#include "./FmSsgWave.h"

#include <algorithm>
#include <cmath>

#include "Shared/Core/Synth/ChipDac.h"
#include "Shared/Synth/Ssg/SynthSsg.h"

void FmSsgWave::prepare(double sampleRate)
{
	if (sampleRate > 0.0) m_sampleRate = sampleRate;

	m_noiseGen.prepare(m_sampleRate);

	// DUTY / PEAK RATIO ENV はカーブを持たない
	m_dutyEnv.prepare(0, -1, m_sampleRate);
	m_peakEnv.prepare(0, -1, m_sampleRate);
}

void FmSsgWave::setSampleRate(double sampleRate)
{
	if (sampleRate <= 0.0) return;

	m_sampleRate = sampleRate;

	m_noiseGen.updateTargetRate(m_sampleRate);
	m_dutyEnv.updateTargetSampleRate(m_sampleRate);
	m_peakEnv.updateTargetSampleRate(m_sampleRate);
}

void FmSsgWave::setParameters(const FmSsgWaveParams& params)
{
	m_params = params;

	m_hold.setParameters(params.hold);
	m_dutyEnv.setParameters(params.dutyEnv);
	m_peakEnv.setParameters(params.peakEnv);

	m_noiseGen.setFcMode(params.noise.moreFc);
	m_noiseGen.setParameters({ .level = params.tn.noiseLevel, .noiseOnNote = params.tn.noiseOnNote, .baseFreq = params.tn.noiseFreq });
}

void FmSsgWave::noteOn(bool isLegato)
{
	m_hold.reset();

	if (isLegato) return;

	m_2a03Filter.reset();
	m_triFcFilter.reset();
	m_noiseFcFilter.reset();
	m_ssgDcCut.reset();

	if (m_params.dutyEnvEnable) m_dutyEnv.noteOn();
	if (m_params.peakEnvEnable) m_peakEnv.noteOn();
}

void FmSsgWave::noteOff()
{
	if (m_params.dutyEnvEnable) m_dutyEnv.noteOff();
	if (m_params.peakEnvEnable) m_peakEnv.noteOff();
}

void FmSsgWave::updateFrequency(float frequency)
{
	m_noiseGen.updateFrequency(frequency);
	m_noiseGen.updateDelta();
}

float FmSsgWave::baseDuty() const
{
	const int preset = std::clamp(m_params.duty.preset, 0, (int)SsgCore::dutyPresets.size() - 1);

	float duty = m_params.duty.mode == 0 ? SsgCore::dutyPresets[(size_t)preset] : m_params.duty.var;

	if (m_params.duty.invert) duty = 1.0f - duty;

	return duty;
}

float FmSsgWave::advance(float phaseInc, float speed)
{
	// 矩形波のデューティ比。DUTY RATIO ENV が入っていればその値 (Invert は掛けない)
	m_pulseDuty = baseDuty();

	if (m_params.dutyEnvEnable) m_pulseDuty = std::clamp(m_dutyEnv.process() / 100.0f, 0.0f, 1.0f);

	// 三角波の頂点。PEAK RATIO ENV が入っていればその値
	m_triPeak = m_params.peakEnvEnable ? std::clamp(m_peakEnv.process(), 0.0f, 1.0f) : m_params.tri.peak;

	m_silent2A03 = false;

	// 2A03 の鳴り方では、周波数を 11bit タイマーの刻みへ寄せる。
	// 実際に位相を進める量 (速さを掛けたもの) で寄せ、t < 8 は鳴らさない。
	if (is2A03()) {
		m_2a03Filter.prepare(m_sampleRate, m_params.duty.moreFc ? Pulse2A03::OutputFilter::Model::Fc : Pulse2A03::OutputFilter::Model::Nes);

		const double effective = (double)phaseInc * (double)speed * m_sampleRate;
		const double quantized = Pulse2A03::quantizeFrequency(effective);

		if (quantized <= 0.0 || speed <= 0.0f) m_silent2A03 = true;
		else phaseInc = (float)(quantized / m_sampleRate / (double)speed);
	}

	// 三角波の More Real FC。周波数を三角波のタイマー (矩形波の倍の段) へ寄せる
	if (isTri2A03()) {
		m_triFcFilter.prepare(m_sampleRate, Pulse2A03::OutputFilter::Model::Fc);

		const double effective = (double)phaseInc * (double)speed * m_sampleRate;
		const double quantized = Tnd2A03::quantizeTriangleFrequency(effective);

		if (quantized <= 0.0 || speed <= 0.0f) m_silent2A03 = true;
		else phaseInc = (float)(quantized / m_sampleRate / (double)speed);
	}

	if (m_params.noise.moreFc) m_noiseFcFilter.prepare(m_sampleRate, Pulse2A03::OutputFilter::Model::Fc);

	if (isSsgReal()) m_ssgDcCut.prepare(m_sampleRate);

	m_phaseInc = phaseInc;

	m_noiseGen.generate();

	return phaseInc;
}

float FmSsgWave::sample(double phase)
{
	// 部分再生。波形を引く位相だけを動かし、進み方は変えない。
	double windowed = phase - std::floor(phase);

	const bool muted = m_hold.windowPhase(windowed);

	const float wavePhase = (float)windowed;

	const bool use2A03 = is2A03();
	const bool useTri2A03 = isTri2A03();
	const bool ssgReal = isSsgReal();

	float toneSample = 0.0f;
	float fcFluc = 0.0f;

	if (m_params.waveform == 0) // Pulse
	{
		if (use2A03) {
			// 実機の 4 種のデューティ比へ寄せ、0 / 1 の単極で出す。直流はあとのフィルタが抜く。
			toneSample = m_silent2A03 ? 0.0f : Pulse2A03::sample(wavePhase, Pulse2A03::nearestDuty(m_pulseDuty));
		}
		else if (ssgReal) {
			// SSG はデューティ比 50% 固定。0 / 1 の単極で出し、直流はあとで抜く
			toneSample = wavePhase < 0.5f ? 1.0f : 0.0f;
		}
		else {
			float currentDuty = m_pulseDuty;

			// 極端なデューティ比による波形消失を防ぐ最低保証
			const float minDuty = m_phaseInc;

			if (currentDuty < minDuty) currentDuty = minDuty;
			if (currentDuty > 1.0f - minDuty) currentDuty = 1.0f - minDuty;

			toneSample = (wavePhase < currentDuty) ? 1.0f : -1.0f;

			if (m_params.duty.fc) {
				fcFluc = (wavePhase < currentDuty)
					? -m_params.duty.fcFluc * (wavePhase / currentDuty)
					: m_params.duty.fcFluc * ((wavePhase - currentDuty) / (1.0f - currentDuty));
			}
		}
	}
	else if (useTri2A03) // Triangle (2A03)
	{
		// 4bit × 32 段の階段。0〜1 の単極で出し、直流はあとのフィルタが抜く
		toneSample = m_silent2A03 ? 0.0f : Tnd2A03::triangle(wavePhase);
	}
	else // Triangle / Saw
	{
		const float k = std::clamp(m_triPeak, 0.001f, 0.999f);

		if (wavePhase < k) toneSample = -1.0f + 2.0f * (wavePhase / k);
		else toneSample = 1.0f - 2.0f * ((wavePhase - k) / (1.0f - k));
	}

	// 区間の外で端の値を保たない側は 0 にする
	if (muted) toneSample = 0.0f;

	// 決めた回数まで回したら、キーが離れるまで同じ値を出し続ける
	if (m_hold.isHolding()) toneSample = m_hold.holdValue();

	// 2A03 の出力の後ろのフィルタ。単極の 0〜1 を通すので、振れ幅を
	// ほかの矩形波 (-1〜1) へ揃えるために 2 倍する。
	if (use2A03) toneSample = m_2a03Filter.process(toneSample) * 2.0f;
	else if (useTri2A03) toneSample = m_triFcFilter.process(toneSample) * 2.0f;

	const float mix = m_params.tn.mix;

	if (ssgReal) {
		// SSG はトーンとノイズを論理積で混ぜる。0〜1 の単極のまま直流カットへ通し、
		// 振れ幅をほかの矩形波へ揃える
		const float mixed = SsgReal::mix(toneSample * m_params.tn.tone, m_noiseGen.bit() * m_noiseGen.gainLevel(), mix);

		return m_ssgDcCut.process(mixed) * 2.0f;
	}

	float noiseSample = m_noiseGen.generateSample(mix);

	// ノイズの More Real FC。単極の 0〜1 を FC の出力のフィルタへ通し、振れ幅を揃える
	if (m_params.noise.moreFc) noiseSample = m_noiseFcFilter.process(noiseSample) * 2.0f;

	return toneSample * m_params.tn.tone * (1.0f - mix) + noiseSample + fcFluc;
}

float FmSsgWave::volume(float level) const
{
	// 2A03 の音量は 4bit。エンベロープの値を 16 段へ丸め、DAC の曲がりを通す。
	if (is2A03()) return Pulse2A03::volume(level);

	// More Real SSG は SSG の音量のレジスタ (16 段) の表を通す
	if (isSsgReal()) return SsgDac::volume(level);

	return level;
}

float FmSsgWave::shape(double phase) const
{
	double windowed = phase - std::floor(phase);

	const bool muted = m_hold.windowPhase(windowed);

	const float wavePhase = (float)windowed;

	float toneSample = 0.0f;

	if (m_params.waveform == 0) {
		const float duty = std::clamp(baseDuty(), 0.0f, 1.0f);

		if (is2A03()) toneSample = Pulse2A03::sample(wavePhase, Pulse2A03::nearestDuty(duty)) * 2.0f - 1.0f;
		else if (isSsgReal()) toneSample = wavePhase < 0.5f ? 1.0f : -1.0f;
		else toneSample = wavePhase < duty ? 1.0f : -1.0f;
	}
	else if (isTri2A03()) {
		toneSample = Tnd2A03::triangle(wavePhase) * 2.0f - 1.0f;
	}
	else {
		const float k = std::clamp(m_params.tri.peak, 0.001f, 0.999f);

		if (wavePhase < k) toneSample = -1.0f + 2.0f * (wavePhase / k);
		else toneSample = 1.0f - 2.0f * ((wavePhase - k) / (1.0f - k));
	}

	if (muted) toneSample = 0.0f;

	return toneSample * m_params.tn.tone;
}
