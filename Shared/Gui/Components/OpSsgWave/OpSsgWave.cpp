#include "./OpSsgWave.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Gui/GuiRefresh.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorHelper.h"
#include "Shared/Core/Processor/ProcessorValueEnv.h"
#include "../../../Core/Const/ConstFileValues.h"

namespace
{
    namespace Text
    {
        inline const juce::String form = u8"FORM";
        inline const juce::String optional = u8"OPTIONAL";
        inline const juce::String duty = u8"DUTY";
        inline const juce::String tri = u8"TRIANGLE / SAW";
        inline const juce::String noise = u8"NOISE";

        inline const juce::String tone = u8"T.LEVEL";
        inline const juce::String noiseLevel = u8"N.LEVEL";
        inline const juce::String noiseFreq = u8"N.FREQ";
        inline const juce::String noiseOnNote = u8"Noise On Note";
        inline const juce::String mix = u8"MIX";
        inline const juce::String speed = u8"SPEED";

        inline const juce::String dutyMode = u8"MODE";
        inline const juce::String dutyPreset = u8"PRESET";
        inline const juce::String dutyVar = u8"RATIO";
        inline const juce::String dutyInvert = u8"Invert Phrase";
        inline const juce::String dutyFc = u8"FC Mode";
        inline const juce::String dutyFcFluc = u8"FC FLUC";
        inline const juce::String moreFc = u8"More Real FC";
        inline const juce::String moreNes = u8"More Real NES";
        inline const juce::String moreSsg = u8"More Real SSG";

        inline const juce::String keyTrack = u8"Key Track (Pitch)";
        inline const juce::String triFreq = u8"FREQ";
        inline const juce::String peak = u8"PEAK";
        inline const juce::String peakTo00 = u8"0.0 (Down)";
        inline const juce::String peakTo05 = u8"0.5 (Tri)";
        inline const juce::String peakTo10 = u8"1.0 (Up)";
    }

    // 列の見出し。チャンネルの区分と見分けられるよう、頭に SSG を付ける
    const char* columnTitles[GuiComponentOpSsgWave::ColumnCount] = {
        "SSG FORM", "SSG OPTIONAL", "SSG DUTY", "SSG DUTY RATIO ENVELOPE",
        "SSG TRIANGLE / SAW", "SSG PEAK RATIO ENVELOPE", "SSG NOISE",
    };

    const char* foldNames[GuiComponentOpSsgWave::ColumnCount] = {
        "ssgForm", "ssgOptional", "ssgDuty", "ssgDutyEnv", "ssgTri", "ssgPeakEnv", "ssgNoise",
    };

    std::vector<SelectItem> formItems = {
        {.name = "0: Pulse(Rect)",    .value = 1 },
        {.name = "1: Triangle / Saw", .value = 2 },
    };

    std::vector<SelectItem> dutyModeItems = {
        {.name = "0: Preset Ratio",      .value = 1 },
        {.name = "1: Variable (Slider)", .value = 2 },
    };

    std::vector<SelectItem> dutyPresetItems = {
        {.name = "0: 1:1 (50%)",     .value = 1 },
        {.name = "1: 7:9 (43.75%)",  .value = 2 },
        {.name = "2: 3:5 (37.5%)",   .value = 3 },
        {.name = "3: 5:11 (31.25%)", .value = 4 },
        {.name = "4: 1:3 (25%)",     .value = 5 },
        {.name = "5: 1:4 (20%)",     .value = 6 },
        {.name = "6: 3:13 (18.75%)", .value = 7 },
        {.name = "7: 1:7 (12.5%)",   .value = 8 },
        {.name = "8: 1:15 (6.25%)",  .value = 9 },
    };

    // 区分のファイルの印。FORM は SSG チャンネルの TONE/NOISE と同じ形にして、互いに読めるようにする
    const Io::ParamFormat formFormat{ "toneNoise", 1 };
    const Io::ParamFormat optionalFormat{ "ssgOptional", 1 };
    const Io::ParamFormat dutyFormat{ "ssgDuty", 1 };
    const Io::ParamFormat triFormat{ "ssgTri", 1 };
    const Io::ParamFormat noiseFormat{ "ssgNoise", 1 };

    // オペレーターのパラメータファイルの中で、SSG の設定を入れるまとまり
    const juce::String opFileKey = "ssg";
}

GuiComponentOpSsgWave::GuiComponentOpSsgWave(const GuiContext& context) :
    ctx(context),
    colForm(context),
    colOptional(context),
    colDuty(context),
    colDutyEnv(context),
    colTri(context),
    colPeakEnv(context),
    colNoise(context),
    formCat(context),
    waveSelector(context),
    formSeparator(context),
    toneSlider(context),
    noiseSlider(context),
    noiseFreqSlider(context),
    toneNoiseValue(context),
    noiseOnNoteButton(context),
    mixSlider(context),
    mixSetTone(context),
    mixSetMix(context),
    mixSetNoise(context),
    optionalCat(context),
    speedSlider(context),
    waveHold(context),
    dutyCat(context),
    dutyModeSelector(context),
    dutyPresetSelector(context),
    dutyVarSlider(context),
    dutyFcButton(context),
    dutyFcFlucSlider(context),
    dutyMoreFcButton(context),
    dutyMoreNesButton(context),
    dutyMoreSsgButton(context),
    dutyInvertButton(context),
    dutyEnv(context),
    triCat(context),
    triKeyTrackButton(context),
    triFreqSlider(context),
    triMoreFcButton(context),
    triPeakSlider(context),
    triSetSawDown(context),
    triSetTri(context),
    triSetSawUp(context),
    peakEnv(context),
    noiseCat(context),
    noiseMoreFcButton(context)
{
}

GuiScrollGroup& GuiComponentOpSsgWave::column(Column c)
{
    switch (c) {
    case Form: return colForm;
    case Optional: return colOptional;
    case Duty: return colDuty;
    case DutyEnv: return colDutyEnv;
    case Tri: return colTri;
    case PeakEnv: return colPeakEnv;
    default: return colNoise;
    }
}

const char* GuiComponentOpSsgWave::foldName(Column c)
{
    return foldNames[(size_t)juce::jlimit(0, (int)ColumnCount - 1, (int)c)];
}

void GuiComponentOpSsgWave::setupComponent(juce::Component& strip, const juce::String& code, int& tabOrder,
    juce::String& dir, std::function<void()> changedFn)
{
    paramDir = &dir;
    onChanged = std::move(changedFn);

    for (int i = 0; i < ColumnCount; ++i) {
        column((Column)i).setup(strip, juce::String(columnTitles[i]));
    }

    // 波形の形が変わる値は、動いたらプレビューを描き直す
    auto watchSlider = [this](GuiSlider& s) { s.onValueChange = [this] { changed(); }; };
    auto watchToggle = [this](GuiToggleButton& b) { b.watchToggle([this] { changed(); }); };

    // 並びを変える値は、並べ直しもする
    auto relayout = [this] { changed(); ctx.editor.resized(); };

    auto focus = [&tabOrder](juce::Component& c) {
        c.setWantsKeyboardFocus(true);
        c.setExplicitFocusOrder(++tabOrder);
        };

    // ---------------------------------------------------------------- FORM
    auto& formCanvas = colForm.contentCanvas;

    formCat.setupHwCategory({ .parent = formCanvas, .title = Text::form, .detailVisible = true, .enableChangeDetailVisible = true });
    formCat.onImport = [this] { importFile(EditorGuiText::ParamBrowser::kindToneNoise, [this](const juce::File& f) {
        if (auto r = Io::ParamReader::open(f, formFormat)) { GuiRefresh::Batch batch; readForm(*r); }
        }); };
    formCat.onExport = [this] { exportFile(EditorGuiText::ParamBrowser::kindToneNoise, Io::Extension::ToneNoiseParam, [this](const juce::File& f) {
        Io::ParamWriter w(formFormat); writeForm(w); w.writeTo(f);
        }); };

    waveSelector.setup({ .parent = formCanvas, .id = code + CPK::ssgWaveform, .title = Text::form, .items = formItems, .isReset = true });
    waveSelector.onChange = relayout;
    focus(waveSelector);

    formSeparator.setupComponent(formCanvas);

    toneSlider.setup({ .parent = formCanvas, .id = code + CPK::Tn::tone, .title = Text::tone, .isReset = true });
    watchSlider(toneSlider);
    focus(toneSlider);

    noiseSlider.setup({ .parent = formCanvas, .id = code + CPK::Tn::noise, .title = Text::noiseLevel, .isReset = true });
    watchSlider(noiseSlider);
    focus(noiseSlider);

    noiseFreqSlider.setup({ .parent = formCanvas, .id = code + CPK::Tn::freq, .title = Text::noiseFreq, .isReset = true });
    focus(noiseFreqSlider);

    toneNoiseValue.setupComponent(formCanvas, code, tabOrder, &noiseFreqSlider);

    noiseOnNoteButton.setup({ .parent = formCanvas, .id = code + CPK::Tn::nON, .title = Text::noiseOnNote, .isReset = true });
    focus(noiseOnNoteButton);

    mixSlider.setup({ .parent = formCanvas, .id = code + CPK::Tn::mix, .title = Text::mix, .isReset = true });
    watchSlider(mixSlider);
    focus(mixSlider);

    mixSetTone.setup({ .parent = formCanvas, .title = Text::tone });
    mixSetTone.onClick = [this] { mixSlider.setValue(0.0, juce::sendNotification); };
    focus(mixSetTone);

    mixSetMix.setup({ .parent = formCanvas, .title = Text::mix });
    mixSetMix.onClick = [this] { mixSlider.setValue(0.5, juce::sendNotification); };
    focus(mixSetMix);

    mixSetNoise.setup({ .parent = formCanvas, .title = Text::noiseLevel });
    mixSetNoise.onClick = [this] { mixSlider.setValue(1.0, juce::sendNotification); };
    focus(mixSetNoise);

    // ---------------------------------------------------------------- OPTIONAL
    auto& optionalCanvas = colOptional.contentCanvas;

    optionalCat.setupHwCategory({ .parent = optionalCanvas, .title = Text::optional, .detailVisible = true, .enableChangeDetailVisible = true });
    optionalCat.onImport = [this] { importFile(EditorGuiText::ParamBrowser::kindSsgOptional, [this](const juce::File& f) {
        if (auto r = Io::ParamReader::open(f, optionalFormat)) { GuiRefresh::Batch batch; readOptional(*r); }
        }); };
    optionalCat.onExport = [this] { exportFile(EditorGuiText::ParamBrowser::kindSsgOptional, Io::Extension::SsgOptionalParam, [this](const juce::File& f) {
        Io::ParamWriter w(optionalFormat); writeOptional(w); w.writeTo(f);
        }); };

    // SPEED はオペレーターの SPEED (WAVE SHAPE の WT / PCM と同じもの)
    speedSlider.setup({ .parent = optionalCanvas, .id = code + CPK::speed, .title = Text::speed, .isReset = true });
    focus(speedSlider);

    waveHold.setupComponent(optionalCanvas, code, tabOrder, WaveHoldUnit::Level, [this] { changed(); });

    // 列は PSG/SSG を選んだときだけ並べるので、並べるのを待たずに使える状態にしておく
    waveHold.setEnables(true);

    // ---------------------------------------------------------------- DUTY
    auto& dutyCanvas = colDuty.contentCanvas;

    dutyCat.setupHwCategory({ .parent = dutyCanvas, .title = Text::duty, .detailVisible = true, .enableChangeDetailVisible = true });
    dutyCat.onImport = [this] { importFile(EditorGuiText::ParamBrowser::kindSsgDuty, [this](const juce::File& f) {
        if (auto r = Io::ParamReader::open(f, dutyFormat)) { GuiRefresh::Batch batch; readDuty(*r); }
        }); };
    dutyCat.onExport = [this] { exportFile(EditorGuiText::ParamBrowser::kindSsgDuty, Io::Extension::SsgDutyParam, [this](const juce::File& f) {
        Io::ParamWriter w(dutyFormat); writeDuty(w); w.writeTo(f);
        }); };

    dutyModeSelector.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::mode, .title = Text::dutyMode, .items = dutyModeItems, .isReset = true });
    dutyModeSelector.onChange = relayout;
    focus(dutyModeSelector);

    dutyPresetSelector.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::preset, .title = Text::dutyPreset, .items = dutyPresetItems, .isReset = true });
    dutyPresetSelector.onChange = [this] { changed(); };
    focus(dutyPresetSelector);

    dutyVarSlider.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::var, .title = Text::dutyVar, .isReset = true });
    watchSlider(dutyVarSlider);
    focus(dutyVarSlider);

    dutyFcButton.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::fc, .title = Text::dutyFc, .isReset = true });
    watchToggle(dutyFcButton);
    focus(dutyFcButton);

    dutyFcFlucSlider.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::fcFluc, .title = Text::dutyFcFluc, .isReset = true });
    focus(dutyFcFlucSlider);

    dutyMoreFcButton.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::moreFc, .title = Text::moreFc, .isReset = true });
    watchToggle(dutyMoreFcButton);
    focus(dutyMoreFcButton);

    dutyMoreNesButton.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::moreNes, .title = Text::moreNes, .isReset = true });
    watchToggle(dutyMoreNesButton);
    focus(dutyMoreNesButton);

    // More Real SSG はデューティ比を使わないので、入れたら DUTY のつまみを止める (並べ直しで決める)
    dutyMoreSsgButton.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::moreSsg, .title = Text::moreSsg, .isReset = true, .isResized = true });
    watchToggle(dutyMoreSsgButton);
    focus(dutyMoreSsgButton);

    // FC Mode / More Real FC / More Real NES / More Real SSG は 1 つだけ入る (SSG チャンネルと同じ)。
    // setup が入れた onClick (isResized の並べ直し) は消さずに、先に呼ぶ。
    auto makeExclusive = [](GuiToggleButton& self, std::vector<GuiToggleButton*> others) {
        self.onClick = [&self, others, before = std::move(self.onClick)] {
            if (before) before();

            if (!self.getToggleState()) return;

            for (auto* other : others) {
                if (other->getToggleState()) other->setToggleState(false, juce::sendNotification);
            }
            };
        };

    makeExclusive(dutyFcButton, { &dutyMoreFcButton, &dutyMoreNesButton, &dutyMoreSsgButton });
    makeExclusive(dutyMoreFcButton, { &dutyFcButton, &dutyMoreNesButton, &dutyMoreSsgButton });
    makeExclusive(dutyMoreNesButton, { &dutyFcButton, &dutyMoreFcButton, &dutyMoreSsgButton });
    makeExclusive(dutyMoreSsgButton, { &dutyFcButton, &dutyMoreFcButton, &dutyMoreNesButton });

    dutyInvertButton.setup({ .parent = dutyCanvas, .id = code + CPK::SsgDuty::inv, .title = Text::dutyInvert, .isReset = true });
    watchToggle(dutyInvertButton);
    focus(dutyInvertButton);

    // ---------------------------------------------------------------- DUTY RATIO ENVELOPE
    dutyEnv.setupComponent(colDutyEnv.contentCanvas, code, tabOrder, ValueEnv::duty().keys.enable, "Enable", true);
    dutyEnv.category().onImport = [this] { dutyEnv.importParams(); };
    dutyEnv.category().onExport = [this] { dutyEnv.exportParams(); };

    // ---------------------------------------------------------------- TRIANGLE / SAW
    auto& triCanvas = colTri.contentCanvas;

    triCat.setupHwCategory({ .parent = triCanvas, .title = Text::tri, .detailVisible = true, .enableChangeDetailVisible = true });
    triCat.onImport = [this] { importFile(EditorGuiText::ParamBrowser::kindSsgTri, [this](const juce::File& f) {
        if (auto r = Io::ParamReader::open(f, triFormat)) { GuiRefresh::Batch batch; readTri(*r); }
        }); };
    triCat.onExport = [this] { exportFile(EditorGuiText::ParamBrowser::kindSsgTri, Io::Extension::SsgTriParam, [this](const juce::File& f) {
        Io::ParamWriter w(triFormat); writeTri(w); w.writeTo(f);
        }); };

    // Key Track を入れると FREQ を使わないので、並べ直して隠す
    triKeyTrackButton.setup({ .parent = triCanvas, .id = code + CPK::SsgTri::keyTrk, .title = Text::keyTrack, .isReset = true, .isResized = true });
    focus(triKeyTrackButton);

    triFreqSlider.setup({ .parent = triCanvas, .id = code + CPK::SsgTri::freq, .title = Text::triFreq, .isReset = true });
    focus(triFreqSlider);

    // More Real FC は頂点を使わないので、並べ直して PEAK を止める
    triMoreFcButton.setup({ .parent = triCanvas, .id = code + CPK::SsgTri::moreFc, .title = Text::moreFc, .isReset = true, .isResized = true });
    watchToggle(triMoreFcButton);
    focus(triMoreFcButton);

    triPeakSlider.setup({ .parent = triCanvas, .id = code + CPK::SsgTri::peak, .title = Text::peak, .isReset = true });
    watchSlider(triPeakSlider);
    focus(triPeakSlider);

    triSetSawDown.setup({ .parent = triCanvas, .title = Text::peakTo00 });
    triSetSawDown.onClick = [this] { triPeakSlider.setValue(0.0, juce::sendNotification); };
    focus(triSetSawDown);

    triSetTri.setup({ .parent = triCanvas, .title = Text::peakTo05 });
    triSetTri.onClick = [this] { triPeakSlider.setValue(0.5, juce::sendNotification); };
    focus(triSetTri);

    triSetSawUp.setup({ .parent = triCanvas, .title = Text::peakTo10 });
    triSetSawUp.onClick = [this] { triPeakSlider.setValue(1.0, juce::sendNotification); };
    focus(triSetSawUp);

    // ---------------------------------------------------------------- PEAK RATIO ENVELOPE
    peakEnv.setupComponent(colPeakEnv.contentCanvas, code, tabOrder, ValueEnv::peak().keys.enable, "Enable", true);
    peakEnv.category().onImport = [this] { peakEnv.importParams(); };
    peakEnv.category().onExport = [this] { peakEnv.exportParams(); };

    // ---------------------------------------------------------------- NOISE
    auto& noiseCanvas = colNoise.contentCanvas;

    noiseCat.setupHwCategory({ .parent = noiseCanvas, .title = Text::noise, .detailVisible = true, .enableChangeDetailVisible = true });
    noiseCat.onImport = [this] { importFile(EditorGuiText::ParamBrowser::kindSsgNoise, [this](const juce::File& f) {
        if (auto r = Io::ParamReader::open(f, noiseFormat)) { GuiRefresh::Batch batch; readNoise(*r); }
        }); };
    noiseCat.onExport = [this] { exportFile(EditorGuiText::ParamBrowser::kindSsgNoise, Io::Extension::SsgNoiseParam, [this](const juce::File& f) {
        Io::ParamWriter w(noiseFormat); writeNoise(w); w.writeTo(f);
        }); };

    noiseMoreFcButton.setup({ .parent = noiseCanvas, .id = code + CPK::SsgNoise::moreFc, .title = Text::moreFc, .isReset = true });
    focus(noiseMoreFcButton);
}

void GuiComponentOpSsgWave::rebind(const juce::String& code)
{
    waveSelector.rebind(code + CPK::ssgWaveform);
    toneSlider.rebind(code + CPK::Tn::tone);
    noiseSlider.rebind(code + CPK::Tn::noise);
    noiseFreqSlider.rebind(code + CPK::Tn::freq);
    toneNoiseValue.rebind(code);
    noiseOnNoteButton.rebind(code + CPK::Tn::nON);
    mixSlider.rebind(code + CPK::Tn::mix);

    speedSlider.rebind(code + CPK::speed);
    waveHold.rebind(code);

    dutyModeSelector.rebind(code + CPK::SsgDuty::mode);
    dutyPresetSelector.rebind(code + CPK::SsgDuty::preset);
    dutyVarSlider.rebind(code + CPK::SsgDuty::var);
    dutyFcButton.rebind(code + CPK::SsgDuty::fc);
    dutyFcFlucSlider.rebind(code + CPK::SsgDuty::fcFluc);
    dutyMoreFcButton.rebind(code + CPK::SsgDuty::moreFc);
    dutyMoreNesButton.rebind(code + CPK::SsgDuty::moreNes);
    dutyMoreSsgButton.rebind(code + CPK::SsgDuty::moreSsg);
    dutyInvertButton.rebind(code + CPK::SsgDuty::inv);
    dutyEnv.rebind(code);

    triKeyTrackButton.rebind(code + CPK::SsgTri::keyTrk);
    triFreqSlider.rebind(code + CPK::SsgTri::freq);
    triMoreFcButton.rebind(code + CPK::SsgTri::moreFc);
    triPeakSlider.rebind(code + CPK::SsgTri::peak);
    peakEnv.rebind(code);

    noiseMoreFcButton.rebind(code + CPK::SsgNoise::moreFc);
}

bool GuiComponentOpSsgWave::isColumnShown(Column c) const
{
    switch (c) {
    case Duty:
    case DutyEnv:
        return isPulse();
    case Tri:
    case PeakEnv:
        return !isPulse();
    default:
        return true;
    }
}

// ---------------------------------------------------------------- 並べ方
void GuiComponentOpSsgWave::layoutColumn(Column c, juce::Rectangle<int>& rect)
{
    switch (c) {
    case Form: {
        layoutRowCategory({ .rowRect = rect, .component = &formCat });

        const bool visible = formCat.isDetailVisible();

        waveSelector.setVisibleWithLabel(visible);
        formSeparator.setVisible(visible);
        toneSlider.setVisibleWithLabel(visible);
        noiseSlider.setVisibleWithLabel(visible);
        noiseFreqSlider.setVisibleWithLabel(visible);
        toneNoiseValue.setVisibles(visible);
        noiseOnNoteButton.setVisible(visible);
        mixSlider.setVisibleWithLabel(visible);
        mixSetTone.setVisible(visible);
        mixSetMix.setVisible(visible);
        mixSetNoise.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .label = &waveSelector.label, .component = &waveSelector });
        formSeparator.layoutComponent(rect);
        layoutRow({ .rowRect = rect, .label = &toneSlider.label, .component = &toneSlider });
        layoutRow({ .rowRect = rect, .label = &noiseSlider.label, .component = &noiseSlider });
        layoutRow({ .rowRect = rect, .label = &noiseFreqSlider.label, .component = &noiseFreqSlider });
        toneNoiseValue.layoutComponentRow(rect);
        layoutRow({ .rowRect = rect, .component = &noiseOnNoteButton });
        layoutRow({ .rowRect = rect, .label = &mixSlider.label, .component = &mixSlider });
        layoutRowThreeComps({ .rect = rect, .comp1 = &mixSetTone, .comp2 = &mixSetMix, .comp3 = &mixSetNoise });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case Optional: {
        layoutRowCategory({ .rowRect = rect, .component = &optionalCat });

        const bool visible = optionalCat.isDetailVisible();

        speedSlider.setVisibleWithLabel(visible);
        waveHold.setVisibles(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .label = &speedSlider.label, .component = &speedSlider });
        waveHold.layoutComponentRow(rect);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case Duty: {
        layoutRowCategory({ .rowRect = rect, .component = &dutyCat });

        const bool visible = dutyCat.isDetailVisible();
        const bool preset = dutyModeSelector.getSelectedItemIndex() == 0;

        dutyModeSelector.setVisibleWithLabel(visible);
        dutyPresetSelector.setVisibleWithLabel(visible && preset);
        dutyVarSlider.setVisibleWithLabel(visible && !preset);
        dutyFcButton.setVisible(visible);
        dutyFcFlucSlider.setVisibleWithLabel(visible);
        dutyMoreFcButton.setVisible(visible);
        dutyMoreNesButton.setVisible(visible);
        dutyMoreSsgButton.setVisible(visible);
        dutyInvertButton.setVisible(visible);

        // More Real SSG は実機の音色の表で鳴らすので、デューティ比は使わない
        const bool ssgReal = dutyMoreSsgButton.getToggleState();

        dutyModeSelector.setEnabledWithLabel(!ssgReal);
        dutyPresetSelector.setEnabledWithLabel(!ssgReal);
        dutyVarSlider.setEnabledWithLabel(!ssgReal);
        dutyInvertButton.setEnabled(!ssgReal);
        dutyEnv.setEnabled(!ssgReal);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .label = &dutyModeSelector.label, .component = &dutyModeSelector });

        if (preset) layoutRow({ .rowRect = rect, .label = &dutyPresetSelector.label, .component = &dutyPresetSelector });
        else layoutRow({ .rowRect = rect, .label = &dutyVarSlider.label, .component = &dutyVarSlider });

        layoutRow({ .rowRect = rect, .component = &dutyFcButton });
        layoutRow({ .rowRect = rect, .label = &dutyFcFlucSlider.label, .component = &dutyFcFlucSlider });
        layoutRow({ .rowRect = rect, .component = &dutyMoreFcButton });
        layoutRow({ .rowRect = rect, .component = &dutyMoreNesButton });
        layoutRow({ .rowRect = rect, .component = &dutyMoreSsgButton });
        layoutRow({ .rowRect = rect, .component = &dutyInvertButton });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case DutyEnv:
        dutyEnv.setCategoryVisible(true);
        dutyEnv.layoutComponent(rect);
        break;
    case Tri: {
        layoutRowCategory({ .rowRect = rect, .component = &triCat });

        const bool visible = triCat.isDetailVisible();
        const bool keyTrack = triKeyTrackButton.getToggleState();

        triKeyTrackButton.setVisible(visible);
        triFreqSlider.setVisibleWithLabel(visible && !keyTrack);
        triMoreFcButton.setVisible(visible);
        triPeakSlider.setVisibleWithLabel(visible);
        triSetSawDown.setVisible(visible);
        triSetTri.setVisible(visible);
        triSetSawUp.setVisible(visible);

        // More Real FC は FC の三角波 (32 段) で鳴らすので、頂点は使わない
        const bool triFc = triMoreFcButton.getToggleState();

        triPeakSlider.setEnabledWithLabel(!triFc);
        triSetSawDown.setEnabled(!triFc);
        triSetTri.setEnabled(!triFc);
        triSetSawUp.setEnabled(!triFc);
        peakEnv.setEnabled(!triFc);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &triKeyTrackButton });

        if (!keyTrack) layoutRow({ .rowRect = rect, .label = &triFreqSlider.label, .component = &triFreqSlider });

        layoutRow({ .rowRect = rect, .component = &triMoreFcButton });
        layoutRow({ .rowRect = rect, .label = &triPeakSlider.label, .component = &triPeakSlider });
        layoutRowThreeComps({ .rect = rect, .comp1 = &triSetSawDown, .comp2 = &triSetTri, .comp3 = &triSetSawUp });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case PeakEnv:
        peakEnv.setCategoryVisible(true);
        peakEnv.layoutComponent(rect);
        break;
    default: {
        layoutRowCategory({ .rowRect = rect, .component = &noiseCat });

        const bool visible = noiseCat.isDetailVisible();

        noiseMoreFcButton.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &noiseMoreFcButton });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    }
}

// ---------------------------------------------------------------- 区分のファイル
void GuiComponentOpSsgWave::importFile(const juce::String& kind, std::function<void(const juce::File&)> apply)
{
    if (paramDir == nullptr) return;

    // 一覧から選ぶ画面を出す。読めるのはこの区分だけ
    ctx.editor.openParamBrowser(*paramDir, { kind },
        [this, apply](const juce::File& file) {
            if (!file.existsAsFile()) return;

            *paramDir = file.getParentDirectory().getFullPathName();

            apply(file);
        });
}

void GuiComponentOpSsgWave::exportFile(const juce::String& kind, const juce::String& extension, std::function<void(const juce::File&)> write)
{
    if (paramDir == nullptr) return;

    ctx.editor.openParamBrowserToSave(*paramDir, { kind }, extension,
        [this, write](const juce::File& file) {
            if (file == juce::File{}) return;

            *paramDir = file.getParentDirectory().getFullPathName();

            write(file);
        });
}

// FORM。鍵は SSG チャンネルの TONE/NOISE のファイルと同じ (wave と noiseOnNote を足してある)
void GuiComponentOpSsgWave::readForm(const Io::ParamReader& r)
{
    waveSelector.setSelectedItemIndex(r.getInt("wave", waveSelector.getSelectedItemIndex()), juce::sendNotification);
    toneSlider.setValue(r.getFloat("tone", (float)toneSlider.getValue()), juce::sendNotification);
    noiseSlider.setValue(r.getFloat("noise", (float)noiseSlider.getValue()), juce::sendNotification);
    noiseFreqSlider.setValue(r.getFloat("noiseFreq", (float)noiseFreqSlider.getValue()), juce::sendNotification);
    toneNoiseValue.readParams(r);
    noiseOnNoteButton.setToggleState(r.getBool("noiseOnNote", noiseOnNoteButton.getToggleState()), juce::sendNotification);
    mixSlider.setValue(r.getFloat("mix", (float)mixSlider.getValue()), juce::sendNotification);
}

void GuiComponentOpSsgWave::writeForm(Io::ParamWriter& w)
{
    w.set("wave", waveSelector.getSelectedItemIndex());
    w.set("tone", (float)toneSlider.getValue());
    w.set("noise", (float)noiseSlider.getValue());
    w.set("noiseFreq", (float)noiseFreqSlider.getValue());
    toneNoiseValue.writeParams(w);
    w.set("noiseOnNote", noiseOnNoteButton.getToggleState());
    w.set("mix", (float)mixSlider.getValue());
}

void GuiComponentOpSsgWave::readOptional(const Io::ParamReader& r)
{
    speedSlider.setValue(r.getFloat("speed", (float)speedSlider.getValue()), juce::sendNotification);
    waveHold.readParams(r);
}

void GuiComponentOpSsgWave::writeOptional(Io::ParamWriter& w)
{
    w.set("speed", (float)speedSlider.getValue());
    waveHold.writeParams(w);
}

// DUTY。鍵は SSG チャンネルのパラメータファイルと同じ
void GuiComponentOpSsgWave::readDuty(const Io::ParamReader& r)
{
    dutyModeSelector.setSelectedItemIndex(r.getInt("dutyMode", dutyModeSelector.getSelectedItemIndex()), juce::sendNotification);
    dutyPresetSelector.setSelectedItemIndex(r.getInt("dutyPreset", dutyPresetSelector.getSelectedItemIndex()), juce::sendNotification);
    dutyVarSlider.setValue(r.getFloat("dutyVar", (float)dutyVarSlider.getValue()), juce::sendNotification);
    dutyInvertButton.setToggleState(r.getBool("dutyInvert", dutyInvertButton.getToggleState()), juce::sendNotification);
    dutyFcButton.setToggleState(r.getBool("dutyFc", dutyFcButton.getToggleState()), juce::sendNotification);
    dutyFcFlucSlider.setValue(r.getFloat("dutyFcFluc", (float)dutyFcFlucSlider.getValue()), juce::sendNotification);
    dutyMoreFcButton.setToggleState(r.getBool("dutyMoreFc", false), juce::sendNotification);
    dutyMoreNesButton.setToggleState(r.getBool("dutyMoreNes", false), juce::sendNotification);
    dutyMoreSsgButton.setToggleState(r.getBool("dutyMoreSsg", false), juce::sendNotification);
}

void GuiComponentOpSsgWave::writeDuty(Io::ParamWriter& w)
{
    w.set("dutyMode", dutyModeSelector.getSelectedItemIndex());
    w.set("dutyPreset", dutyPresetSelector.getSelectedItemIndex());
    w.set("dutyVar", (float)dutyVarSlider.getValue());
    w.set("dutyInvert", dutyInvertButton.getToggleState());
    w.set("dutyFc", dutyFcButton.getToggleState());
    w.set("dutyFcFluc", (float)dutyFcFlucSlider.getValue());
    w.set("dutyMoreFc", dutyMoreFcButton.getToggleState());
    w.set("dutyMoreNes", dutyMoreNesButton.getToggleState());
    w.set("dutyMoreSsg", dutyMoreSsgButton.getToggleState());
}

void GuiComponentOpSsgWave::readTri(const Io::ParamReader& r)
{
    triKeyTrackButton.setToggleState(r.getBool("triKeyTrack", triKeyTrackButton.getToggleState()), juce::sendNotification);
    triFreqSlider.setValue(r.getFloat("triFreq", (float)triFreqSlider.getValue()), juce::sendNotification);
    triPeakSlider.setValue(r.getFloat("triPeak", (float)triPeakSlider.getValue()), juce::sendNotification);
    triMoreFcButton.setToggleState(r.getBool("triMoreFc", false), juce::sendNotification);
}

void GuiComponentOpSsgWave::writeTri(Io::ParamWriter& w)
{
    w.set("triKeyTrack", triKeyTrackButton.getToggleState());
    w.set("triFreq", (float)triFreqSlider.getValue());
    w.set("triPeak", (float)triPeakSlider.getValue());
    w.set("triMoreFc", triMoreFcButton.getToggleState());
}

void GuiComponentOpSsgWave::readNoise(const Io::ParamReader& r)
{
    noiseMoreFcButton.setToggleState(r.getBool("noiseMoreFc", false), juce::sendNotification);
}

void GuiComponentOpSsgWave::writeNoise(Io::ParamWriter& w)
{
    w.set("noiseMoreFc", noiseMoreFcButton.getToggleState());
}

// ---------------------------------------------------------------- オペレーターのファイル
void GuiComponentOpSsgWave::readParams(const Io::ParamReader& reader)
{
    // 4.5.0 より前のファイルには無い。無ければ今の値のまま
    if (!reader.keys().contains(opFileKey)) return;

    const auto r = reader.child(opFileKey);

    readForm(r);
    readOptional(r);
    readDuty(r);
    readTri(r);
    readNoise(r);

    dutyEnv.readParams(r, "dutyEnv");
    peakEnv.readParams(r, "peakEnv");
}

void GuiComponentOpSsgWave::writeParams(Io::ParamWriter& writer)
{
    auto w = writer.child(opFileKey);

    writeForm(w);
    writeOptional(w);
    writeDuty(w);
    writeTri(w);
    writeNoise(w);

    dutyEnv.writeParams(w, "dutyEnv");
    peakEnv.writeParams(w, "peakEnv");
}

// ---------------------------------------------------------------- プレビュー
FmSsgWaveParams GuiComponentOpSsgWave::paramsOf(juce::AudioProcessorValueTreeState& apvts, const juce::String& code)
{
    PrPtrsFmSsgWave ptrs;

    PrHelper::setupOpSsgWavePtrs(apvts, code, ptrs);

    FmSsgWaveParams params;

    PrHelper::applyOpSsgWave(ptrs, params);

    return params;
}
