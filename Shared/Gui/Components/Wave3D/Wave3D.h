#pragma once

#include <array>
#include <deque>
#include <functional>
#include <vector>

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiContext.h"

// ============================================================================
// 3D 波形表示 (4.5.0)
// ============================================================================
// 線を奥へ重ねて立体に見せる窓。上の切り替えで 3 つの絵を選ぶ。
//
//   ウェーブテーブル : 横 = 1 周期の位相、縦 = 振幅、奥 = WT+ のスロット (1 が手前)。
//                      時間の変化ではなく、「スロットを動かしたら音色がどう移るか」の地図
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
	~GuiWave3D() override;

	void paint(juce::Graphics& g) override;
	void resized() override;

	Mode mode() const { return m_mode; }
	void setMode(Mode mode);

	// WT+ があるか (無ければウェーブテーブルは選べない)
	bool hasWavetable() const;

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

	juce::TextButton wavetableBtn;
	juce::TextButton waterfallBtn;
	juce::TextButton cyclesBtn;
	juce::TextButton pauseBtn;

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

	// 奥行き depth (0 = 手前、1 = いちばん奥) の段の線を描く。values は 0〜1 の
	// 横位置に並んだ値。bipolar なら -1〜1、そうでなければ 0〜1
	struct Frame
	{
		juce::Rectangle<float> area;
		float depthDx = 0.0f;
		float depthDy = 0.0f;
		float rowWidth = 0.0f;
		float rowHeight = 0.0f;
		bool bipolar = true;

		juce::Point<float> at(float depth, float x, float value) const;
		float baseY(float depth) const;
	};

	Frame makeFrame(bool bipolar) const;

	void drawRow(juce::Graphics& g, const Frame& frame, float depth, const std::vector<float>& values, juce::Colour colour, float thickness) const;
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
