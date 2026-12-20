#include "./Wave3D.h"

#include <algorithm>
#include <cmath>

#include "./Wave3DMath.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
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

	pauseBtn.onClick = [this] {
		m_paused = !m_paused;
		updateButtons();
	};
	addAndMakeVisible(pauseBtn);

	// 窓を開いているあいだは、メーターを切っていても音を書いてもらう
	ctx.audioProcessor.levelMeterFeed.wave3d.store(true, std::memory_order_relaxed);

	updateButtons();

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
		m_rowTimes.clear();
		m_detectedHz = 0.0;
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
}

juce::Rectangle<int> GuiWave3D::plotArea() const
{
	auto area = getLocalBounds();

	area.removeFromTop(margin + barHeight + plotTop);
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

	if (m_mode == Mode::waterfall) pushWaterfall();
	else pushCycle();

	repaint();
}

void GuiWave3D::pushRow(std::vector<float> row)
{
	m_rows.push_front(std::move(row));
	m_rowTimes.push_front(juce::Time::getMillisecondCounterHiRes());

	while ((int)m_rows.size() > historyRows)
	{
		m_rows.pop_back();
		m_rowTimes.pop_back();
	}
}

void GuiWave3D::pushWaterfall()
{
	const auto& feed = ctx.audioProcessor.levelMeterFeed;
	const double rate = feed.sampleRate.load(std::memory_order_relaxed);

	feed.copyLatest(m_fftData.data(), fftSize);

	for (int i = 0; i < fftSize; ++i) m_fftData[(size_t)i] *= m_window[(size_t)i];

	std::fill(m_fftData.begin() + fftSize, m_fftData.end(), 0.0f);

	m_fft.performFrequencyOnlyForwardTransform(m_fftData.data(), true);

	// 正弦波の振幅がそのまま読めるようにする (Hann の和は fftSize / 2、実数の正弦波は半分ずつ)
	const float scale = 4.0f / (float)fftSize;
	const int bins = fftSize / 2;

	for (int i = 0; i < bins; ++i) m_fftData[(size_t)i] *= scale;

	pushRow(Wave3DMath::spectrumRow(m_fftData.data(), bins, rate, fftSize, spectrumColumns));
}

void GuiWave3D::pushCycle()
{
	const auto& feed = ctx.audioProcessor.levelMeterFeed;
	const double rate = feed.sampleRate.load(std::memory_order_relaxed);

	feed.copyLatest(m_samples.data(), pitchSamples);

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
		vTick(1.0f, "0 dB");
		vTick(0.5f, juce::String((int)(Wave3DMath::floorDb * 0.5f)) + " dB");
		vTick(0.0f, juce::String((int)Wave3DMath::floorDb) + " dB");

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
		vTick(1.0f, "+1");
		vTick(0.0f, "0");
		vTick(-1.0f, "-1");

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

void GuiWave3D::paint(juce::Graphics& g)
{
	// 壁紙 (4.5.0)。敷いたときは描く面の地を塗らず、壁紙を見せる
	// (段の下は面の地で塗って奥を隠すので、山の形が壁紙の上に立って見える)
	m_wallpaper.load(ctx.audioProcessor.wave3dWallpaperPath);

	if (!m_wallpaper.draw(g, getLocalBounds().toFloat(), ctx.audioProcessor.wave3dWallpaperMode))
	{
		g.fillAll(GuiColor::Wave3D::WindowBg);

		g.setColour(GuiColor::Wave3D::PlotBg);
		g.fillRect(getLocalBounds().withTrimmedTop(margin * 2 + barHeight));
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

	g.reduceClipRegion(getLocalBounds().withTrimmedTop(margin * 2 + barHeight));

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

		Wave3DPaint::drawRow(g, frame, depth, values, colour, thickness, GuiColor::Wave3D::PlotBg);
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

	g.setColour(GuiColor::Wave3D::AxisText);
	g.setFont(juce::FontOptions(textSize));

	const auto info = juce::Rectangle<int>(margin, margin * 2 + barHeight, getWidth() - margin * 2, 18);

	g.drawText(any ? EditorGuiText::Wave3D::currentSlot.get() + juce::String(current + 1)
		: EditorGuiText::Wave3D::emptySlots.get(), info, juce::Justification::centredRight, false);
}

float GuiWave3D::tickDepth(const std::deque<double>& rowTimes, double seconds)
{
	const double last = (double)(historyRows - 1);

	// 決めた速さどおりの位置
	double rowsPerSecond = (double)framesPerSecond;

	// いちばん近い段へ付けると、段を作る間隔の揺れで最寄りの段が入れ替わるたびに 1 段ぶん跳ねる。
	// 並んでいる段全体の平均の速さを使えば、揺れは段の数だけならされる。両端の 2 段だけで決めると
	// 端の段の揺れがそのまま出るので、全部の段の (経った時間, 何段目か) に最小二乗で直線を引き、
	// その傾きを速さにする
	if (rowTimes.size() >= 2)
	{
		const double n = (double)rowTimes.size();

		double meanAge = 0.0;
		double meanIndex = 0.0;

		for (size_t k = 0; k < rowTimes.size(); ++k)
		{
			meanAge += (rowTimes.front() - rowTimes[k]) / 1000.0;
			meanIndex += (double)k;
		}

		meanAge /= n;
		meanIndex /= n;

		double covariance = 0.0;
		double variance = 0.0;

		for (size_t k = 0; k < rowTimes.size(); ++k)
		{
			const double age = (rowTimes.front() - rowTimes[k]) / 1000.0 - meanAge;

			covariance += age * ((double)k - meanIndex);
			variance += age * age;
		}

		if (variance > 0.0 && covariance > 0.0) rowsPerSecond = covariance / variance;
	}

	return juce::jlimit(0.0f, 1.0f, (float)(seconds * rowsPerSecond / last));
}

void GuiWave3D::paintHistory(juce::Graphics& g)
{
	const bool bipolar = (m_mode == Mode::cycles);
	const auto frame = makeFrame(bipolar);

	{
		juce::Graphics::ScopedSaveState clip(g);

		g.reduceClipRegion(getLocalBounds().withTrimmedTop(margin * 2 + barHeight));

		const int n = (int)m_rows.size();

		for (int k = n - 1; k >= 0; --k)
		{
			const float depth = (float)k / (float)(historyRows - 1);
			const auto colour = GuiColor::Wave3D::Line.get().withMultipliedAlpha(1.0f - depth * (1.0f - backAlpha));

			Wave3DPaint::drawRow(g, frame, depth, m_rows[(size_t)k], colour, k == 0 ? 1.8f : 1.1f, GuiColor::Wave3D::PlotBg);
		}
	}

	drawAxes(g, frame);

	// 時間の目盛り。0.5 秒おきに、段の平均の速さから決めた奥行きへ付ける (tickDepth)
	std::vector<std::pair<float, juce::String>> ticks;

	const double span = (double)(historyRows - 1) / (double)framesPerSecond;

	// 字が重ならないよう、前の目盛りに近すぎるものは付けない (画面が重くて段の間が空いたとき)
	constexpr float minTickGap = 0.08f;
	float lastDepth = -1.0f;

	for (double t = 0.0; t <= span + 1.0e-6; t += 0.5)
	{
		const float depth = tickDepth(m_rowTimes, t);

		if (lastDepth >= 0.0f && depth - lastDepth < minTickGap) continue;

		lastDepth = depth;

		const juce::String text = (t == 0.0 ? juce::String("0") : "-" + juce::String(t, 1)) + EditorGuiText::Wave3D::seconds.get();

		ticks.push_back({ depth, text });
	}

	drawDepthTicks(g, frame, ticks);

	if (m_mode == Mode::cycles)
	{
		g.setColour(GuiColor::Wave3D::AxisText);
		g.setFont(juce::FontOptions(textSize));

		const auto info = juce::Rectangle<int>(margin, margin * 2 + barHeight, getWidth() - margin * 2, 18);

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
