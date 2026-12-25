#include "./StageWave.h"

#include <algorithm>
#include <cmath>

#include "Shared/Core/Editor/EditorStageWaveText.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiValues.h"
#include "Shared/Gui/Components/Loading/GuiLoading.h"
#include "Shared/Gui/Components/Wave3D/Wave3DMath.h"

namespace
{
	constexpr int itemGap = 4;
	constexpr int groupGap = 14;

	// 様子を見直す間隔 (コマの数)。60 コマで 2 秒ほど
	constexpr int infoRefreshTicks = 60;

	// RHYTHM (音程の無い音) で 1 周期とみなす長さ
	constexpr double rhythmCycleSeconds = 0.01;

	juce::String noteName(int note)
	{
		return juce::MidiMessage::getMidiNoteName(note, true, true, 3);
	}

	bool dawFollowAvailable()
	{
		return !juce::JUCEApplicationBase::isStandaloneApp();
	}

	void styleLabel(juce::Label& label, const juce::String& text)
	{
		label.setText(text, juce::dontSendNotification);
		label.setFont(juce::FontOptions(12.0f));
		label.setJustificationType(juce::Justification::centredLeft);
	}
}

// ============================================================================
// 組み立て
// ============================================================================
GuiStageWave::GuiStageWave(const GuiContext& context) : ctx(context)
{
	auto& host = ctx.audioProcessor;

	generateBtn.setButtonText(EditorGuiText::StageWave::generate);
	generateBtn.setTooltip(EditorGuiText::StageWave::generateTooltip);
	generateBtn.onClick = [this] { startGenerate(); };
	addAndMakeVisible(generateBtn);

	deleteBtn.setButtonText(EditorGuiText::StageWave::remove);
	deleteBtn.onClick = [this] { clearResult(); };
	deleteBtn.setEnabled(false);
	addAndMakeVisible(deleteBtn);

	// ---- キー (RHYTHM では出さない)
	styleLabel(keyLabel, EditorGuiText::StageWave::key);
	addAndMakeVisible(keyLabel);

	keySlider.setSliderStyle(juce::Slider::LinearHorizontal);
	keySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 18);
	keySlider.setRange(0.0, 127.0, 1.0);
	keySlider.textFromValueFunction = [](double v) { return noteName((int)v); };
	keySlider.valueFromTextFunction = [](const juce::String& text) {
		for (int n = 0; n < 128; ++n) {
			if (noteName(n).equalsIgnoreCase(text.trim())) return (double)n;
		}

		return (double)text.getIntValue();
	};
	keySlider.setDoubleClickReturnValue(true, 60.0);
	keySlider.onValueChange = [this] {
		ctx.audioProcessor.stageMidiNote = (int)keySlider.getValue();
		touch();
	};
	addAndMakeVisible(keySlider);

	// ---- 再生の FPS
	styleLabel(fpsLabel, EditorGuiText::StageWave::fps);
	fpsLabel.setTooltip(EditorGuiText::StageWave::fpsTooltip);
	addAndMakeVisible(fpsLabel);

	for (int i = 0; i < (int)fpsChoices.size(); ++i) fpsBox.addItem(juce::String(fpsChoices[(size_t)i]), fpsChoices[(size_t)i]);

	fpsBox.setTooltip(EditorGuiText::StageWave::fpsTooltip);
	fpsBox.onChange = [this] {
		if (fpsBox.getSelectedId() > 0) ctx.audioProcessor.stageFps = fpsBox.getSelectedId();

		applyFps();
		settingsChanged();
	};
	addAndMakeVisible(fpsBox);

	// ---- 描画 (4.5.0)
	styleLabel(drawStyleLabel, EditorGuiText::Wave3D::styleLabel);
	drawStyleLabel.setTooltip(EditorGuiText::Wave3D::styleTooltip);
	addAndMakeVisible(drawStyleLabel);

	addWave3DStyleItems(drawStyleBox);
	drawStyleBox.setTooltip(EditorGuiText::Wave3D::styleTooltip);
	drawStyleBox.onChange = [this] {
		if (drawStyleBox.getSelectedId() > 0) m_drawStyle = drawStyleBox.getSelectedId() - 1;

		ctx.audioProcessor.stageDrawStyle = m_drawStyle;

		repaint();
	};
	addAndMakeVisible(drawStyleBox);

	// ---- テンポ
	styleLabel(tempoLabel, EditorGuiText::StageWave::tempo);
	addAndMakeVisible(tempoLabel);

	tempoSlider.setSliderStyle(juce::Slider::IncDecButtons);
	tempoSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 56, 18);
	tempoSlider.setRange(20.0, 300.0, 0.1);
	tempoSlider.setNumDecimalPlacesToDisplay(1);
	tempoSlider.onValueChange = [this] {
		ctx.audioProcessor.stageBpm = (float)tempoSlider.getValue();
		touch();
	};
	addAndMakeVisible(tempoSlider);

	for (int i = 0; i < (int)tempoPresets.size(); ++i) tempoPresetBox.addItem(juce::String(tempoPresets[(size_t)i]), i + 1);

	tempoPresetBox.setTextWhenNothingSelected("BPM");
	tempoPresetBox.onChange = [this] {
		const int index = tempoPresetBox.getSelectedItemIndex();

		if (index >= 0) tempoSlider.setValue(tempoPresets[(size_t)index], juce::sendNotificationSync);
	};
	addAndMakeVisible(tempoPresetBox);

	followDawToggle.setButtonText(EditorGuiText::StageWave::followDaw);
	followDawToggle.setTooltip(EditorGuiText::StageWave::followDawTooltip);
	followDawToggle.setEnabled(dawFollowAvailable());
	followDawToggle.onClick = [this] {
		ctx.audioProcessor.stageFollowDaw = followDawToggle.getToggleState();
		updateFollowDawState();
		touch();
	};
	addAndMakeVisible(followDawToggle);

	// ---- 1 小節の拍 (音符と数)
	styleLabel(beatLabel, EditorGuiText::StageWave::beat);
	beatLabel.setTooltip(EditorGuiText::StageWave::beatTooltip);
	addAndMakeVisible(beatLabel);

	for (int note : beatNotes) beatNoteBox.addItem(divisionName(note), note);

	beatNoteBox.setTooltip(EditorGuiText::StageWave::beatTooltip);
	beatNoteBox.onChange = [this] {
		const int note = beatNoteBox.getSelectedId();

		if (note <= 0) return;

		// 音符を替えたら、数はその音符の既定 (4 分音符は 4、8 分音符は 6) に戻す
		ctx.audioProcessor.stageBeatDiv = note;
		ctx.audioProcessor.stageBeatCount = defaultBeatCount(note);
		beatCountSlider.setValue(ctx.audioProcessor.stageBeatCount, juce::dontSendNotification);
		touch();
	};
	addAndMakeVisible(beatNoteBox);

	beatCountSlider.setSliderStyle(juce::Slider::LinearHorizontal);
	beatCountSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 28, 18);
	beatCountSlider.setRange(1.0, (double)beatCountMax, 1.0);
	beatCountSlider.setTooltip(EditorGuiText::StageWave::beatTooltip);
	beatCountSlider.onValueChange = [this] {
		ctx.audioProcessor.stageBeatCount = juce::jlimit(1, beatCountMax, (int)beatCountSlider.getValue());
		touch();
	};
	addAndMakeVisible(beatCountSlider);

	// ---- 小節数
	styleLabel(barsLabel, EditorGuiText::StageWave::bars);
	addAndMakeVisible(barsLabel);

	for (int i = 1; i <= 16; ++i) barsBox.addItem(juce::String(i), i);

	barsBox.onChange = [this] {
		ctx.audioProcessor.stageBars = juce::jlimit(1, 16, barsBox.getSelectedId());
		touch();
	};
	addAndMakeVisible(barsBox);

	// ---- 間隔と音符
	setupNoteControls(intervalControls, EditorGuiText::StageWave::interval,
		host.stageIntervalDiv, host.stageIntervalTriplet, host.stageIntervalDotted);
	setupNoteControls(lengthControls, EditorGuiText::StageWave::length,
		host.stageLengthDiv, host.stageLengthTriplet, host.stageLengthDotted);

	// ---- 最後のリリースを反映するか
	releaseTailToggle.setButtonText(EditorGuiText::StageWave::releaseTail);
	releaseTailToggle.setTooltip(EditorGuiText::StageWave::releaseTailTooltip);
	releaseTailToggle.onClick = [this] {
		ctx.audioProcessor.stageReleaseTail = releaseTailToggle.getToggleState();
		touch();
	};
	addAndMakeVisible(releaseTailToggle);

	// ---- 入れ切り
	styleLabel(switchesLabel, EditorGuiText::StageWave::switches);
	switchesLabel.setTooltip(EditorGuiText::StageWave::switchesTooltip);
	addAndMakeVisible(switchesLabel);

	for (int m = 0; m < StageSwitch::count; ++m)
	{
		auto& t = moduleToggles[(size_t)m];

		t.setButtonText(EditorGuiText::StageWave::moduleNames[m]);
		t.setTooltip(EditorGuiText::StageWave::switchesTooltip);
		t.setToggleState(true, juce::dontSendNotification);
		t.onClick = [this] { touch(); };
		addChildComponent(t);
	}

	// ---- RHYTHM の第 3 段に混ぜるパッド
	styleLabel(padsLabel, EditorGuiText::StageWave::pads);
	addChildComponent(padsLabel);

	for (int i = 0; i < StageProbe::maxOps; ++i)
	{
		auto& t = padToggles[(size_t)i];

		t.setButtonText("PAD" + juce::String(i + 1));
		t.setToggleState(true, juce::dontSendNotification);
		t.onClick = [this] { touch(); };
		addChildComponent(t);
	}

	// 操作の段を横へずらすスクロールバー
	m_controlScrollBar.setAutoHide(false);
	m_controlScrollBar.addListener(this);
	addChildComponent(m_controlScrollBar);

	// 第 1 段・第 2 段を横へずらすスクロールバー (4.5.0)
	m_opScrollBar.setAutoHide(false);
	m_opScrollBar.addListener(this);
	addChildComponent(m_opScrollBar);

	// 縦の倍率は再生の段に置かず、周期のボタンの右に置く
	m_player.setZoomInRow(false);

	// 再生のボタンの右にループ再生のボタン (既定は入り)
	m_player.setLoopInRow(true);
	m_player.setLooping(host.stageLoop);

	m_drawStyle = host.stageDrawStyle = (int)wave3DStyleFromIndex(host.stageDrawStyle);

	syncFromHost();
	applyColours();

	setSize(contentWidth, contentHeight);

	refreshInfo();

	applyFps();

	// キー操作 (4.5.0) はこの窓でまとめて受ける
	GuiKeys::leaveKeysToWindow(*this);
	setWantsKeyboardFocus(true);
}

GuiStageWave::~GuiStageWave()
{
	stopTimer();

	// 走っている計算が終わるまで待つ。待たずに壊すと、出来上がりを書き戻す先が無くなる
	m_pool.removeAllJobs(true, 8000);
}

void GuiStageWave::setupNoteControls(NoteControls& c, const juce::String& title, int& division, bool& triplet, bool& dotted)
{
	styleLabel(c.label, title);
	addAndMakeVisible(c.label);

	for (int i = 0; i < (int)StageWaveRender::divisions.size(); ++i) {
		c.division.addItem(divisionName(StageWaveRender::divisions[(size_t)i]), i + 1);
	}

	c.division.onChange = [this, &c, &division] {
		const int index = c.division.getSelectedItemIndex();

		if (index >= 0) division = StageWaveRender::divisions[(size_t)index];

		touch();
	};
	addAndMakeVisible(c.division);

	c.triplet.setButtonText(EditorGuiText::StageWave::triplet);
	c.triplet.onClick = [this, &c, &triplet] {
		triplet = c.triplet.getToggleState();
		touch();
	};
	addAndMakeVisible(c.triplet);

	c.dotted.setButtonText(EditorGuiText::StageWave::dotted);
	c.dotted.onClick = [this, &c, &dotted] {
		dotted = c.dotted.getToggleState();
		touch();
	};
	addAndMakeVisible(c.dotted);
}

// 色を部品へ写す。部品の色は写したときの値が残るので、COLORS で変えたら写し直す
void GuiStageWave::applyColours()
{
	using namespace GuiColor::GenWave;

	m_controlScrollBar.setColour(juce::ScrollBar::thumbColourId, GuiColor::ScrollBar::Thumb);
	m_opScrollBar.setColour(juce::ScrollBar::thumbColourId, GuiColor::ScrollBar::Thumb);

	generateBtn.setColour(juce::TextButton::buttonColourId, GenerateBg);
	generateBtn.setColour(juce::TextButton::textColourOffId, GenerateText);
	generateBtn.setColour(juce::TextButton::textColourOnId, GenerateText);

	deleteBtn.setColour(juce::TextButton::buttonColourId, DeleteBg);
	deleteBtn.setColour(juce::TextButton::textColourOffId, DeleteText);
	deleteBtn.setColour(juce::TextButton::textColourOnId, DeleteText);

	for (auto* label : { &keyLabel, &fpsLabel, &drawStyleLabel, &tempoLabel, &beatLabel, &barsLabel, &intervalControls.label, &lengthControls.label, &switchesLabel, &padsLabel }) {
		label->setColour(juce::Label::textColourId, RowText);
	}

	for (auto* box : { &fpsBox, &drawStyleBox, &tempoPresetBox, &beatNoteBox, &barsBox, &intervalControls.division, &lengthControls.division })
	{
		box->setColour(juce::ComboBox::backgroundColourId, WindowControlBg);
		box->setColour(juce::ComboBox::textColourId, WindowControlText);
		box->setColour(juce::ComboBox::outlineColourId, WindowControlOutline);
		box->setColour(juce::ComboBox::arrowColourId, WindowControlText);
	}

	for (auto* slider : { &keySlider, &tempoSlider, &beatCountSlider })
	{
		slider->setColour(juce::Slider::textBoxBackgroundColourId, WindowControlBg);
		slider->setColour(juce::Slider::textBoxTextColourId, WindowControlText);
		slider->setColour(juce::Slider::textBoxOutlineColourId, WindowControlOutline);
		slider->setColour(juce::Slider::backgroundColourId, WindowControlBg);
		slider->setColour(juce::Slider::trackColourId, WindowControlAccent);
		slider->setColour(juce::Slider::thumbColourId, WindowControlAccent);
	}

	std::vector<juce::ToggleButton*> toggles{ &followDawToggle, &releaseTailToggle,
		&intervalControls.triplet, &intervalControls.dotted, &lengthControls.triplet, &lengthControls.dotted };

	for (auto& t : moduleToggles) toggles.push_back(&t);
	for (auto& t : padToggles) toggles.push_back(&t);

	for (auto* t : toggles)
	{
		t->setColour(juce::ToggleButton::textColourId, RowText);
	}

	repaint();
}

void GuiStageWave::applyFps()
{
	int fps = ctx.audioProcessor.stageFps;

	if (std::find(fpsChoices.begin(), fpsChoices.end(), fps) == fpsChoices.end()) fps = 30;

	ctx.audioProcessor.stageFps = fps;

	// コマの番号が変わるので、見ている位置を保ったまま頭から数え直す
	const double nowMs = juce::Time::getMillisecondCounterHiRes();
	const auto* wave = timeline();
	const bool paused = m_player.isPaused();
	const double seconds = (wave != nullptr) ? m_player.frame(*wave, nowMs) * m_player.frameSamples(*wave) / wave->sampleRate : 0.0;

	m_player.setFramesPerSecond(fps);

	if (wave != nullptr)
	{
		m_player.showFrame(*wave, (int)std::floor(seconds * wave->sampleRate / m_player.frameSamples(*wave)), nowMs);

		if (!paused) m_player.resume(wave, nowMs);
	}

	// 描き直しはコマの速さに合わせる
	startTimerHz(fps);

	repaint();
}

// 設定ファイルから読んだ値を画面へ映す
void GuiStageWave::syncFromHost()
{
	auto& host = ctx.audioProcessor;

	keySlider.setValue(juce::jlimit(0, 127, host.stageMidiNote), juce::dontSendNotification);
	tempoSlider.setValue(juce::jlimit(20.0, 300.0, (double)host.stageBpm), juce::dontSendNotification);
	followDawToggle.setToggleState(host.stageFollowDaw && dawFollowAvailable(), juce::dontSendNotification);
	barsBox.setSelectedId(juce::jlimit(1, 16, host.stageBars), juce::dontSendNotification);
	releaseTailToggle.setToggleState(host.stageReleaseTail, juce::dontSendNotification);

	if (std::find(beatNotes.begin(), beatNotes.end(), host.stageBeatDiv) == beatNotes.end()) host.stageBeatDiv = beatNotes[0];

	host.stageBeatCount = juce::jlimit(1, beatCountMax, host.stageBeatCount);

	beatNoteBox.setSelectedId(host.stageBeatDiv, juce::dontSendNotification);
	beatCountSlider.setValue(host.stageBeatCount, juce::dontSendNotification);

	updateFollowDawState();

	intervalControls.division.setSelectedItemIndex(divisionIndex(host.stageIntervalDiv), juce::dontSendNotification);
	intervalControls.triplet.setToggleState(host.stageIntervalTriplet, juce::dontSendNotification);
	intervalControls.dotted.setToggleState(host.stageIntervalDotted, juce::dontSendNotification);

	lengthControls.division.setSelectedItemIndex(divisionIndex(host.stageLengthDiv), juce::dontSendNotification);
	lengthControls.triplet.setToggleState(host.stageLengthTriplet, juce::dontSendNotification);
	lengthControls.dotted.setToggleState(host.stageLengthDotted, juce::dontSendNotification);

	host.stageCycles = juce::jlimit(0, (int)cycleChoices.size() - 1, host.stageCycles);

	if (std::find(fpsChoices.begin(), fpsChoices.end(), host.stageFps) == fpsChoices.end()) host.stageFps = 30;

	fpsBox.setSelectedId(host.stageFps, juce::dontSendNotification);

	drawStyleBox.setSelectedId(m_drawStyle + 1, juce::dontSendNotification);
}

void GuiStageWave::adoptSettings(const GuiStageWave& other)
{
	const int fps = fpsBox.getSelectedId();

	syncFromHost();

	for (size_t i = 0; i < moduleToggles.size(); ++i) moduleToggles[i].setToggleState(other.moduleToggles[i].getToggleState(), juce::dontSendNotification);
	for (size_t i = 0; i < padToggles.size(); ++i) padToggles[i].setToggleState(other.padToggles[i].getToggleState(), juce::dontSendNotification);

	m_player.setLooping(ctx.audioProcessor.stageLoop);

	if (fpsBox.getSelectedId() != fps) applyFps();

	repaint();
}

void GuiStageWave::adoptAll(const GuiStageWave& other)
{
	adoptSettings(other);

	if (!other.m_result.isEmpty())
	{
		m_generatedTouches = other.m_generatedTouches;
		finishGenerate(other.m_result);
	}
	else if (other.m_busy) startGenerate();
	else generateOnOpen();
}

void GuiStageWave::updateFollowDawState()
{
	const bool daw = followDawToggle.getToggleState() && dawFollowAvailable();

	tempoSlider.setEnabled(!daw);
	tempoPresetBox.setEnabled(!daw);
	beatNoteBox.setEnabled(!daw);
	beatCountSlider.setEnabled(!daw);
}

void GuiStageWave::refreshInfo()
{
	if (m_busy) return;

	const auto info = StageWaveRender::inspect(ctx.audioProcessor);

	const bool changed = info.kind != m_info.kind || info.opCount != m_info.opCount
		|| info.modules != m_info.modules || info.padNotes != m_info.padNotes
		|| info.opUnused != m_info.opUnused;

	m_info = info;

	if (changed) {
		updateVisibility();
		resized();
		repaint();
	}
}

void GuiStageWave::updateVisibility()
{
	const bool rhythm = m_info.kind == StageProbe::Kind::rhythm;

	keyLabel.setVisible(!rhythm);
	keySlider.setVisible(!rhythm);

	for (int m = 0; m < StageSwitch::count; ++m) {
		moduleToggles[(size_t)m].setVisible((m_info.modules & StageSwitch::bit(m)) != 0);
	}

	padsLabel.setVisible(rhythm);

	for (int i = 0; i < StageProbe::maxOps; ++i)
	{
		auto& t = padToggles[(size_t)i];

		t.setVisible(rhythm && i < m_info.opCount);
		t.setButtonText("PAD" + juce::String(i + 1) + " " + noteName(m_info.padNotes[(size_t)i]));
	}
}

StageWaveRender::Options GuiStageWave::currentOptions() const
{
	StageWaveRender::Options options;

	options.pattern = StageWaveRender::patternFrom(ctx.audioProcessor,
		ctx.audioProcessor.stageFollowDaw && dawFollowAvailable());

	for (int m = 0; m < StageSwitch::count; ++m)
	{
		const bool present = (m_info.modules & StageSwitch::bit(m)) != 0;

		if (present && !moduleToggles[(size_t)m].getToggleState()) options.off |= StageSwitch::bit(m);
	}

	for (int i = 0; i < StageProbe::maxOps; ++i) options.padChecked[(size_t)i] = padToggles[(size_t)i].getToggleState();

	options.releaseTail = ctx.audioProcessor.stageReleaseTail;

	return options;
}

// ============================================================================
// 並べ方
// ============================================================================
void GuiStageWave::resized()
{
	// 操作の段は m_controlScroll だけ左へずらして置く。x はずらす前の位置で数える
	const int scroll = m_controlScroll;
	int x = margin;
	int y = margin;
	int right = 0;

	m_dividers.clear();

	const auto place = [&](juce::Component& c, int width) {
		if (c.isVisible()) {
			c.setBounds(x - scroll, y, width, controlHeight);
			x += width + itemGap;
			right = juce::jmax(right, x);
		}
	};

	// ---- 1 段目: 生成・削除・キー・周期
	place(generateBtn, 90);
	place(deleteBtn, 60);
	x += groupGap;
	place(keyLabel, 34);
	place(keySlider, 260);

	// 周期の欄は cycleArea、倍率の見出しは zoomLabelArea、倍率の欄は zoomBox で描く。その右に FPS
	{
		const auto zoom = zoomBox();

		fpsLabel.setBounds(zoom.getRight() + groupGap, margin, 30, controlHeight);
		fpsBox.setBounds(fpsLabel.getRight() + itemGap, margin, 70, controlHeight);

		// FPS の右に描画 (4.5.0)
		drawStyleLabel.setBounds(fpsBox.getRight() + groupGap, margin, 34, controlHeight);
		drawStyleBox.setBounds(drawStyleLabel.getRight() + itemGap, margin, wave3DStyleBoxWidth(drawStyleBox, 150), controlHeight);

		right = juce::jmax(right, drawStyleBox.getRight() + scroll);

		// 区分のあいだの縦線: 生成・削除 | キー | 周期・倍率 | FPS
		if (keySlider.isVisible())
		{
			addDivider(deleteBtn.getRight(), keyLabel.getX(), margin);
			addDivider(keySlider.getRight(), cycleArea().getX(), margin);
		}
		else
		{
			addDivider(deleteBtn.getRight(), cycleArea().getX(), margin);
		}

		addDivider(cycleArea().getRight(), zoomLabelArea().getX(), margin);
		addDivider(zoom.getRight(), fpsLabel.getX(), margin);
		addDivider(fpsBox.getRight(), drawStyleLabel.getX(), margin);
	}

	// ---- 2 段目: テンポ・小節・間隔・音符。1 段目との間に横線を引く
	m_separators.clear();
	m_separators.push_back({ 0, margin + controlHeight + separatorPad, getWidth(), separatorHeight });

	x = margin;
	y = margin + controlHeight + separatorGap;

	place(tempoLabel, 48);
	place(tempoSlider, 110);
	place(tempoPresetBox, 70);
	place(followDawToggle, 100);
	x += groupGap;
	place(beatLabel, 24);
	place(beatNoteBox, 90);
	place(beatCountSlider, 120);
	x += groupGap;
	place(barsLabel, 36);
	place(barsBox, 60);

	for (auto* c : { &intervalControls, &lengthControls })
	{
		x += groupGap;
		place(c->label, c == &intervalControls ? 80 : 36);
		place(c->division, 100);
		place(c->triplet, 56);
		place(c->dotted, 56);
	}

	x += groupGap;
	place(releaseTailToggle, 150);

	// 区分のあいだの縦線: テンポ | 拍 | 小節 | キーオン周期 | 音符 | リリース
	addDivider(lengthControls.dotted.getRight(), releaseTailToggle.getX(), y);
	addDivider(followDawToggle.getRight(), beatLabel.getX(), y);
	addDivider(beatCountSlider.getRight(), barsLabel.getX(), y);
	addDivider(barsBox.getRight(), intervalControls.label.getX(), y);
	addDivider(intervalControls.dotted.getRight(), lengthControls.label.getX(), y);

	// ---- 3 段目: 入れ切り
	x = margin;
	y += controlHeight + viewGap;

	place(switchesLabel, 48);

	for (auto& t : moduleToggles) place(t, 112);

	// ---- 操作の段が窓に収まらなければ、その下に横のスクロールバーを出す
	m_controlsWidth = right - itemGap + margin;

	const int hidden = juce::jmax(0, m_controlsWidth - getWidth());

	if (m_controlScroll > hidden)
	{
		// 窓を広げて、ずらしすぎになった。ずらしを詰めて置き直す
		m_controlScroll = hidden;
		resized();
		return;
	}

	const bool scrollShown = hidden > 0;

	m_controlScrollBar.setVisible(scrollShown);

	if (scrollShown)
	{
		m_controlScrollBar.setBounds(0, y + controlHeight + viewGap / 2, getWidth(), controlScrollHeight);
		m_controlScrollBar.setRangeLimits(0.0, (double)m_controlsWidth, juce::dontSendNotification);
		m_controlScrollBar.setCurrentRange((double)m_controlScroll, (double)getWidth(), juce::dontSendNotification);
	}

	// 「加工」の段 (とスクロールバー) と、その下の再生の段のあいだに横線を引く
	{
		m_separators.push_back({ 0, controlsBottom(scrollShown) + separatorPad, getWidth(), separatorHeight });
	}

	// ---- RHYTHM の混ぜるパッドは、第 3 段の見出しの右に置く。狭ければ 1 つの幅を詰める
	auto strip = rowArea(2).withHeight(rowLabelHeight);

	x = strip.getX() + 220;
	y = strip.getY();

	padsLabel.setBounds(x, y, 90, rowLabelHeight);
	x += 90;

	const int padWidth = juce::jlimit(60, 104, (strip.getRight() - x) / juce::jlimit(1, StageProbe::maxOps, m_info.opCount));

	for (auto& t : padToggles)
	{
		t.setBounds(x, y, padWidth, rowLabelHeight);
		x += padWidth;
	}

	// ---- 第 1 段・第 2 段が窓に収まらないとき (OP24 など) は、第 1 段の見出しの右に横のスクロールバーを出す
	{
		const auto row = rowArea(0);
		const int visible = row.getWidth();
		const int total = opRowsWidth();
		const bool opShown = total > visible;

		m_opScrollBar.setVisible(opShown);

		m_opScroll = opShown ? juce::jlimit(0, total - visible, m_opScroll) : 0;

		if (opShown)
		{
			const int left = row.getX() + opScrollLeft;

			m_opScrollBar.setBounds(left, row.getY() + (rowLabelHeight - controlScrollHeight) / 2,
				juce::jmax(0, row.getRight() - left), controlScrollHeight);
			m_opScrollBar.setRangeLimits(0.0, (double)total, juce::dontSendNotification);
			m_opScrollBar.setCurrentRange((double)m_opScroll, (double)visible, juce::dontSendNotification);
		}
	}

	// 枠の大きさが変わるので描き直す
	repaint();
}

void GuiStageWave::setControlScroll(int newScroll)
{
	const int clamped = juce::jlimit(0, juce::jmax(0, m_controlsWidth - getWidth()), newScroll);

	if (clamped == m_controlScroll) return;

	m_controlScroll = clamped;
	resized();
}

void GuiStageWave::scrollBarMoved(juce::ScrollBar* bar, double newRangeStart)
{
	if (bar == &m_opScrollBar) setOpScroll((int)std::lround(newRangeStart));
	else setControlScroll((int)std::lround(newRangeStart));
}

int GuiStageWave::opColumns() const
{
	const bool many = m_info.kind == StageProbe::Kind::fm || m_info.kind == StageProbe::Kind::rhythm;

	return many ? juce::jlimit(0, StageProbe::maxOps, m_info.opCount) : 1;
}

int GuiStageWave::opRowsWidth() const
{
	const int n = opColumns();

	return n <= 0 ? 0 : n * currentViewWidth() + (n - 1) * viewGap;
}

void GuiStageWave::setOpScroll(int newScroll)
{
	const int clamped = juce::jlimit(0, juce::jmax(0, opRowsWidth() - rowArea(0).getWidth()), newScroll);

	if (clamped == m_opScroll) return;

	m_opScroll = clamped;

	m_opScrollBar.setCurrentRange((double)m_opScroll, (double)rowArea(0).getWidth(), juce::dontSendNotification);

	repaint();
}

void GuiStageWave::addDivider(int leftEdge, int rightEdge, int y)
{
	const int centre = (leftEdge + rightEdge) / 2;

	m_dividers.push_back({ centre - dividerWidth / 2, y, dividerWidth, controlHeight });
}

juce::Rectangle<int> GuiStageWave::rowArea(int row) const
{
	const int top = viewsTop(m_controlScrollBar.isVisible());

	const int h = currentViewHeight();

	return { margin, top + row * (rowLabelHeight + h + rowGap), getWidth() - margin * 2, rowLabelHeight + h };
}

int GuiStageWave::currentViewWidth() const
{
	const int n = StageWaveRender::viewsPerRow;

	return juce::jmax(minViewWidth, (getWidth() - margin * 2 - (n - 1) * viewGap) / n);
}

int GuiStageWave::currentViewHeight() const
{
	// 枠の 3 段より上 (操作と再生の段) と下の余白を引いた残りを 3 段で分ける
	const int rows = getHeight() - viewsTop(m_controlScrollBar.isVisible()) - margin + rowGap;

	return juce::jmax(minViewHeight, rows / 3 - rowLabelHeight - rowGap);
}

int GuiStageWave::controlsBottom(bool controlScrollShown) const
{
	// 1 段目・(横線)・2 段目・3 段目 (「加工」)・(スクロールバー)
	return margin + controlHeight * 3 + separatorGap + viewGap
		+ (controlScrollShown ? viewGap / 2 + controlScrollHeight : 0);
}

int GuiStageWave::viewsTop(bool controlScrollShown) const
{
	// 操作の段・(横線)・再生の段の下
	return controlsBottom(controlScrollShown) + separatorGap + GenWavePlayer::height + viewGap + rowGap;
}

int GuiStageWave::minimumWidth() const
{
	const int n = StageWaveRender::viewsPerRow;

	return margin * 2 + n * minViewWidth + (n - 1) * viewGap;
}

int GuiStageWave::minimumHeight(int forWidth) const
{
	return viewsTop(m_controlsWidth > forWidth) + (rowLabelHeight + minViewHeight + rowGap) * 3 - rowGap + margin;
}

juce::Rectangle<int> GuiStageWave::viewArea(int row, int column) const
{
	const auto area = rowArea(row);

	const int w = currentViewWidth();

	// 第 1 段・第 2 段は、横のスクロールのぶんだけ左へずらす
	const int shift = row < 2 ? m_opScroll : 0;

	return { area.getX() + column * (w + viewGap) - shift, area.getY() + rowLabelHeight, w, area.getHeight() - rowLabelHeight };
}

juce::Rectangle<int> GuiStageWave::cycleArea() const
{
	// 1 段目の右側
	const int width = cycleLabelWidth + (int)cycleChoices.size() * cycleCellWidth;

	return { margin + 90 + 60 + itemGap * 2 + groupGap + 34 + 260 + itemGap * 2 + groupGap - m_controlScroll, margin, width, controlHeight };
}

juce::Rectangle<int> GuiStageWave::cycleCell(int index) const
{
	auto area = cycleArea().withTrimmedLeft(cycleLabelWidth);

	return { area.getX() + index * cycleCellWidth, area.getY(), cycleCellWidth, area.getHeight() };
}

juce::Rectangle<int> GuiStageWave::zoomLabelArea() const
{
	// 周期のボタンの右に「表示倍率」の見出し。あいだに縦線を引く
	return { cycleArea().getRight() + groupGap, margin, zoomLabelWidth, controlHeight };
}

juce::Rectangle<int> GuiStageWave::zoomBox() const
{
	// 「表示倍率」の見出しの右
	return { zoomLabelArea().getRight() + itemGap, margin + 2, GenWavePlayer::zoomBoxWidth, controlHeight - 4 };
}

juce::Rectangle<int> GuiStageWave::playerArea() const
{
	// 操作の 3 段 (と、出ていれば横のスクロールバー) の下
	const int top = controlsBottom(m_controlScrollBar.isVisible()) + separatorGap;

	return { margin, top, getWidth() - margin * 2, GenWavePlayer::height };
}

// ============================================================================
// 作る
// ============================================================================
void GuiStageWave::startGenerate()
{
	// ファイルブラウザーがファイルを当てているあいだは作らない (ユーザーの音ではないため)
	if (m_busy || ctx.audioProcessor.stagePreviewHold > 0) return;

	auto job = StageWaveRender::prepare(ctx.audioProcessor, currentOptions());

	if (job == nullptr) return;

	// 作り始めた時点までに触ったぶんは、この結果に入る
	m_generatedTouches = ctx.audioProcessor.paramTouches.count();

	setBusy(true);
	m_info = job->info;

	updateVisibility();
	resized();

	generateBtn.setEnabled(false);
	deleteBtn.setEnabled(false);

	repaint();

	juce::Component::SafePointer<GuiStageWave> safe(this);

	m_pool.addJob([safe, job] {
		auto result = std::make_shared<StageWaveRender::Result>(StageWaveRender::run(*job));

		juce::MessageManager::callAsync([safe, result] {
			if (safe != nullptr) safe->finishGenerate(*result);
		});
	});
}

void GuiStageWave::finishGenerate(const StageWaveRender::Result& result)
{
	m_result = result;
	m_info = result.info;
	clearRows3d();
	setBusy(false);

	m_player.restart(juce::Time::getMillisecondCounterHiRes());

	// 作り終えたらすぐに再生するか (SETTINGS。4.5.0)。切っていれば頭のコマで止めておく
	if (!ctx.audioProcessor.stageAutoPlay)
	{
		if (const auto* wave = timeline()) m_player.showFrame(*wave, 0, juce::Time::getMillisecondCounterHiRes());
	}

	generateBtn.setEnabled(true);
	generateBtn.setButtonText(EditorGuiText::StageWave::regenerate);
	deleteBtn.setEnabled(!m_result.isEmpty());

	updateVisibility();
	resized();
	repaint();
}

void GuiStageWave::setBusy(bool busy)
{
	m_busy = busy;

	if (onBusyChanged) onBusyChanged(busy);
}

// ----------------------------------------------------------------------------
// 自動生成 (4.4.1)
// ----------------------------------------------------------------------------
bool GuiStageWave::autoGenerateDue(double nowMs, bool immediate) const
{
	const auto& host = ctx.audioProcessor;

	if (!host.stageAutoGenerate || m_busy || host.stagePreviewHold > 0) return false;

	// 一度も触っていない・作ったあとに触っていない
	const auto touches = host.paramTouches.count();

	if (touches == 0 || touches == m_generatedTouches) return false;

	if (immediate) return true;

	// つまみを掴んだまま止めているあいだは、まだ触っている最中とみなす
	if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) return false;

	const double interval = juce::jlimit((double)GuiProcessorHost::stageAutoIntervalMin,
		(double)GuiProcessorHost::stageAutoIntervalMax, (double)host.stageAutoInterval);

	return nowMs - host.paramTouches.lastMs() >= interval * 1000.0;
}

void GuiStageWave::generateOnOpen()
{
	auto& host = ctx.audioProcessor;

	// ファイルブラウザーがファイルを当てているあいだは作らない。「最初に開いた」も使わずに残し、
	// 当て終わったあとは、当てた・戻したぶんの履歴で自動生成が作る
	if (!host.stageAutoGenerate || host.stagePreviewHold > 0) return;

	// 起動して最初に開いたときは、初期値のままの音がどうなるかを見せるため、無条件に作る
	if (!host.stageOpenedOnce)
	{
		host.stageOpenedOnce = true;
		startGenerate();
		return;
	}

	if (autoGenerateDue(juce::Time::getMillisecondCounterHiRes(), true)) startGenerate();
}

void GuiStageWave::checkAutoGenerate()
{
	if (autoGenerateDue(juce::Time::getMillisecondCounterHiRes(), false)) startGenerate();
}

void GuiStageWave::clearRows3d()
{
	for (auto& row : m_rows3d)
		for (auto& rows : row) rows.clear();
}

void GuiStageWave::clearResult()
{
	m_result = {};
	clearRows3d();

	generateBtn.setButtonText(EditorGuiText::StageWave::generate);
	deleteBtn.setEnabled(false);

	repaint();
}

juce::String GuiStageWave::divisionName(int division)
{
	// 全音符の何倍か (4.4.1)
	if (division < 0) return juce::String(EditorGuiText::StageWave::whole) + juce::String(EditorGuiText::StageWave::times) + juce::String(-division);

	if (division <= 1) return EditorGuiText::StageWave::whole;

	return juce::String(division) + juce::String(EditorGuiText::StageWave::fraction);
}

int GuiStageWave::divisionIndex(int division)
{
	const auto& list = StageWaveRender::divisions;

	for (int i = 0; i < (int)list.size(); ++i) {
		if (list[(size_t)i] == division) return i;
	}

	for (int i = 0; i < (int)list.size(); ++i) {
		if (list[(size_t)i] == 4) return i;
	}

	return 0;
}

void GuiStageWave::timerCallback()
{
	m_keyLatch.refresh();

	checkAutoGenerate();

	// SETTINGS の「必ず最前面」を、開いている窓にもすぐ当てる (4.4.1)
	if (auto* window = findParentComponentOfClass<juce::DocumentWindow>(); window != nullptr
		&& window->isAlwaysOnTop() != ctx.audioProcessor.stageAlwaysOnTop)
	{
		window->setAlwaysOnTop(ctx.audioProcessor.stageAlwaysOnTop);
	}

	// SETTINGS で壁紙を変えたら、開いている窓にもすぐ当てる (4.5.0)
	if (m_wallpaper.load(ctx.audioProcessor.stageWallpaperPath)) repaint();

	if (++m_idleTicks >= infoRefreshTicks) {
		m_idleTicks = 0;

		refreshInfo();
	}

	if (m_player.stopAtEnd(timeline(), juce::Time::getMillisecondCounterHiRes()))
	{
		repaint();
		return;
	}

	// 再生で変わるのは、再生の段から下 (枠) だけ。窓全体 (壁紙・操作の段) を毎コマ描き直すと
	// 重く、コンボボックスなどの操作も待たされる (4.5.0)
	if (!m_result.isEmpty() && !m_player.isPaused()) repaint(playbackArea());
}

juce::Rectangle<int> GuiStageWave::playbackArea() const
{
	const int top = playerArea().getY();

	return { 0, top, getWidth(), juce::jmax(0, getHeight() - top) };
}

// ============================================================================
// キー (4.5.0)
// ============================================================================
bool GuiStageWave::keyPressed(const juce::KeyPress& key)
{
	// 作っているあいだは窓を覆っているので、受けない
	if (m_busy || GuiKeys::isTyping()) return false;

	const double nowMs = juce::Time::getMillisecondCounterHiRes();
	const auto* wave = timeline();
	const int arrow = key.isKeyCode(juce::KeyPress::rightKey) ? 1 : key.isKeyCode(juce::KeyPress::leftKey) ? -1 : 0;

	if (GuiKeys::isCtrlOnly(key))
	{
		if (arrow != 0) m_player.nudgeZoom(arrow);
		else if (GuiKeys::isLetter(key, 'Q')) m_player.setZoom(GuiZoom::initial);
		else return false;
	}
	else if (!GuiKeys::isPlain(key)) return false;
	else if (arrow != 0) m_player.stepFrame(wave, key.getModifiers().isShiftDown() ? arrow * 10 : arrow, nowMs);
	else if (key.isKeyCode(juce::KeyPress::spaceKey))
	{
		if (m_keyLatch.press(juce::KeyPress::spaceKey) && wave != nullptr)
		{
			if (m_player.isPaused()) m_player.resume(wave, nowMs);
			else m_player.pause(wave, nowMs);
		}
	}
	else if (GuiKeys::isLetter(key, 'R'))
	{
		if (m_keyLatch.press('R'))
		{
			// ループの入り切りは、ボタンと同じく設定に残す
			m_player.setLooping(!m_player.isLooping());
			ctx.audioProcessor.stageLoop = m_player.isLooping();
		settingsChanged();
		}
	}
	else if (key.isKeyCode('0') || key.isKeyCode(juce::KeyPress::numberPad0)) m_player.rewind(wave, nowMs);
	else return false;

	repaint();

	return true;
}

bool GuiStageWave::keyStateChanged(bool)
{
	m_keyLatch.refresh();

	return false;
}

// ============================================================================
// マウス
// ============================================================================
void GuiStageWave::mouseDown(const juce::MouseEvent& event)
{
	const double nowMs = juce::Time::getMillisecondCounterHiRes();
	const auto* wave = timeline();

	switch (m_player.mouseDown(playerArea(), event.getPosition(), wave, nowMs, event.mods.isPopupMenu()))
	{
	case GenWavePlayer::Hit::frameInput:
	{
		if (wave == nullptr) return;

		juce::Component::SafePointer<GuiStageWave> safe(this);

		GenWavePlayer::showFrameInput(*this, playerArea(), m_player.frame(*wave, nowMs) + 1, m_player.frameCount(*wave),
			[safe](int shown) {
				if (safe == nullptr || safe->timeline() == nullptr) return;

				safe->m_player.showFrame(*safe->timeline(), shown - 1, juce::Time::getMillisecondCounterHiRes());
				safe->repaint();
			}, m_player.isZoomInRow(), m_player.isLoopInRow());
		return;
	}
	case GenWavePlayer::Hit::handled:
		// ループの入り切りは設定に残す
		ctx.audioProcessor.stageLoop = m_player.isLooping();
		settingsChanged();
		repaint();
		return;
	default:
		break;
	}

	if (zoomBox().contains(event.getPosition()))
	{
		juce::Component::SafePointer<GuiStageWave> safe(this);

		GenWavePlayer::showZoomMenuAt(*this, zoomBox(), m_player.zoom(), [safe](float zoom) {
			if (safe == nullptr) return;

			safe->m_player.setZoom(zoom);
			safe->repaint();
		});
		return;
	}

	for (int i = 0; i < (int)cycleChoices.size(); ++i)
	{
		if (!cycleCell(i).contains(event.getPosition())) continue;

		ctx.audioProcessor.stageCycles = i;
		settingsChanged();
		repaint();
		return;
	}
}

void GuiStageWave::mouseDrag(const juce::MouseEvent& event)
{
	if (m_player.mouseDrag(playerArea(), event.getPosition(), timeline(), juce::Time::getMillisecondCounterHiRes())) repaint();
}

void GuiStageWave::mouseUp(const juce::MouseEvent&)
{
	m_player.mouseUp();
}

void GuiStageWave::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
	if (m_player.mouseWheel(playerArea(), event.getPosition(), timeline(), juce::Time::getMillisecondCounterHiRes(), wheel.deltaY))
	{
		repaint();
		return;
	}

	// 操作の段の上の横ホイール (Shift + ホイール) は、操作の段を横へずらす
	if (m_controlScrollBar.isVisible() && event.getPosition().y < rowArea(0).getY() && !playerArea().contains(event.getPosition()))
	{
		const float delta = wheel.deltaX != 0.0f ? wheel.deltaX : (event.mods.isShiftDown() ? wheel.deltaY : 0.0f);

		if (delta != 0.0f)
		{
			setControlScroll(m_controlScroll - (int)std::lround(delta * 120.0f));
			return;
		}
	}

	// 第 1 段・第 2 段の上の横ホイール (Shift + ホイール) は、その 2 段を横へずらす (4.5.0)
	if (m_opScrollBar.isVisible() && (rowArea(0).contains(event.getPosition()) || rowArea(1).contains(event.getPosition())))
	{
		const float delta = wheel.deltaX != 0.0f ? wheel.deltaX : (event.mods.isShiftDown() ? wheel.deltaY : 0.0f);

		if (delta != 0.0f)
		{
			setOpScroll(m_opScroll - (int)std::lround(delta * 120.0f));
			return;
		}
	}

	// 倍率の欄と枠の上のホイールは縦の倍率 (全部の枠で同じ)
	if ((zoomBox().contains(event.getPosition()) || event.getPosition().y >= rowArea(0).getY()) && wheel.deltaY != 0.0f)
	{
		m_player.setZoom(GuiZoom::step(m_player.zoom(), wheel.deltaY > 0.0f ? 1 : -1));
		repaint();
		return;
	}

	juce::Component::mouseWheelMove(event, wheel);
}

void GuiStageWave::mouseMove(const juce::MouseEvent& event)
{
	m_hover = event.getPosition();
	m_hoverOn = true;

	// 札は枠の段 (再生の段から下) にだけ出る
	repaint(playbackArea());
}

void GuiStageWave::mouseExit(const juce::MouseEvent&)
{
	if (!m_hoverOn) return;

	m_hoverOn = false;

	repaint(playbackArea());
}

namespace
{
	juce::String frequencyText(double hz)
	{
		return hz >= 1000.0 ? juce::String(hz / 1000.0, 2) + " kHz" : juce::String(hz, 1) + " Hz";
	}

	juce::String levelText(float level)
	{
		return juce::String(Wave3DMath::levelToDb(level), 1) + " dB";
	}
}

juce::String GuiStageWave::hoverValue(juce::Rectangle<int> inner, const GenWaveRender::Wave& wave, bool stereo, int start, int window,
	Wave3DStyle style, const Wave3DRows& rows, int cycles) const
{
	using namespace EditorGuiText;

	const auto point = m_hover.toFloat();
	const float zoom = (float)m_player.zoom();

	if (style == Wave3DStyle::flat)
	{
		// drawView の線と同じところを見る。L / R / 真ん中のうち、カーソルにいちばん近い線
		const float centreY = (float)inner.getCentreY();
		const float halfHeight = (inner.getHeight() * 0.5f - 1.0f) * zoom;
		const int width = juce::jmax(1, inner.getWidth());
		const size_t index = (size_t)start + (size_t)((juce::int64)window * (m_hover.x - inner.getX()) / width);

		if (index >= wave.size()) return {};

		constexpr float tolerance = 3.5f;

		int bestChannel = -1;
		float bestDistance = tolerance;
		float bestValue = 0.0f;

		for (int channel : stereo ? std::vector<int>{ 1, 0, 2 } : std::vector<int>{ 1 })
		{
			const float v = wave.at(channel, index);
			const float distance = std::abs(centreY - v * halfHeight - point.y);

			if (distance <= bestDistance)
			{
				bestDistance = distance;
				bestChannel = channel;
				bestValue = v;
			}
		}

		if (bestChannel < 0) return {};

		const juce::String lane = stereo ? juce::String(bestChannel == 0 ? "L " : bestChannel == 2 ? "R " : "M ") : juce::String();

		return lane + Wave3D::hoverAmplitude.get() + juce::String(bestValue, 3);
	}

	float position = 0.0f;
	float value = 0.0f;
	juce::String lane;

	if (style == Wave3DStyle::flatHarmonics)
	{
		// L / R / 真ん中のうち、カーソルにいちばん近い線
		const auto plot = spectrumArea(inner);

		float bestDistance = 3.5f;
		bool found = false;

		for (int channel : stereo ? std::vector<int>{ 1, 0, 2 } : std::vector<int>{ 1 })
		{
			float y = 0.0f;
			float v = 0.0f;

			if (!flatSpectrumAt(plot, m_spectra[(size_t)channel], point.x, y, v)) continue;

			const float distance = std::abs(y - point.y);

			// 重なっているときは真ん中を採る
			if (found ? distance >= bestDistance : distance > bestDistance) continue;

			found = true;
			bestDistance = distance;
			value = v;

			if (stereo) lane = channel == 0 ? "L " : channel == 2 ? "R " : "M ";
		}

		if (!found) return {};

		position = (point.x - (float)plot.getX()) / (float)juce::jmax(1, plot.getWidth() - 1);
	}
	else if (!rows.hitTest(inner, 12, style, zoom, point, position, value)) return {};

	if (style == Wave3DStyle::cycles) return Wave3D::hoverAmplitude.get() + juce::String(value, 3);

	double hz = 0.0;

	if (style == Wave3DStyle::waterfall)
	{
		hz = Wave3DMath::positionToFrequency(position, wave.sampleRate * 0.5);
	}
	else
	{
		hz = position * Wave3DRowMaker::harmonicTopHz(wave, Wave3DRows::harmonicsFor(cycles));
	}

	juce::String text = lane + Wave3D::hoverFrequency.get() + frequencyText(hz);

	// (周波数) の 2 つは、基音の何倍かも添える (倍数の分布を読むための絵なので)
	if (wave3DIsHarmonic(style) && wave.noteHz > 0.0)
		text << " (" << juce::String(hz / wave.noteHz, 1) << Wave3D::hoverMultiple.get() << ")";

	return text + "  " + Wave3D::hoverLevel.get() + levelText(value);
}

void GuiStageWave::drawHover(juce::Graphics& g) const
{
	if (!m_hoverOn || m_hoverText.isEmpty()) return;

	const juce::Font font(juce::FontOptions(11.0f));
	const int textWidth = juce::GlyphArrangement::getStringWidthInt(font, m_hoverText);
	const int w = textWidth + 10;
	const int h = 18;

	// カーソルの右上に出す。はみ出すなら左・下へ寄せる
	int x = m_hover.x + 12;
	int y = m_hover.y - h - 6;

	if (x + w > getWidth() - 2) x = m_hover.x - w - 12;
	if (y < playerArea().getBottom()) y = m_hover.y + 14;

	const juce::Rectangle<int> box(juce::jmax(2, x), y, w, h);

	g.setColour(GuiColor::Wave3D::HoverBg);
	g.fillRect(box);
	g.setColour(GuiColor::Wave3D::HoverBorder);
	g.drawRect(box, 1);
	g.setColour(GuiColor::Wave3D::HoverText);
	g.setFont(font);
	g.drawText(m_hoverText, box.reduced(5, 0), juce::Justification::centredLeft, false);
}

// ============================================================================
// 描く
// ============================================================================
const GenWaveRender::Wave* GuiStageWave::timeline() const
{
	const auto& w = m_result.stages[StageWaveRender::stageFx];

	return w.isEmpty() ? nullptr : &w;
}

int GuiStageWave::windowSamples() const
{
	const auto* wave = timeline();

	if (wave == nullptr) return 2;

	const int cycles = cycleChoices[(size_t)juce::jlimit(0, (int)cycleChoices.size() - 1, ctx.audioProcessor.stageCycles)];

	const double perCycle = wave->noteHz > 0.0 ? wave->samplesPerCycle() : wave->sampleRate * rhythmCycleSeconds;

	return juce::jlimit(2, juce::jmax(2, (int)wave->size()), (int)std::lround(perCycle * cycles));
}

juce::String GuiStageWave::rowTitle(int row) const
{
	using namespace EditorGuiText::StageWave;

	switch (row)
	{
	case 0:
		if (m_info.kind == StageProbe::Kind::fm) return row1Fm;
		if (m_info.kind == StageProbe::Kind::rhythm) return row1Rhythm;
		return row1Other;
	case 1:
		return m_info.kind == StageProbe::Kind::fm ? juce::String(row2Fm) : juce::String();
	default:
		return row3;
	}
}

juce::String GuiStageWave::viewTitle(int row, int column) const
{
	using namespace EditorGuiText::StageWave;

	if (row == 2)
	{
		switch (column)
		{
		case StageWaveRender::stageRaw: return stageRaw;
		case StageWaveRender::stageCore: return stageCore;
		case StageWaveRender::stageUnison: return stageUnison;
		case StageWaveRender::stageDac: return stageDac;
		case StageWaveRender::stageFx: return stageFx;
		default: return {};
		}
	}

	if (m_info.kind == StageProbe::Kind::rhythm) return "PAD" + juce::String(column + 1) + " " + noteName(m_info.padNotes[(size_t)column]);

	if (m_info.kind == StageProbe::Kind::fm) return "OP" + juce::String(column + 1);

	return rawOnly;
}

void GuiStageWave::paint(juce::Graphics& g)
{
	using namespace StageWaveRender;

	// 壁紙 (4.5.0)。無ければこれまでどおりの地の色
	m_wallpaper.load(ctx.audioProcessor.stageWallpaperPath);

	if (!m_wallpaper.draw(g, getLocalBounds().toFloat(), ctx.audioProcessor.stageWallpaperMode))
		g.fillAll(GuiColor::GenWave::WindowBg);

	// 区分のあいだの縦線
	g.setColour(GuiColor::GenWave::GroupDivider);

	for (const auto& d : m_dividers) g.fillRect(d);
	for (const auto& s : m_separators) g.fillRect(s);

	// ---- 周期の欄
	{
		g.setFont(juce::FontOptions(12.0f));
		g.setColour(GuiColor::GenWave::RowText);
		g.drawText(EditorGuiText::StageWave::cycles, cycleArea().withWidth(cycleLabelWidth), juce::Justification::centredLeft, false);

		for (int i = 0; i < (int)cycleChoices.size(); ++i)
		{
			const auto cell = cycleCell(i).reduced(1);
			const bool on = (i == ctx.audioProcessor.stageCycles);

			g.setColour(on ? GuiColor::GenWave::CycleBgOn : GuiColor::GenWave::CycleBg);
			g.fillRect(cell);
			g.setColour(GuiColor::GenWave::Border);
			g.drawRect(cell, 1);
			g.setColour(on ? GuiColor::GenWave::CycleTextOn : GuiColor::GenWave::CycleText);
			g.drawText(juce::String(cycleChoices[(size_t)i]), cell, juce::Justification::centred, false);
		}

		g.setColour(GuiColor::GenWave::RowText);
		g.drawText(EditorGuiText::StageWave::zoom, zoomLabelArea(), juce::Justification::centredLeft, false);

		m_player.drawZoom(g, zoomBox());

		// 様子 (作っている最中・打ち切り・音源が無い)
		auto status = juce::Rectangle<int>(drawStyleBox.getRight() + groupGap, margin,
			getWidth() - margin - drawStyleBox.getRight() - groupGap, controlHeight);

		juce::String text;

		if (m_busy) text = EditorGuiText::StageWave::working;
		else if (m_result.truncated) text = EditorGuiText::StageWave::truncated;

		g.setColour(GuiColor::GenWave::HintText);
		g.drawText(text, status, juce::Justification::centredLeft, true);
	}

	const bool fm = m_info.kind == StageProbe::Kind::fm;
	const bool rhythm = m_info.kind == StageProbe::Kind::rhythm;
	const bool built = !m_result.isEmpty();

	// ---- 段の見出し
	for (int row = 0; row < 3; ++row)
	{
		const auto title = rowTitle(row);

		if (title.isEmpty()) continue;

		g.setColour(GuiColor::GenWave::RowText);
		g.setFont(juce::FontOptions(12.0f));
		// 第 1 段の見出しは、横のスクロールバーを出しているときはその手前まで
		const int titleWidth = rhythm && row == 2 ? 216 : (row == 0 && m_opScrollBar.isVisible() ? opScrollLeft - 4 : 600);

		g.drawText(title, rowArea(row).withHeight(rowLabelHeight).withWidth(titleWidth),
			juce::Justification::centredLeft, true);
	}

	// 線の上のカーソルで拾う値は、描きながら決める (4.5.0)
	m_hoverText.clear();

	// ---- 第 1 段・第 2 段
	const int columns = opColumns();

	for (int row = 0; row < 2; ++row)
	{
		if (row == 1 && !fm) continue;

		// 横へずらした枠は、段の幅からはみ出したところを描かない
		const auto rowRect = rowArea(row);

		juce::Graphics::ScopedSaveState rowClip(g);

		g.reduceClipRegion(rowRect);

		for (int c = 0; c < columns; ++c)
		{
			if (!viewArea(row, c).intersects(rowRect)) continue;

			const auto& w = row == 0 ? m_result.row1[(size_t)c] : m_result.row2[(size_t)c];

			// アルゴリズムで出力へ届かない OP は作らない (4.5.0)
			const bool unused = fm && m_info.opUnused[(size_t)c];

			drawView(g, viewArea(row, c), viewTitle(row, c), built && !unused ? &w : nullptr, false, unused, m_rows3d[(size_t)row][(size_t)c],
				unused ? juce::String(EditorGuiText::StageWave::unusedOp) : juce::String());
		}
	}

	// ---- 第 3 段
	for (int s = 0; s < stageCount; ++s)
	{
		// ① は FM だけ。それ以外は第 1 段に出している
		const bool off = built ? !m_result.stageOn[(size_t)s] : (s == stageRaw && !fm);

		drawView(g, viewArea(2, s), viewTitle(2, s), built ? &m_result.stages[(size_t)s] : nullptr, s >= stageUnison, off, m_rows3d[2][(size_t)s]);
	}

	m_player.draw(g, playerArea(), timeline(), juce::Time::getMillisecondCounterHiRes());

	drawHover(g);
}

void GuiStageWave::drawView(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title,
	const GenWaveRender::Wave* wave, bool stereo, bool off, Wave3DRows& rows, const juce::String& offText)
{
	g.setColour(GuiColor::GenWave::Bg);
	g.fillRect(area);
	g.setColour(GuiColor::GenWave::Border);
	g.drawRect(area, 1);

	const auto inner = area.reduced(1);
	const auto style = drawStyle();

	// 真ん中の線は 2D (振幅) のときだけ (3D は床の線を描き、2D (周波数) は下端が底)
	if (style == Wave3DStyle::flat || off || wave == nullptr || wave->isEmpty())
	{
		g.setColour(GuiColor::GenWave::Axis);
		g.drawHorizontalLine(inner.getCentreY(), (float)inner.getX(), (float)inner.getRight());
	}

	if (off)
	{
		g.setColour(GuiColor::GenWave::OffText);
		g.setFont(juce::FontOptions(14.0f));
		g.drawText(offText.isNotEmpty() ? offText : juce::String(EditorGuiText::StageWave::off), inner, juce::Justification::centred, true);
	}
	else if (wave == nullptr || wave->isEmpty())
	{
		g.setColour(GuiColor::GenWave::HintText);
		g.setFont(juce::FontOptions(10.0f));
		g.drawText(EditorGuiText::StageWave::empty, inner, juce::Justification::centred, true);
	}
	else if (const auto* time = timeline())
	{
		const double nowMs = juce::Time::getMillisecondCounterHiRes();
		const int window = windowSamples();
		const int start = m_player.windowStart(*time, window, nowMs);

		if (style == Wave3DStyle::flatHarmonics)
		{
			// 2D (周波数) (4.5.0)。窓の右端までの音を、0Hz から基音の何倍かまでの線形の横軸で描く
			const int cycles = cycleChoices[(size_t)juce::jlimit(0, (int)cycleChoices.size() - 1, ctx.audioProcessor.stageCycles)];
			const auto plot = spectrumArea(inner);

			for (int channel : stereo ? std::vector<int>{ 0, 2, 1 } : std::vector<int>{ 1 })
			{
				auto& spectrum = m_spectra[(size_t)channel];

				spectrum = m_rowMaker.harmonics(*wave, (double)juce::jmin((size_t)(start + window), wave->size()),
					Wave3DRows::harmonicsFor(cycles), juce::jmax(2, plot.getWidth()), channel);

				// 2D (振幅) と同じく L / R を重ね、真ん中をいちばん上に描く
				drawFlatSpectrum(g, plot, spectrum, channel == 0 ? GuiColor::GenWave::LineL.get()
					: channel == 2 ? GuiColor::GenWave::LineR.get() : GuiColor::GenWave::LineFrequency.get(), 1.1f);
			}
		}
		else if (style != Wave3DStyle::flat)
		{
			// 3D (4.5.0)。窓の右端を今として、前へ奥に並べる。周期の数は「表示周期」に合わせる
			const int cycles = cycleChoices[(size_t)juce::jlimit(0, (int)cycleChoices.size() - 1, ctx.audioProcessor.stageCycles)];
			// 点は枠の幅の半分 (2 画素に 1 点)。線を描く手間を抑える
			const int points = juce::jlimit(48, 128, inner.getWidth() / 2);

			rows.update(m_rowMaker, *wave, style, (size_t)(start + window), cycles, points);

			rows.paint(g, inner, 12, style, m_player.zoom(),
				wave3DPreviewLine(style), GuiColor::Wave3D::PreviewAxis, GuiColor::Wave3D::PreviewText);
		}
		else
		{
			const float centreY = (float)inner.getCentreY();
			const float halfHeight = (inner.getHeight() * 0.5f - 1.0f) * (float)m_player.zoom();
			const int width = juce::jmax(1, inner.getWidth());

			const auto lane = [&](int channel, GuiColor::Entry& colour) {
				juce::Path path;

				for (int i = 0; i < width; ++i)
				{
					const size_t index = (size_t)start + (size_t)((juce::int64)window * i / width);

					if (index >= wave->size()) break;

					const float y = centreY - wave->at(channel, index) * halfHeight;

					if (i == 0) path.startNewSubPath((float)inner.getX(), y);
					else path.lineTo((float)(inner.getX() + i), y);
				}

				g.setColour(colour);
				g.strokePath(path, juce::PathStrokeType(1.1f));
			};

			juce::Graphics::ScopedSaveState clip(g);

			g.reduceClipRegion(inner);

			// L / R を重ね、真ん中をいちばん上に描く
			if (stereo)
			{
				lane(0, GuiColor::GenWave::LineL);
				lane(2, GuiColor::GenWave::LineR);
			}

			lane(1, GuiColor::GenWave::LineM);
		}

		// 線の上にカーソルがあれば、値を拾う (札は最後にまとめて描く。4.5.0)
		if (m_hoverOn && m_hoverText.isEmpty() && inner.contains(m_hover))
		{
			const int cycles = cycleChoices[(size_t)juce::jlimit(0, (int)cycleChoices.size() - 1, ctx.audioProcessor.stageCycles)];

			m_hoverText = hoverValue(inner, *wave, stereo, start, window, style, rows, cycles);
		}

		// 全体のうち今どこか
		g.setColour(GuiColor::GenWave::Progress);
		g.fillRect((float)inner.getX(), (float)inner.getBottom() - 2.0f, inner.getWidth() * m_player.progress(*time, nowMs), 2.0f);
	}

	g.setColour(GuiColor::GenWave::RowText);
	g.setFont(juce::FontOptions(10.0f));
	g.drawText(title, area.reduced(4, 2).withHeight(12), juce::Justification::topLeft, true);
}

// ============================================================================
// 別の窓
// ============================================================================
namespace
{
	// 窓が中身の最小より小さいときに、縦横のスクロールで見せる
	class StageWaveScroller : public juce::Viewport
	{
	public:
		explicit StageWaveScroller(GuiStageWave& stage) : m_stage(stage)
		{
			setViewedComponent(&stage, true);
			setScrollBarsShown(true, true);
			setScrollBarThickness(CoreGuiValue::ScrollBar::vertical);
			applyColours();
		}

		// 横のスクロールバーが出ていると、外側が ←・→ を取ってしまう。先に中身へ渡す (4.5.0)
		bool keyPressed(const juce::KeyPress& key) override { return m_stage.keyPressed(key) || juce::Viewport::keyPressed(key); }
		bool keyStateChanged(bool isKeyDown) override { return m_stage.keyStateChanged(isKeyDown) || juce::Viewport::keyStateChanged(isKeyDown); }

		// 作っているあいだは、見えているところ全体をローディング画面で覆う
		void setBusy(bool busy)
		{
			if (busy) m_loading.show(*this, EditorGuiText::StageWave::working);
			else m_loading.hide();
		}

		void resized() override
		{
			// 縦横のスクロールバーが出ると、見える幅・高さがそのぶん減る
			const int thickness = getScrollBarThickness();
			int w = getWidth();
			int h = getHeight();
			bool needW = false;
			bool needH = false;

			for (int pass = 0; pass < 2; ++pass)
			{
				needW = m_stage.minimumWidth() > w;
				needH = m_stage.minimumHeight(juce::jmax(w, m_stage.minimumWidth())) > h;
				w = getWidth() - (needH ? thickness : 0);
				h = getHeight() - (needW ? thickness : 0);
			}

			const int width = juce::jmax(w, m_stage.minimumWidth());

			m_stage.setSize(width, juce::jmax(h, m_stage.minimumHeight(width)));

			juce::Viewport::resized();

			// 窓の大きさを変えても、覆いは見えているところいっぱいに
			if (m_loading.isVisible()) m_loading.setBounds(getLocalBounds());
		}

	private:
		GuiStageWave& m_stage;

		GuiLoading m_loading;

		void applyColours()
		{
			getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, GuiColor::ScrollBar::Thumb);
			getHorizontalScrollBar().setColour(juce::ScrollBar::thumbColourId, GuiColor::ScrollBar::Thumb);
		}

		GuiColor::Refresher m_colourRefresher{ [this] { applyColours(); } };
	};
}

GuiStageWaveWindow::GuiStageWaveWindow(const GuiContext& context, std::function<void()> closed)
	: juce::DocumentWindow(EditorGuiText::StageWave::windowTitle, GuiColor::GenWave::WindowBg, juce::DocumentWindow::closeButton),
	onClose(std::move(closed))
{
	auto content = std::make_unique<GuiStageWave>(context);

	m_content = content.get();

	auto scroller = std::make_unique<StageWaveScroller>(*content.release());

	m_content->onBusyChanged = [s = scroller.get()](bool busy) { s->setBusy(busy); };

	scroller->setSize(GuiStageWave::contentWidth, GuiStageWave::contentHeight);

	setUsingNativeTitleBar(true);
	setContentOwned(scroller.release(), true);

	// 枠は窓に合わせて伸び縮みする。窓の最小は最初の大きさの縦横半分
	setResizable(true, false);
	setResizeLimits(GuiStageWave::minWindowWidth, GuiStageWave::minWindowHeight,
		GuiStageWave::maxContentWidth, GuiStageWave::maxContentHeight);

	// 最前面にするかは SETTINGS で選ぶ (4.4.1。既定は切)
	setAlwaysOnTop(context.audioProcessor.stageAlwaysOnTop);

	centreWithSize(getWidth(), getHeight());
}
