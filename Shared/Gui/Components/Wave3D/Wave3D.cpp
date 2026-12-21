#include "./Wave3D.h"

#include <algorithm>
#include <cmath>

#include "./Wave3DMath.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
#include "Shared/Core/Gui/GuiScopeZoom.h"
#include "Shared/Core/Processor/ProcessorKeys.h"

namespace
{
	constexpr int margin = 8;
	constexpr int barHeight = 28;
	constexpr int gap = 6;

	constexpr int modeLabelWidth = 40;
	constexpr int modeBoxWidth = 220;
	constexpr int sourceBoxWidth = 150;
	constexpr int pauseButtonWidth = 90;
	constexpr int peakToggleWidth = 130;
	constexpr int zoomLabelWidth = 60;
	constexpr int zoomTextBoxWidth = 44;
	constexpr int zoomSliderMaxWidth = 220;

	// 2 段目 (縦の倍率のつまみとナッジ)
	constexpr int zoomRowHeight = 22;
	constexpr int nudgeWidth = 44;
	constexpr int nudgeGap = 4;

	// 操作の段 (2 段) の高さ。この下が描く面
	constexpr int controlsHeight = margin + barHeight + gap + zoomRowHeight + margin;

	// 縦の倍率のナッジ。色の分け方はほかの値のナッジと同じ (増減・基準・上げる・下げる)
	struct ZoomNudge
	{
		const char* title;
		float value;
		bool add;
		GuiColor::Entry& colour;
	};

	const std::array<ZoomNudge, GuiWave3D::zoomNudgeCount>& zoomNudges()
	{
		using namespace GuiColor::ValueNudge;

		static const std::array<ZoomNudge, GuiWave3D::zoomNudgeCount> specs{ {
			{ "-0.1", -0.1f, true, Step },
			{ "x0.1", 0.1f, false, Down }, { "x0.5", 0.5f, false, Down },
			{ "x1.0", 1.0f, false, Base },
			{ "x1.5", 1.5f, false, Up }, { "x2.0", 2.0f, false, Up }, { "x4.0", 4.0f, false, Up },
			{ "x8.0", 8.0f, false, Up }, { "x16", 16.0f, false, Up },
			{ "+0.1", 0.1f, true, Step },
		} };

		return specs;
	}

	// 描く面の周りに空ける余裕 (左は縦の軸の字、右は奥行きの目盛り、下は横の軸の字)
	constexpr int plotLeft = 64;
	constexpr int plotRight = 150;
	constexpr int plotTop = 30;
	constexpr int plotBottom = 46;

	constexpr float textSize = 12.0f;

	constexpr float backAlpha = Wave3DPaint::backAlpha;

	// 選択肢の番号は Mode の値 + 1
	int modeId(GuiWave3D::Mode mode) { return (int)mode + 1; }
}

GuiWave3D::GuiWave3D(const GuiContext& context) : ctx(context), m_table(context)
{
	m_fftData.assign((size_t)fftSize * 2, 0.0f);
	m_samples.assign((size_t)pitchSamples, 0.0f);

	juce::dsp::WindowingFunction<float>::fillWindowingTables(m_window.data(), (size_t)fftSize,
		juce::dsp::WindowingFunction<float>::hann, false);

	// 表示 (絵の選択)。並べる音源を持たないプラグインでは、ウェーブテーブルを選べなくする
	modeLabel.setText(EditorGuiText::Wave3D::modeLabel, juce::dontSendNotification);
	modeLabel.setFont(juce::FontOptions(13.0f));
	modeLabel.setJustificationType(juce::Justification::centredLeft);
	addAndMakeVisible(modeLabel);

	modeBox.addItem(hasWavetable() ? EditorGuiText::Wave3D::modeWavetable.get()
		: EditorGuiText::Wave3D::modeWavetable.get() + " (" + EditorGuiText::Wave3D::modeWavetableMissing.get() + ")", modeId(Mode::wavetable));
	modeBox.addItem(EditorGuiText::Wave3D::modeWaterfall, modeId(Mode::waterfall));
	modeBox.addItem(EditorGuiText::Wave3D::modeCycles, modeId(Mode::cycles));
	modeBox.setItemEnabled(modeId(Mode::wavetable), hasWavetable());
	modeBox.onChange = [this] {
		if (modeBox.getSelectedId() > 0) setMode((Mode)(modeBox.getSelectedId() - 1));
	};
	addAndMakeVisible(modeBox);

	// 対象 (並べる音源)。プラグインに無いものは選べなくする
	for (int i = 0; i < Wave3DTable::sourceCount; ++i)
	{
		const auto source = (Wave3DTable::Source)i;

		sourceBox.addItem(Wave3DTable::name(source), i + 1);
		sourceBox.setItemEnabled(i + 1, m_table.available(source));
	}

	m_source = m_table.firstAvailable();
	sourceBox.setTooltip(EditorGuiText::Wave3D::sourceTooltip);
	sourceBox.onChange = [this] {
		if (sourceBox.getSelectedId() > 0) setSource((Wave3DTable::Source)(sourceBox.getSelectedId() - 1));
	};
	addChildComponent(sourceBox);

	pauseBtn.setTooltip(EditorGuiText::Wave3D::pauseTooltip);
	pauseBtn.onClick = [this] { togglePause(); };
	addAndMakeVisible(pauseBtn);

	peakToggle.setButtonText(EditorGuiText::Wave3D::peakValues);
	peakToggle.setTooltip(EditorGuiText::Wave3D::peakValuesTooltip);
	peakToggle.setToggleState(ctx.audioProcessor.wave3dPeakValues, juce::dontSendNotification);
	peakToggle.onClick = [this] {
		ctx.audioProcessor.wave3dPeakValues = peakToggle.getToggleState();
		repaint();
	};
	addAndMakeVisible(peakToggle);

	// 縦の倍率。範囲も効き方もリアルタイムのオシロのつまみ (GuiScopeZoom) と同じ
	zoomLabel.setText(EditorGuiText::Wave3D::zoomLabel, juce::dontSendNotification);
	zoomLabel.setFont(juce::FontOptions(13.0f));
	zoomLabel.setJustificationType(juce::Justification::centredLeft);
	zoomLabel.setTooltip(EditorGuiText::Wave3D::zoomTooltip);
	addAndMakeVisible(zoomLabel);

	zoomSlider.setRange(GuiScopeZoom::zoomMin, GuiScopeZoom::zoomMax, 0.01);
	zoomSlider.setSkewFactorFromMidPoint(1.0);
	zoomSlider.setNumDecimalPlacesToDisplay(2);
	zoomSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, zoomTextBoxWidth, 18);
	zoomSlider.setDoubleClickReturnValue(true, 1.0);
	zoomSlider.setTooltip(EditorGuiText::Wave3D::zoomTooltip);
	zoomSlider.setValue(zoom(), juce::dontSendNotification);
	zoomSlider.onValueChange = [this] { setZoom((float)zoomSlider.getValue()); };
	addAndMakeVisible(zoomSlider);

	// ナッジ (4.5.0)。決まった倍率へ一度で合わせる。両端は 0.1 ずつの増減
	for (const auto& spec : zoomNudges())
	{
		auto button = std::make_unique<GuiTextButton>(ctx);

		button->setup(GuiTextButton::Config{ .parent = *this, .id = "", .title = spec.title,
			.font = juce::Font(juce::FontOptions(12.0f)), .bgColor = spec.colour.get(), .isReset = false, .darkenWhenPressed = true });
		button->onClick = [this, &spec] {
			if (spec.add) nudgeZoom(spec.value);
			else setZoom(spec.value);
		};

		zoomNudgeButtons.push_back(std::move(button));
	}

	// 窓を開いているあいだは、メーターを切っていても音を書いてもらう
	ctx.audioProcessor.levelMeterFeed.wave3d.store(true, std::memory_order_relaxed);

	updateButtons();

	// キー操作 (4.5.0) はこの窓でまとめて受ける
	GuiKeys::leaveKeysToWindow(*this);
	setWantsKeyboardFocus(true);

	startTimerHz(framesPerSecond);
}

GuiWave3D::~GuiWave3D()
{
	stopTimer();

	ctx.audioProcessor.levelMeterFeed.wave3d.store(false, std::memory_order_relaxed);
}

bool GuiWave3D::hasWavetable() const
{
	return m_table.anyAvailable();
}

void GuiWave3D::setSource(Wave3DTable::Source source)
{
	if (m_table.available(source)) m_source = source;

	updateButtons();
	repaint();
}

void GuiWave3D::setMode(Mode mode)
{
	if (mode == Mode::wavetable && !hasWavetable()) mode = Mode::waterfall;

	if (mode != m_mode)
	{
		m_mode = mode;

		// 絵が変われば、奥へ送ってきた段の意味も変わる
		m_rows.clear();
		m_spectrumPeaks.clear();
		m_frontMs = -1.0;
		m_detectedHz = 0.0;

		// 止めたまま絵を変えると、捨てた段の代わりが来ず、軸だけになってしまう。動かし直す
		m_paused = false;
	}

	updateButtons();
	repaint();
}

void GuiWave3D::updateButtons()
{
	modeBox.setSelectedId(modeId(m_mode), juce::dontSendNotification);

	// 選んでいる絵の説明を出す
	switch (m_mode)
	{
	case Mode::wavetable: modeBox.setTooltip(EditorGuiText::Wave3D::modeWavetableTooltip); break;
	case Mode::waterfall: modeBox.setTooltip(EditorGuiText::Wave3D::modeWaterfallTooltip); break;
	default: modeBox.setTooltip(EditorGuiText::Wave3D::modeCyclesTooltip); break;
	}

	modeLabel.setColour(juce::Label::textColourId, GuiColor::Wave3D::AxisText);
	zoomLabel.setColour(juce::Label::textColourId, GuiColor::Wave3D::AxisText);

	for (size_t i = 0; i < zoomNudgeButtons.size(); ++i)
		zoomNudgeButtons[i]->setColour(juce::TextButton::buttonColourId, zoomNudges()[i].colour.get());

	sourceBox.setSelectedId((int)m_source + 1, juce::dontSendNotification);
	sourceBox.setVisible(m_mode == Mode::wavetable);
	modeBox.setColour(juce::ComboBox::backgroundColourId, GuiColor::GenWave::WindowControlBg);
	modeBox.setColour(juce::ComboBox::textColourId, GuiColor::GenWave::WindowControlText);
	modeBox.setColour(juce::ComboBox::outlineColourId, GuiColor::GenWave::WindowControlOutline);
	modeBox.setColour(juce::ComboBox::arrowColourId, GuiColor::GenWave::WindowControlText);

	sourceBox.setColour(juce::ComboBox::backgroundColourId, GuiColor::GenWave::WindowControlBg);
	sourceBox.setColour(juce::ComboBox::textColourId, GuiColor::GenWave::WindowControlText);
	sourceBox.setColour(juce::ComboBox::outlineColourId, GuiColor::GenWave::WindowControlOutline);
	sourceBox.setColour(juce::ComboBox::arrowColourId, GuiColor::GenWave::WindowControlText);

	pauseBtn.setButtonText(m_paused ? EditorGuiText::Wave3D::resume : EditorGuiText::Wave3D::pause);
	pauseBtn.setColour(juce::TextButton::buttonColourId, GuiColor::GenWave::GenerateBg);
	pauseBtn.setColour(juce::TextButton::textColourOffId, GuiColor::GenWave::GenerateText);

	peakToggle.setColour(juce::ToggleButton::textColourId, GuiColor::Wave3D::AxisText);
	peakToggle.setColour(juce::ToggleButton::tickColourId, GuiColor::GenWave::WindowControlAccent);
	peakToggle.setColour(juce::ToggleButton::tickDisabledColourId, GuiColor::GenWave::WindowControlOutline);

	// ウェーブテーブルは時間を送らないので、止める意味が無い
	pauseBtn.setEnabled(m_mode != Mode::wavetable);
}

void GuiWave3D::resized()
{
	int x = margin;

	modeLabel.setBounds(x, margin, modeLabelWidth, barHeight);
	x += modeLabelWidth + gap;
	modeBox.setBounds(x, margin, modeBoxWidth, barHeight);
	x += modeBoxWidth + gap;
	sourceBox.setBounds(x, margin, sourceBoxWidth, barHeight);
	x += sourceBoxWidth + gap * 3;
	pauseBtn.setBounds(x, margin, pauseButtonWidth, barHeight);
	x += pauseButtonWidth + gap * 3;
	peakToggle.setBounds(x, margin, peakToggleWidth, barHeight);

	// 2 段目: 縦の倍率のつまみと、その右にナッジ。狭ければつまみを縮める
	const int y = margin + barHeight + gap;
	const int nudgesWidth = (nudgeWidth + nudgeGap) * zoomNudgeCount - nudgeGap;

	x = margin;
	zoomLabel.setBounds(x, y, zoomLabelWidth, zoomRowHeight);
	x += zoomLabelWidth;
	zoomSlider.setBounds(x, y, juce::jlimit(0, zoomSliderMaxWidth, getWidth() - margin - x - gap * 2 - nudgesWidth), zoomRowHeight);
	x = zoomSlider.getRight() + gap * 2;

	for (auto& button : zoomNudgeButtons)
	{
		button->setBounds(x, y, nudgeWidth, zoomRowHeight);
		x += nudgeWidth + nudgeGap;
	}
}

float GuiWave3D::zoom() const
{
	return GuiScopeZoom::clampZoom(ctx.audioProcessor.wave3dZoom);
}

void GuiWave3D::setZoom(float value)
{
	ctx.audioProcessor.wave3dZoom = GuiScopeZoom::clampZoom(value);

	zoomSlider.setValue(zoom(), juce::dontSendNotification);
	repaint();
}

void GuiWave3D::nudgeZoom(float delta)
{
	// 0.1 の刻みへそろえる
	setZoom(std::round((zoom() + delta) * 10.0f) / 10.0f);
}

void GuiWave3D::togglePause()
{
	if (m_mode == Mode::wavetable) return;

	m_paused = !m_paused;

	// 止めていたあいだの時間は送らない
	m_frontMs = -1.0;
	updateButtons();
}

bool GuiWave3D::keyPressed(const juce::KeyPress& key)
{
	if (GuiKeys::isTyping()) return false;

	if (GuiKeys::isPlain(key) && key.isKeyCode(juce::KeyPress::spaceKey))
	{
		if (m_keyLatch.press(juce::KeyPress::spaceKey)) togglePause();

		return true;
	}

	if (!GuiKeys::isCtrlOnly(key)) return false;

	if (key.isKeyCode(juce::KeyPress::rightKey)) { nudgeZoom(1.0f); return true; }
	if (key.isKeyCode(juce::KeyPress::leftKey)) { nudgeZoom(-1.0f); return true; }
	if (key.isKeyCode(juce::KeyPress::upKey)) { nudgeZoom(0.1f); return true; }
	if (key.isKeyCode(juce::KeyPress::downKey)) { nudgeZoom(-0.1f); return true; }
	if (GuiKeys::isLetter(key, 'Q')) { setZoom(1.0f); return true; }

	return false;
}

bool GuiWave3D::keyStateChanged(bool)
{
	m_keyLatch.refresh();

	return false;
}

void GuiWave3D::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
	// 操作の段の上では変えない
	if (event.y < controlsHeight)
	{
		juce::Component::mouseWheelMove(event, wheel);

		return;
	}

	// 効き方はリアルタイムのオシロと同じ
	setZoom(zoom() * std::pow(2.0f, wheel.deltaY * 2.0f));
}

float GuiWave3D::zoomedValue(float value, float zoom, bool bipolar)
{
	return bipolar ? juce::jlimit(-1.0f, 1.0f, value * zoom) : juce::jmax(0.0f, value * zoom);
}

void GuiWave3D::drawRow(juce::Graphics& g, const Frame& frame, float depth, std::vector<float> values,
	juce::Colour colour, float thickness) const
{
	const float scale = zoom();

	for (auto& v : values) v = zoomedValue(v, scale, frame.bipolar);

	Wave3DPaint::drawRow(g, frame, depth, values, colour, thickness, GuiColor::Wave3D::PlotBg);
}

juce::Rectangle<int> GuiWave3D::plotArea() const
{
	auto area = getLocalBounds();

	area.removeFromTop(controlsHeight - margin + plotTop);
	area.removeFromLeft(plotLeft);
	area.removeFromRight(plotRight);
	area.removeFromBottom(plotBottom);

	return area;
}

// ---------------------------------------------------------------------------
// 時間を進める
// ---------------------------------------------------------------------------
void GuiWave3D::tick()
{
	// SETTINGS で壁紙を変えたら、開いている窓にもすぐ当てる
	if (m_wallpaper.load(ctx.audioProcessor.wave3dWallpaperPath)) repaint();

	if (m_mode == Mode::wavetable)
	{
		// スロットを動かしたり読み込んだりしたら追う
		repaint();

		return;
	}

	if (m_paused) return;

	pushRowAt(0);

	repaint();
}

int GuiWave3D::advance(double nowMs)
{
	if (m_mode == Mode::wavetable || m_paused)
	{
		tick();

		return 0;
	}

	constexpr double stepMs = 1000.0 / (double)framesPerSecond;

	int due = 1;

	if (m_frontMs < 0.0)
	{
		m_frontMs = nowMs;
	}
	else
	{
		// いちばん近い格子の時刻まで進める。揺れが半段より小さければ、いつも 1 段ずつになる
		const double steps = std::round((nowMs - m_frontMs) / stepMs);

		if (steps < 1.0) return 0;

		// 長く止まっていたら、画面に入るぶんだけ作る
		due = (int)std::min(steps, (double)historyRows);
		m_frontMs += steps * stepMs;
	}

	if (m_wallpaper.load(ctx.audioProcessor.wave3dWallpaperPath)) repaint();

	const double perRow = ctx.audioProcessor.levelMeterFeed.sampleRate.load(std::memory_order_relaxed) / (double)framesPerSecond;

	// 音が残っているのは最新の 8192 点までで、それより前の段はどれも同じ音から作ることになる。
	// 同じ音を何度も計算せずに写す。遅れたぶんだけ計算が増えると、さらに遅れて画面が追いつかなくなる
	const int oldest = LevelMeterFeed::ringSize - (m_mode == Mode::waterfall ? fftSize : pitchSamples);
	int made = -1;

	for (int k = due - 1; k >= 0; --k)
	{
		const int back = std::min(oldest, (int)std::lround(perRow * (double)k));

		if (back == made) pushRow(std::vector<float>(m_rows.front()));
		else pushRowAt(back);

		made = back;
	}

	repaint();

	return due;
}

void GuiWave3D::pushRowAt(int back)
{
	++m_analysedRows;

	if (m_mode == Mode::waterfall) pushWaterfall(back);
	else pushCycle(back);
}

void GuiWave3D::pushRow(std::vector<float> row)
{
	m_rows.push_front(std::move(row));

	while ((int)m_rows.size() > historyRows) m_rows.pop_back();
}

void GuiWave3D::pushWaterfall(int back)
{
	const auto& feed = ctx.audioProcessor.levelMeterFeed;
	const double rate = feed.sampleRate.load(std::memory_order_relaxed);

	feed.copyLatest(m_fftData.data(), fftSize, back);

	for (int i = 0; i < fftSize; ++i) m_fftData[(size_t)i] *= m_window[(size_t)i];

	std::fill(m_fftData.begin() + fftSize, m_fftData.end(), 0.0f);

	m_fft.performFrequencyOnlyForwardTransform(m_fftData.data(), true);

	// 正弦波の振幅がそのまま読めるようにする (Hann の和は fftSize / 2、実数の正弦波は半分ずつ)
	const float scale = 4.0f / (float)fftSize;
	const int bins = fftSize / 2;

	for (int i = 0; i < bins; ++i) m_fftData[(size_t)i] *= scale;

	auto row = Wave3DMath::spectrumRow(m_fftData.data(), bins, rate, fftSize, spectrumColumns);

	// 山は 6dB 以上際立つものだけ
	m_spectrumPeaks.clear();

	for (int column : Wave3DMath::findPeaks(row, 6.0f / -Wave3DMath::floorDb, maxPeaks))
		m_spectrumPeaks.push_back({ column, Wave3DMath::peakFrequency(m_fftData.data(), bins, rate, fftSize, spectrumColumns, column) });

	pushRow(std::move(row));
}

void GuiWave3D::pushCycle(int back)
{
	const auto& feed = ctx.audioProcessor.levelMeterFeed;
	const double rate = feed.sampleRate.load(std::memory_order_relaxed);

	feed.copyLatest(m_samples.data(), pitchSamples, back);

	const double period = Wave3DMath::detectPeriod(m_samples.data(), pitchSamples, rate);

	auto cycle = Wave3DMath::latestCycle(m_samples.data(), pitchSamples, period, cyclePoints);

	m_detectedHz = (period > 0.0 && !cycle.empty()) ? rate / period : 0.0;

	// 高さが分からないとき (無音・雑音) は平らな段を送る。時間の目盛りは崩さない
	if (cycle.empty()) cycle.assign((size_t)cyclePoints, 0.0f);

	pushRow(std::move(cycle));
}

// ---------------------------------------------------------------------------
// 描く
// ---------------------------------------------------------------------------
GuiWave3D::Frame GuiWave3D::makeFrame(bool bipolar) const
{
	return Wave3DPaint::makeFrame(plotArea().toFloat(), bipolar);
}

void GuiWave3D::drawAxes(juce::Graphics& g, const Frame& frame) const
{
	const float low = frame.bipolar ? -1.0f : 0.0f;
	const float scale = zoom();

	g.setColour(GuiColor::Wave3D::Axis);

	// 手前の段の床と、奥へ向かう左右の辺
	g.drawLine(juce::Line<float>(frame.at(0.0f, 0.0f, low), frame.at(0.0f, 1.0f, low)), 1.0f);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 0.0f, low), frame.at(1.0f, 0.0f, low)), 1.0f);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 1.0f, low), frame.at(1.0f, 1.0f, low)), 1.0f);

	// 縦の軸 (手前の左端)
	g.drawLine(juce::Line<float>(frame.at(0.0f, 0.0f, low), frame.at(0.0f, 0.0f, 1.0f)), 1.0f);

	g.setFont(juce::FontOptions(textSize));

	// 縦の目盛り
	const auto vTick = [&](float value, const juce::String& text) {
		const auto p = frame.at(0.0f, 0.0f, value);

		g.setColour(GuiColor::Wave3D::Axis);
		g.drawLine(p.x - 4.0f, p.y, p.x, p.y, 1.0f);
		g.setColour(GuiColor::Wave3D::AxisText);
		g.drawText(text, juce::Rectangle<float>(p.x - 60.0f, p.y - 8.0f, 54.0f, 16.0f), juce::Justification::centredRight, false);
	};

	// 横の目盛り
	const auto hTick = [&](float x, const juce::String& text) {
		const auto p = frame.at(0.0f, x, low);

		g.setColour(GuiColor::Wave3D::Axis);
		g.drawLine(p.x, p.y, p.x, p.y + 4.0f, 1.0f);
		g.setColour(GuiColor::Wave3D::AxisText);
		g.drawText(text, juce::Rectangle<float>(p.x - 40.0f, p.y + 5.0f, 80.0f, 16.0f), juce::Justification::centred, false);
	};

	juce::String vCaption;
	juce::String hCaption;

	if (m_mode == Mode::waterfall)
	{
		// 拡大すると軸の上端は 0dB より下、縮めると 0dB の目盛りが軸の途中へ下りる
		const float top = juce::jmin(1.0f, scale);

		const auto db = [&](float position) {
			const float value = std::round(Wave3DMath::levelToDb(position / scale) * 10.0f) / 10.0f;

			return (value == std::round(value) ? juce::String((int)value) : juce::String(value, 1)) + " dB";
		};

		vTick(top, db(top));
		vTick(top * 0.5f, db(top * 0.5f));
		vTick(0.0f, db(0.0f));

		for (const auto& [hz, text] : { std::pair<double, const char*>{ 50.0, "50" }, { 100.0, "100" }, { 500.0, "500" },
			{ 1000.0, "1k" }, { 5000.0, "5k" }, { 10000.0, "10k" } })
		{
			hTick((float)Wave3DMath::frequencyToPosition(hz), juce::String(text) + " Hz");
		}

		vCaption = EditorGuiText::Wave3D::axisLevel;
		hCaption = EditorGuiText::Wave3D::axisFrequency;
	}
	else
	{
		// 軸の両端が表す振幅
		auto range = juce::String(1.0f / scale, 3);

		while (range.endsWithChar('0')) range = range.dropLastCharacters(1);

		if (range.endsWithChar('.')) range = range.dropLastCharacters(1);

		vTick(1.0f, "+" + range);
		vTick(0.0f, "0");
		vTick(-1.0f, "-" + range);

		hTick(0.0f, juce::String::fromUTF8(u8"0°"));
		hTick(0.5f, juce::String::fromUTF8(u8"180°"));
		hTick(1.0f, juce::String::fromUTF8(u8"360°"));

		vCaption = EditorGuiText::Wave3D::axisAmplitude;
		hCaption = EditorGuiText::Wave3D::axisPhase;
	}

	g.setColour(GuiColor::Wave3D::AxisText);

	const auto top = frame.at(0.0f, 0.0f, 1.0f);
	g.drawText(vCaption, juce::Rectangle<float>(top.x - 60.0f, top.y - 26.0f, 120.0f, 16.0f), juce::Justification::centredLeft, false);

	const auto left = frame.at(0.0f, 0.0f, low);
	const auto right = frame.at(0.0f, 1.0f, low);
	g.drawText(hCaption, juce::Rectangle<float>(left.x, left.y + 22.0f, right.x - left.x, 16.0f), juce::Justification::centred, false);
}

void GuiWave3D::drawDepthTicks(juce::Graphics& g, const Frame& frame, const std::vector<std::pair<float, juce::String>>& ticks) const
{
	const float low = frame.bipolar ? -1.0f : 0.0f;

	g.setFont(juce::FontOptions(textSize));

	for (const auto& [depth, text] : ticks)
	{
		const auto p = frame.at(depth, 1.0f, low);

		g.setColour(GuiColor::Wave3D::Axis);
		g.drawLine(p.x, p.y, p.x + 6.0f, p.y, 1.0f);
		g.setColour(GuiColor::Wave3D::AxisText);
		g.drawText(text, juce::Rectangle<float>(p.x + 9.0f, p.y - 8.0f, (float)plotRight - 12.0f, 16.0f), juce::Justification::centredLeft, false);
	}

	// 奥行きの軸の見出し。いちばん奥の端の上に置く
	const auto back = frame.at(1.0f, 1.0f, low);

	g.setColour(GuiColor::Wave3D::AxisText);
	g.setFont(juce::FontOptions(textSize, juce::Font::bold));
	g.drawText(m_mode == Mode::wavetable ? EditorGuiText::Wave3D::axisSlot.get() : EditorGuiText::Wave3D::axisTime.get(),
		juce::Rectangle<float>(back.x - 40.0f, back.y - 34.0f, (float)plotRight + 40.0f, 16.0f), juce::Justification::centredLeft, false);
}

std::vector<GuiWave3D::Peak> GuiWave3D::peaks()
{
	std::vector<Peak> out;

	if (m_mode == Mode::waterfall)
	{
		if (m_rows.empty()) return out;

		const auto& row = m_rows.front();

		for (const auto& [column, hz] : m_spectrumPeaks)
		{
			const float value = row[(size_t)column];

			out.push_back({ (float)column / (float)(row.size() - 1), value, false,
				(hz < 1000.0 ? juce::String(hz, 1) + " Hz" : juce::String(hz / 1000.0, 2) + " kHz")
					+ "\n" + juce::String(Wave3DMath::levelToDb(value), 1) + " dB" });
		}

		return out;
	}

	std::vector<float> row;

	if (m_mode == Mode::wavetable)
	{
		const auto& slots = m_table.collect(m_source, cyclePoints);

		if (slots.current >= 0 && slots.current < (int)slots.rows.size()) row = slots.rows[(size_t)slots.current];
	}
	else if (!m_rows.empty())
	{
		row = m_rows.front();
	}

	if (row.size() < 3) return out;

	// 小さな音でも拾えるよう、際立ちは振れ幅との比で決める
	const auto [low, high] = std::minmax_element(row.begin(), row.end());
	const float prominence = juce::jmax(0.002f, (*high - *low) * 0.08f);

	for (const float sign : { 1.0f, -1.0f })
	{
		for (int index : Wave3DMath::findPeaks(row, prominence, maxPeaks / 2, sign))
		{
			const float value = row[(size_t)index];

			out.push_back({ (float)index / (float)(row.size() - 1), value, sign < 0.0f,
				(value > 0.0f ? "+" : "") + juce::String(value, 3) });
		}
	}

	return out;
}

void GuiWave3D::drawPeaks(juce::Graphics& g, const Frame& frame, float depth)
{
	if (!ctx.audioProcessor.wave3dPeakValues) return;

	const juce::Font font(juce::FontOptions(11.0f));
	const auto bounds = getLocalBounds().withTrimmedTop(controlsHeight).toFloat().reduced(2.0f);
	const float scale = zoom();

	std::vector<juce::Rectangle<float>> placed;

	g.setFont(font);

	for (const auto& peak : peaks())
	{
		const auto lines = juce::StringArray::fromLines(peak.text);
		const auto point = frame.at(depth, peak.position, zoomedValue(peak.value, scale, frame.bipolar));

		float width = 0.0f;

		for (const auto& line : lines) width = juce::jmax(width, juce::GlyphArrangement::getStringWidth(font, line));

		width += 8.0f;

		const float height = 13.0f * (float)lines.size() + 2.0f;
		const float away = peak.dip ? 1.0f : -1.0f;

		// 山は上、谷は下へ置く。先に置いた (際立つ) 札と重なるなら、もう 1〜3 段離す。それでも重なるなら出さない
		for (int step = 0; step < 4; ++step)
		{
			const float centre = point.y + away * (8.0f + height * 0.5f + (height + 3.0f) * (float)step);
			const auto box = juce::Rectangle<float>(width, height).withCentre({ point.x, centre }).constrainedWithin(bounds);

			if (std::any_of(placed.begin(), placed.end(), [&](const auto& other) { return other.expanded(2.0f).intersects(box); })) continue;

			placed.push_back(box);

			g.setColour(GuiColor::Wave3D::PeakMark);
			g.fillEllipse(juce::Rectangle<float>(5.0f, 5.0f).withCentre(point));

			if (step > 0) g.drawLine(point.x, point.y, box.getCentreX(), peak.dip ? box.getY() : box.getBottom(), 0.8f);

			g.setColour(GuiColor::Wave3D::PeakBg);
			g.fillRoundedRectangle(box, 3.0f);
			g.setColour(GuiColor::Wave3D::PeakText);

			for (int i = 0; i < lines.size(); ++i)
				g.drawText(lines[i], box.withTrimmedTop(1.0f + 13.0f * (float)i).withHeight(13.0f), juce::Justification::centred, false);

			break;
		}
	}
}

void GuiWave3D::paint(juce::Graphics& g)
{
	// 壁紙 (4.5.0)。敷いたときは描く面の地を塗らず、壁紙を見せる
	// (段の下は面の地で塗って奥を隠すので、山の形が壁紙の上に立って見える)
	m_wallpaper.load(ctx.audioProcessor.wave3dWallpaperPath);

	if (!m_wallpaper.draw(g, getLocalBounds().toFloat(), ctx.audioProcessor.wave3dWallpaperMode))
	{
		g.fillAll(GuiColor::Wave3D::WindowBg);

		g.setColour(GuiColor::Wave3D::PlotBg);
		g.fillRect(getLocalBounds().withTrimmedTop(controlsHeight));
	}

	if (m_mode == Mode::wavetable) paintWavetable(g);
	else paintHistory(g);
}

void GuiWave3D::paintWavetable(juce::Graphics& g)
{
	const auto& slots = m_table.collect(m_source, cyclePoints);
	const auto frame = makeFrame(true);
	const int count = (int)slots.rows.size();
	const int current = slots.current;

	if (count < 2) return;

	bool any = false;

	juce::Graphics::ScopedSaveState clip(g);

	g.reduceClipRegion(getLocalBounds().withTrimmedTop(controlsHeight));

	// 奥から順に描き、手前の段で奥を覆う
	for (int i = count - 1; i >= 0; --i)
	{
		const float depth = (float)i / (float)(count - 1);
		const auto& row = slots.rows[(size_t)i];
		const bool loaded = !row.empty();

		any = any || loaded;

		// 読み込んでいないスロットは描かない (平らな線が並ぶと形が読みにくい)。
		// 鳴らしているスロットだけは、空でも平らな線で場所を示す
		if (!loaded && i != current) continue;

		const auto values = loaded ? row : std::vector<float>((size_t)cyclePoints, 0.0f);

		juce::Colour colour;
		float thickness = 1.1f;

		if (i == current)
		{
			colour = GuiColor::Wave3D::CurrentSlot;
			thickness = 2.2f;
		}
		else
		{
			colour = GuiColor::Wave3D::Line.get().withMultipliedAlpha(1.0f - depth * (1.0f - backAlpha));
		}

		drawRow(g, frame, depth, values, colour, thickness);
	}

	drawAxes(g, frame);

	std::vector<std::pair<float, juce::String>> ticks;

	// 目盛りは 32 スロットなら 1・8・16・24・32、8 スロットなら 1〜8 のすべて
	std::vector<int> marks;

	if (count <= 8) for (int s = 1; s <= count; ++s) marks.push_back(s);
	else marks = { 1, count / 4, count / 2, count * 3 / 4, count };

	for (int slot : marks)
	{
		ticks.push_back({ (float)(slot - 1) / (float)(count - 1), EditorGuiText::Wave3D::slotPrefix.get() + juce::String(slot) });
	}

	drawDepthTicks(g, frame, ticks);
	drawPeaks(g, frame, (float)current / (float)(count - 1));

	g.setColour(GuiColor::Wave3D::AxisText);
	g.setFont(juce::FontOptions(textSize));

	const auto info = juce::Rectangle<int>(margin, controlsHeight, getWidth() - margin * 2, 18);

	g.drawText(any ? EditorGuiText::Wave3D::currentSlot.get() + juce::String(current + 1)
		: EditorGuiText::Wave3D::emptySlots.get(), info, juce::Justification::centredRight, false);
}

void GuiWave3D::paintHistory(juce::Graphics& g)
{
	const bool bipolar = (m_mode == Mode::cycles);
	const auto frame = makeFrame(bipolar);

	{
		juce::Graphics::ScopedSaveState clip(g);

		g.reduceClipRegion(getLocalBounds().withTrimmedTop(controlsHeight));

		const int n = (int)m_rows.size();

		for (int k = n - 1; k >= 0; --k)
		{
			const float depth = (float)k / (float)(historyRows - 1);
			const auto colour = GuiColor::Wave3D::Line.get().withMultipliedAlpha(1.0f - depth * (1.0f - backAlpha));

			drawRow(g, frame, depth, m_rows[(size_t)k], colour, k == 0 ? 1.8f : 1.1f);
		}
	}

	drawAxes(g, frame);

	// 時間の目盛り。0.5 秒おき。段はいつも同じ間隔で並ぶので、位置は動かない (tickDepth)
	std::vector<std::pair<float, juce::String>> ticks;

	const double span = (double)(historyRows - 1) / (double)framesPerSecond;

	for (double t = 0.0; t <= span + 1.0e-6; t += 0.5)
	{
		const juce::String text = (t == 0.0 ? juce::String("0") : "-" + juce::String(t, 1)) + EditorGuiText::Wave3D::seconds.get();

		ticks.push_back({ tickDepth(t), text });
	}

	drawDepthTicks(g, frame, ticks);
	drawPeaks(g, frame, 0.0f);

	if (m_mode == Mode::cycles)
	{
		g.setColour(GuiColor::Wave3D::AxisText);
		g.setFont(juce::FontOptions(textSize));

		const auto info = juce::Rectangle<int>(margin, controlsHeight, getWidth() - margin * 2, 18);

		g.drawText(m_detectedHz > 0.0 ? EditorGuiText::Wave3D::pitchFound.get() + juce::String(m_detectedHz, 1) + " Hz"
			: EditorGuiText::Wave3D::pitchMissing.get(), info, juce::Justification::centredRight, false);
	}
}

// ---------------------------------------------------------------------------
// 窓
// ---------------------------------------------------------------------------
GuiWave3DWindow::GuiWave3DWindow(const GuiContext& context, std::function<void()> onClose)
	: juce::DocumentWindow(EditorGuiText::Wave3D::windowTitle, GuiColor::Wave3D::WindowBg, juce::DocumentWindow::closeButton),
	m_onClose(std::move(onClose))
{
	auto content = std::make_unique<GuiWave3D>(context);

	m_content = content.get();
	m_content->setSize(GuiWave3D::contentWidth, GuiWave3D::contentHeight);

	setUsingNativeTitleBar(true);
	setContentOwned(content.release(), true);

	setResizable(true, false);
	setResizeLimits(GuiWave3D::minWidth, GuiWave3D::minHeight, 4000, 3000);

	centreWithSize(getWidth(), getHeight());
}
