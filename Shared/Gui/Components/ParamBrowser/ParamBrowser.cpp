#include "./ParamBrowser.h"
#include "../NameLabel/NameLabel.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

#include "../StageWave/StageWave.h"
#include "../StageWave/StageWaveRender.h"
#include "Shared/Core/Gui/GuiRefresh.h"
#include "Shared/Core/Editor/EditorStageWaveText.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
#include "Shared/Core/Editor/EditorGenWaveText.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "../../../Core/Const/ConstFileValues.h"

namespace
{
    // ファイル名の後ろと、画面に出す区分の名前。
    //
    // ".param.opl" は ".param.opl3" の一部、".ssgSwEnv" は
    // ".ssgSwEnv256" や ".ssgSwEnv11" の一部になっている。前から順に見ると取り違えるので、
    // いちばん長く一致したものを採ること。
    // 表示名を切り出すための目印。パラメータファイルは
    // 「名前 + .param.〜」という形をしている。
    constexpr const char* paramMark = ".param.";

    struct KindRow { juce::String suffix; juce::String label; };

    const std::vector<KindRow>& kindTableRows()
    {
        static const std::vector<KindRow> table = {
            // チャンネル
        { ".param.opna", "OPNA" },
        { ".param.opn", "OPN" },
        { ".param.opl3", "OPL3" },
        { ".param.opl", "OPL" },
        { ".param.opm", "OPM" },
        { ".param.opzx7s", "OPZX7" },
        { ".param.op24", "OP24" },
        { ".param.ssg", "SSG" },
        { ".param.wtplus", "WT+" },
        { ".param.wt2", "WT2" },
        { ".param.wt", "WT" },
        { ".param.rhythm", "RHYTHM" },
        { ".param.adpcmplus", "PCM+" },
        { ".param.adpcm", "PCM" },
        { ".param.beep", "BEEP" },

            // 波形そのもの
            { ".wt2", EditorGuiText::ParamBrowser::waveWt2 },
            { ".wt", EditorGuiText::ParamBrowser::waveWt },

            // 区分ごとのパラメータ
        { ".ccolor", EditorGuiText::ParamBrowser::kindColors },
        { ".fxo", EditorGuiText::ParamBrowser::kindFxOrder },
        { ".2fx", EditorGuiText::ParamBrowser::kindFxParam },
        { ".param.opna.op", EditorGuiText::ParamBrowser::kindOpnaOp },
        { ".param.opn.op", EditorGuiText::ParamBrowser::kindOpnOp },
        { ".param.opl.op", EditorGuiText::ParamBrowser::kindOplOp },
        { ".param.opl3.op", EditorGuiText::ParamBrowser::kindOpl3Op },
        { ".param.opm.op", EditorGuiText::ParamBrowser::kindOpmOp },
        { ".param.opzx7s.op", EditorGuiText::ParamBrowser::kindOpzx7Op },
        { ".param.op24.op", EditorGuiText::ParamBrowser::kindOp24Op },
        { ".param.rhythm.pad", EditorGuiText::ParamBrowser::kindRhythmPad },
        { ".opnahwlfo", EditorGuiText::ParamBrowser::kindHwLfo },
        { ".lfon88", EditorGuiText::ParamBrowser::kindLfoN88 },
        { ".lfoopm", EditorGuiText::ParamBrowser::kindLfoOpm },
        { ".lfoopl", EditorGuiText::ParamBrowser::kindLfoOpl },
        { ".lfoopzx7", EditorGuiText::ParamBrowser::kindLfoOpzx7 },
        { ".lfoop24", EditorGuiText::ParamBrowser::kindLfoOp24 },
        { ".algmatrix", EditorGuiText::ParamBrowser::kindAlgFb },
        { ".ampenv", EditorGuiText::ParamBrowser::kindAmpEnv },
        { ".ssghwenv", EditorGuiText::ParamBrowser::kindSsgHwEnv },
        { ".ssghwpenv", EditorGuiText::ParamBrowser::kindSsgHwPEnv },
        { ".ssgswenv256", EditorGuiText::ParamBrowser::kindSsgSwEnv256 },
        { ".ssgswpenv256", EditorGuiText::ParamBrowser::kindSsgSwPEnv256 },
        { ".dutyenv", EditorGuiText::ParamBrowser::kindDutyEnv },
        { ".peakenv", EditorGuiText::ParamBrowser::kindPeakEnv },
        { ".algenv", EditorGuiText::ParamBrowser::kindAlgEnv },
        { ".paramenv", EditorGuiText::ParamBrowser::kindParamEnv },
        { ".tapamp", EditorGuiText::ParamBrowser::kindTapAmp },
        { ".tappitch", EditorGuiText::ParamBrowser::kindTapPitch },
        { ".tapparam", EditorGuiText::ParamBrowser::kindTapParam },

        // 4.2.x までの TL ENV のファイル。PARAM ENV (TARGET が TL) として読み込める
        { ".tlenv", EditorGuiText::ParamBrowser::kindParamEnv },

        // 3.6.3 までの 6 段と [11] のファイル。[256] として読み込める
        { ".ssgswenv", EditorGuiText::ParamBrowser::kindSsgSwEnv256 },
        { ".ssgswenv11", EditorGuiText::ParamBrowser::kindSsgSwEnv256 },
        { ".ssgswpenv11", EditorGuiText::ParamBrowser::kindSsgSwPEnv256 },
        { ".pitchenv", EditorGuiText::ParamBrowser::kindPitchEnv },
        { ".detune", EditorGuiText::ParamBrowser::kindDetune },
        { ".unison", EditorGuiText::ParamBrowser::kindUnison },
        { ".midiparam", EditorGuiText::ParamBrowser::kindMidi },
        { ".quality", EditorGuiText::ParamBrowser::kindQuality },
        { ".pcmquality", EditorGuiText::ParamBrowser::kindPcmQuality },
        { ".pcmplay", EditorGuiText::ParamBrowser::kindPcmPlay },
        { ".tonenoise", EditorGuiText::ParamBrowser::kindToneNoise },
        { ".ssgoptional", EditorGuiText::ParamBrowser::kindSsgOptional },
        { ".ssgduty", EditorGuiText::ParamBrowser::kindSsgDuty },
        { ".ssgtri", EditorGuiText::ParamBrowser::kindSsgTri },
        { ".ssgnoise", EditorGuiText::ParamBrowser::kindSsgNoise },
        { ".wtmod", EditorGuiText::ParamBrowser::kindWtMod },
        { ".wtampmod", EditorGuiText::ParamBrowser::kindWtAmpMod },
        };

        return table;
    }
}

juce::String GuiParamBrowser::categoryOf(const juce::File& file)
{
    juce::String name = file.getFileName().toLowerCase();

    // JSON / YAML はどちらも同じ中身なので、後ろを落としてから見る
    if (name.endsWith(".json")) name = name.dropLastCharacters(5);
    else if (name.endsWith(".yaml")) name = name.dropLastCharacters(5);

    // CURVE は「curve_<置き場>_<対象>」と後ろが変わるので、表では
    // 拾えない。名前の中に印があるかどうかで見る。
    if (name.contains("curve_")) return EditorGuiText::ParamBrowser::kindCurve;

    const KindRow* best = nullptr;

    for (const auto& row : kindTableRows())
    {
        if (!name.endsWith(row.suffix.toLowerCase())) continue;
        if (best != nullptr && row.suffix.length() <= best->suffix.length()) continue;

        best = &row;
    }

    return best != nullptr ? best->label : juce::String();
}

juce::String GuiParamBrowser::formatOf(const juce::File& file)
{
    const juce::String name = file.getFileName().toLowerCase();

    if (name.endsWith(".json")) return EditorGuiText::ParamBrowser::formatJson;
    if (name.endsWith(".yaml")) return EditorGuiText::ParamBrowser::formatYaml;

    return EditorGuiText::ParamBrowser::formatPlain;
}

// ============================================================================
GuiParamBrowser::GuiParamBrowser(const GuiContext& context) : ctx(context)
{
    setInterceptsMouseClicks(true, true);
    setVisible(false);

    setupCustomControls();
}

// ----------------------------------------------------------------------------
// 作り方・見せ方の行 (4.4.1)
// ----------------------------------------------------------------------------
namespace
{
    juce::String noteName(int note)
    {
        return juce::MidiMessage::getMidiNoteName(note, true, true, 3);
    }

    // 音符の名前と番号は生成過程プレビューと共通
    juce::String divisionName(int division) { return GuiStageWave::divisionName(division); }
    int divisionIndex(int division) { return GuiStageWave::divisionIndex(division); }

    // 240 は 4.5.0 で足した
    constexpr std::array<int, 5> browserFpsChoices{ 15, 30, 60, 120, 240 };

    void styleLabel(juce::Label& label, const juce::String& text)
    {
        label.setText(text, juce::dontSendNotification);
        label.setFont(juce::FontOptions(12.0f));
        label.setJustificationType(juce::Justification::centredLeft);
        label.setMinimumHorizontalScale(1.0f);
    }
}

void GuiParamBrowser::setupCustomControls()
{
    auto& host = ctx.audioProcessor;

    // ---- テンポ (DAW 同期も可)
    styleLabel(tempoLabel, EditorGuiText::ParamBrowser::customTempo);
    addAndMakeVisible(tempoLabel);

    tempoSlider.setSliderStyle(juce::Slider::IncDecButtons);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 52, 18);
    tempoSlider.setRange(20.0, 300.0, 0.1);
    tempoSlider.setNumDecimalPlacesToDisplay(1);
    tempoSlider.onValueChange = [this] {
        ctx.audioProcessor.browserBpm = (float)tempoSlider.getValue();
        patternChanged();
    };
    addAndMakeVisible(tempoSlider);

    followDawToggle.setButtonText(EditorGuiText::ParamBrowser::customFollowDaw);
    followDawToggle.setTooltip(EditorGuiText::ParamBrowser::customFollowDawTooltip);
    followDawToggle.setEnabled(!juce::JUCEApplicationBase::isStandaloneApp());
    followDawToggle.onClick = [this] {
        ctx.audioProcessor.browserFollowDaw = followDawToggle.getToggleState();
        tempoSlider.setEnabled(!ctx.audioProcessor.browserFollowDaw || juce::JUCEApplicationBase::isStandaloneApp());
        patternChanged();
    };
    addAndMakeVisible(followDawToggle);

    // ---- 小節
    styleLabel(barsLabel, EditorGuiText::ParamBrowser::customBars);
    addAndMakeVisible(barsLabel);

    for (int i = 1; i <= 16; ++i) barsBox.addItem(juce::String(i), i);

    barsBox.onChange = [this] {
        ctx.audioProcessor.browserBars = juce::jlimit(1, 16, barsBox.getSelectedId());
        patternChanged();
    };
    addAndMakeVisible(barsBox);

    // ---- キーオン周期と音符長 (3 連符・付点は既定で切)
    setupNoteControls(intervalControls, EditorGuiText::ParamBrowser::customInterval,
        host.browserIntervalDiv, host.browserIntervalTriplet, host.browserIntervalDotted);
    setupNoteControls(lengthControls, EditorGuiText::ParamBrowser::customLength,
        host.browserLengthDiv, host.browserLengthTriplet, host.browserLengthDotted);

    // ---- キー (既定は C3)
    styleLabel(keyLabel, EditorGuiText::ParamBrowser::customKey);
    addAndMakeVisible(keyLabel);

    keySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    keySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 18);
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
        ctx.audioProcessor.browserMidiNote = (int)keySlider.getValue();
        patternChanged();
    };
    addAndMakeVisible(keySlider);

    // ---- 生成周期 (枠に何周期ぶんを出すか)
    styleLabel(cyclesLabel, EditorGuiText::ParamBrowser::customCycles);
    addAndMakeVisible(cyclesLabel);

    for (int i = 0; i < (int)GuiStageWave::cycleChoices.size(); ++i)
        cyclesBox.addItem(juce::String(GuiStageWave::cycleChoices[(size_t)i]), i + 1);

    cyclesBox.onChange = [this] {
        if (cyclesBox.getSelectedId() > 0) ctx.audioProcessor.browserCycles = cyclesBox.getSelectedId() - 1;

        repaint(listArea());
    };
    addAndMakeVisible(cyclesBox);

    // ---- 表示倍率 (全部の行へ当てる。行ごとの欄でも変えられる)
    styleLabel(zoomLabel, EditorGuiText::ParamBrowser::customZoom);
    addAndMakeVisible(zoomLabel);

    // 項目の番号は選択肢の番号 + 1
    for (int i = 0; i < (int)GuiZoom::choices.size(); ++i) zoomBox.addItem(GuiZoom::label(GuiZoom::choices[(size_t)i]), i + 1);

    zoomBox.onChange = [this] {
        if (zoomBox.getSelectedId() > 0) ctx.audioProcessor.browserZoom = GuiZoom::choices[(size_t)(zoomBox.getSelectedId() - 1)];

        applyPlayerSettingsToAll(false);
    };
    addAndMakeVisible(zoomBox);

    // ---- FPS
    styleLabel(fpsLabel, EditorGuiText::ParamBrowser::customFps);
    addAndMakeVisible(fpsLabel);

    for (int f : browserFpsChoices) fpsBox.addItem(juce::String(f), f);

    fpsBox.onChange = [this] {
        if (fpsBox.getSelectedId() > 0) ctx.audioProcessor.browserFps = fpsBox.getSelectedId();

        applyPlayerSettingsToAll(true);
    };
    addAndMakeVisible(fpsBox);

    // ---- 描画 (4.5.0)
    styleLabel(drawStyleLabel, EditorGuiText::Wave3D::styleLabel);
    addAndMakeVisible(drawStyleLabel);

    addWave3DStyleItems(drawStyleBox);
    drawStyleBox.setTooltip(EditorGuiText::Wave3D::styleTooltip);
    drawStyleBox.onChange = [this] {
        if (drawStyleBox.getSelectedId() > 0) ctx.audioProcessor.browserDrawStyle = drawStyleBox.getSelectedId() - 1;

        repaint(listArea());
    };
    addAndMakeVisible(drawStyleBox);

    for (auto* label : { &tempoLabel, &barsLabel, &intervalControls.label, &lengthControls.label, &keyLabel, &cyclesLabel, &zoomLabel, &fpsLabel })
        label->setTooltip(EditorGuiText::ParamBrowser::customTooltip);

    drawStyleLabel.setTooltip(EditorGuiText::Wave3D::styleTooltip);

    // ---- 行の高さ (4.5.0)。選択肢を選ぶと数値へ移し、数値が選択肢と同じならそれを選んで見せる
    styleLabel(rowHeightLabel, EditorGuiText::ParamBrowser::rowHeight);
    rowHeightLabel.setTooltip(EditorGuiText::ParamBrowser::rowHeightTooltip);
    addAndMakeVisible(rowHeightLabel);

    for (int i = 0; i < (int)rowHeightChoices.size(); ++i) rowHeightBox.addItem(EditorGuiText::ParamBrowser::rowHeightNames[(size_t)i], i + 1);

    rowHeightBox.setTooltip(EditorGuiText::ParamBrowser::rowHeightTooltip);
    rowHeightBox.onChange = [this] {
        const int id = rowHeightBox.getSelectedId();

        if (id > 0) setRowHeight(rowHeightChoices[(size_t)(id - 1)]);
    };
    addAndMakeVisible(rowHeightBox);

    rowHeightSlider.setSliderStyle(juce::Slider::IncDecButtons);
    rowHeightSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 44, 18);
    rowHeightSlider.setRange(rowHeightMin, rowHeightMax, 1.0);
    rowHeightSlider.setTooltip(EditorGuiText::ParamBrowser::rowHeightTooltip);
    rowHeightSlider.onValueChange = [this] { setRowHeight((int)rowHeightSlider.getValue()); };
    addAndMakeVisible(rowHeightSlider);
}

// SETTINGS の既定 (GuiHost::browserRowHeight) は「中」
static_assert(GuiParamBrowser::rowHeightMedium == 85);

void GuiParamBrowser::setRowHeight(int height)
{
    height = juce::jlimit(rowHeightMin, rowHeightMax, height);

    ctx.audioProcessor.browserRowHeight = height;

    rowHeightSlider.setValue(height, juce::dontSendNotification);

    // 選択肢と同じ高さならそれを、違えば空欄を見せる
    const auto it = std::find(rowHeightChoices.begin(), rowHeightChoices.end(), height);

    rowHeightBox.setSelectedId(it != rowHeightChoices.end() ? (int)(it - rowHeightChoices.begin()) + 1 : 0, juce::dontSendNotification);

    if (height == m_rowHeight) return;

    m_rowHeight = height;

    // 1 画面に出る行の数が変わるので、送りすぎを詰める
    m_scroll = juce::jlimit(0, juce::jmax(0, (int)m_view.size() - visibleRows()), m_scroll);

    repaint();
}

void GuiParamBrowser::setupNoteControls(NoteControls& c, const juce::String& title, int& division, bool& triplet, bool& dotted)
{
    styleLabel(c.label, title);
    addAndMakeVisible(c.label);

    for (int i = 0; i < (int)StageWaveRender::divisions.size(); ++i) {
        c.division.addItem(divisionName(StageWaveRender::divisions[(size_t)i]), i + 1);
    }

    c.division.onChange = [this, &c, &division] {
        const int index = c.division.getSelectedItemIndex();

        if (index >= 0) division = StageWaveRender::divisions[(size_t)index];

        patternChanged();
    };
    addAndMakeVisible(c.division);

    c.triplet.setButtonText(EditorGuiText::StageWave::triplet);
    c.triplet.onClick = [this, &c, &triplet] {
        triplet = c.triplet.getToggleState();
        patternChanged();
    };
    addAndMakeVisible(c.triplet);

    c.dotted.setButtonText(EditorGuiText::StageWave::dotted);
    c.dotted.onClick = [this, &c, &dotted] {
        dotted = c.dotted.getToggleState();
        patternChanged();
    };
    addAndMakeVisible(c.dotted);
}

// 設定ファイルの値を画面へ映す (開くたび)
void GuiParamBrowser::syncCustomFromHost()
{
    auto& host = ctx.audioProcessor;

    host.browserBars = juce::jlimit(1, 16, host.browserBars);
    host.browserMidiNote = juce::jlimit(0, 127, host.browserMidiNote);
    host.browserCycles = juce::jlimit(0, (int)GuiStageWave::cycleChoices.size() - 1, host.browserCycles);
    host.browserZoom = GuiZoom::snap(host.browserZoom);
    host.browserIntervalDiv = StageWaveRender::divisions[(size_t)divisionIndex(host.browserIntervalDiv)];
    host.browserLengthDiv = StageWaveRender::divisions[(size_t)divisionIndex(host.browserLengthDiv)];

    if (std::find(browserFpsChoices.begin(), browserFpsChoices.end(), host.browserFps) == browserFpsChoices.end()) host.browserFps = 30;

    const bool standalone = juce::JUCEApplicationBase::isStandaloneApp();

    tempoSlider.setValue(juce::jlimit(20.0, 300.0, (double)host.browserBpm), juce::dontSendNotification);
    followDawToggle.setToggleState(host.browserFollowDaw && !standalone, juce::dontSendNotification);
    tempoSlider.setEnabled(!(host.browserFollowDaw && !standalone));
    barsBox.setSelectedId(host.browserBars, juce::dontSendNotification);

    intervalControls.division.setSelectedItemIndex(divisionIndex(host.browserIntervalDiv), juce::dontSendNotification);
    intervalControls.triplet.setToggleState(host.browserIntervalTriplet, juce::dontSendNotification);
    intervalControls.dotted.setToggleState(host.browserIntervalDotted, juce::dontSendNotification);

    lengthControls.division.setSelectedItemIndex(divisionIndex(host.browserLengthDiv), juce::dontSendNotification);
    lengthControls.triplet.setToggleState(host.browserLengthTriplet, juce::dontSendNotification);
    lengthControls.dotted.setToggleState(host.browserLengthDotted, juce::dontSendNotification);

    keySlider.setValue(host.browserMidiNote, juce::dontSendNotification);
    cyclesBox.setSelectedId(host.browserCycles + 1, juce::dontSendNotification);
    zoomBox.setSelectedId(GuiZoom::nearestIndex(host.browserZoom) + 1, juce::dontSendNotification);
    fpsBox.setSelectedId(host.browserFps, juce::dontSendNotification);

    host.browserDrawStyle = (int)wave3DStyleFromIndex(host.browserDrawStyle);
    drawStyleBox.setSelectedId(host.browserDrawStyle + 1, juce::dontSendNotification);

    setRowHeight(host.browserRowHeight);
}

// 色を部品へ写す。COLORS で変えたあとも、次に開いたときに映る
void GuiParamBrowser::applyCustomColours()
{
    for (auto* label : { &tempoLabel, &barsLabel, &intervalControls.label, &lengthControls.label, &keyLabel, &cyclesLabel, &zoomLabel, &fpsLabel, &drawStyleLabel, &rowHeightLabel })
        GuiColor::bind(*label, juce::Label::textColourId, GuiColor::ParamBrowser::LabelText);

    for (auto* t : { &followDawToggle, &intervalControls.triplet, &intervalControls.dotted, &lengthControls.triplet, &lengthControls.dotted })
    {
        GuiColor::bind(*t, juce::ToggleButton::textColourId, GuiColor::ParamBrowser::Text);
    }
}

juce::String GuiParamBrowser::currentPatternKey() const
{
    return StageWaveRender::patternKey(StageWaveRender::browserPattern(ctx.audioProcessor));
}

juce::File GuiParamBrowser::cacheFileOf(const Item& item) const
{
    return GenWaveRender::cacheFileFor(GenWaveRender::cacheDirectory(ctx.audioProcessor), item.file, currentPatternKey());
}

void GuiParamBrowser::patternChanged()
{
    // 作りかけのものは、作り始めたときの作り方で貯まる。終わってから読み直す
    if (m_busy) return;

    m_previewOrder.clear();

    for (auto& item : m_items)
    {
        if (item.isFolder || item.kind != Kind::param) continue;

        item.wave = {};
        item.hasWave = false;
        item.rows3d.clear();
        item.previewLoaded = false;
    }

    repaint();
}

void GuiParamBrowser::applyPlayerSettings(Item& item, double nowMs, bool fpsChanged)
{
    const auto& host = ctx.audioProcessor;

    item.player.setZoom(host.browserZoom);

    if (!fpsChanged) return;

    const bool paused = item.player.isPaused();

    item.player.setFramesPerSecond(host.browserFps);

    // コマの番号が変わるので、頭から数え直す
    item.player.restart(nowMs);

    if (paused || m_allPaused) item.player.pause(timelineOf(item), nowMs);
}

void GuiParamBrowser::applyPlayerSettingsToAll(bool fpsChanged)
{
    const double nowMs = juce::Time::getMillisecondCounterHiRes();

    for (auto& item : m_items)
        if (!item.isFolder) applyPlayerSettings(item, nowMs, fpsChanged);

    repaint(listArea());
}

bool GuiParamBrowser::needsAutoGenerate() const
{
    if (!ctx.audioProcessor.browserAutoGenerate) return false;

    const auto dir = GenWaveRender::cacheDirectory(ctx.audioProcessor);
    const auto key = currentPatternKey();

    for (const auto& item : m_items)
    {
        if (item.isFolder || item.kind != Kind::param) continue;

        if (!GenWaveRender::cacheFileFor(dir, item.file, key).existsAsFile()) return true;
    }

    return false;
}

void GuiParamBrowser::autoGenerateIfNeeded()
{
    if (m_busy || m_searching || !needsAutoGenerate()) return;

    // 一覧を出してから作り始める
    juce::Component::SafePointer<GuiParamBrowser> safe(this);

    juce::MessageManager::callAsync([safe] {
        if (safe == nullptr || !safe->isVisible() || safe->m_busy || !safe->needsAutoGenerate()) return;

        // 一部だけ出来ていても、このフォルダの全部を作り直す
        std::vector<int> targets;

        for (int i = 0; i < (int)safe->m_items.size(); ++i)
        {
            const auto& item = safe->m_items[(size_t)i];

            if (!item.isFolder && item.kind == Kind::param) targets.push_back(i);
        }

        safe->startGenerate(targets);
    });
}

GuiParamBrowser::~GuiParamBrowser()
{
    stopTimer();

    cancelSearch();

    m_searchPool.removeAllJobs(true, 4000);
    m_pool.removeAllJobs(true, 4000);

    // 作っている途中で壊れたときも、生成過程プレビューを止めたままにしない
    holdStagePreview(false);
}

void GuiParamBrowser::holdStagePreview(bool hold)
{
    if (hold == m_holdsStagePreview) return;

    m_holdsStagePreview = hold;

    auto& count = ctx.audioProcessor.stagePreviewHold;

    count = hold ? count + 1 : juce::jmax(0, count - 1);
}

bool GuiParamBrowser::isAllowed(const Item& item) const
{
    if (item.isFolder) return true;

    if (m_nameMustContain.isNotEmpty()
        && !item.file.getFileName().containsIgnoreCase(m_nameMustContain)) return false;

    return m_allowed.isEmpty() || m_allowed.contains(item.category);
}

void GuiParamBrowser::open(juce::Component& parent, const Request& request)
{
    m_root = request.root;
    m_limit = request.limit;
    m_home = request.home.isDirectory() ? request.home : request.root;

    // 前に開いていた先が縛りの外だったときは、縛りの根から出し直す。
    // そのままだと、上へも下へも行けないところで開いてしまう。
    if (!canGoTo(m_root)) m_root = m_limit;

    m_allowed = request.allowed;
    m_mode = request.mode;
    m_extension = request.extension;
    m_nameMustContain = request.nameMustContain;
    m_onChoose = request.onChoose;
    m_cancelled = false;
    m_selected = -1;
    m_scroll = 0;

    // 前に打っていたキーワードはそのまま残す。開くたびに白紙へ戻ると、
    // 探し直すのに毎回打ち直すことになる。残っていることは欄を見れば
    // 分かるので、見当違いの結果が出ても迷わない。
    keyword.setTextToShowWhenEmpty(EditorGuiText::ParamBrowser::keywordHint,
        GuiColor::ParamBrowser::HintText);

    // キーワードを打つと、下のフォルダまで潜って探す形へ切り替わる。
    // 集め直しが要るので、絞り込みだけを掛け直す口とは別にしてある。
    keyword.onTextChange = [this] { m_scroll = 0; refresh(false); };

    // ESC はここで止めず、エディタまで通す。打ちかけの文字を消すより、
    // ブラウザごと閉じられたほうが早い。Return は onReturnKey が先に
    // 呼ばれるので、通しても書き出しの確定は効く。
    keyword.setEscapeAndReturnKeysConsumed(false);
    GuiColor::bind(keyword, juce::TextEditor::backgroundColourId, GuiColor::ParamBrowser::FieldBg);
    GuiColor::bind(keyword, juce::TextEditor::textColourId, GuiColor::ParamBrowser::Text);
    GuiColor::bind(keyword, juce::TextEditor::outlineColourId, GuiColor::ParamBrowser::Border);
    addAndMakeVisible(keyword);

    // 種類の絞り込みは、今回扱える区分のものだけを引き継ぐ。別のタブで開いたときの
    // 区分が残っていると、ADPCM で開いたのに RHYTHM のファイルだけが並ぶ。
    // 一覧が集まる前 (キーワードの検索中) でも正しく見えるよう、ここで入れ直しておく
    if (!m_allowed.isEmpty() && !m_allowed.contains(categoryFilter.getText()))
        categoryFilter.clear(juce::dontSendNotification);

    refillCategoryFilter();

    categoryFilter.onChange = [this] { m_scroll = 0; rebuildView(); repaint(); };
    addAndMakeVisible(categoryFilter);

    // 形式の絞り込みも、前に選んでいたものを引き継ぐ。選択肢は毎回
    // 作り直すので、番号を控えてから入れ直す。
    const int keptFormat = juce::jlimit(1, 4, formatFilter.getSelectedId());

    formatFilter.clear(juce::dontSendNotification);
    formatFilter.addItem(EditorGuiText::ParamBrowser::filterAll, 1);
    formatFilter.addItem(EditorGuiText::ParamBrowser::formatJson, 2);
    formatFilter.addItem(EditorGuiText::ParamBrowser::formatYaml, 3);
    formatFilter.addItem(EditorGuiText::ParamBrowser::formatPlain, 4);
    formatFilter.setSelectedId(keptFormat, juce::dontSendNotification);
    formatFilter.onChange = [this] { m_scroll = 0; rebuildView(); repaint(); };
    addAndMakeVisible(formatFilter);

    // 遠くのフォルダへ一息で移りたいときのための逃げ道。
    // 隣り合ったフォルダは一覧から辿れる。
    folderBtn.setButtonText(EditorGuiText::ParamBrowser::folder);
    folderBtn.onClick = [this] { chooseRoot(); };
    addAndMakeVisible(folderBtn);

    newFolderBtn.setButtonText(EditorGuiText::ParamBrowser::newFolder);
    newFolderBtn.onClick = [this] { createFolder(); };
    addAndMakeVisible(newFolderBtn);

    deleteFolderBtn.setButtonText(EditorGuiText::ParamBrowser::deleteFolder);
    GuiColor::bind(deleteFolderBtn, juce::TextButton::buttonColourId, GuiColor::GenWave::DeleteBg);
    GuiColor::bind(deleteFolderBtn, juce::TextButton::textColourOffId, GuiColor::GenWave::DeleteText);
    GuiColor::bind(deleteFolderBtn, juce::TextButton::textColourOnId, GuiColor::GenWave::DeleteText);
    deleteFolderBtn.onClick = [this] { deleteSelectedFolder(); };
    addAndMakeVisible(deleteFolderBtn);

    // 設定で決めてある置き場へ一息で戻る。潜っていったフォルダから
    // 「上へ」を何度も押さずに済むように。
    homeBtn.setButtonText(EditorGuiText::ParamBrowser::homeFolder);
    GuiColor::bind(homeBtn, juce::TextButton::buttonColourId, GuiColor::ParamBrowser::HomeBg);
    GuiColor::bind(homeBtn, juce::TextButton::textColourOffId, GuiColor::ParamBrowser::HomeText);
    GuiColor::bind(homeBtn, juce::TextButton::textColourOnId, GuiColor::ParamBrowser::HomeText);
    homeBtn.onClick = [this] { goHome(); };
    addAndMakeVisible(homeBtn);

    GuiColor::bind(playAllBtn, juce::TextButton::buttonColourId, GuiColor::GenWave::GenerateBg);
    GuiColor::bind(playAllBtn, juce::TextButton::textColourOffId, GuiColor::GenWave::GenerateText);
    GuiColor::bind(playAllBtn, juce::TextButton::textColourOnId, GuiColor::GenWave::GenerateText);
    playAllBtn.onClick = [this] { toggleAllPlayback(); };
    updatePlayAllText();
    addAndMakeVisible(playAllBtn);

    // 全部のプレビューを頭へ戻す。止めているものは止めたまま頭のコマを出す
    rewindAllBtn.setButtonText(EditorGuiText::ParamBrowser::rewindAllIcon);
    rewindAllBtn.setTooltip(EditorGuiText::ParamBrowser::rewindAll);
    GuiColor::bind(rewindAllBtn, juce::TextButton::buttonColourId, GuiColor::GenWave::GenerateBg);
    GuiColor::bind(rewindAllBtn, juce::TextButton::textColourOffId, GuiColor::GenWave::GenerateText);
    GuiColor::bind(rewindAllBtn, juce::TextButton::textColourOnId, GuiColor::GenWave::GenerateText);
    rewindAllBtn.onClick = [this] { rewindAllPlayback(); };
    addAndMakeVisible(rewindAllBtn);

    bulkGenerateBtn.setButtonText(EditorGuiText::ParamBrowser::bulkGenerate);
    GuiColor::bind(bulkGenerateBtn, juce::TextButton::buttonColourId, GuiColor::GenWave::GenerateBg);
    GuiColor::bind(bulkGenerateBtn, juce::TextButton::textColourOffId, GuiColor::GenWave::GenerateText);
    GuiColor::bind(bulkGenerateBtn, juce::TextButton::textColourOnId, GuiColor::GenWave::GenerateText);
    bulkGenerateBtn.onClick = [this] { startBulkGenerate(); };
    addAndMakeVisible(bulkGenerateBtn);

    bulkDeleteBtn.setButtonText(EditorGuiText::ParamBrowser::bulkDelete);
    GuiColor::bind(bulkDeleteBtn, juce::TextButton::buttonColourId, GuiColor::GenWave::DeleteBg);
    GuiColor::bind(bulkDeleteBtn, juce::TextButton::textColourOffId, GuiColor::GenWave::DeleteText);
    GuiColor::bind(bulkDeleteBtn, juce::TextButton::textColourOnId, GuiColor::GenWave::DeleteText);
    bulkDeleteBtn.onClick = [this] { deleteAllPreviews(); };
    addAndMakeVisible(bulkDeleteBtn);

    // 書き出す先を決めるときだけ、名前の欄と保存ボタンを出す
    // 欄には名前の部分だけを出し、拡張子は欄の右に固定の字で添える。拡張子まで
    // 欄に入れていると、途中へ字を足したときに末尾が拡張子の形でなくなり、
    // 書くときに拡張子がもう一度付いて「名前.param.x.足した字json.param.x.json」
    // のような長い名前になる
    nameEditor.setText(withoutSaveExtension(request.defaultName), juce::dontSendNotification);
    GuiColor::bind(nameEditor, juce::TextEditor::backgroundColourId, GuiColor::ParamBrowser::FieldBg);
    GuiColor::bind(nameEditor, juce::TextEditor::textColourId, GuiColor::ParamBrowser::Text);
    GuiColor::bind(nameEditor, juce::TextEditor::outlineColourId, GuiColor::ParamBrowser::Border);
    nameEditor.onReturnKey = [this] { commitSave(); };
    nameEditor.setEscapeAndReturnKeysConsumed(false);
    nameEditor.setVisible(m_mode == Mode::save);
    addChildComponent(nameEditor);

    saveBtn.setButtonText(EditorGuiText::ParamBrowser::save);
    GuiColor::bind(saveBtn, juce::TextButton::buttonColourId, GuiColor::GenWave::GenerateBg);
    GuiColor::bind(saveBtn, juce::TextButton::textColourOffId, GuiColor::GenWave::GenerateText);
    GuiColor::bind(saveBtn, juce::TextButton::textColourOnId, GuiColor::GenWave::GenerateText);
    saveBtn.onClick = [this] { commitSave(); };
    saveBtn.setVisible(m_mode == Mode::save);
    addChildComponent(saveBtn);

    syncCustomFromHost();
    applyCustomColours();

    parent.addAndMakeVisible(*this);

    setBounds(parent.getLocalBounds());

    // 大きさが前と同じだと setBounds は resized を呼ばない。読み込みで
    // 開いたときは保存の行を並べていないので、ここで必ず並べ直す
    resized();

    toFront(true);
    setVisible(true);

    m_dragView = -1;

    startTimer(frameMs);

    refresh(true);
}

void GuiParamBrowser::close()
{
    stopTimer();
    cancelSearch();
    setVisible(false);

    m_folderChanged = false;
    m_refreshPending = false;

    // プレビューを作っている途中なら、そこでやめて元の音へ戻す。走っている 1 件は
    // 裏で最後まで進んで貯められるが、並びへは戻さない
    if (m_busy) finishBulk();

    m_items.clear();
    m_view.clear();
    m_onChoose = nullptr;
}

// ----------------------------------------------------------------------------
// 集める・絞る・並べる
// ----------------------------------------------------------------------------
void GuiParamBrowser::refresh(bool folderChanged)
{
    m_folderChanged = m_folderChanged || folderChanged;

    // プレビューを作っているあいだは m_items の番号で当て先を覚えているので、入れ替えない
    if (m_busy)
    {
        m_refreshPending = true;

        return;
    }

    cancelSearch();

    m_selected = -1;
    m_dragView = -1;

    // キーワードを打っているときだけ、下のフォルダまで潜って探す。
    // 打っていないときは、今いるフォルダの中身だけを出す。
    if (keyword.getText().trim().isNotEmpty() && m_root.isDirectory())
    {
        startSearch();

        return;
    }

    collect();
    finishRefresh();
}

// 集め終えた。並べて出す
void GuiParamBrowser::finishRefresh()
{
    const bool folderChanged = std::exchange(m_folderChanged, false);

    startPlayers();

    if (folderChanged) refillCategoryFilter();

    rebuildView();
    repaint();

    if (folderChanged) autoGenerateIfNeeded();
}

// 下のフォルダまで裏で探す。終わるまでは前の並びを出したままにし、押せないようにする
void GuiParamBrowser::startSearch()
{
    auto cancelled = std::make_shared<std::atomic<bool>>(false);

    m_searchCancel = cancelled;
    m_searching = true;
    m_searchStartMs = juce::Time::getMillisecondCounter();

    // ラベルで並べるときは全部のファイルを開くので、それも裏で済ませる
    const bool withLabels = m_sort != Sort::none && m_sortColumn == Column::label;

    juce::Component::SafePointer<GuiParamBrowser> safe(this);

    m_searchPool.addJob([safe, cancelled, withLabels, root = m_root, extensions = audioExtensions()] {
        auto found = std::make_shared<std::vector<Item>>();

        collectFiles(root, true, extensions, cancelled.get(), *found);

        if (withLabels)
        {
            for (auto& item : *found)
            {
                if (cancelled->load()) return;

                loadLabel(item);
            }
        }

        if (cancelled->load()) return;

        juce::MessageManager::callAsync([safe, cancelled, found] {
            // 待っているあいだに打ち直した・閉じたときは捨てる
            if (safe == nullptr || cancelled->load()) return;

            safe->cancelSearch();

            // 探しているあいだにプレビューを作り始めていたら、終わってから探し直す
            if (safe->m_busy)
            {
                safe->m_refreshPending = true;

                return;
            }

            safe->m_previewOrder.clear();
            safe->m_items = std::move(*found);
            safe->finishRefresh();
        });
    });
}

void GuiParamBrowser::cancelSearch()
{
    if (m_searchCancel != nullptr) m_searchCancel->store(true);

    m_searchCancel.reset();
    m_searching = false;
    m_searchLoading.hide();
}

// 覆うのは並びだけ。検索の欄は出したままにして、続けて打てるようにする
juce::Rectangle<int> GuiParamBrowser::searchLoadingArea() const
{
    return headerArea().getUnion(listArea());
}

void GuiParamBrowser::timerCallback()
{
    if (m_searching && !m_searchLoading.isVisible()
        && juce::Time::getMillisecondCounter() - m_searchStartMs >= (juce::uint32)searchLoadingDelayMs)
    {
        m_searchLoading.show(*this, EditorGuiText::ParamBrowser::searching);
        m_searchLoading.setBounds(searchLoadingArea());
    }

    repaint(listArea());
}

void GuiParamBrowser::collect()
{
    m_items.clear();
    m_previewOrder.clear();

    if (!m_root.isDirectory()) return;

    const auto parent = m_root.getParentDirectory();

    if (parent != m_root && parent.isDirectory() && canGoTo(parent))
    {
        Item up;

        up.file = parent;
        up.name = EditorGuiText::ParamBrowser::parentFolder;
        up.isFolder = true;
        up.isParent = true;

        m_items.push_back(up);
    }

    for (const auto& dir : m_root.findChildFiles(juce::File::findDirectories, false))
    {
        Item item;

        item.file = dir;
        item.name = dir.getFileName();
        item.isFolder = true;

        m_items.push_back(item);
    }

    collectFiles(m_root, false, audioExtensions(), nullptr, m_items);
}

void GuiParamBrowser::collectFiles(const juce::File& root, bool deep, const juce::StringArray& audioExtensions,
    const std::atomic<bool>* cancelled, std::vector<Item>& items)
{
    // 途中で止められるよう、まとめて集めずに 1 件ずつ辿る
    for (const auto& entry : juce::RangedDirectoryIterator(root, deep, "*", juce::File::findFiles))
    {
        if (cancelled != nullptr && cancelled->load()) return;

        const auto file = entry.getFile();

        juce::String category = categoryOf(file);
        Kind kind = Kind::param;

        if (category == EditorGuiText::ParamBrowser::waveWt
            || category == EditorGuiText::ParamBrowser::waveWt2)
        {
            kind = Kind::wave;
        }
        else if (category.isEmpty())
        {
            // 音声ファイルかどうかは、読める形式かで決める
            if (!audioExtensions.contains(file.getFileExtension(), true)) continue;

            category = EditorGuiText::ParamBrowser::audioFile;
            kind = Kind::audio;
        }

        Item item;

        item.file = file;
        item.category = category;
        item.format = formatOf(file);
        item.kind = kind;

        // 表示名は「.param.〜」より前。形式と区分は別の列に出るので、
        // ここへ重ねて出しても読みにくくなるだけ。
        const int at = file.getFileName().toLowerCase().lastIndexOf(paramMark);

        item.name = (at > 0) ? file.getFileName().substring(0, at) : file.getFileNameWithoutExtension();

        items.push_back(std::move(item));
    }
}

// 対応している形式は音源側の持ち物なので、そちらへ訊く。
// 「*.wav;*.aiff」の形で返ってくるので、拡張子だけにする
juce::StringArray GuiParamBrowser::audioExtensions() const
{
    auto extensions = juce::StringArray::fromTokens(
        ctx.audioProcessor.formatManager.getWildcardForAllFormats(), ";", {});

    for (auto& extension : extensions) extension = extension.trimCharactersAtStart("*");

    extensions.removeEmptyStrings();

    return extensions;
}

void GuiParamBrowser::startPlayers()
{
    // 行のプレビューはどれも同じ時刻から動かす。揃っていたほうが見比べやすい。
    const double nowMs = juce::Time::getMillisecondCounterHiRes();

    for (auto& item : m_items)
    {
        if (item.isFolder) continue;

        item.player.setZoom(ctx.audioProcessor.browserZoom);
        item.player.setFramesPerSecond(ctx.audioProcessor.browserFps);
        item.player.restart(nowMs);

        if (m_allPaused) item.player.pause(nullptr, nowMs);
    }
}

void GuiParamBrowser::refillCategoryFilter()
{
    const juce::String kept = categoryFilter.getSelectedId() > 1 ? categoryFilter.getText() : juce::String();

    categoryFilter.clear(juce::dontSendNotification);
    categoryFilter.addItem(EditorGuiText::ParamBrowser::filterAll, 1);

    juce::StringArray kinds;

    for (const auto& item : m_items)
    {
        if (!item.isFolder) kinds.addIfNotAlreadyThere(item.category);
    }

    // 扱える区分は、そのフォルダに 1 件も無くても選択肢へ出す。
    // 出しておかないと絞り込みが「すべて」へ落ちて、選べない行が
    // ずらりと並ぶだけになる。空なら空と分かるほうがよい。
    for (const auto& allowedKind : m_allowed) kinds.addIfNotAlreadyThere(allowedKind);

    kinds.sort(true);

    for (int i = 0; i < kinds.size(); ++i) categoryFilter.addItem(kinds[i], i + 2);

    // 前に選んでいた区分があればそのまま。無ければ、扱える区分が
    // ひとつだけのときにそこへ絞る。
    juce::String want = kept;

    if (want.isEmpty() && m_allowed.size() == 1) want = m_allowed[0];

    int id = 1;

    if (want.isNotEmpty())
    {
        const int at = kinds.indexOf(want);

        if (at >= 0) id = at + 2;
    }

    categoryFilter.setSelectedId(id, juce::dontSendNotification);
}

void GuiParamBrowser::rebuildView()
{
    m_view.clear();

    const juce::String word = keyword.getText().trim().toLowerCase();
    const juce::String cat = categoryFilter.getSelectedId() <= 1 ? juce::String()
        : categoryFilter.getText();
    const juce::String fmt = formatFilter.getSelectedId() <= 1 ? juce::String()
        : formatFilter.getText();

    std::vector<int> folders;
    std::vector<int> files;

    int parentRow = -1;

    for (int i = 0; i < (int)m_items.size(); ++i)
    {
        const auto& item = m_items[(size_t)i];

        if (item.isParent)
        {
            // 「上へ」は絞り込みに関わらず出す。ここが消えると戻れない。
            parentRow = i;

            continue;
        }

        if (word.isNotEmpty() && !item.name.toLowerCase().contains(word)) continue;

        if (item.isFolder)
        {
            // 区分と形式はファイルの持ち物なので、フォルダは落とさない
            folders.push_back(i);

            continue;
        }

        if (cat.isNotEmpty() && item.category != cat) continue;
        if (fmt.isNotEmpty() && item.format != fmt) continue;

        files.push_back(i);
    }

    if (m_sort != Sort::none)
    {
        // ラベルで並べるときは、出す前に全部を読む
        if (m_sortColumn == Column::label)
        {
            for (int i : files) loadLabel(m_items[(size_t)i]);
        }

        const bool up = (m_sort == Sort::ascending);
        const Column column = m_sortColumn;
        const auto* items = &m_items;

        auto byKey = [items, column, up](int a, int b) {
            const auto& x = (*items)[(size_t)a];
            const auto& y = (*items)[(size_t)b];

            auto key = [column](const Item& item) -> const juce::String& {
                switch (column)
                {
                case Column::category: return item.category;
                case Column::format: return item.format;
                case Column::label: return item.label;
                default: return item.name;
                }
            };

            const int order = key(x).compareNatural(key(y));

            return up ? (order < 0) : (order > 0);
        };

        // フォルダは名前でしか並べようがないので、区分や形式で
        // 並べ替えているときも名前順のまま置く。
        std::stable_sort(folders.begin(), folders.end(), [items, up](int a, int b) {
            const int order = (*items)[(size_t)a].name.compareNatural((*items)[(size_t)b].name);

            return up ? (order < 0) : (order > 0);
        });

        std::stable_sort(files.begin(), files.end(), byKey);
    }

    // 「上へ」→ フォルダ → ファイル の順に置く
    if (parentRow >= 0) m_view.push_back(parentRow);

    m_view.insert(m_view.end(), folders.begin(), folders.end());
    m_view.insert(m_view.end(), files.begin(), files.end());

    m_selected = -1;

    const int maxScroll = juce::jmax(0, (int)m_view.size() - visibleRows());

    m_scroll = juce::jlimit(0, maxScroll, m_scroll);
}

void GuiParamBrowser::loadLabel(Item& item)
{
    if (item.labelLoaded) return;

    item.labelLoaded = true;

    if (!item.isFolder && item.kind == Kind::param) item.label = ChannelLabel::readFrom(item.file);
}

// プレビューは行を出すときに用意する。作り方は種類ごとに違う。
void GuiParamBrowser::loadPreview(int itemIndex)
{
    auto& item = m_items[(size_t)itemIndex];

    if (item.previewLoaded || item.isFolder) return;

    item.previewLoaded = true;

    m_previewOrder.push_back(itemIndex);

    dropOldPreviews();

    switch (item.kind)
    {
    case Kind::wave: loadWavePoints(item); return;
    case Kind::audio: loadAudioShape(item); return;
    default: break;
    }

    item.wave = GenWaveRender::read(cacheFileOf(item));
    item.hasWave = !item.wave.isEmpty();
    item.rows3d.clear();
}

// 波形ファイルはそのまま線にする。
//
//   .wt  … 1 行目がサンプル数、その後ろに -1.0〜1.0 の値
//   .wt2 … 1 行目がサンプル数、2 行目が解像度、その後ろに 0〜解像度-1 の値
//
// 読み込み側 (GuiWt / GuiWt2) と同じ読み方をしている。
// 出した順に捨てていく。捨てた行はまた出したときに読み直す。
void GuiParamBrowser::dropOldPreviews()
{
    while ((int)m_previewOrder.size() > previewKeep)
    {
        const int index = m_previewOrder.front();

        m_previewOrder.pop_front();

        if (index < 0 || index >= (int)m_items.size()) continue;

        auto& old = m_items[(size_t)index];

        old.wave = {};
        old.hasWave = false;
        old.rows3d.clear();
        old.points.clear();
        old.points.shrink_to_fit();
        old.mins.clear();
        old.mins.shrink_to_fit();
        old.maxs.clear();
        old.maxs.shrink_to_fit();
        old.previewLoaded = false;
    }
}

void GuiParamBrowser::loadWavePoints(Item& item)
{
    juce::StringArray lines;

    item.file.readLines(lines);

    if (lines.size() < 2) return;

    const int count = lines[0].trim().getIntValue();

    if (count <= 0 || count > 256) return;

    const bool isWt2 = (item.category == EditorGuiText::ParamBrowser::waveWt2);
    const int first = isWt2 ? 2 : 1;
    const int resolution = isWt2 ? lines[1].trim().getIntValue() : 0;

    if (isWt2 && resolution <= 1) return;

    const float centre = isWt2 ? (float)(resolution >> 1) : 0.0f;

    item.points.reserve((size_t)count);

    for (int i = 0; i < count; ++i)
    {
        if (i + first >= lines.size()) break;

        const float value = isWt2
            ? (lines[i + first].getIntValue() - centre) / juce::jmax(1.0f, centre)
            : lines[i + first].getFloatValue();

        item.points.push_back(juce::jlimit(-1.0f, 1.0f, value));
    }
}

// 音声ファイルは 1 点ずつ拾っても形が分からないので、区間ごとの
// 最小値と最大値で出す。長いものでも一度に読み込まず、少しずつ舐める。
void GuiParamBrowser::loadAudioShape(Item& item)
{
    std::unique_ptr<juce::AudioFormatReader> reader(
        ctx.audioProcessor.formatManager.createReaderFor(item.file));

    if (reader == nullptr || reader->lengthInSamples <= 0) return;

    const int buckets = previewWidth;
    const juce::int64 total = reader->lengthInSamples;
    const juce::int64 perBucket = juce::jmax((juce::int64)1, total / buckets);

    item.mins.assign((size_t)buckets, 0.0f);
    item.maxs.assign((size_t)buckets, 0.0f);

    constexpr int blockSize = 8192;

    juce::AudioBuffer<float> block((int)juce::jmin((juce::uint32)2, reader->numChannels), blockSize);

    for (int b = 0; b < buckets; ++b)
    {
        const juce::int64 start = (juce::int64)b * perBucket;

        if (start >= total) break;

        const int num = (int)juce::jmin((juce::int64)blockSize, juce::jmin(perBucket, total - start));

        block.clear();

        if (!reader->read(&block, 0, num, start, true, block.getNumChannels() > 1)) break;

        float low = 0.0f;
        float high = 0.0f;

        for (int ch = 0; ch < block.getNumChannels(); ++ch)
        {
            const auto range = juce::FloatVectorOperations::findMinAndMax(block.getReadPointer(ch), num);

            low = juce::jmin(low, range.getStart());
            high = juce::jmax(high, range.getEnd());
        }

        item.mins[(size_t)b] = juce::jlimit(-1.0f, 1.0f, low);
        item.maxs[(size_t)b] = juce::jlimit(-1.0f, 1.0f, high);
    }
}

void GuiParamBrowser::toggleSort(Column column)
{
    if (m_sortColumn != column)
    {
        m_sortColumn = column;
        m_sort = Sort::ascending;
    }
    else
    {
        switch (m_sort)
        {
        case Sort::none: m_sort = Sort::ascending; break;
        case Sort::ascending: m_sort = Sort::descending; break;
        default: m_sort = Sort::none; break;
        }
    }

    rebuildView();
    repaint();
}

bool GuiParamBrowser::canGoTo(const juce::File& dir) const
{
    if (m_limit == juce::File{}) return true;

    return dir == m_limit || dir.isAChildOf(m_limit);
}

void GuiParamBrowser::goTo(const juce::File& dir)
{
    if (!dir.isDirectory()) return;
    if (!canGoTo(dir)) return;

    m_root = dir;
    m_scroll = 0;

    if (onRootChanged) onRootChanged(dir);

    refresh(true);
}

void GuiParamBrowser::goHome()
{
    if (m_busy) return;

    // 置き場が縛りの外にあるときは、縛りの根まで戻る
    goTo(canGoTo(m_home) ? m_home : m_limit);
}

// 一覧のプレビューをまとめて止める・動かす。
//
// 行ごとに止めたり動かしたりしていても、押したら全部そろえる。
// 見えていない行 (スクロールの外) もそろえるので、送っていっても揃ったまま。
void GuiParamBrowser::toggleAllPlayback()
{
    m_allPaused = !m_allPaused;

    const double nowMs = juce::Time::getMillisecondCounterHiRes();

    for (auto& item : m_items)
    {
        if (item.isFolder) continue;

        if (m_allPaused) item.player.pause(timelineOf(item), nowMs);
        else item.player.resume(timelineOf(item), nowMs);
    }

    updatePlayAllText();

    repaint(listArea());
}

// 一覧のプレビューを全部、頭へ戻す (4.4.1)。動いているものは頭から続けて動き、
// 止めているものは止めたまま頭のコマを出す。見えていない行もそろえる。
void GuiParamBrowser::rewindAllPlayback()
{
    const double nowMs = juce::Time::getMillisecondCounterHiRes();

    for (auto& item : m_items)
    {
        if (item.isFolder) continue;

        const auto* wave = timelineOf(item);

        if (wave == nullptr) continue;

        if (item.player.isPaused()) item.player.showFrame(*wave, 0, nowMs);
        else item.player.restart(nowMs);
    }

    repaint(listArea());
}

// ボタンには、押したら何が起きるかを記号で出す (■ = 止める、▶ = 動かす)。言葉は吹き出しに
void GuiParamBrowser::updatePlayAllText()
{
    playAllBtn.setButtonText(m_allPaused ? EditorGuiText::ParamBrowser::playAllIcon
                                         : EditorGuiText::ParamBrowser::pauseAllIcon);
    playAllBtn.setTooltip(m_allPaused ? EditorGuiText::ParamBrowser::playAll
                                      : EditorGuiText::ParamBrowser::pauseAll);
}

void GuiParamBrowser::chooseAt(int viewIndex)
{
    if (viewIndex < 0 || viewIndex >= (int)m_view.size()) return;

    const auto& item = m_items[(size_t)m_view[(size_t)viewIndex]];

    if (item.isFolder)
    {
        goTo(item.file);

        return;
    }

    // 呼んだ側が扱えない区分は選ばせない
    if (!isAllowed(item)) return;

    if (m_mode == Mode::save)
    {
        // 書き出す先を決めているときは、名前を写すだけにする。
        // 押した拍子に上書きされては困る。
        copyNameFrom(item);

        return;
    }

    auto chosen = item.file;
    auto callback = m_onChoose;

    close();

    if (callback) callback(chosen);
}

void GuiParamBrowser::copyNameFrom(const Item& item)
{
    // 既定の名前と同じく、名前の部分だけを出す (拡張子は欄の右に添えてある)
    nameEditor.setText(withoutSaveExtension(item.file.getFileName()), juce::dontSendNotification);
}

// ----------------------------------------------------------------------------
// フォルダ
// ----------------------------------------------------------------------------
void GuiParamBrowser::chooseRoot()
{
    if (m_busy) return;

    m_fileChooser = std::make_unique<juce::FileChooser>(
        EditorGuiText::ParamBrowser::folderTitle, m_root);

    juce::Component::SafePointer<GuiParamBrowser> safe(this);

    m_fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [safe](const juce::FileChooser& fc) {
            if (safe == nullptr) return;

            safe->goTo(fc.getResult());
        });
}

void GuiParamBrowser::createFolder()
{
    if (m_busy || !m_root.isDirectory()) return;

    auto* window = new juce::AlertWindow(
        EditorGuiText::ParamBrowser::newFolderTitle,
        m_root.getFullPathName(),
        juce::MessageBoxIconType::NoIcon);

    window->addTextEditor("name", {}, EditorGuiText::ParamBrowser::newFolderPrompt);
    window->addButton(EditorGuiText::ParamBrowser::create, 1,
        juce::KeyPress(juce::KeyPress::returnKey, 0, 0));
    window->addButton(EditorGuiText::ParamBrowser::cancel, 0,
        juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));

    GuiDialog::styleButtons(*window);

    juce::Component::SafePointer<GuiParamBrowser> safe(this);

    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe, window](int result) {
            if (safe == nullptr || result != 1) return;

            const juce::String name = window->getTextEditorContents("name").trim();

            if (name.isEmpty()) return;

            // 使えない文字はここで落とす。作れない名前をそのまま渡すと
            // 失敗の理由が分かりにくい。
            auto dir = safe->m_root.getChildFile(juce::File::createLegalFileName(name));

            dir.createDirectory();

            safe->refresh(false);
        }), true);
}

void GuiParamBrowser::deleteSelectedFolder()
{
    if (m_busy) return;
    if (m_selected < 0 || m_selected >= (int)m_view.size()) return;

    const auto& item = m_items[(size_t)m_view[(size_t)m_selected]];

    if (!item.isFolder || item.isParent) return;

    const auto dir = item.file;
    const int count = dir.getNumberOfChildFiles(juce::File::findFilesAndDirectories, "*");

    auto* window = new juce::AlertWindow(
        EditorGuiText::ParamBrowser::deleteFolderTitle,
        dir.getFullPathName() + "\n\n"
        + EditorGuiText::ParamBrowser::deleteFolderCount.get().replace("%d", juce::String(count)),
        juce::MessageBoxIconType::NoIcon);

    window->addButton(EditorGuiText::ParamBrowser::moveToTrash, 1);
    window->addButton(EditorGuiText::ParamBrowser::cancel, 0,
        juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));

    GuiDialog::styleButtons(*window);

    juce::Component::SafePointer<GuiParamBrowser> safe(this);

    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe, dir](int result) {
            if (safe == nullptr || result != 1) return;

            // 消し切らずにごみ箱へ入れる。間違えても取り戻せるように。
            dir.moveToTrash();

            safe->refresh(false);
        }), true);
}

juce::String GuiParamBrowser::withoutSaveExtension(const juce::String& name) const
{
    if (m_extension.isEmpty()) return name;

    if (name.endsWithIgnoreCase(m_extension)) return name.dropLastCharacters(m_extension.length());

    // 「.ccolor.json」なら「.ccolor」。形式の拡張子だけのとき (.json) は空になる。
    const juce::String mark = m_extension.upToLastOccurrenceOf(".", false, false);

    if (mark.isEmpty()) return name;

    for (const char* format : { ".json", ".yaml" })
    {
        const juce::String full = mark + format;

        if (name.endsWithIgnoreCase(full)) return name.dropLastCharacters(full.length());
    }

    if (name.endsWithIgnoreCase(mark)) return name.dropLastCharacters(mark.length());

    return name;
}

void GuiParamBrowser::commitSave()
{
    if (m_mode != Mode::save || !m_root.isDirectory()) return;

    const juce::String name = nameEditor.getText().trim();

    if (name.isEmpty()) return;

    juce::String fileName = withoutSaveExtension(juce::File::createLegalFileName(name));

    if (fileName.isEmpty()) return;

    fileName += m_extension;

    const auto target = m_root.getChildFile(fileName);

    auto finish = [this](const juce::File& file) {
        auto callback = m_onChoose;

        close();

        if (callback) callback(file);
    };

    if (!target.existsAsFile())
    {
        finish(target);

        return;
    }

    auto* window = new juce::AlertWindow(
        EditorGuiText::ParamBrowser::overwriteTitle,
        target.getFullPathName(),
        juce::MessageBoxIconType::NoIcon);

    window->addButton(EditorGuiText::ParamBrowser::overwrite, 1);
    window->addButton(EditorGuiText::ParamBrowser::cancel, 0,
        juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));

    GuiDialog::styleButtons(*window);

    juce::Component::SafePointer<GuiParamBrowser> safe(this);

    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safe, target](int result) {
            if (safe == nullptr || result != 1) return;

            auto callback = safe->m_onChoose;

            safe->close();

            if (callback) callback(target);
        }), true);
}

// ----------------------------------------------------------------------------
// プレビューを作る
// ----------------------------------------------------------------------------
// 1 件ずつ「当てる → 計算する → 貯める」を繰り返す。当てるところは
// メッセージスレッドで、計算だけ別のスレッドへ回す。こうしておくと
// 待っている間もローディングの棒が動く。
//
// 当てると今の音が変わってしまうので、始める前に状態を控えておき、
// 終わったら戻す。
//
// パラメータの値だけは、1 件ごとに音源を組んだらその場で戻す。APVTS は変わった値を
// あとからまとめて Undo の履歴へ移すので、当てたまま待つと、ファイルの値が
// ユーザーの操作として履歴に載ってしまう。
void GuiParamBrowser::startBulkGenerate()
{
    if (m_busy || m_searching || m_view.empty()) return;

    std::vector<int> targets;

    for (int index : m_view)
    {
        const auto& item = m_items[(size_t)index];

        if (item.isFolder || item.kind != Kind::param) continue;

        targets.push_back(index);
    }

    startGenerate(targets);
}

void GuiParamBrowser::startGenerate(const std::vector<int>& targets)
{
    if (m_busy || m_searching || targets.empty()) return;

    m_queue = targets;
    m_cancelled = false;
    m_queueAt = 0;
    m_busy = true;

    // ファイルを当てているあいだ、生成過程プレビューは作らない (当てたファイルの音になるため)
    holdStagePreview(true);

    bulkGenerateBtn.setEnabled(false);
    bulkDeleteBtn.setEnabled(false);

    saveState();

    ctx.editor.showLoading(EditorGuiText::ParamBrowser::working,
        [this] { m_cancelled = true; });

    generateNext();
}

void GuiParamBrowser::generateOne(int itemIndex)
{
    if (m_busy || m_searching) return;

    m_queue.assign(1, itemIndex);
    m_queueAt = 0;
    m_cancelled = false;
    m_busy = true;

    // ファイルを当てているあいだ、生成過程プレビューは作らない (当てたファイルの音になるため)
    holdStagePreview(true);

    bulkGenerateBtn.setEnabled(false);
    bulkDeleteBtn.setEnabled(false);

    saveState();

    ctx.editor.showLoading(EditorGuiText::ParamBrowser::working,
        [this] { m_cancelled = true; });

    generateNext();
}

void GuiParamBrowser::saveState()
{
    // 溜まっている変更は、ここで Undo の履歴へ移し切られる
    ctx.audioProcessor.getStateInformation(m_savedState);

    m_savedValues.clear();

    for (auto* p : ctx.apvts.processor.getParameters()) m_savedValues.push_back(p->getValue());
}

void GuiParamBrowser::restoreValues()
{
    const auto& params = ctx.apvts.processor.getParameters();

    if (m_savedValues.size() != (size_t)params.size()) return;

    // 値を戻すと画面の部品が別の値を直すことがあるので、変わらなくなるまで見る
    for (int pass = 0; pass < 3; ++pass)
    {
        bool changed = false;

        {
            GuiRefresh::Batch batch;

            for (int i = 0; i < params.size(); ++i)
            {
                const float value = m_savedValues[(size_t)i];

                if (params[i]->getValue() == value) continue;

                params[i]->setValueNotifyingHost(value);
                changed = true;
            }
        }

        if (!changed) break;
    }

    // 使う組 (PATTERN) も戻ったので、音の側を合わせる。合わせないと、当てたファイルの
    // 組の値があとから APVTS へ書かれることがある
    ctx.audioProcessor.patterns.settle();
}

void GuiParamBrowser::generateNext()
{
    // 中止は次の 1 件へ進む前に見る。走っている計算は最後まで進むが、
    // せいぜい 1 件ぶんなのですぐ止まる。
    if (m_cancelled || m_queueAt >= m_queue.size())
    {
        finishBulk();

        return;
    }

    const int index = m_queue[m_queueAt];
    auto& item = m_items[(size_t)index];

    ctx.editor.updateLoading(EditorGuiText::ParamBrowser::working
        + " (" + juce::String((int)m_queueAt + 1) + " / " + juce::String((int)m_queue.size()) + ")");

    // 当てて、その設定で音源を組む。どちらもメッセージスレッド。
    if (!ctx.editor.applyChannelParamFile(item.file))
    {
        restoreValues();

        ++m_queueAt;

        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<GuiParamBrowser>(this), id = m_generateId] {
            if (safe != nullptr && safe->m_generateId == id) safe->generateNext();
        });

        return;
    }

    // 組 (PATTERN) を持つ区分の値は、音の側が読む写しへ移してから組む
    ctx.audioProcessor.patterns.settle();
    ctx.audioProcessor.patterns.process();

    std::shared_ptr<GuiRenderRig> rig = ctx.audioProcessor.createRenderRig(GenWaveRender::renderRate);

    // 組んだものは値の写しを持つので、もう戻してよい
    restoreValues();

    // 作り方 (打鍵の並び) は全フォルダ共通の設定から
    const auto pattern = StageWaveRender::browserPattern(ctx.audioProcessor);
    const auto cacheDir = GenWaveRender::cacheDirectory(ctx.audioProcessor);
    const auto cacheFile = GenWaveRender::cacheFileFor(cacheDir, item.file, StageWaveRender::patternKey(pattern));
    const auto source = item.file;

    juce::Component::SafePointer<GuiParamBrowser> safe(this);

    m_pool.addJob([safe, rig, cacheDir, cacheFile, source, index, pattern, id = m_generateId] {
        auto wave = std::make_shared<GenWaveRender::Wave>(StageWaveRender::renderPattern(*rig, pattern));

        // 貯めるのは 1 件につき今の並びのぶんだけ。前の並び (と 4.4.0 までの名前) で
        // 作ったものは誰も読まないので消す。消さないと、並びを変えるたびに増えていく
        if (GenWaveRender::write(cacheFile, *wave)) GenWaveRender::deleteOtherCacheFiles(cacheDir, source, cacheFile);

        juce::MessageManager::callAsync([safe, wave, index, id] {
            // 待っているあいだに閉じたときは捨てる (m_items はもう別の並び)
            if (safe == nullptr || safe->m_generateId != id) return;

            safe->m_items[(size_t)index].wave = *wave;
            safe->m_items[(size_t)index].hasWave = !wave->isEmpty();
            safe->m_items[(size_t)index].rows3d.clear();
            safe->m_items[(size_t)index].previewLoaded = true;
            auto& done = safe->m_items[(size_t)index];
            const double nowMs = juce::Time::getMillisecondCounterHiRes();

            done.player.restart(nowMs);

            if (safe->m_allPaused) done.player.pause(&done.wave, nowMs);

            // 再生の位置を頭へ戻したので、作り終えた行から順に動き出す

            ++safe->m_queueAt;

            safe->generateNext();
        });
    });
}

void GuiParamBrowser::finishBulk()
{
    // 控えておいた状態へ戻す。当てたぶんはここで消える。Undo の履歴は残す
    if (m_savedState.getSize() > 0)
    {
        const juce::ScopedValueSetter<bool> keep(ctx.audioProcessor.keepUndoHistory, true);

        restoreValues();

        ctx.audioProcessor.setStateInformation(m_savedState.getData(), (int)m_savedState.getSize());

        // 波形・音声を読み直したときに変わった値があれば、もう一度
        restoreValues();
    }

    m_savedState.reset();
    m_savedValues.clear();
    m_queue.clear();
    m_queueAt = 0;
    m_busy = false;
    m_cancelled = false;
    ++m_generateId;

    // 戻したので、生成過程プレビューを作ってよい。戻したぶんも「触った」に数えるので、
    // 自動生成が入っていれば、ユーザーの音で作り直す
    holdStagePreview(false);

    bulkGenerateBtn.setEnabled(true);
    bulkDeleteBtn.setEnabled(true);

    ctx.editor.hideLoading();

    repaint();

    // 作っているあいだに打ち直していたら、ここで集め直す
    if (std::exchange(m_refreshPending, false)) refresh(false);
}

void GuiParamBrowser::deleteAllPreviews()
{
    if (m_busy || m_searching) return;

    const auto cacheDir = GenWaveRender::cacheDirectory(ctx.audioProcessor);

    for (int index : m_view)
    {
        auto& item = m_items[(size_t)index];

        if (item.isFolder) continue;

        // 今の並びのものだけでなく、前の並び (と 4.4.0 までの名前) で作ったものも消す
        for (const auto& file : GenWaveRender::cacheFilesFor(cacheDir, item.file)) file.deleteFile();

        item.wave = {};
        item.hasWave = false;
        item.rows3d.clear();
        item.previewLoaded = true;
    }

    repaint();
}

// ----------------------------------------------------------------------------
// 区画
// ----------------------------------------------------------------------------
juce::Rectangle<int> GuiParamBrowser::panelArea() const
{
    return getLocalBounds().reduced(margin);
}

juce::Rectangle<int> GuiParamBrowser::innerArea() const
{
    return panelArea().reduced(padding);
}

int GuiParamBrowser::topRowsHeight() const
{
    // 検索の枠 → ボタンの行 → (書き出す名前の札) → 横線 → 作り方・見せ方の行 → 横線 → 今いるフォルダ。
    // 横線の上下は separatorPad だけ空ける
    int height = frameRowHeight() + padding + searchRowHeight;

    if (m_mode == Mode::save) height += padding + frameRowHeight();

    height += separatorGap + customRowHeight + separatorGap;

    return height + pathRowHeight;
}

juce::Rectangle<int> GuiParamBrowser::searchFrameArea() const
{
    return innerArea().removeFromTop(frameRowHeight());
}

juce::Rectangle<int> GuiParamBrowser::buttonRowArea() const
{
    auto area = innerArea();

    area.removeFromTop(frameRowHeight() + padding);

    return area.removeFromTop(searchRowHeight);
}

juce::Rectangle<int> GuiParamBrowser::saveFrameArea() const
{
    auto area = innerArea();

    area.removeFromTop(frameRowHeight() + padding + searchRowHeight + padding);

    return area.removeFromTop(frameRowHeight());
}

juce::Rectangle<int> GuiParamBrowser::customRowArea() const
{
    auto area = innerArea();

    area.removeFromTop(topRowsHeight() - pathRowHeight - separatorGap - customRowHeight);

    return area.removeFromTop(customRowHeight);
}

juce::Rectangle<int> GuiParamBrowser::pathArea() const
{
    auto area = innerArea();

    area.removeFromTop(topRowsHeight() - pathRowHeight);

    return area.removeFromTop(pathRowHeight);
}

juce::Rectangle<int> GuiParamBrowser::headerArea() const
{
    auto area = innerArea();

    area.removeFromTop(topRowsHeight());

    return area.removeFromTop(headerHeight);
}

juce::Rectangle<int> GuiParamBrowser::listArea() const
{
    auto area = innerArea();

    area.removeFromTop(topRowsHeight() + headerHeight);

    return area;
}

int GuiParamBrowser::visibleRows() const
{
    return juce::jmax(1, listArea().getHeight() / rowHeight());
}

juce::Rectangle<int> GuiParamBrowser::scrollTrack() const
{
    return listArea().removeFromRight(scrollBarWidth).reduced(2, 0);
}

juce::Rectangle<int> GuiParamBrowser::scrollThumb() const
{
    const int rows = (int)m_view.size();
    const int shown = visibleRows();

    if (rows <= shown) return {};

    const auto track = scrollTrack();
    const float ratio = (float)shown / (float)rows;
    const int thumbHeight = juce::jmax(20, (int)(track.getHeight() * ratio));
    const int span = track.getHeight() - thumbHeight;
    const int top = track.getY() + (int)(span * (float)m_scroll / (float)(rows - shown));

    return { track.getX(), top, track.getWidth(), thumbHeight };
}

// つまみの頭をその位置へ置いたときの一番上の行へ送る
void GuiParamBrowser::scrollToThumbTop(int thumbTop)
{
    const int rows = (int)m_view.size();
    const int shown = visibleRows();

    if (rows <= shown) return;

    const auto track = scrollTrack();
    const int span = track.getHeight() - scrollThumb().getHeight();

    if (span <= 0) return;

    const float ratio = juce::jlimit(0.0f, 1.0f, (float)(thumbTop - track.getY()) / (float)span);

    m_scroll = juce::jlimit(0, rows - shown, (int)std::lround(ratio * (rows - shown)));

    repaint(listArea());
}

int GuiParamBrowser::viewIndexAt(juce::Point<int> at) const
{
    if (!listArea().contains(at)) return -1;

    const int viewIndex = m_scroll + (at.getY() - listArea().getY()) / rowHeight();

    return (viewIndex >= 0 && viewIndex < (int)m_view.size()) ? viewIndex : -1;
}

const GenWaveRender::Wave* GuiParamBrowser::timelineOf(const Item& item) const
{
    // 時間の軸があるのは、鳴らして作った 10 秒ぶんだけ。
    // 波形ファイルと音声ファイルは止め絵なので、拡大率だけが効く。
    return (item.kind == Kind::param && item.hasWave) ? &item.wave : nullptr;
}

juce::Rectangle<int> GuiParamBrowser::rowArea(int viewIndex) const
{
    auto area = listArea().withTrimmedRight(scrollBarWidth);

    return { area.getX(), area.getY() + (viewIndex - m_scroll) * rowHeight(),
             area.getWidth(), rowHeight() };
}

juce::Rectangle<int> GuiParamBrowser::columnArea(juce::Rectangle<int> row, Column column) const
{
    const int nameWidth = juce::jmax(80,
        row.getWidth() - labelWidth - categoryWidth - formatWidth - previewWidth - actionWidth);

    switch (column)
    {
    case Column::label: return { row.getX() + nameWidth, row.getY(), labelWidth, row.getHeight() };
    case Column::category: return { row.getX() + nameWidth + labelWidth, row.getY(), categoryWidth, row.getHeight() };
    case Column::format: return { row.getX() + nameWidth + labelWidth + categoryWidth, row.getY(), formatWidth, row.getHeight() };
    default: return { row.getX(), row.getY(), nameWidth, row.getHeight() };
    }
}

juce::Rectangle<int> GuiParamBrowser::previewArea(juce::Rectangle<int> row) const
{
    return { row.getRight() - actionWidth - previewWidth, row.getY(), previewWidth, row.getHeight() };
}

// 行の中の波形。列の上側に置き、下に再生の操作を 1 段空ける。
juce::Rectangle<int> GuiParamBrowser::waveBox(juce::Rectangle<int> row) const
{
    return previewArea(row).reduced(rowPad, 0).withY(row.getY() + rowPad).withHeight(previewHeight());
}

juce::Rectangle<int> GuiParamBrowser::playerBox(juce::Rectangle<int> row) const
{
    const auto wave = waveBox(row);

    return wave.withY(wave.getBottom() + playerGap).withHeight(GenWavePlayer::height);
}

juce::Rectangle<int> GuiParamBrowser::actionArea(juce::Rectangle<int> row) const
{
    return { row.getRight() - actionWidth, row.getY(), actionWidth, row.getHeight() };
}

void GuiParamBrowser::resized()
{
    // 検索の区画。枠の内側に「検索」の見出し・キーワード・絞り込み 2 つを並べる。
    // 見出しは描くだけなので、ここでは場所を空けておくだけ。
    auto row1 = searchFrameArea().reduced(frameInset);

    row1.removeFromLeft(searchLabelWidth);

    formatFilter.setBounds(row1.removeFromRight(filterWidth));
    row1.removeFromRight(padding);
    categoryFilter.setBounds(row1.removeFromRight(filterWidth));
    row1.removeFromRight(padding);
    keyword.setBounds(row1);

    auto row2 = buttonRowArea();

    playAllBtn.setBounds(row2.removeFromRight(playAllButtonWidth));
    row2.removeFromRight(padding);
    rewindAllBtn.setBounds(row2.removeFromRight(rewindAllButtonWidth));
    row2.removeFromRight(padding);

    folderBtn.setBounds(row2.removeFromLeft(folderButtonWidth));
    row2.removeFromLeft(padding);
    newFolderBtn.setBounds(row2.removeFromLeft(newFolderButtonWidth));
    row2.removeFromLeft(padding);
    deleteFolderBtn.setBounds(row2.removeFromLeft(deleteFolderButtonWidth));
    row2.removeFromLeft(padding);
    homeBtn.setBounds(row2.removeFromLeft(homeButtonWidth));
    row2.removeFromLeft(padding * 2);
    bulkGenerateBtn.setBounds(row2.removeFromLeft(bulkButtonWidth));
    row2.removeFromLeft(padding);
    bulkDeleteBtn.setBounds(row2.removeFromLeft(deleteButtonWidth));

    // 行の高さ (4.5.0)。見出し・選択肢・数値
    row2.removeFromLeft(padding * 2);
    rowHeightLabel.setBounds(row2.removeFromLeft(rowHeightLabelWidth));
    rowHeightBox.setBounds(row2.removeFromLeft(rowHeightBoxWidth));
    row2.removeFromLeft(padding / 2);
    rowHeightSlider.setBounds(row2.removeFromLeft(rowHeightSliderWidth).withSizeKeepingCentre(rowHeightSliderWidth, customRowHeight));

    layoutCustomRow();

    if (m_searchLoading.isVisible()) m_searchLoading.setBounds(searchLoadingArea());

    if (m_mode != Mode::save) return;

    // 書き出す名前の札。見出し・名前の欄・保存ボタンを 1 枚に載せる。
    auto row3 = saveFrameArea().reduced(frameInset);

    row3.removeFromLeft(nameLabelWidth);
    saveBtn.setBounds(row3.removeFromRight(saveButtonWidth));
    row3.removeFromRight(padding);
    row3.removeFromRight(extensionWidth());
    nameEditor.setBounds(row3);
}

// 作り方・見せ方の行。テンポ | 小節 | キーオン周期 | 音符長 | キー | 生成周期 | 表示倍率 | FPS | 描画
void GuiParamBrowser::layoutCustomRow()
{
    const auto row = customRowArea();

    int x = row.getX();
    const int y = row.getY();

    m_dividers.clear();

    const auto place = [&](juce::Component& c, int width) {
        c.setBounds(x, y, juce::jmax(0, juce::jmin(width, row.getRight() - x)), customRowHeight);
        x += width + customItemGap;
    };

    // 区分の切れ目。前の区分の右端と次の区分の左端のあいだに縦線を引く
    const auto group = [&] {
        const int left = x - customItemGap;

        x += customGroupGap;

        const int centre = (left + x) / 2;

        if (centre < row.getRight()) m_dividers.push_back({ centre - dividerWidth / 2, y, dividerWidth, customRowHeight });
    };

    place(tempoLabel, 44);
    place(tempoSlider, 92);
    place(followDawToggle, 84);
    group();
    place(barsLabel, 34);
    place(barsBox, 56);

    for (auto* c : { &intervalControls, &lengthControls })
    {
        group();
        place(c->label, c == &intervalControls ? 78 : 50);
        place(c->division, 100);
        place(c->triplet, 52);
        place(c->dotted, 52);
    }

    group();
    place(keyLabel, 30);
    place(keySlider, 124);
    group();
    place(cyclesLabel, 56);
    place(cyclesBox, 56);
    group();
    place(zoomLabel, 56);
    place(zoomBox, 64);
    group();
    place(fpsLabel, 30);
    place(fpsBox, 64);
    group();
    place(drawStyleLabel, 30);
    place(drawStyleBox, wave3DStyleBoxWidth(drawStyleBox, 130));
}

// ----------------------------------------------------------------------------
// マウス
// ----------------------------------------------------------------------------
void GuiParamBrowser::mouseDown(const juce::MouseEvent& event)
{
    const auto at = event.getPosition();

    // 外を押したら、選ばずに閉じる
    if (!panelArea().contains(at))
    {
        close();

        return;
    }

    // 検索中に見えているのは前の並びなので、押させない
    if (m_busy || m_searching) return;

    auto header = headerArea();

    if (header.contains(at))
    {
        for (Column column : { Column::name, Column::label, Column::category, Column::format })
        {
            if (columnArea(header.withTrimmedRight(scrollBarWidth), column).contains(at))
            {
                toggleSort(column);

                return;
            }
        }

        return;
    }

    // スクロールバー。つまみを押せばそのまま引っぱれる。溝を押したときは、
    // つまみの真ん中がそこへ来るよう送ってから引っぱれるようにする。
    if (scrollTrack().contains(at) && !scrollThumb().isEmpty())
    {
        auto thumb = scrollThumb();

        if (!thumb.contains(at))
        {
            scrollToThumbTop(at.getY() - thumb.getHeight() / 2);

            thumb = scrollThumb();
        }

        m_scrollDragging = true;
        m_thumbGrab = at.getY() - thumb.getY();

        return;
    }

    const int viewIndex = viewIndexAt(at);

    if (viewIndex < 0) return;

    const int itemIndex = m_view[(size_t)viewIndex];
    auto& item = m_items[(size_t)itemIndex];

    // プレビューの下の再生の操作。行を選ぶより先に見る。
    if (!item.isFolder)
    {
        const auto box = playerBox(rowArea(viewIndex));
        const double nowMs = juce::Time::getMillisecondCounterHiRes();

        switch (item.player.mouseDown(box, at, timelineOf(item), nowMs, event.mods.isPopupMenu()))
        {
        case GenWavePlayer::Hit::frameInput:
        {
            // 番号を当てるころには一覧が集め直されていることがある。
            // 拡大率と同じく、ファイルで当て先を探し直す。
            juce::Component::SafePointer<GuiParamBrowser> safe(this);
            const auto file = item.file;

            GenWavePlayer::showFrameInput(*this, box,
                item.player.frame(item.wave, nowMs) + 1, item.player.frameCount(item.wave),
                [safe, file](int shown) {
                    if (safe == nullptr) return;

                    for (auto& each : safe->m_items)
                    {
                        if (each.file != file || !each.hasWave) continue;

                        each.player.showFrame(each.wave, shown - 1,
                            juce::Time::getMillisecondCounterHiRes());

                        break;
                    }

                    safe->repaint(safe->listArea());
                });

            return;
        }
        case GenWavePlayer::Hit::zoomMenu:
        {
            // メニューを閉じるまでに一覧が集め直されることがある。
            // 番号ではなくファイルで当て先を探し直す。
            juce::Component::SafePointer<GuiParamBrowser> safe(this);
            const auto file = item.file;

            GenWavePlayer::showZoomMenu(*this, box, item.player.zoom(), [safe, file](float zoom) {
                if (safe == nullptr) return;

                for (auto& each : safe->m_items)
                {
                    if (each.file != file) continue;

                    each.player.setZoom(zoom);

                    break;
                }

                safe->repaint(safe->listArea());
            });

            return;
        }
        case GenWavePlayer::Hit::handled:
            if (item.player.isDragging()) m_dragView = viewIndex;

            repaint(listArea());

            return;
        default:
            break;
        }
    }

    if (!item.isFolder && item.kind == Kind::param && actionArea(rowArea(viewIndex)).contains(at))
    {
        generateOne(itemIndex);

        return;
    }

    // 扱えない区分は選ばせない。生成だけは押せるままにしてある
    // (どの行のプレビューも作れたほうが都合がよいため)。
    if (!isAllowed(item)) return;

    // フォルダも「上へ」も、押しただけでは移らない。ほかの行と同じく
    // ダブルクリックで移る。片方だけ一押しで動くと、選ぶつもりが移って
    // しまう。
    //
    // すでに選んでいる行をもう一度押したときは、選ぶのをやめる。
    // 選び直す先が無いときに、外を押して閉じる以外の手が無かった。
    // ダブルクリックは別に拾うので、ここへは来ない。
    m_selected = (m_selected == viewIndex) ? -1 : viewIndex;

    // 書き出すときは、選んだファイルの名前を欄へ写す (4.5.0)。番号違いの名前を
    // 付けたいときに、打ち直さずに済む。選ぶのをやめたときは欄をそのままにする
    if (m_mode == Mode::save && m_selected >= 0 && !item.isFolder) copyNameFrom(item);

    repaint(listArea());
}

void GuiParamBrowser::mouseDrag(const juce::MouseEvent& event)
{
    if (m_scrollDragging)
    {
        scrollToThumbTop(event.getPosition().getY() - m_thumbGrab);

        return;
    }

    if (m_dragView < 0 || m_dragView >= (int)m_view.size()) return;

    auto& item = m_items[(size_t)m_view[(size_t)m_dragView]];

    if (item.player.mouseDrag(playerBox(rowArea(m_dragView)), event.getPosition(),
        timelineOf(item), juce::Time::getMillisecondCounterHiRes()))
    {
        repaint(listArea());
    }
}

void GuiParamBrowser::mouseUp(const juce::MouseEvent&)
{
    m_scrollDragging = false;

    if (m_dragView >= 0 && m_dragView < (int)m_view.size())
    {
        m_items[(size_t)m_view[(size_t)m_dragView]].player.mouseUp();
    }

    m_dragView = -1;
}

void GuiParamBrowser::mouseDoubleClick(const juce::MouseEvent& event)
{
    if (m_busy || m_searching) return;

    const int viewIndex = viewIndexAt(event.getPosition());

    if (viewIndex < 0) return;

    const auto& item = m_items[(size_t)m_view[(size_t)viewIndex]];
    const auto row = rowArea(viewIndex);

    if (!item.isFolder && actionArea(row).contains(event.getPosition())) return;

    // 再生の操作を続けて押しただけで、ファイルを選んだことにはしない
    if (!item.isFolder && playerBox(row).contains(event.getPosition())) return;

    chooseAt(viewIndex);
}

bool GuiParamBrowser::handleShortcut(const juce::KeyPress& key)
{
    if (!isVisible()) return false;

    // ESC で閉じる。選ばずに閉じるので、外側を押したときと同じ扱い。
    if (key.isKeyCode(juce::KeyPress::escapeKey))
    {
        close();

        return true;
    }

    // Ctrl+M でプレビューを作る。
    //
    // 行を選んでいればその 1 件だけ、選んでいなければ一覧に出ている
    // ものすべて。作れるのはパラメータファイルだけなので、フォルダや
    // 波形・音の素材を選んでいるときは一覧ぶんへ回す。
    if (key.getModifiers().isCommandDown()
        && (key.getKeyCode() == 'M' || key.getKeyCode() == 'm'))
    {
        if (m_busy) return true;

        if (m_selected >= 0 && m_selected < (int)m_view.size())
        {
            const int itemIndex = m_view[(size_t)m_selected];
            const auto& item = m_items[(size_t)itemIndex];

            if (!item.isFolder && item.kind == Kind::param)
            {
                generateOne(itemIndex);

                return true;
            }
        }

        startBulkGenerate();

        return true;
    }

    return false;
}

void GuiParamBrowser::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    // シークバーの上ならコマ送り、拡大率の上なら拡大率を回す。
    // それ以外では一覧を送る。
    const int viewIndex = viewIndexAt(event.getPosition());

    if (viewIndex >= 0)
    {
        auto& item = m_items[(size_t)m_view[(size_t)viewIndex]];

        if (!item.isFolder
            && item.player.mouseWheel(playerBox(rowArea(viewIndex)), event.getPosition(),
                timelineOf(item), juce::Time::getMillisecondCounterHiRes(), wheel.deltaY))
        {
            repaint(listArea());

            return;
        }
    }

    const int maxScroll = juce::jmax(0, (int)m_view.size() - visibleRows());

    m_scroll = juce::jlimit(0, maxScroll, m_scroll - (int)std::lround(wheel.deltaY * 6.0f));

    repaint(listArea());
}

// ----------------------------------------------------------------------------
// 描く
// ----------------------------------------------------------------------------
void GuiParamBrowser::paint(juce::Graphics& g)
{
    // 下の画面は半透明の黒で覆う
    g.fillAll(GuiColor::ParamBrowser::Backdrop);

    auto panel = panelArea();

    g.setColour(GuiColor::ParamBrowser::PanelBg);
    g.fillRoundedRectangle(panel.toFloat(), 6.0f);

    g.setColour(GuiColor::ParamBrowser::Border);
    g.drawRoundedRectangle(panel.toFloat(), 6.0f, 1.0f);

    drawSearchFrame(g);

    if (m_mode == Mode::save) drawSaveFrame(g);

    // 作り方・見せ方の行の上 (「フォルダ…」の行、書き出すときは名前の行とのあいだ) と下の横線、
    // 区分のあいだの縦線 (オフホワイト)
    const auto custom = customRowArea();

    g.setColour(GuiColor::GenWave::GroupDivider);
    g.fillRect(custom.getX(), custom.getY() - separatorPad - separatorHeight, custom.getWidth(), separatorHeight);
    g.fillRect(custom.getX(), custom.getBottom() + separatorPad, custom.getWidth(), separatorHeight);

    for (const auto& d : m_dividers) g.fillRect(d);

    drawPath(g);
    drawHeader(g);
    drawRows(g);
    drawScrollBar(g);
}

// 検索の区画。「検索」の見出しと、キーワード・絞り込み 2 つをまとめて
// 枠で囲む。書き出す名前の欄と見た目が似ているので、取り違えないように。
void GuiParamBrowser::drawSearchFrame(juce::Graphics& g)
{
    const auto frame = searchFrameArea();

    g.setColour(GuiColor::ParamBrowser::SearchFrame);
    g.drawRect(frame, 2);

    const auto label = frame.reduced(frameInset).withWidth(searchLabelWidth);

    g.setColour(GuiColor::ParamBrowser::LabelText);
    g.setFont(juce::FontOptions(labelFontSize, juce::Font::bold));
    g.drawText(EditorGuiText::ParamBrowser::search, label, juce::Justification::centred, false);
}

// 書き出す名前の札。見出し・名前の欄・保存ボタンを 1 枚の暗い灰に載せる。
void GuiParamBrowser::drawSaveFrame(juce::Graphics& g)
{
    const auto frame = saveFrameArea();

    g.setColour(GuiColor::ParamBrowser::SaveRowBg);
    g.fillRoundedRectangle(frame.toFloat(), 4.0f);

    const auto label = frame.reduced(frameInset).withWidth(nameLabelWidth);

    g.setColour(GuiColor::ParamBrowser::LabelText);
    g.setFont(juce::FontOptions(labelFontSize, juce::Font::bold));
    g.drawText(EditorGuiText::ParamBrowser::saveName, label, juce::Justification::centred, false);

    // 名前の欄の右に、書くときに付く拡張子を添える
    if (m_extension.isNotEmpty())
    {
        const auto ext = nameEditor.getBounds().withX(nameEditor.getRight()).withWidth(extensionWidth());

        g.setColour(GuiColor::ParamBrowser::Text);
        g.setFont(juce::FontOptions(extensionFontSize));
        g.drawText(m_extension, ext.withTrimmedLeft(extensionGap), juce::Justification::centredLeft, false);
    }
}

// 名前の欄の右に添える拡張子の幅。無いときは 0
int GuiParamBrowser::extensionWidth() const
{
    if (m_extension.isEmpty()) return 0;

    return extensionGap * 2
        + juce::GlyphArrangement::getStringWidthInt(juce::Font(juce::FontOptions(extensionFontSize)), m_extension);
}

void GuiParamBrowser::drawPath(juce::Graphics& g)
{
    const auto area = pathArea();

    g.setColour(GuiColor::ParamBrowser::PathBg);
    g.fillRect(area);

    g.setColour(GuiColor::ParamBrowser::PathText);
    g.setFont(juce::FontOptions(12.0f));
    g.drawText(m_root.getFullPathName(), area.reduced(6, 0), juce::Justification::centredLeft, true);
}

void GuiParamBrowser::drawHeader(juce::Graphics& g)
{
    auto header = headerArea();

    g.setColour(GuiColor::ParamBrowser::HeaderBg);
    g.fillRect(header);

    g.setFont(juce::FontOptions(13.0f));

    auto row = header.withTrimmedRight(scrollBarWidth);

    struct HeadRow { Column column; const juce::String& text; };

    const HeadRow heads[] = {
        { Column::name, EditorGuiText::ParamBrowser::columnName },
        { Column::label, EditorGuiText::ParamBrowser::columnLabel },
        { Column::category, EditorGuiText::ParamBrowser::columnCategory },
        { Column::format, EditorGuiText::ParamBrowser::columnFormat },
    };

    for (const auto& head : heads)
    {
        auto cell = columnArea(row, head.column).reduced(6, 0);

        g.setColour(GuiColor::ParamBrowser::HeaderText);
        g.drawText(head.text, cell, juce::Justification::centredLeft, false);

        if (m_sortColumn != head.column || m_sort == Sort::none) continue;

        // 並べ替えの向きは、列名の右へ三角で添える
        const juce::String mark = (m_sort == Sort::ascending)
            ? EditorGuiText::ParamBrowser::sortUp
            : EditorGuiText::ParamBrowser::sortDown;

        g.drawText(mark, cell, juce::Justification::centredRight, false);
    }

    g.setColour(GuiColor::ParamBrowser::HeaderText);
    g.drawText(EditorGuiText::ParamBrowser::columnPreview, previewArea(row).reduced(6, 0),
        juce::Justification::centredLeft, false);
    g.drawText(EditorGuiText::ParamBrowser::columnAction, actionArea(row).reduced(6, 0),
        juce::Justification::centredLeft, false);

    g.setColour(GuiColor::ParamBrowser::Border);
    g.drawHorizontalLine(header.getBottom() - 1, (float)header.getX(), (float)header.getRight());
}

void GuiParamBrowser::drawRows(juce::Graphics& g)
{
    auto list = listArea();

    juce::Graphics::ScopedSaveState clip(g);

    g.reduceClipRegion(list);

    if (m_view.empty())
    {
        // 探し終えるまでは、無いとは言い切れない
        if (m_searching) return;

        g.setColour(GuiColor::ParamBrowser::HintText);
        g.setFont(juce::FontOptions(14.0f));
        g.drawText(EditorGuiText::ParamBrowser::empty, list, juce::Justification::centred, false);

        return;
    }

    const int last = juce::jmin((int)m_view.size(), m_scroll + visibleRows() + 1);

    // 貯めてあるものは、出す行のぶんだけ見に行く。開いた時点で全部を
    // 見に行くと、件数の多いフォルダで待たされる。
    for (int i = m_scroll; i < last; ++i)
    {
        loadPreview(m_view[(size_t)i]);
        loadLabel(m_items[(size_t)m_view[(size_t)i]]);
    }

    for (int i = m_scroll; i < last; ++i) drawRow(g, i);
}

void GuiParamBrowser::drawRow(juce::Graphics& g, int viewIndex)
{
    const auto& item = m_items[(size_t)m_view[(size_t)viewIndex]];
    const auto row = rowArea(viewIndex);
    const bool allowed = isAllowed(item);

    if (viewIndex == m_selected)
    {
        g.setColour(GuiColor::ParamBrowser::SelectedBg);
        g.fillRect(row);
    }
    else if ((viewIndex % 2) == 1)
    {
        g.setColour(GuiColor::ParamBrowser::StripeBg);
        g.fillRect(row);
    }

    auto nameCell = columnArea(row, Column::name).reduced(6, 0);

    if (item.isFolder)
    {
        // フォルダは名前だけ。区分も形式も持たない。ファイルと見分けが
        // 付くよう、明るい金の太字で描く。
        g.setColour(GuiColor::ParamBrowser::FolderText);
        g.setFont(juce::FontOptions(nameFontSize, juce::Font::bold));
        g.drawText(EditorGuiText::ParamBrowser::folderMark + item.name, nameCell,
            juce::Justification::centredLeft, true);

        g.setColour(GuiColor::ParamBrowser::Border);
        g.drawHorizontalLine(row.getBottom() - 1, (float)row.getX(), (float)row.getRight());

        return;
    }

    g.setFont(juce::FontOptions(13.0f));
    g.setColour(allowed ? GuiColor::ParamBrowser::Text.get()
                        : GuiColor::ParamBrowser::DisabledText.get());

    // 名前だけ 1.2 倍の字で描く (4.5.0)
    g.setFont(juce::FontOptions(nameFontSize));
    g.drawText(item.name, nameCell, juce::Justification::centredLeft, true);

    g.setFont(juce::FontOptions(13.0f));
    g.drawText(item.label, columnArea(row, Column::label).reduced(6, 0),
        juce::Justification::centredLeft, true);
    g.drawText(item.category, columnArea(row, Column::category).reduced(6, 0),
        juce::Justification::centredLeft, false);
    g.drawText(item.format, columnArea(row, Column::format).reduced(6, 0),
        juce::Justification::centredLeft, false);

    const double nowMs = juce::Time::getMillisecondCounterHiRes();

    // 波形と音声は鳴らして見せられないので、中身をそのまま止め絵で出す。
    // 生成ボタンも要らない。再生の操作は、拡大率だけが効く。
    if (item.kind != Kind::param)
    {
        drawStill(g, waveBox(row), item);

        item.player.draw(g, playerBox(row), nullptr, nowMs);

        g.setColour(GuiColor::ParamBrowser::Border);
        g.drawHorizontalLine(row.getBottom() - 1, (float)row.getX(), (float)row.getRight());

        return;
    }

    drawWave(g, waveBox(row), item);

    item.player.draw(g, playerBox(row), timelineOf(item), nowMs);

    // 行ごとの生成・再生成。ボタンの形に描いてあるだけで、部品ではない。
    const auto action = actionArea(row).withSizeKeepingCentre(actionWidth - 12, actionButtonHeight);

    g.setColour(GuiColor::GenWave::GenerateBg);
    g.fillRoundedRectangle(action.toFloat(), 3.0f);

    g.setColour(GuiColor::GenWave::GenerateText);
    g.setFont(juce::FontOptions(12.0f));
    g.drawText(item.hasWave ? EditorGuiText::GenWave::regenerate : EditorGuiText::GenWave::generate,
        action, juce::Justification::centred, false);

    g.setColour(GuiColor::ParamBrowser::Border);
    g.drawHorizontalLine(row.getBottom() - 1, (float)row.getX(), (float)row.getRight());
}

void GuiParamBrowser::drawWave(juce::Graphics& g, juce::Rectangle<int> area, const Item& item)
{
    g.setColour(GuiColor::GenWave::Bg);
    g.fillRect(area);

    if (!item.hasWave)
    {
        g.setColour(GuiColor::ParamBrowser::HintText);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText(EditorGuiText::ParamBrowser::noPreview, area, juce::Justification::centred, false);

        return;
    }

    // 見せ方は「生成波形のプレビュー」と同じ。作った波形の上を窓が動き、
    // L / M / R を 3 段で出す。窓の位置は行ごとの再生の操作が決める。
    // 枠に何周期ぶんを出すかは「生成周期」で選ぶ (全フォルダ共通)。
    const int cycleIndex = juce::jlimit(0, (int)GuiStageWave::cycleChoices.size() - 1, ctx.audioProcessor.browserCycles);
    const double perCycle = item.wave.samplesPerCycle();
    const int total = (int)item.wave.size();
    const int window = juce::jlimit(2, juce::jmax(2, total),
        (int)std::lround(perCycle * GuiStageWave::cycleChoices[(size_t)cycleIndex]));

    const int start = item.player.windowStart(item.wave, window, juce::Time::getMillisecondCounterHiRes());

    // 縦の拡大率。枠の高さは変えず、波形の振れ幅だけを伸ばす。
    const float zoom = (float)item.player.zoom();

    // 3D (4.5.0)。窓の右端を今として、前へ奥に並べる。L / R は分けず、真ん中だけを描く
    const auto style = wave3DStyleFromIndex(ctx.audioProcessor.browserDrawStyle);

    if (!wave3DIsFlat(style))
    {
        const int points = juce::jlimit(48, 128, area.getWidth() / 2);

        item.rows3d.update(m_rowMaker, item.wave, style, (size_t)(start + window),
            GuiStageWave::cycleChoices[(size_t)cycleIndex], points);

        item.rows3d.paint(g, area, 0, style, zoom,
            wave3DPreviewLine(style), GuiColor::Wave3D::PreviewAxis, GuiColor::Wave3D::PreviewText);

        return;
    }

    GuiColor::Entry* const colours[] = {
        &GuiColor::GenWave::LineL, &GuiColor::GenWave::LineM, &GuiColor::GenWave::LineR,
    };

    const int laneHeight = area.getHeight() / 3;
    const int width = juce::jmax(1, area.getWidth());

    for (int lane = 0; lane < 3; ++lane)
    {
        auto strip = juce::Rectangle<int>(area.getX(), area.getY() + laneHeight * lane,
            area.getWidth(), laneHeight);

        // 2D (周波数) (4.5.0)。2D (振幅) と同じ 3 段で、線の色は 1 つ
        if (style == Wave3DStyle::flatHarmonics)
        {
            const auto plot = strip.reduced(0, 1);

            drawFlatSpectrum(g, plot, m_rowMaker.harmonics(item.wave, (double)juce::jmin(start + window, total),
                Wave3DRows::harmonicsFor(GuiStageWave::cycleChoices[(size_t)cycleIndex]), juce::jmax(2, plot.getWidth()), lane),
                GuiColor::GenWave::LineFrequency, 1.0f);

            continue;
        }

        juce::Path path;

        const float centreY = (float)strip.getCentreY();
        const float halfHeight = (strip.getHeight() * 0.5f - 1.0f) * zoom;

        for (int i = 0; i < width; ++i)
        {
            const size_t index = (size_t)start + (size_t)((juce::int64)window * i / width);

            if (index >= item.wave.size()) break;

            const float y = centreY - item.wave.at(lane, index) * halfHeight;

            if (i == 0) path.startNewSubPath((float)strip.getX(), y);
            else path.lineTo((float)(strip.getX() + i), y);
        }

        // はみ出したぶんは段の中で切る
        juce::Graphics::ScopedSaveState clip(g);

        g.reduceClipRegion(strip);
        g.setColour(*colours[lane]);
        g.strokePath(path, juce::PathStrokeType(1.0f));
    }
}

// 波形ファイルと音声ファイルの止め絵。動かさないので、開いている間
// ずっと同じ形が出る。縦の拡大率だけは効く。
void GuiParamBrowser::drawStill(juce::Graphics& g, juce::Rectangle<int> area, const Item& item)
{
    g.setColour(GuiColor::GenWave::Bg);
    g.fillRect(area);

    const float centreY = (float)area.getCentreY();
    const float halfHeight = (area.getHeight() * 0.5f - 1.0f) * (float)item.player.zoom();
    const int width = juce::jmax(1, area.getWidth());

    g.setColour(GuiColor::GenWave::Axis);
    g.drawHorizontalLine(area.getCentreY(), (float)area.getX(), (float)area.getRight());

    juce::Graphics::ScopedSaveState clip(g);

    g.reduceClipRegion(area);

    if (item.kind == Kind::audio)
    {
        if (item.mins.empty())
        {
            g.setColour(GuiColor::ParamBrowser::HintText);
            g.setFont(juce::FontOptions(11.0f));
            g.drawText(EditorGuiText::ParamBrowser::noPreview, area,
                juce::Justification::centred, false);

            return;
        }

        g.setColour(GuiColor::WavePreview::AudioFile);

        for (int i = 0; i < width; ++i)
        {
            const size_t at = (size_t)((juce::int64)item.mins.size() * i / width);

            if (at >= item.mins.size()) break;

            const float top = centreY - item.maxs[at] * halfHeight;
            const float bottom = centreY - item.mins[at] * halfHeight;

            g.drawVerticalLine(area.getX() + i, juce::jmin(top, bottom), juce::jmax(top, bottom) + 1.0f);
        }

        return;
    }

    if (item.points.empty())
    {
        g.setColour(GuiColor::ParamBrowser::HintText);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText(EditorGuiText::ParamBrowser::noPreview, area,
            juce::Justification::centred, false);

        return;
    }

    juce::Path path;

    for (int i = 0; i < width; ++i)
    {
        const size_t at = (size_t)((juce::int64)item.points.size() * i / width);

        if (at >= item.points.size()) break;

        const float y = centreY - item.points[at] * halfHeight;

        if (i == 0) path.startNewSubPath((float)area.getX(), y);
        else path.lineTo((float)(area.getX() + i), y);
    }

    g.setColour(GuiColor::WavePreview::WaveMemory);
    g.strokePath(path, juce::PathStrokeType(1.0f));
}

void GuiParamBrowser::drawScrollBar(juce::Graphics& g)
{
    const auto thumb = scrollThumb();

    if (thumb.isEmpty()) return;

    g.setColour(GuiColor::ParamBrowser::StripeBg);
    g.fillRect(scrollTrack());

    g.setColour(GuiColor::ScrollBar::Thumb);
    g.fillRect(thumb);
}
