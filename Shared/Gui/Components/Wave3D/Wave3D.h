#pragma once

#include <array>
#include <deque>
#include <functional>
#include <vector>

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Gui/Components/Wallpaper/Wallpaper.h"
#include "./Wave3DPaint.h"
#include "./Wave3DTable.h"

// ============================================================================
// 3D 波形表示 (4.5.0)
// ============================================================================
// 線を奥へ重ねて立体に見せる窓。上の「表示」のコンボボックスで 3 つの絵を選ぶ
// (並べる音源を 1 つも持たないプラグインでは、ウェーブテーブルは選べない)。
// SETTINGS で壁紙を敷ける。
//
//   ウェーブテーブル : 横 = 1 周期の位相、縦 = 振幅、奥 = スロット (1 が手前)。
//                      時間の変化ではなく、「スロットを動かしたら音色がどう移るか」の地図。
//                      並べる音源 (WT+・WT / WT2 の変調波形・ADPCM+) は「対象」で選ぶ
//   ウォーターフォール: 横 = 周波数 (対数)、縦 = 強さ、奥 = 時間 (手前が今)。
//                      鳴っている音 (FX の後) を FFT して描く
//   3D オシロ         : 横 = 1 周期、縦 = 振幅、奥 = 時間 (手前が今)。
//                      音の高さに合わせて 1 周期を切り出し、奥へ送る
//
// 鳴っている音は、レベルメーターと同じ LevelMeterFeed から読む。窓を開いて
// いるあいだは、メーターを切っていても書いてもらう (wave3d)。
//
// どの絵も奥行きの軸に見出しと目盛りを付け、何を重ねたものかが分かるようにする。
class GuiWave3D : public juce::Component, private juce::Timer
{
public:
	enum class Mode { wavetable = 0, waterfall = 1, cycles = 2 };

	// 時間を奥へ送る絵の段の数と、1 段の点の数
	static constexpr int historyRows = 48;
	static constexpr int cyclePoints = 128;
	static constexpr int spectrumColumns = 160;

	// 1 秒あたりに送る段の数
	static constexpr int framesPerSecond = 30;

	// FFT の点の数 (2 の 12 乗)
	static constexpr int fftOrder = 12;
	static constexpr int fftSize = 1 << fftOrder;

	// 周期を探すのに読む点の数 (30Hz の 2 周期ぶんが入る)
	static constexpr int pitchSamples = 4096;

	static constexpr int contentWidth = 960;
	static constexpr int contentHeight = 600;
	static constexpr int minWidth = 520;
	static constexpr int minHeight = 360;

	explicit GuiWave3D(const GuiContext& context);

	// 時間の目盛り (seconds 秒前) を付ける奥行き (0 = 手前、1 = いちばん奥)。rowTimes は段を作った
	// 時刻 (ms。先頭が手前)。並んでいる段全体の平均の速さ (1 秒に何段か。全部の段に最小二乗で引いた
	// 直線の傾き) から決める。段を作る間隔が
	// 揺れても目盛りは跳ねず、画面が重くて段の間が空いたときも、だいたい正しい段に付く (4.5.0)。
	// 段が 2 つ未満なら、決めた速さ (framesPerSecond) どおりの位置
	static float tickDepth(const std::deque<double>& rowTimes, double seconds);
	~GuiWave3D() override;

	void paint(juce::Graphics& g) override;
	void resized() override;

	Mode mode() const { return m_mode; }
	void setMode(Mode mode);

	// 並べる音源を 1 つでも持つか (無ければウェーブテーブルは選べない)
	bool hasWavetable() const;

	// ウェーブテーブルで並べる音源 (4.5.0)
	Wave3DTable::Source source() const { return m_source; }
	void setSource(Wave3DTable::Source source);

	// 時間を進める (タイマーから。テストからも呼ぶ)
	void tick();

	// 送った段 (手前が先頭)。テスト用
	const std::deque<std::vector<float>>& rows() const { return m_rows; }

	// 3D オシロで最後に見つけた高さ (Hz)。見つからなければ 0
	double detectedHz() const { return m_detectedHz; }

	bool isPaused() const { return m_paused; }

private:
	GuiContext ctx;

	Mode m_mode = Mode::waterfall;
	bool m_paused = false;

	juce::Label modeLabel;
	juce::ComboBox modeBox;

	// ウェーブテーブルを選んでいるあいだだけ出す「対象」(4.5.0)
	juce::ComboBox sourceBox;

	GuiWave3DTable m_table;
	Wave3DTable::Source m_source = Wave3DTable::Source::wtPlus;
	juce::TextButton pauseBtn;

	// 窓の壁紙 (SETTINGS。4.5.0)。描くたびに場所を見て、変わっていれば読み直す
	GuiWallpaper m_wallpaper;

	// 時間を奥へ送る絵の段。先頭が手前 (今)。段ごとに作った時刻 (ms) も持つ
	std::deque<std::vector<float>> m_rows;
	std::deque<double> m_rowTimes;

	double m_detectedHz = 0.0;

	juce::dsp::FFT m_fft{ fftOrder };
	std::array<float, fftSize> m_window{};
	std::vector<float> m_fftData;
	std::vector<float> m_samples;

	GuiColor::Refresher m_colourRefresher{ [this] { updateButtons(); repaint(); } };

	void timerCallback() override { tick(); }

	void pushRow(std::vector<float> row);
	void pushWaterfall();
	void pushCycle();

	void updateButtons();

	juce::Rectangle<int> plotArea() const;

	using Frame = Wave3DPaint::Frame;

	Frame makeFrame(bool bipolar) const;

	void drawAxes(juce::Graphics& g, const Frame& frame) const;
	void drawDepthTicks(juce::Graphics& g, const Frame& frame, const std::vector<std::pair<float, juce::String>>& ticks) const;

	void paintWavetable(juce::Graphics& g);
	void paintHistory(juce::Graphics& g);
};

class GuiWave3DWindow : public juce::DocumentWindow
{
public:
	GuiWave3DWindow(const GuiContext& context, std::function<void()> onClose);

	GuiWave3D& content() { return *m_content; }

	void closeButtonPressed() override { if (m_onClose) m_onClose(); }

private:
	GuiWave3D* m_content = nullptr;
	std::function<void()> m_onClose;

	GuiColor::Refresher m_colourRefresher{ [this] { setBackgroundColour(GuiColor::Wave3D::WindowBg); } };
};
