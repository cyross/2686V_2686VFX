#pragma once

#include <algorithm>
#include <array>
#include <iterator>
#include <map>
#include <vector>

#include <JuceHeader.h>

#include "Shared/Gui/Components/GenWave/GenWaveRender.h"

// ============================================================================
// 作った波形を 3D で描く (4.5.0)
// ============================================================================
// 生成過程プレビューの枠と、ファイルブラウザーの行のプレビューは「描画」で
// 描き方を選べる。2D (振幅) はこれまでどおりの線、2D (周波数) は今の音の周波数ごとの
// レベルを 1 本の線で、ほかは 3D の窓と同じような絵を枠の中に小さく描く。
//
// 鳴っている音を読む 3D の窓と違い、こちらは作り終えた波形を丸ごと持っている。
// 再生の窓の位置 (今) から前へ、1/30 秒おきの時刻で段を作って奥へ並べる。
// 段の時刻は波形の頭から数えた格子に乗せ、作った段は覚えておく。再生が進んでも、
// 新しく手前に来た段だけを作ればよい。
//
// 描いた絵も枠ごとに作り置きする。段が送られるのは 1 秒に 30 回なので、FPS を
// 上げても、段が変わらないコマは作り置きを貼るだけで済む (21 枠 × 24 段の線を
// コマごとに描くと重い)。
//
// 3D オシロ (周波数) (4.5.0) は、ウォーターフォールと同じく周波数ごとのレベルを並べるが、
// 横軸を線形にし、0Hz から基音 (noteHz) の何倍かまでを取る。倍音が等間隔に並ぶので、
// どの倍音が強いか (倍数の分布) が読みやすい。何倍までかは「表示周期」で選ぶ (harmonicsFor)。
// 高さの無い音 (RHYTHM) は、持っている音の上限 (サンプリング周波数の半分) まで。
//
// 3D オシロの 1 周期は、弾いた音の高さ (noteHz) から決め、2D の窓と同じく波形の
// 頭から数えた周期の切れ目を頭にする。高さの推定にもゼロ交差にも頼らないので、
// 倍音の多い音でも形が揺れない。高さの無い音 (RHYTHM) だけは、推定して上がりの
// ゼロ交差でそろえる。

// 描画の方法。番号は設定に保存するので、足すときは後ろへ (選択肢の並びは addWave3DStyleItems)。
// flat は「2D (振幅)」、cycles は「3D オシロ (振幅)」、harmonics は「3D オシロ (周波数)」、
// flatHarmonics は「2D (周波数)」
enum class Wave3DStyle { flat = 0, waterfall = 1, cycles = 2, harmonics = 3, flatHarmonics = 4 };

inline constexpr int wave3DStyleCount = 5;

// 段を奥へ並べない描き方か (2D の 2 つ)
inline bool wave3DIsFlat(Wave3DStyle style) { return style == Wave3DStyle::flat || style == Wave3DStyle::flatHarmonics; }

// 横軸が、0Hz から基音の何倍かまでの線形の周波数か (2D・3D オシロの「(周波数)」)
inline bool wave3DIsHarmonic(Wave3DStyle style) { return style == Wave3DStyle::harmonics || style == Wave3DStyle::flatHarmonics; }

inline Wave3DStyle wave3DStyleFromIndex(int index)
{
	return (Wave3DStyle)juce::jlimit(0, wave3DStyleCount - 1, index);
}

// 「描画」のコンボボックスへ選択肢を並べる (id は番号 + 1)。生成過程プレビューとファイルブラウザーで共通
void addWave3DStyleItems(juce::ComboBox& box);

// いちばん長い選択肢がきれいに収まる「描画」のコンボボックスの幅 (minimum より狭くはしない)
int wave3DStyleBoxWidth(juce::ComboBox& box, int minimum);

// 枠の中の 3D の線の色。3D オシロ (周波数) だけは別の色 (Wave3D.PreviewFrequencyLine)
juce::Colour wave3DPreviewLine(Wave3DStyle style);

// 「2D (周波数)」の線 (4.5.0)。values は左端から右端へ等間隔に並べた 0〜1 のレベル (0 が area の下端)。
// 横の位置から線の高さと値を読むのは flatSpectrumAt (value は 0〜1。area の外なら false)
void drawFlatSpectrum(juce::Graphics& g, juce::Rectangle<int> area, const std::vector<float>& values, juce::Colour colour, float thickness);
bool flatSpectrumAt(juce::Rectangle<int> area, const std::vector<float>& values, float x, float& y, float& value);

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

	// end (点の番号) までの音の周波数ごとのレベル (0〜1 が columns 個)
	std::vector<float> waterfall(const GenWaveRender::Wave& wave, double end, int columns);

	// end までの音から cycleCount 周期を切り出したもの (points 点)。分からなければ平ら
	std::vector<float> cycles(const GenWaveRender::Wave& wave, double end, int cycleCount, int points);

	// end までの音の、0Hz〜harmonicTopHz の線形の周波数ごとのレベル (0〜1 が columns 個。4.5.0)。
	// channel は 0 = L、1 = 真ん中、2 = R
	std::vector<float> harmonics(const GenWaveRender::Wave& wave, double end, int harmonicCount, int columns, int channel = 1);

	// 3D オシロ (周波数) の横軸の右端 (Hz)。基音の harmonicCount 倍。高さの無い音や、
	// 持っている音の上限 (サンプリング周波数の半分) を超えるときは、その上限
	static double harmonicTopHz(const GenWaveRender::Wave& wave, int harmonicCount);

private:
	juce::dsp::FFT m_fft{ fftOrder };
	std::array<float, fftSize> m_window{};
	std::vector<float> m_fftData;
	std::vector<float> m_samples;

	// end で終わる count 点 (channel。既定は L と R の平均) を m_samples へ写す。頭より前は 0
	void gather(const GenWaveRender::Wave& wave, int end, int count, int channel = 1);
};

// 枠 1 つぶんの段。作った段を覚えておく
class Wave3DRows
{
public:
	// 奥行きの段の数と、1 秒あたりの段の数 (奥のいちばん端が約 0.8 秒前)
	static constexpr int rowCount = 24;
	static constexpr int rowsPerSecond = 30;

	static double depthSeconds() { return (double)(rowCount - 1) / (double)rowsPerSecond; }

	// 3D オシロ (周波数) で、横軸に何倍音までを並べるか。「表示周期」の 1・2・5・10 を
	// 8・16・32・64 倍音にあてる (4.5.0)
	static int harmonicsFor(int cycleCount);

	// 値を -1〜1 で描くか (3D オシロ (振幅) だけ。ほかは 0〜1)
	static bool isBipolar(Wave3DStyle style) { return style == Wave3DStyle::cycles; }

	// 描いた線の上に point があれば、その段の横の位置 (0〜1) と値 (表示倍率を掛ける前) を返す。
	// area・topInset・style・zoom は paint に渡したもの。手前の段に隠れているところは拾わない。
	// tolerance は線からどれだけ離れていてもよいか (画素。4.5.0)
	bool hitTest(juce::Rectangle<int> area, int topInset, Wave3DStyle style, float zoom, juce::Point<float> point,
		float& position, float& value, float tolerance = 3.5f) const;

	// 覚えた段を捨てる。波形を作り直したときに呼ぶ
	void clear();

	// end (再生の窓の右端の点の番号) を今として、手前から奥へ並べた段を返す。
	// 波形の頭より前の段は無いので、始まったばかりは段が少ない
	const std::vector<std::vector<float>>& update(Wave3DRowMaker& maker, const GenWaveRender::Wave& wave,
		Wave3DStyle style, size_t end, int cycleCount, int points);

	const std::vector<std::vector<float>>& rows() const { return m_rows; }

	// 段を並べ直した回数。段が変わらなければ増えない (絵の作り置きを使える)
	juce::uint32 revision() const { return m_revision; }

	// 枠の中に描く (update で並べた段)。area は枠の内側、topInset は上に空ける幅
	// (枠の見出し)。3D オシロの値は zoom 倍する (2D の表示倍率と同じ)。
	// 段・大きさ・倍率・色が前と同じなら、作り置きの絵を貼るだけにする
	void paint(juce::Graphics& g, juce::Rectangle<int> area, int topInset, Wave3DStyle style, float zoom,
		juce::Colour line, juce::Colour axis, juce::Colour text);

	// 作り置きの絵を作り直した回数 (テスト用)
	int renderCount() const { return m_renderCount; }

	// 右上の「奥: 0.8 秒前」の字。段が送られても変わらないので、絵とは別に作り置きする
	// (字を描くのは段を描くより重い)
	static juce::String depthLabel();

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

	// 今並べている段の手前の番号 (格子の番号)。-1 なら並べていない
	int m_front = -1;
	juce::uint32 m_revision = 0;

	// 動かない絵 (床の線と奥行きの字) と、それを作ったときの条件。大きさや色が変わらなければ
	// 作り直さない (なめらかな線や字を描くのは、段を描くより重い)
	struct StaticKey
	{
		int width = 0;
		int height = 0;
		int topInset = 0;
		bool bipolar = false;
		juce::uint32 axis = 0;
		juce::uint32 text = 0;
		juce::String label;

		bool operator==(const StaticKey& other) const
		{
			return width == other.width && height == other.height && topInset == other.topInset && bipolar == other.bipolar
				&& axis == other.axis && text == other.text && label == other.label;
		}
	};

	juce::Image m_static;
	StaticKey m_staticKey;

	// 段まで描いた絵 (動かない絵を写して、段を画素で描き足したもの) と、それを作ったときの条件
	struct ImageKey
	{
		juce::uint32 revision = 0;
		Wave3DStyle style = Wave3DStyle::flat;
		float zoom = 0.0f;
		juce::uint32 line = 0;

		bool operator==(const ImageKey& other) const
		{
			return revision == other.revision && style == other.style && zoom == other.zoom && line == other.line;
		}
	};

	juce::Image m_image;
	ImageKey m_imageKey;
	bool m_hasImage = false;
	int m_renderCount = 0;

	// 床の線と奥行きの字を描く。image は scale 倍の画素、area は枠の内側の大きさ (左上が 0)
	static void renderStatic(juce::Image& image, float scale, juce::Rectangle<int> area, int topInset, bool bipolar,
		juce::Colour axis, juce::Colour text, const juce::String& label);
};
