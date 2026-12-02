#pragma once

#include <array>
#include <map>
#include <vector>

#include <JuceHeader.h>

#include "Shared/Gui/Components/GenWave/GenWaveRender.h"

// ============================================================================
// 作った波形を 3D で描く (4.5.0)
// ============================================================================
// 生成過程プレビューの枠と、ファイルブラウザーの行のプレビューは「描画」で
// 描き方を選べる。2D はこれまでどおりの線、ほかの 2 つは 3D の窓と同じ絵を
// 枠の中に小さく描く。
//
// 鳴っている音を読む 3D の窓と違い、こちらは作り終えた波形を丸ごと持っている。
// 再生の窓の位置 (今) から前へ、1/30 秒おきの時刻で段を作って奥へ並べる。
// 段の時刻は波形の頭から数えた格子に乗せ、作った段は覚えておく。再生が進んでも、
// 新しく手前に来た段だけを作ればよい。
//
// 3D オシロの 1 周期は、弾いた音の高さ (noteHz) から決め、2D の窓と同じく波形の
// 頭から数えた周期の切れ目を頭にする。高さの推定にもゼロ交差にも頼らないので、
// 倍音の多い音でも形が揺れない。高さの無い音 (RHYTHM) だけは、推定して上がりの
// ゼロ交差でそろえる。

// 描画の方法。選択肢の並びもこの順
enum class Wave3DStyle { flat = 0, waterfall = 1, cycles = 2 };

inline constexpr int wave3DStyleCount = 3;

inline Wave3DStyle wave3DStyleFromIndex(int index)
{
	return (Wave3DStyle)juce::jlimit(0, wave3DStyleCount - 1, index);
}

// 1 段を作る。FFT と作業場所を持つので、持ち主 (窓・ブラウザー) ごとに 1 つ持つ
class Wave3DRowMaker
{
public:
	// 作った波形は 16kHz で持つ。2048 点で 1 bin が約 7.8Hz
	static constexpr int fftOrder = 11;
	static constexpr int fftSize = 1 << fftOrder;

	// 高さの分からない音で、周期を探すのに読む点の数
	static constexpr int pitchSamples = 1024;

	Wave3DRowMaker();

	// end (点の番号) までの音の周波数ごとの強さ (0〜1 が columns 個)
	std::vector<float> waterfall(const GenWaveRender::Wave& wave, double end, int columns);

	// end までの音から cycleCount 周期を切り出したもの (points 点)。分からなければ平ら
	std::vector<float> cycles(const GenWaveRender::Wave& wave, double end, int cycleCount, int points);

private:
	juce::dsp::FFT m_fft{ fftOrder };
	std::array<float, fftSize> m_window{};
	std::vector<float> m_fftData;
	std::vector<float> m_samples;

	// end で終わる count 点の真ん中 (L と R の平均) を m_samples へ写す。頭より前は 0
	void gatherMid(const GenWaveRender::Wave& wave, int end, int count);
};

// 枠 1 つぶんの段。作った段を覚えておく
class Wave3DRows
{
public:
	// 奥行きの段の数と、1 秒あたりの段の数 (奥のいちばん端が約 0.8 秒前)
	static constexpr int rowCount = 24;
	static constexpr int rowsPerSecond = 30;

	static double depthSeconds() { return (double)(rowCount - 1) / (double)rowsPerSecond; }

	// 覚えた段を捨てる。波形を作り直したときに呼ぶ
	void clear();

	// end (再生の窓の右端の点の番号) を今として、手前から奥へ並べた段を返す。
	// 波形の頭より前の段は無いので、始まったばかりは段が少ない
	const std::vector<std::vector<float>>& update(Wave3DRowMaker& maker, const GenWaveRender::Wave& wave,
		Wave3DStyle style, size_t end, int cycleCount, int points);

	const std::vector<std::vector<float>>& rows() const { return m_rows; }

	// 枠の中に描く。area は枠の内側、topInset は上に空ける幅 (枠の見出し)。
	// 3D オシロの値は zoom 倍する (2D の表示倍率と同じ)
	static void paint(juce::Graphics& g, juce::Rectangle<int> area, int topInset,
		const std::vector<std::vector<float>>& rows, Wave3DStyle style, float zoom,
		juce::Colour line, juce::Colour cover, juce::Colour axis, juce::Colour text);

private:
	struct Key
	{
		Wave3DStyle style = Wave3DStyle::flat;
		int cycleCount = 0;
		int points = 0;
		const float* data = nullptr;
		size_t size = 0;
		double sampleRate = 0.0;
		double noteHz = 0.0;

		bool operator==(const Key& other) const
		{
			return style == other.style && cycleCount == other.cycleCount && points == other.points
				&& data == other.data && size == other.size && sampleRate == other.sampleRate && noteHz == other.noteHz;
		}
	};

	Key m_key;
	std::map<int, std::vector<float>> m_cache;
	std::vector<std::vector<float>> m_rows;
};
