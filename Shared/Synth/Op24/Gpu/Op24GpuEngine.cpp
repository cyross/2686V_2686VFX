#include "./Op24GpuEngine.h"
#include "./Op24GpuKernel.h"

#include <algorithm>
#include <cstring>

#include "../SynthOp24.h"
#include "../SynthOp24Params.h"

namespace Op24Gpu
{
	namespace
	{
		// WT AMP MOD を切ってあるときに返す倍率 (GenWtAmpModulator::process と同じ)
		float wtAmpIdle(const WtAmpModParams& p) { return std::max(p.min, p.max); }

		// PITCH ENV が引くカーブが、切ってあるか線形か
		bool pitchCurveIsLinear(const CurveCore* curve, int position)
		{
			if (curve == nullptr || !curve->audioEnabled()) return true;

			constexpr int target = (int)CurveParams::Target::PitchEnv;

			for (const auto prm : { CurveParams::TargetPitchEnv::Ar, CurveParams::TargetPitchEnv::Dr, CurveParams::TargetPitchEnv::Rr })
				if (!curve->audioLinear(position, target, (int)prm)) return false;

			return true;
		}

		// AMP ENV が引くカーブが、切ってあるか線形か (GPU は線形までしか引けない)
		bool curveIsLinear(const CurveCore* curve, int position)
		{
			if (curve == nullptr || !curve->audioEnabled()) return true;

			constexpr int target = (int)CurveParams::Target::AmpEnv;

			for (const auto prm : { CurveParams::TargetAmpEnv::Ar, CurveParams::TargetAmpEnv::Dr, CurveParams::TargetAmpEnv::Sr, CurveParams::TargetAmpEnv::Rr })
				if (!curve->audioLinear(position, target, (int)prm)) return false;

			return true;
		}

		// SSG HW AMP ENV を切ってあるときに返す倍率 (SsgHwEnv::process と同じ。スムースは切の前提)
		float ssgHwIdle(const SsgHwEnvParams& p) { return std::max(p.min, p.max); }

		int nextPow2(int v)
		{
			int p = 1;
			while (p < v) p <<= 1;
			return p;
		}

		size_t roundUp(size_t v, size_t to) { return (v + to - 1) / to * to; }
	}

	Engine::~Engine()
	{
		release();
	}

	// ========================================================================
	// 用意と片付け
	// ========================================================================
	void Engine::prepare(double hostRate, int maxBlock, int voices)
	{
		release();

		if (!GpuCl::status().available || voices <= 0 || hostRate <= 0.0) return;

		m_hostRate = hostRate;
		m_voices = voices;
		m_stride = std::max(4096, std::max(1, maxBlock) * 2);

		// 1 ブロック遅らせる。ホストのブロックがごく短いときも GPU が間に合うよう、256 サンプルは取る
		m_latency = std::max(maxBlock, 256);

		m_slots.assign((size_t)voices, Slot{});
		m_alive.assign((size_t)voices, 1);
		m_aliveGeneration.assign((size_t)voices, 0);

		for (auto& job : m_jobs) {
			job = Job{};
			job.params.resize((size_t)voices * maxParamSets);
			job.inits.resize((size_t)voices);
			job.segments.resize((size_t)voices * maxSegments);
			job.segmentCounts.resize((size_t)voices);
			job.generations.resize((size_t)voices);
		}

		const int ringSize = nextPow2(m_latency + m_stride * 2);

		m_ringL.assign((size_t)ringSize, 0.0f);
		m_ringR.assign((size_t)ringSize, 0.0f);
		m_ringMask = ringSize - 1;

		if (!buildProgram()) {
			release();
			return;
		}

		m_ready = true;
		m_failed.store(false, std::memory_order_relaxed);
		m_active = false;
		resetTimeline();
	}

	bool Engine::buildProgram()
	{
		const auto& cl = GpuCl::api();
		GpuCl::Device device = GpuCl::device();
		GpuCl::Int err = 0;

		m_context = cl.createContext(nullptr, 1, &device, nullptr, nullptr, &err);
		if (m_context == nullptr || err != GpuCl::success) return false;

		m_queue = cl.createCommandQueue(m_context, device, 0, &err);
		if (m_queue == nullptr || err != GpuCl::success) return false;

		const char* parts[std::size(kernelSourceParts)];
		for (size_t i = 0; i < std::size(kernelSourceParts); ++i) parts[i] = kernelSourceParts[i];

		m_program = cl.createProgramWithSource(m_context, (GpuCl::UInt)std::size(parts), parts, nullptr, &err);
		if (m_program == nullptr || err != GpuCl::success) return false;

		if (cl.buildProgram(m_program, 1, &device, "-cl-std=CL1.2", nullptr, nullptr) != GpuCl::success) {
			char log[4096] = {};
			cl.getProgramBuildInfo(m_program, device, 0x1183, sizeof(log) - 1, log, nullptr);
			DBG("OP24 GPU kernel build failed: " << log);
			return false;
		}

		m_renderKernel = cl.createKernel(m_program, "render", &err);
		if (m_renderKernel == nullptr || err != GpuCl::success) return false;

		m_mixKernel = cl.createKernel(m_program, "mix", &err);
		if (m_mixKernel == nullptr || err != GpuCl::success) return false;

		auto make = [&](GpuCl::Mem& mem, size_t bytes) {
			mem = cl.createBuffer(m_context, GpuCl::memReadWrite, std::max<size_t>(bytes, 16), nullptr, &err);
			return mem != nullptr && err == GpuCl::success;
		};

		const size_t v = (size_t)m_voices;

		if (!make(m_stateBuf, v * sizeof(VoiceState))) return false;
		if (!make(m_paramBuf, v * maxParamSets * sizeof(VoiceParams))) return false;
		if (!make(m_initBuf, v * sizeof(VoiceState))) return false;
		if (!make(m_segmentBuf, v * maxSegments * sizeof(Segment))) return false;
		if (!make(m_countBuf, v * sizeof(std::int32_t))) return false;
		if (!make(m_voiceOutBuf, v * 2 * (size_t)m_stride * sizeof(float))) return false;
		if (!make(m_outBuf, 2 * (size_t)m_stride * sizeof(float))) return false;
		if (!make(m_aliveBuf, v * sizeof(std::int32_t))) return false;

		// 受け取り先はページを固定したメモリーにして、ずっと写像 (map) したままにする
		auto pin = [&](GpuCl::Mem& mem, size_t bytes, void*& ptr) {
			mem = cl.createBuffer(m_context, GpuCl::memReadWrite | GpuCl::memAllocHostPtr, std::max<size_t>(bytes, 16), nullptr, &err);
			if (mem == nullptr || err != GpuCl::success) return false;

			ptr = cl.enqueueMapBuffer(m_queue, mem, GpuCl::trueValue, GpuCl::mapRead | GpuCl::mapWrite, 0, std::max<size_t>(bytes, 16), 0, nullptr, nullptr, &err);
			return ptr != nullptr && err == GpuCl::success;
		};

		for (auto& job : m_jobs) {
			void* out = nullptr;
			void* alive = nullptr;

			if (!pin(job.pinOut, 2 * (size_t)m_stride * sizeof(float), out)) return false;
			job.out = static_cast<float*>(out);

			if (!pin(job.pinAlive, v * sizeof(std::int32_t), alive)) return false;
			job.alive = static_cast<std::int32_t*>(alive);
		}

		// 鳴っていない状態から始める
		std::vector<VoiceState> zero(v);
		std::memset(zero.data(), 0, zero.size() * sizeof(VoiceState));
		cl.enqueueWriteBuffer(m_queue, m_stateBuf, GpuCl::trueValue, 0, v * sizeof(VoiceState), zero.data(), 0, nullptr, nullptr);

		const std::int32_t voices = m_voices;
		const std::int32_t stride = m_stride;

		cl.setKernelArg(m_renderKernel, 0, sizeof(GpuCl::Mem), &m_stateBuf);
		cl.setKernelArg(m_renderKernel, 1, sizeof(GpuCl::Mem), &m_paramBuf);
		cl.setKernelArg(m_renderKernel, 2, sizeof(GpuCl::Mem), &m_initBuf);
		cl.setKernelArg(m_renderKernel, 3, sizeof(GpuCl::Mem), &m_segmentBuf);
		cl.setKernelArg(m_renderKernel, 4, sizeof(GpuCl::Mem), &m_countBuf);
		cl.setKernelArg(m_renderKernel, 5, sizeof(GpuCl::Mem), &m_voiceOutBuf);
		cl.setKernelArg(m_renderKernel, 6, sizeof(GpuCl::Mem), &m_aliveBuf);
		cl.setKernelArg(m_renderKernel, 7, sizeof(std::int32_t), &voices);
		cl.setKernelArg(m_renderKernel, 9, sizeof(std::int32_t), &stride);

		cl.setKernelArg(m_mixKernel, 0, sizeof(GpuCl::Mem), &m_voiceOutBuf);
		cl.setKernelArg(m_mixKernel, 1, sizeof(GpuCl::Mem), &m_outBuf);
		cl.setKernelArg(m_mixKernel, 2, sizeof(std::int32_t), &voices);
		cl.setKernelArg(m_mixKernel, 4, sizeof(std::int32_t), &stride);

		return true;
	}

	void Engine::release()
	{
		if (m_queue != nullptr) GpuCl::api().finish(m_queue);

		for (auto& job : m_jobs) {
			if (job.done != nullptr) GpuCl::api().releaseEvent(job.done);

			if (job.pinOut != nullptr) {
				if (job.out != nullptr) GpuCl::api().enqueueUnmapMemObject(m_queue, job.pinOut, job.out, 0, nullptr, nullptr);
				GpuCl::api().releaseMemObject(job.pinOut);
			}

			if (job.pinAlive != nullptr) {
				if (job.alive != nullptr) GpuCl::api().enqueueUnmapMemObject(m_queue, job.pinAlive, job.alive, 0, nullptr, nullptr);
				GpuCl::api().releaseMemObject(job.pinAlive);
			}

			job = Job{};
		}

		if (m_queue != nullptr) GpuCl::api().finish(m_queue);

		auto drop = [](GpuCl::Mem& m) { if (m != nullptr) { GpuCl::api().releaseMemObject(m); m = nullptr; } };

		drop(m_stateBuf);
		drop(m_paramBuf);
		drop(m_initBuf);
		drop(m_segmentBuf);
		drop(m_countBuf);
		drop(m_voiceOutBuf);
		drop(m_outBuf);
		drop(m_aliveBuf);

		if (m_renderKernel != nullptr) { GpuCl::api().releaseKernel(m_renderKernel); m_renderKernel = nullptr; }
		if (m_mixKernel != nullptr) { GpuCl::api().releaseKernel(m_mixKernel); m_mixKernel = nullptr; }
		if (m_program != nullptr) { GpuCl::api().releaseProgram(m_program); m_program = nullptr; }
		if (m_queue != nullptr) { GpuCl::api().releaseCommandQueue(m_queue); m_queue = nullptr; }
		if (m_context != nullptr) { GpuCl::api().releaseContext(m_context); m_context = nullptr; }

		m_ready = false;
		m_active = false;
	}

	// 頼んでいたものを全部終わらせ、時間軸を空にする
	void Engine::resetTimeline()
	{
		for (auto& job : m_jobs) {
			if (!job.busy) continue;

			waitJob(job);
			job.busy = false;
		}

		std::fill(m_ringL.begin(), m_ringL.end(), 0.0f);
		std::fill(m_ringR.begin(), m_ringR.end(), 0.0f);
		m_time = 0;
		m_nextJob = 0;

		for (auto& s : m_slots) s = Slot{};

		std::fill(m_alive.begin(), m_alive.end(), 1);
		std::fill(m_aliveGeneration.begin(), m_aliveGeneration.end(), 0u);
	}

	// ========================================================================
	// GPU で鳴らせる声か
	// ========================================================================
	bool Engine::eligible(const Op24Params& p, const Op24Core& c, bool usesArp)
	{
		if (usesArp) return false;

		// チャンネル
		if (p.delay > 0.0f) return false;
		if (p.glLfo.pmEnable || p.glLfo.amEnable) return false;
		if (!p.ampEnvG.bypass || !p.ssgSwEnv256g.bypass || !p.ssgSwPEnv256g.bypass) return false;
		if (p.ssgHwEnv.enable || p.ssgHwEnv.smooth) return false;
		if (p.ssgHwPEnv.enable || p.ssgHwPEnv.smooth) return false;
		if (p.wtMod.enable || p.wtAmpMod.enable) return false;

		// オペレーター
		for (const auto& o : p.op) {
			if (o.delay > 0.0f) return false;
			if (o.ssgEnv256Enable || o.ssgPEnv256Enable || o.tlEnvEnable) return false;
			if (o.se.eg > 0) return false;
			if (o.lfo.pmEnable || o.lfo.amEnable) return false;
			if (o.ssgHwEnv.enable || o.ssgHwEnv.smooth) return false;
			if (o.ssgHwPEnv.enable || o.ssgHwPEnv.smooth) return false;
			if (o.wtMod.enable || o.wtAmpMod.enable) return false;
			if (o.waveSelect == Op24PrValue::pcmIndex || o.waveSelect == Op24PrValue::wtIndex || o.waveSelect == Op24PrValue::wt2Index || o.waveSelect == Op24PrValue::ssgIndex) return false;
		}

		// 音源の中の状態
		if (c.m_modWheel != 0.0f) return false;
		if (c.m_isMonoMode) return false;
		if (c.m_probe != nullptr) return false;
		if (c.m_delayLeft > 0) return false;
		if (c.m_paramMod.hasEnvs()) return false;

		// カーブを描いてあるときは CPU で。切ってあるか、AMP ENV の 4 つがどれも線形ならよい
		// (OP24S・OP24V はカーブが常に入なので、線形かどうかで分ける)
		for (const auto& op : c.m_operators) {
			const auto& env = op.m_ampAdsr;

			if (!curveIsLinear(env.m_curveCore, env.m_positionIndex)) return false;

			const auto& pitch = op.m_pitchAdsr;

			if (op.m_params.pitchEnvEnable && !pitch.bypass && !pitchCurveIsLinear(pitch.m_curveCore, pitch.targetIndex)) return false;
		}

		return true;
	}

	// ========================================================================
	// CPU の音源から値を写す
	// ========================================================================
	void Engine::fillParams(VoiceParams& p, const Op24Core& c, const Op24Params& chip, float tapGain) const
	{
		std::memset(&p, 0, sizeof(p));

		for (int i = 0; i < ops; ++i) {
			const auto& op = c.m_operators[(size_t)i];
			const auto& env = op.m_ampAdsr;
			auto& o = p.op[i];

			o.phaseDelta = op.m_phaseDelta;
			o.targetLevel = op.m_targetLevel;
			o.attackInc = env.m_attackInc;
			o.decayDec = env.m_decayDec;
			o.sustainRateDec = env.m_sustainRateDec;
			o.releaseDec = env.m_releaseDec;
			o.currentReleaseDec = env.getReleaseDec();
			o.releaseTimeInc = env.m_releaseTimeInc;
			o.sustain = env.m_sustain;
			o.al = env.m_al;
			o.fbScale = (op.m_fbx != 0.0f) ? op.m_fbScale : 0.0f;
			o.pcmSpeed = op.m_params.pcm.speed;
			o.ampConst = wtAmpIdle(op.m_params.wtAmpMod) * ssgHwIdle(op.m_params.ssgHwEnv);
			o.wave = op.m_params.waveSelect;

			std::int32_t f = 0;
			if (env.m_bypass) f |= opFlagBypass;
			if (env.m_alEnable) f |= opFlagAlEnable;
			if (env.m_zeroDecay) f |= opFlagZeroDecay;
			if (env.m_kor) f |= opFlagKor;
			if (env.m_xof) f |= opFlagXof;
			if (env.m_curveCore != nullptr) f |= opFlagCurvePath;
			if (env.m_curveCore != nullptr && env.m_curveCore->audioEnabled()) f |= opFlagCurveLinear;

			// PITCH ENV
			const auto& pitch = op.m_pitchAdsr;

			if (op.m_params.pitchEnvEnable && !pitch.bypass) f |= opFlagPitch;
			if (pitch.keep) f |= opFlagPitchKeep;
			if (pitch.dr <= 0.0f) f |= opFlagPitchDrZero;
			if (pitch.m_curveCore != nullptr && pitch.m_curveCore->audioEnabled()) f |= opFlagPitchCurveLinear;

			o.pitchAttackDelta = pitch.attackDelta;
			o.pitchDecayDelta = pitch.decayDelta;
			o.pitchReleaseDelta = pitch.releaseDelta;
			o.pitchStl = (float)pitch.stl;
			o.pitchAtl = (float)pitch.atl;
			o.pitchSsl = (float)pitch.ssl;
			o.pitchRll = (float)pitch.rll;
			o.pitchEnd = pitch.endCents();
			if (c.m_opRun[(size_t)i]) f |= opFlagRun;
			if (c.m_opMask[(size_t)i]) f |= opFlagMask;
			o.flags = f;
		}

		fillRouting(p, c);

		p.stepSize = c.m_targetRate / c.m_hostSampleRate;
		p.level = c.m_level;
		p.quantSteps = c.m_quantizeSteps;
		p.interpMode = c.m_interpMode;

		float panL = c.m_panpot_l_rate;
		float panR = c.m_panpot_r_rate;
		c.m_unison.applyPan(panL, panR);

		p.panL = panL;
		p.panR = panR;
		p.gainComp = c.m_unison.getGainComp();
		p.coreAmp = ssgHwIdle(chip.ssgHwEnv) * wtAmpIdle(chip.wtAmpMod);
		p.tapGain = tapGain;

		// オペレーター単位のステレオ化
		p.opStereo = c.m_stereo.enable ? 1 : 0;

		for (int i = 0; i < ops; ++i) {
			p.opGainL[i] = c.m_stereo.gainL[(size_t)i];
			p.opGainR[i] = c.m_stereo.gainR[(size_t)i];
			p.opLpfCoef[i] = c.m_stereo.lpfCoef[(size_t)i];
			p.opWide[i] = c.m_stereo.wide[(size_t)i];
		}
	}

	// 変調を、使うところだけの並びと段にする。1 本で 0 番から順に回したときと同じ値を読むよう段を決める:
	//  - dest が src の今の 1 点の音 (ふつうの変調) か、書いたあとの fb1・fb2 (src < dest のフィードバック) を
	//    読むなら、src より後の段にする
	//  - dest が自分より後ろの src の fb1・fb2 を読む (書かれる前の値を読む) なら、src を dest より前の段にしない。
	//    同じ段では、どれも読み終えてから書くので、書かれる前の値を読める
	void Engine::fillRouting(VoiceParams& p, const Op24Core& c)
	{
		float mod[ops][ops] = {};
		float fb[ops][ops] = {};

		for (int d = 0; d < ops; ++d) {
			const auto& r = c.m_activeRoutings[(size_t)d];

			for (int m = 0; m < r.modCount; ++m) mod[d][r.mods[(size_t)m].srcOp] += r.mods[(size_t)m].amount;
			for (int f = 0; f < r.fbModCount; ++f) fb[d][r.fbMods[(size_t)f].srcOp] += r.fbMods[(size_t)f].amount;

			p.outLevel[d] = r.outLevel;
		}

		std::int32_t stages = 0;

		for (int d = 0; d < ops; ++d) {
			const bool run = c.m_opRun[(size_t)d];

			p.modCount[d] = 0;
			p.fbCount[d] = 0;
			p.stage[d] = -1;

			if (!run) continue;

			std::int32_t stage = 0;

			for (int src = 0; src < ops; ++src) {
				// 鳴らさないオペレーターは今の 1 点の音が 0 のまま。CPU と同じく、正の量だけを足す
				if (src < d && mod[d][src] > 0.0f && c.m_opRun[(size_t)src]) {
					const int k = p.modCount[d]++;
					p.modSrc[d][k] = (std::uint8_t)src;
					p.modAmt[d][k] = mod[d][src];
					stage = std::max(stage, p.stage[src] + 1);
				}

				if (fb[d][src] > 0.0f) {
					const int k = p.fbCount[d]++;
					p.fbSrc[d][k] = (std::uint8_t)src;
					p.fbAmt[d][k] = fb[d][src];
					if (src < d && c.m_opRun[(size_t)src]) stage = std::max(stage, p.stage[src] + 1);
				}
			}

			// 前のオペレーターが、自分の書かれる前の fb1・fb2 を読む
			for (int prev = 0; prev < d; ++prev)
				if (p.stage[prev] >= 0 && fb[prev][d] > 0.0f) stage = std::max(stage, p.stage[prev]);

			p.stage[d] = stage;
			stages = std::max(stages, stage + 1);
		}

		p.stageCount = stages;
	}

	void Engine::fillInit(VoiceState& s, const Op24Core& c) const
	{
		std::memset(&s, 0, sizeof(s));

		for (int i = 0; i < ops; ++i) {
			const auto& op = c.m_operators[(size_t)i];
			const auto& env = op.m_ampAdsr;

			s.phase[i] = op.m_phase;
			s.level[i] = op.m_currentLevel;
			s.progress[i] = env.m_phaseProgress;
			s.attackStart[i] = env.m_attackStartLevel;
			s.releaseStart[i] = env.m_releaseStartLevel;
			s.fb1[i] = op.m_fb1;
			s.fb2[i] = op.m_fb2;
			s.envState[i] = (std::int32_t)env.m_state;

			const auto& pitch = op.m_pitchAdsr;

			s.pitchState[i] = (std::int32_t)pitch.state;
			s.pitchProgress[i] = pitch.phaseProgress;
			s.pitchCents[i] = pitch.currentCents;
			s.pitchReleaseStart[i] = pitch.releaseStartCents;
		}

		s.rateAcc = c.m_rateAccumulator;

		for (int k = 0; k < 4; ++k) {
			s.interp[k] = c.m_interp.s[k];
			s.interpR[k] = c.m_interpR.s[k];
		}

		for (int i = 0; i < ops; ++i) {
			s.opLpf[i] = c.m_stereo.lpfState[(size_t)i];
			std::memcpy(s.opWideState[i], c.m_stereo.wideState[(size_t)i].state.data(), sizeof(s.opWideState[i]));
		}

		s.lastSample = c.m_lastSample;
		s.prevSample = c.m_prevSample;
		s.alive = 1;
	}

	// ========================================================================
	// 音のスレッド
	// ========================================================================
	bool Engine::beginBlock(bool enable, int numSamples)
	{
		const bool want = enable && ready();
		const bool changed = want != m_active;

		if (changed) {
			m_active = want;
			resetTimeline();
		}

		m_blockSamples = std::clamp(numSamples, 0, m_stride);

		if (!m_active) return changed;

		// いま組み立てる頼みの入れ物を空ける (3 つ前の頼みが残っていれば、ここで受け取る)
		Job& job = m_jobs[(size_t)m_nextJob];

		if (job.busy) receiveJob(job);

		m_paramUsed = 0;
		m_initUsed = 0;

		for (auto& s : m_slots) {
			s.segmentCount = 0;
			s.paramCount = 0;
			s.needParams = true;
			s.startedThisBlock = false;
		}

		return changed;
	}

	bool Engine::startVoice(int slot, const Op24Core& core, float tapGain)
	{
		if (!m_active || slot < 0 || slot >= m_voices) return false;

		auto& s = m_slots[(size_t)slot];

		// 1 ブロックに 2 度押されたとき・値の組を使い切ったときは CPU で鳴らす
		if (s.startedThisBlock || s.paramCount >= maxParamSets || m_initUsed >= m_voices) return false;

		Job& job = m_jobs[(size_t)m_nextJob];

		fillInit(job.inits[(size_t)m_initUsed], core);

		s.initIndex = m_initUsed++;
		s.pendingFlags = flagStart;
		s.needParams = true;
		s.startedThisBlock = true;
		s.tapGain = tapGain;
		++s.generation;

		return true;
	}

	void Engine::releaseVoice(int slot)
	{
		if (slot < 0 || slot >= m_voices) return;

		m_slots[(size_t)slot].pendingFlags |= flagRelease;
	}

	void Engine::killVoice(int slot)
	{
		if (slot < 0 || slot >= m_voices) return;

		auto& s = m_slots[(size_t)slot];

		// 区切りを積まなくなるので、GPU の側の声はそれきり何も書かない
		s.pendingFlags = 0;
		++s.generation;
	}

	void Engine::render(int slot, const Op24Core& core, const Op24Params& chip, int startSample, int numSamples)
	{
		if (!m_active || slot < 0 || slot >= m_voices || numSamples <= 0) return;

		auto& s = m_slots[(size_t)slot];
		Job& job = m_jobs[(size_t)m_nextJob];

		// 値はブロックの頭 (と押した直後) に 1 回だけ写す
		if (s.needParams && s.paramCount < maxParamSets && m_paramUsed < (int)job.params.size()) {
			fillParams(job.params[(size_t)m_paramUsed], core, chip, s.tapGain);
			s.paramIndex = m_paramUsed++;
			++s.paramCount;
			s.needParams = false;
		}

		const float bend = core.m_operators[0].m_pitchBendRatio;
		Segment* list = job.segments.data() + (size_t)slot * maxSegments;

		if (s.segmentCount < maxSegments) {
			Segment& g = list[s.segmentCount++];

			g.start = startSample;
			g.count = numSamples;
			g.flags = s.pendingFlags;
			g.paramSet = s.paramIndex;
			g.bend = bend;
			g.initIndex = s.initIndex;

			s.pendingFlags = 0;
		}
		else {
			// 区切りが多すぎるとき (ピッチベンドが細かく来たなど) は、最後の区切りを延ばす。
			// 離した印などは次のブロックへ持ち越す
			Segment& g = list[maxSegments - 1];

			g.count = startSample + numSamples - g.start;
			g.bend = bend;
		}
	}

	bool Engine::finished(int slot) const
	{
		if (slot < 0 || slot >= m_voices) return true;

		return m_aliveGeneration[(size_t)slot] == m_slots[(size_t)slot].generation && m_alive[(size_t)slot] == 0;
	}

	// 出来上がるのを待つ。出来上がらなかったら false
	bool Engine::waitJob(Job& job)
	{
		if (job.done == nullptr) return false;

		const bool ok = GpuCl::api().waitForEvents(1, &job.done) == GpuCl::success;

		GpuCl::api().releaseEvent(job.done);
		job.done = nullptr;

		return ok;
	}

	// 出来上がるのを待って受け取る。失敗していたら、受け取り先には前の音が残っているので捨て、
	// 次のブロックから CPU で鳴らす
	void Engine::receiveJob(Job& job)
	{
		if (waitJob(job)) {
			collectJob(job);
			return;
		}

		job.busy = false;
		m_failed.store(true, std::memory_order_relaxed);
	}

	// 出来上がった音を時間軸へ足し、鳴り終わりの印を受け取る
	void Engine::collectJob(Job& job)
	{
		const float* l = job.out;
		const float* r = l + m_stride;

		for (int k = 0; k < job.numSamples; ++k) {
			const int idx = (int)((job.start + k) & m_ringMask);

			m_ringL[(size_t)idx] += l[k];
			m_ringR[(size_t)idx] += r[k];
		}

		for (int v = 0; v < m_voices; ++v) {
			m_alive[(size_t)v] = job.alive[(size_t)v];
			m_aliveGeneration[(size_t)v] = job.generations[(size_t)v];
		}

		job.busy = false;
	}

	void Engine::submitJob()
	{
		const auto& cl = GpuCl::api();
		Job& job = m_jobs[(size_t)m_nextJob];
		const int n = m_blockSamples;

		job.start = m_time;
		job.numSamples = n;

		for (int v = 0; v < m_voices; ++v) {
			job.segmentCounts[(size_t)v] = m_slots[(size_t)v].segmentCount;
			job.generations[(size_t)v] = m_slots[(size_t)v].generation;
		}

		const auto nb = GpuCl::falseValue;

		// 1 つでも断られたら、残りは頼まない
		bool ok = true;
		auto check = [&ok](GpuCl::Int result) { ok = ok && result == GpuCl::success; };

		if (ok && m_paramUsed > 0) check(cl.enqueueWriteBuffer(m_queue, m_paramBuf, nb, 0, (size_t)m_paramUsed * sizeof(VoiceParams), job.params.data(), 0, nullptr, nullptr));
		if (ok && m_initUsed > 0) check(cl.enqueueWriteBuffer(m_queue, m_initBuf, nb, 0, (size_t)m_initUsed * sizeof(VoiceState), job.inits.data(), 0, nullptr, nullptr));

		if (ok) check(cl.enqueueWriteBuffer(m_queue, m_segmentBuf, nb, 0, job.segments.size() * sizeof(Segment), job.segments.data(), 0, nullptr, nullptr));
		if (ok) check(cl.enqueueWriteBuffer(m_queue, m_countBuf, nb, 0, job.segmentCounts.size() * sizeof(std::int32_t), job.segmentCounts.data(), 0, nullptr, nullptr));

		const std::int32_t count = n;

		if (ok) check(cl.setKernelArg(m_renderKernel, 8, sizeof(std::int32_t), &count));
		if (ok) check(cl.setKernelArg(m_mixKernel, 3, sizeof(std::int32_t), &count));

		// 声 1 つに 32 本 (カーネルの LANES)
		const size_t renderGlobal = (size_t)m_voices * 32;
		const size_t renderLocal = 32;
		const size_t mixGlobal = roundUp((size_t)std::max(n, 1), 64);
		const size_t mixLocal = 64;

		if (ok) check(cl.enqueueNDRangeKernel(m_queue, m_renderKernel, 1, nullptr, &renderGlobal, &renderLocal, 0, nullptr, nullptr));
		if (ok) check(cl.enqueueNDRangeKernel(m_queue, m_mixKernel, 1, nullptr, &mixGlobal, &mixLocal, 0, nullptr, nullptr));

		// 使うのは頭の n サンプルだけなので、L と R をそれぞれその分だけ読む
		// (長さ 0 の読み出しは断られるので、長さ 0 のブロックでも 1 サンプルは読む)
		const size_t readBytes = (size_t)std::max(n, 1) * sizeof(float);

		if (ok) check(cl.enqueueReadBuffer(m_queue, m_outBuf, nb, 0, readBytes, job.out, 0, nullptr, nullptr));
		if (ok) check(cl.enqueueReadBuffer(m_queue, m_outBuf, nb, (size_t)m_stride * sizeof(float), readBytes, job.out + m_stride, 0, nullptr, nullptr));
		if (ok) check(cl.enqueueReadBuffer(m_queue, m_aliveBuf, nb, 0, (size_t)m_voices * sizeof(std::int32_t), job.alive, 0, nullptr, &job.done));
		if (ok) check(cl.flush(m_queue));

		if (!ok) {
			// 頼めた読み出しがあっても、書かれる先はこのエンジンが持ち続けるので、そのまま放っておける
			if (job.done != nullptr) {
				cl.releaseEvent(job.done);
				job.done = nullptr;
			}

			m_failed.store(true, std::memory_order_relaxed);
			return;
		}

		job.busy = true;
		m_nextJob = (m_nextJob + 1) % jobCount;
	}

	void Engine::endBlock(juce::AudioBuffer<float>& buffer)
	{
		if (!m_active) return;

		const int n = std::min(buffer.getNumSamples(), m_blockSamples);
		float* outL = buffer.getWritePointer(0);
		float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : outL;

		// 1. CPU で鳴らした声を時間軸へ置く
		for (int k = 0; k < n; ++k) {
			const int idx = (int)((m_time + k) & m_ringMask);

			m_ringL[(size_t)idx] += outL[k];
			m_ringR[(size_t)idx] += outR[k];
		}

		// 2. GPU へ今のブロックを頼む
		submitJob();

		// 3. 読み出す範囲に掛かる頼みを受け取る (古い順)。ふつうはひとつ前のブロックで、もう出来ている
		const std::int64_t readStart = m_time - m_latency;
		const std::int64_t readEnd = readStart + n;

		for (int i = 0; i < jobCount; ++i) {
			Job& job = m_jobs[(size_t)((m_nextJob + i) % jobCount)];

			if (!job.busy || job.start >= readEnd) continue;

			receiveJob(job);
		}

		// 4. 遅らせた音を書き戻す
		for (int k = 0; k < n; ++k) {
			const std::int64_t t = readStart + k;

			if (t < 0) {
				outL[k] = 0.0f;
				if (outR != outL) outR[k] = 0.0f;
				continue;
			}

			const int idx = (int)(t & m_ringMask);

			outL[k] = m_ringL[(size_t)idx];
			if (outR != outL) outR[k] = m_ringR[(size_t)idx];

			m_ringL[(size_t)idx] = 0.0f;
			m_ringR[(size_t)idx] = 0.0f;
		}

		m_time += n;
	}
}
