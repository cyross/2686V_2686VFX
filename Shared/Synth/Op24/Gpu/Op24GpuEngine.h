// OP24 を GPU で鳴らす (4.5.0)
//
// SETTINGS の「GPU を使う」を入れ、NVIDIA の RTX があるときだけ働く。
//
// ■ 1 ブロック遅らせる
// GPU には今のブロックを計算させておき、手元ではひとつ前に出来上がっている音を返す。
// 音のスレッドは GPU を待たないので、CPU の負荷はほぼ 0 になる。代わりにプラグインの出力は
// latencySamples() だけ遅れる (ホストへ知らせるので、再生のときは DAW が補正する)。
// CPU で鳴らす声も同じだけ遅らせて、GPU の声と揃える。
//
// ■ GPU で鳴らす声
// 押したときに eligible() を通った声だけ。通らない機能 (LFO・PITCH ENV・PCM など) を使う声は、
// これまでどおり CPU で鳴らす。音を止めずに切り替えられるのは押し直したときだけ。
//
// ■ どう渡すか
// 押したときや値が変わったときの計算 (周波数・エンベロープの増分・つなぎ方) は CPU の音源が
// これまでどおり行い、その結果をブロックごとに写して GPU へ渡す。GPU は 1 サンプルずつの
// 計算 (エンベロープを進める・波形・変調・補間) だけを受け持つ。
//
// 呼ぶ順 (音のスレッド):
//   beginBlock → (シンセが声ごとに) startVoice / releaseVoice / render → endBlock
#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <vector>

#include "Shared/Core/Gpu/GpuOpenCl.h"
#include "./Op24GpuTypes.h"

class Op24Core;
struct Op24Params;

namespace Op24Gpu
{
	class Engine
	{
	public:
		Engine() = default;
		~Engine();

		Engine(const Engine&) = delete;
		Engine& operator=(const Engine&) = delete;

		// prepareToPlay から。GPU の上に置き場を作り、カーネルを組む。使えなければ ready() が false
		void prepare(double hostRate, int maxBlock, int voices);
		void release();

		// GPU で鳴らせる用意ができているか。鳴らしている途中で GPU が使えなくなったら false に戻る
		// (もう一度 prepare すれば、やり直せる)
		bool ready() const { return m_ready && !m_failed.load(std::memory_order_relaxed); }

		// 入れているあいだの出力の遅れ (サンプル)
		int latencySamples() const { return m_latency; }

		// ---- 音のスレッド ----

		// ブロックの頭で呼ぶ。enable が切り替わったら true を返す (呼ぶ側で声を止め、遅れを知らせ直す)
		bool beginBlock(bool enable, int numSamples);

		// このブロックで GPU の道を使っているか
		bool active() const { return m_active; }

		// 声が GPU で鳴らせるか (押したときに 1 回だけ見る)
		static bool eligible(const Op24Params& params, const Op24Core& core, bool usesArp);

		// 押した。CPU の音源は noteOn を済ませてあること。受けられなければ false (CPU で鳴らす)
		bool startVoice(int slot, const Op24Core& core, float tapGain);

		// 離した
		void releaseVoice(int slot);

		// 声をすぐに止めた (ボイスを奪われたなど)
		void killVoice(int slot);

		// シンセが声に描かせる区切り。音は書かず、GPU へ渡す区切りとして積む
		void render(int slot, const Op24Core& core, const Op24Params& chip, int startSample, int numSamples);

		// GPU の側で鳴り終わったか (ひとつ前に出来上がった結果で見る)
		bool finished(int slot) const;

		// ブロックの終わりに呼ぶ。buffer には CPU で鳴らした声が入っている。
		// GPU へ今のブロックを頼み、buffer を「遅らせた CPU の声 + 出来上がった GPU の声」に置き換える
		void endBlock(juce::AudioBuffer<float>& buffer);

	private:
		struct Slot
		{
			int segmentCount = 0;
			int paramCount = 0;
			bool needParams = true;
			bool startedThisBlock = false;
			std::int32_t pendingFlags = 0;
			std::uint32_t generation = 0;
			float tapGain = 1.0f;
			int paramIndex = 0;   // いま使う値の組 (この頼みの中の番号)
			int initIndex = 0;    // 押したときの状態 (この頼みの中の番号)
		};

		// GPU へ頼んだ 1 ブロックぶん
		struct Job
		{
			bool busy = false;
			std::int64_t start = 0;
			int numSamples = 0;
			GpuCl::Event done = nullptr;

			// GPU へ渡す写し (書き込みが済むまで手放さない)
			std::vector<VoiceParams> params;
			std::vector<VoiceState> inits;
			std::vector<Segment> segments;
			std::vector<std::int32_t> segmentCounts;
			std::vector<std::uint32_t> generations;

			// GPU から受け取るもの。ページを固定したメモリー (pinned) に置く。
			// ふつうのメモリーへ読むと、NVIDIA のドライバーは「待たない」読み出しでも GPU が終わるまで
			// その場で待つ (1 ブロックに 2ms ほど CPU を使っていた)
			float* out = nullptr;             // L: [0, stride)、R: [stride, 2 stride)
			std::int32_t* alive = nullptr;
			GpuCl::Mem pinOut = nullptr;
			GpuCl::Mem pinAlive = nullptr;
		};

		static constexpr int jobCount = 3;

		bool m_ready = false;
		bool m_active = false;

		// GPU への頼みが失敗した (ドライバーの再起動・GPU の取り外しなど)。音のスレッドが立て、
		// 次のブロックから CPU で鳴らす。prepare で下ろす
		std::atomic<bool> m_failed{ false };
		int m_voices = 0;
		int m_stride = 0;      // 1 ブロックの最大の長さ
		int m_latency = 0;
		int m_blockSamples = 0;
		double m_hostRate = 44100.0;

		std::vector<Slot> m_slots;

		// いま組み立てている頼みに積んだ数
		int m_paramUsed = 0;
		int m_initUsed = 0;

		// 鳴り終わりの判定。最後に出来上がった頼みの結果
		std::vector<std::int32_t> m_alive;
		std::vector<std::uint32_t> m_aliveGeneration;

		std::array<Job, jobCount> m_jobs;
		int m_nextJob = 0;

		// 出力の時間軸。CPU の声と GPU の声をここへ足し、latency だけ遅れて読み出す
		std::vector<float> m_ringL;
		std::vector<float> m_ringR;
		int m_ringMask = 0;
		std::int64_t m_time = 0;

		// OpenCL
		GpuCl::Context m_context = nullptr;
		GpuCl::Queue m_queue = nullptr;
		GpuCl::Program m_program = nullptr;
		GpuCl::Kernel m_renderKernel = nullptr;
		GpuCl::Kernel m_mixKernel = nullptr;
		GpuCl::Mem m_stateBuf = nullptr;
		GpuCl::Mem m_paramBuf = nullptr;
		GpuCl::Mem m_initBuf = nullptr;
		GpuCl::Mem m_segmentBuf = nullptr;
		GpuCl::Mem m_countBuf = nullptr;
		GpuCl::Mem m_voiceOutBuf = nullptr;
		GpuCl::Mem m_outBuf = nullptr;
		GpuCl::Mem m_aliveBuf = nullptr;

		bool buildProgram();
		void resetTimeline();
		bool waitJob(Job& job);
		void collectJob(Job& job);
		void receiveJob(Job& job);
		void submitJob();

		void fillParams(VoiceParams& p, const Op24Core& core, const Op24Params& chip, float tapGain) const;
		void fillInit(VoiceState& s, const Op24Core& core) const;
		static void fillRouting(VoiceParams& p, const Op24Core& core);
	};
}
