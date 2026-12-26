#pragma once

#include <array>
#include <deque>
#include <functional>
#include <memory>
#include <vector>

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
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
//   ウォーターフォール: 横 = 周波数 (対数)、縦 = レベル、奥 = 時間 (手前が今)。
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
	static constexpr int contentHeight = 718;
	static constexpr int minWidth = 740;
	static constexpr int minHeight = 388;

	// 縦の倍率のナッジの数 (4.5.0)
	static constexpr int zoomNudgeCount = 10;

	explicit GuiWave3D(const GuiContext& context);

	// 時間の目盛り (seconds 秒前) を付ける奥行き (0 = 手前、1 = いちばん奥)。段はいつも
	// 1/framesPerSecond 秒おきに並ぶ (advance) ので、目盛りの位置は動かない (4.5.0)
	static constexpr float tickDepth(double seconds)
	{
		return (float)(seconds * (double)framesPerSecond / (double)(historyRows - 1));
	}

	~GuiWave3D() override;

	void paint(juce::Graphics& g) override;
	void resized() override;
	// スペースで再生・停止、Ctrl + ↑・↓ で縦の倍率を 0.1 ずつ、Ctrl + ←・→ で 1.0 ずつ、Ctrl + Q で 1 倍 (4.5.0)
	bool keyPressed(const juce::KeyPress& key) override;
	bool keyStateChanged(bool isKeyDown) override;

	void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

	// 縦の倍率 (4.5.0)。3 つの絵で共通。値は GuiProcessorHost::wave3dZoom に持ち、設定ファイルへ保存する
	float zoom() const;
	void setZoom(float zoom);

	// 段の値を zoom 倍した、描く高さ。振幅 (bipolar) は 0 から上下へ伸ばし、オシロと同じく枠 (±1) で
	// 切る。レベルは床 (-90dB) から上へ伸ばし、軸の上へはみ出したぶんも描く (山の形を残す)
	static float zoomedValue(float value, float zoom, bool bipolar);

	Mode mode() const { return m_mode; }
	void setMode(Mode mode);

	// 並べる音源を 1 つでも持つか (無ければウェーブテーブルは選べない)
	bool hasWavetable() const;

	// ウェーブテーブルで並べる音源 (4.5.0)
	Wave3DTable::Source source() const { return m_source; }
	void setSource(Wave3DTable::Source source);

	// 段を 1 つ送る (テストからも呼ぶ)
	void tick();

	// 時刻 nowMs まで進める (タイマーから)。タイマーの間隔は揺れるので、呼ばれた回数ではなく
	// 経った時間のぶんだけ、1/framesPerSecond 秒おきの段を送る (早ければ送らず、遅れれば
	// 抜けたぶんも、その時刻の音から作って埋める)。送った段の数を返す (4.5.0)
	int advance(double nowMs);

	// 送った段 (手前が先頭)。テスト用
	const std::deque<std::vector<float>>& rows() const { return m_rows; }

	// 3D オシロで最後に見つけた高さ (Hz)。見つからなければ 0
	double detectedHz() const { return m_detectedHz; }

	bool isPaused() const { return m_paused; }

	// 再生と停止を切り替える。時間を送らないウェーブテーブルでは何もしない
	void togglePause();

	// 音から段を計算した回数 (テスト用)。遅れを埋めるときも、残っている音のぶんしか増えない
	int analysedRows() const { return m_analysedRows; }

	// 「ピーク値表示」で値を添える山と谷 (4.5.0)。position は横 0〜1、value は縦の倍率を掛ける前の値
	struct Peak
	{
		float position = 0.0f;
		float value = 0.0f;
		bool dip = false;
		juce::String text;
	};

	static constexpr int maxPeaks = 8;

	// いちばん手前の段 (ウェーブテーブルでは鳴らしているスロット) の山と谷。際立つ順
	std::vector<Peak> peaks();

private:
	GuiContext ctx;

	Mode m_mode = Mode::waterfall;
	bool m_paused = false;
	GuiKeys::Latch m_keyLatch;

	// 縦の倍率を 0.1 の刻みで動かす (ナッジの ±0.1 と、矢印キー)
	void nudgeZoom(float delta);

	juce::Label modeLabel;
	juce::ComboBox modeBox;
	GuiComboSkin modeBoxSkin{ modeBox };

	// ウェーブテーブルを選んでいるあいだだけ出す「対象」(4.5.0)
	juce::ComboBox sourceBox;
	GuiComboSkin sourceBoxSkin{ sourceBox };

	GuiWave3DTable m_table;
	Wave3DTable::Source m_source = Wave3DTable::Source::wtPlus;
	juce::TextButton pauseBtn;

	// 山と谷に値を添えるか (4.5.0)
	GuiSwitchToggle peakToggle;

	// 縦の倍率 (4.5.0)
	juce::Label zoomLabel;
	GuiZoomSlider zoomSlider;
	std::vector<std::unique_ptr<GuiTextButton>> zoomNudgeButtons;

	// 窓の壁紙 (SETTINGS。4.5.0)。描くたびに場所を見て、変わっていれば読み直す
	GuiWallpaper m_wallpaper;

	// 時間を奥へ送る絵の段。先頭が手前 (今)。どの段の間も 1/framesPerSecond 秒
	std::deque<std::vector<float>> m_rows;

	// 手前の段の時刻 (ms)。負なら、まだ送っていない (開いたばかり・一時停止のあと)
	double m_frontMs = -1.0;

	double m_detectedHz = 0.0;
	int m_analysedRows = 0;

	// ウォーターフォールの手前の段の山 (列の番号と周波数)。列は粗いので、周波数は FFT から詰めて覚えておく
	std::vector<std::pair<int, double>> m_spectrumPeaks;

	juce::dsp::FFT m_fft{ fftOrder };
	std::array<float, fftSize> m_window{};
	std::vector<float> m_fftData;
	std::vector<float> m_samples;

	GuiColor::Refresher m_colourRefresher{ [this] { updateButtons(); repaint(); } };

	void timerCallback() override { m_keyLatch.refresh(); advance(juce::Time::getMillisecondCounterHiRes()); }

	void pushRow(std::vector<float> row);
	// back は、最新の音から何点前で終わる音から作るか
	void pushRowAt(int back);
	void pushWaterfall(int back);
	void pushCycle(int back);

	void updateButtons();

	juce::Rectangle<int> plotArea() const;

	// 段を縦の倍率で伸ばして描く
	void drawRow(juce::Graphics& g, const Wave3DPaint::Frame& frame, float depth, std::vector<float> values,
		juce::Colour colour, float thickness) const;

	using Frame = Wave3DPaint::Frame;

	Frame makeFrame(bool bipolar) const;

	void drawAxes(juce::Graphics& g, const Frame& frame) const;
	void drawPeaks(juce::Graphics& g, const Frame& frame, float depth);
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

	// 開いた直後は窓そのものがキー入力を受けるので、中身へ渡す (4.5.0)
	bool keyPressed(const juce::KeyPress& key) override { return m_content->keyPressed(key) || juce::DocumentWindow::keyPressed(key); }
	bool keyStateChanged(bool isKeyDown) override { return m_content->keyStateChanged(isKeyDown) || juce::DocumentWindow::keyStateChanged(isKeyDown); }

private:
	GuiWave3D* m_content = nullptr;
	std::function<void()> m_onClose;

	GuiColor::Refresher m_colourRefresher{ [this] { setBackgroundColour(GuiColor::Wave3D::WindowBg); } };
};
