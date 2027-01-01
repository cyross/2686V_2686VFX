#include <vector>

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "./GuiSsg.h"
#include "Shared/Core/Processor/ProcessorValueEnv.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat ssgFormat{ "ssg", 1 };
	const Io::ParamFormat qualityFormat{ "quality", 1 };
	const Io::ParamFormat toneNoiseFormat{ "toneNoise", 1 };
}

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Core/Processor/ProcessorHelper.h"
#include "Shared/Processor/Ssg/ProcessorSsgKeys.h"
#include "Shared/Processor/Ssg/ProcessorSsgValues.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiSsgValues.h"
#include "Shared/Gui/Const/GuiSsgText.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "../../Core/Gui/GuiPluginContext.h"

static std::vector<SelectItem> ssgPrItems = {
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

static std::vector<SelectItem> ssgWsItems = {
    {.name = "0: Pulse(Rect)",    .value = 1 },
    {.name = "1: Triangle / Saw", .value = 2 },
};

static std::vector<SelectItem> ssgDmItems = {
    {.name = "0: Preset Ratio",      .value = 1 },
    {.name = "1: Variable (Slider)", .value = 2 },
};

void GuiSsg::setup()
{
    p_curveCore = pluginOf(ctx).getCurveCore();

    const juce::String code = SsgPrKey::prefix;
    int tabOrder = 1;

    mainGroup.setup(*this, SsgGuiText::Group::mainGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    optionalCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Category::optional, .enableChangeDetailVisible = true });

    speedSlider.setup(GuiSlider::Config{ .parent = mainGroup.contentCanvas, .id = code + CPK::speed, .title = "SPEED", .isReset = true });
    speedSlider.setWantsKeyboardFocus(true);
    speedSlider.setExplicitFocusOrder(++tabOrder);

    // ホールドと部分再生。止まったときの値は音量の倍率。
    waveHold.setupComponent(mainGroup.contentCanvas, code, tabOrder, WaveHoldUnit::Level);

    optSpeedSeparator.setupComponent(mainGroup.contentCanvas);

    formCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Category::form, .detailVisible = true, .enableChangeDetailVisible = true });

    // CHIP DAC (実機の DAC を通す) の行も置く
    qualityComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, true);

    fixComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, "-> 440", 440);

    unisonComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    ampEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    pitchEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::pitchAdsr + CPK::bypass, SsgGuiText::PitchAdsr::bypass);


    ssgSwEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwEnv256 + CPK::bypass, SsgGuiText::SsgSwEnv256::bypass);

    ssgSwPEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwPEnv256 + CPK::bypass, SsgGuiText::SsgSwPEnv256::bypass);

    // SSG チャンネル自身の機能なのでハード扱いにする
    ssgHwEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, GuiColor::Category::HwBg);
    ssgHwPEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    modComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ampModComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    mulDetuneComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    hwEnvCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Category::hwEnv, .enableChangeDetailVisible = true });

    lfo.setupComponent(
        mainGroup.contentCanvas,
        code,
        tabOrder
    );

    midiComponent.setupComponent(mainGroup.contentCanvas, tabOrder);

    // EDIT。Level -> All Ch などは UTILITY からここへ移した
    editComponent.setupComponent({
        .parent = mainGroup.contentCanvas,
        .code = code,
        .setMovedVisible = [this](bool visible) {
            broadcastLevelButton.setVisible(visible);
            },
        .layoutMoved = [this](juce::Rectangle<int>& r) {
            layoutMain({ .mainRect = r, .component = &broadcastLevelButton });
            },
        }, tabOrder);

    // 大区分。音量と音程にかかわる区分を、それぞれまとめて畳めるようにする。
    // 最初は閉じておく。
    ampMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::ampEnv, .enableChangeDetailVisible = true });
    pitchMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::pitchEnv, .enableChangeDetailVisible = true });

    // [[TAP SEQUENCER]]
    tapMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::tapSeq, .enableChangeDetailVisible = true });
    tapAmpSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapAmpSeq.category().onImport = [this] { tapAmpSeq.importParams(); };
    tapAmpSeq.category().onExport = [this] { tapAmpSeq.exportParams(); };
    tapPitchSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapPitchSeq.category().onImport = [this] { tapPitchSeq.importParams(); };
    tapPitchSeq.category().onExport = [this] { tapPitchSeq.exportParams(); };
    tapParamSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapParamSeq.category().onImport = [this] { tapParamSeq.importParams(); };
    tapParamSeq.category().onExport = [this] { tapParamSeq.exportParams(); };

    // [[PARAM ENV]] の大区分。チャンネルの PARAM ENV[256] (4.3.0)
    paramEnvMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::paramEnv, .enableChangeDetailVisible = true });
    paramEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder, ParamEnv::keys().enable, "Enable", true);
    paramEnv.category().onImport = [this] { paramEnv.importParams(); };
    paramEnv.category().onExport = [this] { paramEnv.exportParams(); };

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Category::util, .enableChangeDetailVisible = true });
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    ieToneNoise.setupComponent(mainGroup.contentCanvas, tabOrder, "Tone/Noise");
    ieToneNoise.onClickImport = [this] { importToneNoiseParam(); };
    ieToneNoise.onClickExport = [this] { exportToneNoiseParam(); };

    ieLfo.setupComponentFor(mainGroup.contentCanvas, tabOrder, "LFO", lfo);

    ieDetune.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Detune", mulDetuneComponent);

    ieAmpEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Env", ampEnvComponent);

    iePitchEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Pitch Env", pitchEnvComponent);

    ieSsgHwEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW Env", ssgHwEnvComponent);
    ieSsgHwPEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv", ssgHwPEnvComponent);
    ieWtMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Modulation", modComponent);
    ieWtAmpMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Mod", ampModComponent);


    ieSsgSwEnv256.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW E256", ssgSwEnv256Component);

    ieSsgSwPEnv256.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW P256", ssgSwPEnv256Component);

    ieUnison.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Unison", unisonComponent);

    ieQuality.setupComponent(mainGroup.contentCanvas, tabOrder, "Quality");
    ieQuality.onClickImport = [this] { importQualityParam(); };
    ieQuality.onClickExport = [this] { exportQualityParam(); };

    ieChParam.setupComponent(mainGroup.contentCanvas, tabOrder, "CH Params");
    ieChParam.onClickImport = [this] { importChParam(); };
    ieChParam.onClickExport = [this] { exportChParam(); };

    // 区分の見出しの右クリックの IMPORT / EXPORT を、UTILITY の [IM] / [EX] とつなぐ。
    // 部品ごと渡したもの (setupComponentFor) は、そこでつないである。
    ieQuality.bindCategory(qualityComponent.category());
    ieToneNoise.bindCategory(formCat);

    waveSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::ssgWaveform, .title = SsgGuiText::Ssg::Voice::form, .items = ssgWsItems, .isReset = true, .isResized = true });
    waveSelector.setWantsKeyboardFocus(true);
    waveSelector.setExplicitFocusOrder(++tabOrder);

    formSeparator.setupComponent(mainGroup.contentCanvas);

    toneSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Tn::tone, .title = SsgGuiText::Ssg::Voice::tone, .isReset = true });
    toneSlider.setWantsKeyboardFocus(true);
    toneSlider.setExplicitFocusOrder(++tabOrder);

    noiseSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Tn::noise, .title = SsgGuiText::Ssg::Voice::noise, .isReset = true });
    noiseSlider.setWantsKeyboardFocus(true);
    noiseSlider.setExplicitFocusOrder(++tabOrder);

    noiseFreqSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Tn::freq, .title = SsgGuiText::Ssg::Voice::noiseFreq, .isReset = true });
    noiseFreqSlider.setWantsKeyboardFocus(true);
    noiseFreqSlider.setExplicitFocusOrder(++tabOrder);

    // TONE / NOISE を実機の設定値で決める。NOISE の VALUE を入れると N.FREQ は止まる
    toneNoiseValue.setupComponent(mainGroup.contentCanvas, code, tabOrder, &noiseFreqSlider);

    noiseOnNoteButton.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Tn::nON, .title = SsgGuiText::Ssg::Voice::noiseOnNote, .isReset = true });
    noiseOnNoteButton.setWantsKeyboardFocus(true);
    noiseOnNoteButton.setExplicitFocusOrder(++tabOrder);

    // 初期状態反映
    mixSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Tn::mix , .title = SsgGuiText::Ssg::Voice::mix, .isReset = true });
    mixSlider.setWantsKeyboardFocus(true);
    mixSlider.setExplicitFocusOrder(++tabOrder);

    mixSetTone.setup({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Ssg::Voice::tone, .isReset = false, .isResized = false });
    mixSetTone.setWantsKeyboardFocus(true);
    mixSetTone.setExplicitFocusOrder(++tabOrder);
    mixSetTone.onClick = [this] { mixSlider.setValue(0.0, juce::sendNotification); };

    mixSetMix.setup({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Ssg::Voice::mix, .isReset = false, .isResized = false });
    mixSetMix.setWantsKeyboardFocus(true);
    mixSetMix.setExplicitFocusOrder(++tabOrder);
    mixSetMix.onClick = [this] { mixSlider.setValue(0.5, juce::sendNotification); };

    mixSetNoise.setup({ .parent = mainGroup.contentCanvas, .title = SsgGuiText::Ssg::Voice::noise, .isReset = false, .isResized = false });
    mixSetNoise.setWantsKeyboardFocus(true);
    mixSetNoise.setExplicitFocusOrder(++tabOrder);
    mixSetNoise.onClick = [this] { mixSlider.setValue(1.0, juce::sendNotification); };

    // Duty Controls Setup
    dutyGroup.setup(*this, SsgGuiText::Group::ssgDuty);

    dutyModeSelector.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::mode, .title = SsgGuiText::Ssg::Duty::mode, .items = ssgDmItems, .isReset = true, .isResized = true });
    dutyModeSelector.setWantsKeyboardFocus(true);
    dutyModeSelector.setExplicitFocusOrder(++tabOrder);

    dutyPresetSelector.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::preset, .title = SsgGuiText::Ssg::Duty::preset, .items = ssgPrItems, .isReset = true, .isResized = true });
    dutyPresetSelector.setWantsKeyboardFocus(true);
    dutyPresetSelector.setExplicitFocusOrder(++tabOrder);

    dutyVarSlider.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::var, .title = SsgGuiText::Ssg::Duty::var, .isReset = true });
    dutyVarSlider.setWantsKeyboardFocus(true);
    dutyVarSlider.setExplicitFocusOrder(++tabOrder);

    dutyFcButton.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::fc, .title = SsgGuiText::Ssg::Duty::fc, .isReset = true });
    dutyFcButton.setWantsKeyboardFocus(true);
    dutyFcButton.setExplicitFocusOrder(++tabOrder);

    dutyFcFlucSlider.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::fcFluc, .title = SsgGuiText::Ssg::Duty::fcFluc, .isReset = true });
    dutyFcFlucSlider.setWantsKeyboardFocus(true);
    dutyFcFlucSlider.setExplicitFocusOrder(++tabOrder);

    dutyMoreFcButton.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::moreFc, .title = SsgGuiText::Ssg::Duty::moreFc, .isReset = true });
    dutyMoreFcButton.setWantsKeyboardFocus(true);
    dutyMoreFcButton.setExplicitFocusOrder(++tabOrder);

    dutyMoreNesButton.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::moreNes, .title = SsgGuiText::Ssg::Duty::moreNes, .isReset = true });
    dutyMoreNesButton.setWantsKeyboardFocus(true);
    dutyMoreNesButton.setExplicitFocusOrder(++tabOrder);

    // 入れているあいだはデューティ比 50% に決まるので、DUTY の設定を薄くする (並べ直しで)
    dutyMoreSsgButton.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::moreSsg, .title = SsgGuiText::Ssg::Duty::moreSsg, .isReset = true, .isResized = true });
    dutyMoreSsgButton.setWantsKeyboardFocus(true);
    dutyMoreSsgButton.setExplicitFocusOrder(++tabOrder);

    // FC Mode / More Real FC / More Real NES / More Real SSG は 1 つだけ入る。入れたときに残りを切る。
    // すべて切るのはかまわない。
    // setup が入れた onClick (isResized の並べ直し) は消さずに、先に呼ぶ。
    auto makeExclusive = [this](GuiToggleButton& self, std::vector<GuiToggleButton*> others) {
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

    pulseInvCat.setupSwCategory({ .parent = dutyGroup.contentCanvas, .title = SsgGuiText::Category::invert });

    dutyInvertButton.setup({ .parent = dutyGroup.contentCanvas, .id = code + CPK::SsgDuty::inv, .title = SsgGuiText::Ssg::Duty::invert, .isReset = true });
    dutyInvertButton.setWantsKeyboardFocus(true);
    dutyInvertButton.setExplicitFocusOrder(++tabOrder);

    // DUTY RATIO ENVELOPE。グループの一番下
    dutyEnvComponent.setupComponent(dutyGroup.contentCanvas, code, tabOrder, ValueEnv::duty().keys.enable, "Enable", true);
    dutyEnvComponent.category().onImport = [this] { dutyEnvComponent.importParams(); };
    dutyEnvComponent.category().onExport = [this] { dutyEnvComponent.exportParams(); };

    triGroup.setup(*this, SsgGuiText::Group::ssgTri);

    triKeyTrackButton.setup({ .parent = triGroup.contentCanvas, .id = code + CPK::SsgTri::keyTrk, .title = SsgGuiText::Ssg::Tri::keyTrack, .isReset = true, .isResized = true });
    triKeyTrackButton.setWantsKeyboardFocus(true);
    triKeyTrackButton.setExplicitFocusOrder(++tabOrder);

    triFreqSlider.setup({ .parent = triGroup.contentCanvas, .id = code + CPK::SsgTri::freq, .title = SsgGuiText::Ssg::Tri::manualFreq, .isReset = true });
    triFreqSlider.setWantsKeyboardFocus(true);
    triFreqSlider.setExplicitFocusOrder(++tabOrder);

    // 入れているあいだは PEAK を使わないので、PEAK の区分を薄くする (並べ直しで)
    triMoreFcButton.setup({ .parent = triGroup.contentCanvas, .id = code + CPK::SsgTri::moreFc, .title = SsgGuiText::Ssg::Tri::moreFc, .isReset = true, .isResized = true });
    triMoreFcButton.setWantsKeyboardFocus(true);
    triMoreFcButton.setExplicitFocusOrder(++tabOrder);

    triPeakCat.setupSwCategory({ .parent = triGroup.contentCanvas, .title = SsgGuiText::Category::peak });

    triPeakSlider.setup({ .parent = triGroup.contentCanvas, .id = code + CPK::SsgTri::peak, .title = SsgGuiText::Ssg::Tri::peak, .isReset = true });
    triPeakSlider.setWantsKeyboardFocus(true);
    triPeakSlider.setExplicitFocusOrder(++tabOrder);

    triSetSawDown.setup({ .parent = triGroup.contentCanvas, .title = SsgGuiText::Ssg::Tri::peakTo00, .isReset = false, .isResized = false });
    triSetSawDown.setWantsKeyboardFocus(true);
    triSetSawDown.setExplicitFocusOrder(++tabOrder);
    triSetSawDown.onClick = [this] { triPeakSlider.setValue(0.0, juce::sendNotification); };

    triSetTri.setup({ .parent = triGroup.contentCanvas, .title = SsgGuiText::Ssg::Tri::peakTo05, .isReset = false, .isResized = false });
    triSetTri.setWantsKeyboardFocus(true);
    triSetTri.setExplicitFocusOrder(++tabOrder);
    triSetTri.onClick = [this] { triPeakSlider.setValue(0.5, juce::sendNotification); };

    triSetSawUp.setup({ .parent = triGroup.contentCanvas, .title = SsgGuiText::Ssg::Tri::peakTo10, .isReset = false, .isResized = false });
    triSetSawUp.setWantsKeyboardFocus(true);
    triSetSawUp.setExplicitFocusOrder(++tabOrder);
    triSetSawUp.onClick = [this] { triPeakSlider.setValue(1.0, juce::sendNotification); };

    // PEAK RATIO ENVELOPE。グループの一番下
    peakEnvComponent.setupComponent(triGroup.contentCanvas, code, tabOrder, ValueEnv::peak().keys.enable, "Enable", true);
    peakEnvComponent.category().onImport = [this] { peakEnvComponent.importParams(); };
    peakEnvComponent.category().onExport = [this] { peakEnvComponent.exportParams(); };

    // NOISE (4.3.0)。波形のグループの下半分
    noiseGroup.setup(*this, SsgGuiText::Group::ssgNoise);

    noiseMoreFcButton.setup({ .parent = noiseGroup.contentCanvas, .id = code + CPK::SsgNoise::moreFc, .title = SsgGuiText::Ssg::Noise::moreFc, .isReset = true });
    noiseMoreFcButton.setWantsKeyboardFocus(true);
    noiseMoreFcButton.setExplicitFocusOrder(++tabOrder);

    setupGraph();
    updateGraph();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiSsg::layout(juce::Rectangle<int> content)
{
    juce::String code = SsgPrKey::prefix;
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(SsgGuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(SsgGuiValue::Group::Padding::width, SsgGuiValue::Group::Padding::height);
    mmRect.removeFromTop(SsgGuiValue::Group::TitlePaddingTop);

    presetName.layoutComponent(mmRect);

    // グラフ用の区画を確保
    layoutGraph(mmRect);
    updateGraph();

    // 固定ヘッダーを配置して残った「mmRect」を、Viewportの領域としてセットする
    // (mainArea の左上座標を引いて、グループ内での相対座標に変換しています)
    mainGroup.setViewportCustomBounds(mmRect.translated(-mainArea.getX(), -mainArea.getY()));

    // キャンバスの中身のレイアウトは常に Y=0 からスタートさせる
    juce::Rectangle<int> mRect(0, 0, mainGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    levelComponent.layoutComponent(mRect);

    layoutFormCat(mRect);

    layoutOptionalCat(mRect);

    // [[AMP ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool ampOpen = layoutMajorCategory(ampMajorCat, mRect, true);

    ampEnvComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv));
    ampEnvComponent.layoutComponent(mRect);
    ssgHwEnvComponent.setCategoryVisible(ampOpen);
    ssgHwEnvComponent.layoutComponent(mRect);
    ssgSwEnv256Component.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256));
    ssgSwEnv256Component.layoutComponent(mRect);
    ampModComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod));
    ampModComponent.layoutComponent(mRect);

    ampMajorCat.endMajor(mRect);

    // [[PITCH ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool pitchOpen = layoutMajorCategory(pitchMajorCat, mRect,
        pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)
        || pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod));

    pitchEnvComponent.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv));
    pitchEnvComponent.layoutComponent(mRect);
    ssgHwPEnvComponent.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv));
    ssgHwPEnvComponent.layoutComponent(mRect);
    ssgSwPEnv256Component.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256));
    ssgSwPEnv256Component.layoutComponent(mRect);
    modComponent.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod));
    modComponent.layoutComponent(mRect);

    pitchMajorCat.endMajor(mRect);

    // [[PARAM ENV]] の大区分。チャンネルの PARAM ENV[256] (4.3.0)
    const bool paramEnvOpen = layoutMajorCategory(paramEnvMajorCat, mRect, pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv));

    paramEnv.setCategoryVisible(paramEnvOpen && pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv));
    paramEnv.layoutComponent(mRect);

    paramEnvMajorCat.endMajor(mRect);

    // [[TAP SEQUENCER]] の大区分。鍵を押すたびに段を進めて音量・音程を補正する
    const bool tapOpen = layoutMajorCategory(tapMajorCat, mRect, pluginOf(ctx).isSimpleShown(SimpleView::TapSeq) || pluginOf(ctx).isSimpleShown(SimpleView::TapParam));

    tapAmpSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapSeq));
    tapAmpSeq.layoutComponent(mRect);
    tapPitchSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapSeq));
    tapPitchSeq.layoutComponent(mRect);
    tapParamSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapParam));
    tapParamSeq.layoutComponent(mRect);

    tapMajorCat.endMajor(mRect);

    lfo.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Lfo));
    lfo.layoutComponent(mRect);

    mulDetuneComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::MulDet));
    mulDetuneComponent.layoutComponent(mRect);

    fixComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Fix));
    fixComponent.layoutComponent(mRect);

    unisonComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Unison));
    unisonComponent.layoutComponent(mRect);

    layoutQualityCat(mRect);

    midiComponent.layoutComponent(mRect);

    editComponent.layoutComponent(mRect);

    layoutUtilityCat(mRect);

    int usedHeight = CoreGuiValue::Canvas::layoutHeight - mRect.getHeight();

    // 下部の余白を足して、キャンバスの最終的な高さをセット
    mainGroup.setContentHeight(usedHeight + 20);

    auto paramArea = pageArea.removeFromLeft(SsgGuiValue::ParamGroup::width);

    // Wave Group
    float waveParam = *pluginOf(ctx).apvts.getRawParameterValue(code + CPK::ssgWaveform);
    int waveMode = PrHelper::floatToBoolToInt(waveParam);
    // 一番下に段の数で伸びるエンベロープを持つので、欄の下まで使って中を縦に送る
    auto waveArea = paramArea;

    // 下半分は NOISE グループ (4.3.0)
    auto noiseArea = waveArea.removeFromBottom(waveArea.getHeight() / 2);

    // 送る中身の高さを決めるための仮の長さ
    constexpr int canvasHeight = CoreGuiValue::Canvas::layoutHeight;

    if (waveMode == 0) // Pulse
    {
        dutyGroup.setVisible(true);
        triGroup.setVisible(false);

        triKeyTrackButton.setVisible(false);
        triMoreFcButton.setVisible(false);
        triPeakSlider.setVisibleWithLabel(false);
        triFreqSlider.setVisibleWithLabel(false);
        triSetSawDown.setVisible(false);
        triSetTri.setVisible(false);
        triSetSawUp.setVisible(false);

        dutyModeSelector.setVisibleWithLabel(true);
        dutyVarSlider.setVisibleWithLabel(true);
        dutyFcButton.setVisible(true);
        dutyFcFlucSlider.setVisibleWithLabel(true);
        dutyMoreFcButton.setVisible(true);
        dutyMoreNesButton.setVisible(true);
        dutyMoreSsgButton.setVisible(true);
        dutyInvertButton.setVisible(true);

        // More Real SSG はデューティ比 50% に決まるので、DUTY の設定は効かない
        const bool ssgReal = dutyMoreSsgButton.getToggleState();

        dutyModeSelector.setEnabledWithLabel(!ssgReal);
        dutyPresetSelector.setEnabledWithLabel(!ssgReal);
        dutyVarSlider.setEnabledWithLabel(!ssgReal);
        dutyInvertButton.setEnabled(!ssgReal);
        dutyEnvComponent.setEnabled(!ssgReal);

        dutyGroup.setBounds(waveArea);

        // 中身は送る板 (contentCanvas) の上に並べる。板はグループの枠から 4 だけ内側にある
        auto dRect = juce::Rectangle<int>(0, 0, dutyGroup.getContentWidth(), canvasHeight).reduced(SsgGuiValue::Group::Padding::width - 4, 0);

        layoutRow({ .rowRect = dRect, .label = &dutyModeSelector.label, .component = &dutyModeSelector });

        float dutyModeVal = *pluginOf(ctx).apvts.getRawParameterValue(code + CPK::SsgDuty::mode);
        if (dutyModeVal < 0.5f) {
            dutyPresetSelector.setVisibleWithLabel(true);
            dutyVarSlider.setVisibleWithLabel(false);
            layoutRow({ .rowRect = dRect, .label = &dutyPresetSelector.label, .component = &dutyPresetSelector, });
        }
        else {
            dutyPresetSelector.setVisibleWithLabel(false);
            dutyVarSlider.setVisibleWithLabel(true);
            layoutRow({ .rowRect = dRect, .label = &dutyVarSlider.label, .component = &dutyVarSlider, });
        }

        layoutRow({ .rowRect = dRect, .component = &dutyFcButton });
        layoutRow({ .rowRect = dRect, .label = &dutyFcFlucSlider.label, .component = &dutyFcFlucSlider, });
        layoutRow({ .rowRect = dRect, .component = &dutyMoreFcButton });
        layoutRow({ .rowRect = dRect, .component = &dutyMoreNesButton });
        layoutRow({ .rowRect = dRect, .component = &dutyMoreSsgButton });

        layoutRow({ .rowRect = dRect, .component = &dutyInvertButton });

        dutyEnvComponent.setCategoryVisible(true);
        dutyEnvComponent.layoutComponent(dRect);

        dutyGroup.setContentHeight(canvasHeight - dRect.getHeight() + SsgGuiValue::Group::Padding::height);
    }
    else // Triangle
    {
        dutyGroup.setVisible(false);
        triGroup.setVisible(true);

        dutyModeSelector.setVisibleWithLabel(false);
        dutyInvertButton.setVisible(false);
        dutyPresetSelector.setVisibleWithLabel(false);
        dutyFcButton.setVisible(false);
        dutyFcFlucSlider.setVisibleWithLabel(false);
        dutyMoreFcButton.setVisible(false);
        dutyMoreNesButton.setVisible(false);
        dutyMoreSsgButton.setVisible(false);
        dutyVarSlider.setVisibleWithLabel(false);

        triKeyTrackButton.setVisible(true);
        triMoreFcButton.setVisible(true);
        triFreqSlider.setVisibleWithLabel(true);
        triPeakSlider.setVisibleWithLabel(true);
        triSetSawDown.setVisible(true);
        triSetTri.setVisible(true);
        triSetSawUp.setVisible(true);

        triGroup.setBounds(waveArea);

        auto tRect = juce::Rectangle<int>(0, 0, triGroup.getContentWidth(), canvasHeight).reduced(SsgGuiValue::Group::Padding::width - 4, 0);

        layoutRow({ .rowRect = tRect, .component = &triKeyTrackButton });

        bool isKeyTrack = triKeyTrackButton.getToggleState();
        triFreqSlider.setVisibleWithLabel(!isKeyTrack);

        if (!isKeyTrack) {
            layoutRow({ .rowRect = tRect, .label = &triFreqSlider.label, .component = &triFreqSlider, });
        }
        else
        {
            tRect.removeFromTop(SsgGuiValue::Category::paddingTop);
        }

        layoutRow({ .rowRect = tRect, .component = &triMoreFcButton });

        // More Real FC は 2A03 の三角波なので、PEAK (と PEAK RATIO ENV) は効かない
        const bool triFc = triMoreFcButton.getToggleState();

        triPeakSlider.setEnabledWithLabel(!triFc);
        triSetSawDown.setEnabled(!triFc);
        triSetTri.setEnabled(!triFc);
        triSetSawUp.setEnabled(!triFc);
        peakEnvComponent.setEnabled(!triFc);

        layoutRow({ .rowRect = tRect, .label = &triPeakSlider.label, .component = &triPeakSlider });
        layoutRowThreeComps({ .rect = tRect, .comp1 = &triSetSawDown, .comp2 = &triSetTri, .comp3 = &triSetSawUp });

        peakEnvComponent.setCategoryVisible(true);
        peakEnvComponent.layoutComponent(tRect);

        triGroup.setContentHeight(canvasHeight - tRect.getHeight() + SsgGuiValue::Group::Padding::height);
    }

    // NOISE (4.3.0)
    noiseGroup.setBounds(noiseArea);

    auto nRect = juce::Rectangle<int>(0, 0, noiseGroup.getContentWidth(), canvasHeight).reduced(SsgGuiValue::Group::Padding::width - 4, 0);

    layoutRow({ .rowRect = nRect, .component = &noiseMoreFcButton });

    noiseGroup.setContentHeight(canvasHeight - nRect.getHeight() + SsgGuiValue::Group::Padding::height);
}

void GuiSsg::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

void GuiSsg::initParams()
{
    pluginOf(ctx).initParams("SSG_");
}

// OPTIONAL。区分そのものを v3.3.0 で足した。
//
// いまは再生速度だけだが、この先もここへ足していく。
void GuiSsg::layoutOptionalCat(juce::Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .component = &optionalCat });

    bool visible = optionalCat.isDetailVisible();

    speedSlider.setVisibleWithLabel(visible);
    waveHold.setVisibles(visible);
    waveHold.setEnables(visible);
    optSpeedSeparator.setVisible(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &speedSlider.label, .component = &speedSlider });

        // ホールドと部分再生
        waveHold.layoutComponent(rect);

        optSpeedSeparator.layoutComponent(rect);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiSsg::layoutFormCat(Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .component = &formCat });

    bool visible = formCat.isDetailVisible();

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

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &waveSelector.label, .component = &waveSelector, });
        formSeparator.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .label = &toneSlider.label, .component = &toneSlider, });
        layoutMain({ .mainRect = rect, .label = &noiseSlider.label, .component = &noiseSlider });
        layoutMain({ .mainRect = rect, .label = &noiseFreqSlider.label, .component = &noiseFreqSlider });
        toneNoiseValue.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .component = &noiseOnNoteButton, });
        layoutMain({ .mainRect = rect, .label = &mixSlider.label, .component = &mixSlider });
        layoutMainThreeComps({ .rect = rect, .comp1 = &mixSetTone, .comp2 = &mixSetMix, .comp3 = &mixSetNoise, .paddingBottom = 0 });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiSsg::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityComponent.layoutComponent(rect);
}

void GuiSsg::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool chIeShown = visible && chIeToggle.isShown();
    chIeToggle.setVisible(visible);


    ieToneNoise.setVisible(chIeShown);
    ieLfo.setVisible(chIeShown);
    ieDetune.setVisible(chIeShown);
    ieAmpEnv.setVisible(chIeShown);
    iePitchEnv.setVisible(chIeShown);
    ieSsgHwEnv.setVisible(chIeShown);
    ieSsgHwPEnv.setVisible(chIeShown);
    ieWtMod.setVisible(chIeShown);
    ieWtAmpMod.setVisible(chIeShown);
    ieSsgSwEnv256.setVisible(chIeShown);
    ieSsgSwPEnv256.setVisible(chIeShown);
    ieUnison.setVisible(chIeShown);
    ieQuality.setVisible(chIeShown);
    ieChParam.setVisible(chIeShown);

    if (visible)
    {
        // 出し入れのボタンは中身の上
        chIeToggle.layoutComponent(rect);

        if (chIeShown) {
            ieToneNoise.layoutComponent(rect);
            rect.removeFromTop(4);
            ieLfo.layoutComponent(rect);
            rect.removeFromTop(4);
            ieAmpEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            iePitchEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgHwEnv.layoutComponent(rect);
            ieSsgHwPEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieWtMod.layoutComponent(rect);
            ieWtAmpMod.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwPEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieDetune.layoutComponent(rect);
            rect.removeFromTop(4);
            ieUnison.layoutComponent(rect);
            rect.removeFromTop(4);
            ieQuality.layoutComponent(rect);
            rect.removeFromTop(4);
            ieChParam.layoutComponent(rect);
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiSsg::setupGraph()
{
    addAndMakeVisible(&graph); // グラフを追加

    // 4.0.0: 横方向の拡大 (x1〜x32、ホイール、右ボタンで送る)
    graph.setZoomable(true);

    graphBtnAmp.setup({ .parent = *this, .title = "AMP", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnAmp.setToggleState(true, juce::dontSendNotification); // デフォルトON
    graphBtnAmp.onClick = [this] { setGraphMode(GraphMode::Amp); };

    graphBtnPitch.setup({ .parent = *this, .title = "PIT", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnPitch.onClick = [this] { setGraphMode(GraphMode::Pitch); };


    graphBtnSsg256.setup({ .parent = *this, .title = "S256", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnSsg256.onClick = [this] { setGraphMode(GraphMode::SsgSw256); };

    graphBtnSsgP256.setup({ .parent = *this, .title = "P256", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnSsgP256.onClick = [this] { setGraphMode(GraphMode::SsgSwP256); };

    // PARAM ENV[256] (4.3.0)。鳴っている位置も出す
    graphBtnParam.setup({ .parent = *this, .title = "PRM", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnParam.onClick = [this] { setGraphMode(GraphMode::ParamEnv256); };

    auto repaintGraph = [this]() {
        if (this->isUpdatingGraph) return; // 既に更新中なら無視

        // 旗は必ず下ろす。途中で抜けたときに立ちっぱなしになると、
        // 以後グラフの更新が全部素通りしてしまうため。
        const juce::ScopedValueSetter<bool> guard(this->isUpdatingGraph, true);

        this->updateGraph();
        };

    ampEnvComponent.setupGraph(repaintGraph);
    paramEnv.setupGraph(repaintGraph);

    pitchEnvComponent.setupGraph(repaintGraph);


    ssgSwEnv256Component.setupGraph(repaintGraph);

    ssgSwPEnv256Component.setupGraph(repaintGraph);

    graphSeparator.setupComponent(*this);
}

void GuiSsg::setGraphMode(GraphMode mode)
{
    currentGraphMode = mode;

    // ラジオボタン的な排他制御
    graphBtnAmp.setToggleState(mode == GraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GraphMode::ParamEnv256, juce::dontSendNotification);

    // モードが変わったらグラフを描画し直す
    updateGraph();
}

void GuiSsg::layoutGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(SsgGuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    graphSeparator.layoutComponentBottom(mainArea);

    // そのうち下部20pxをボタンエリアにする
    auto btnArea = mainArea.removeFromBottom(SsgGuiValue::MainGroup::Graph::ButtonHeight);
    int btnWidth = btnArea.getWidth() / 5;

    graphBtnAmp.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnPitch.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnSsg256.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnSsgP256.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnParam.setBounds(btnArea);

    // 残りをグラフエリアにする
    graph.setBounds(mainArea);
}

// グラフを再計算して描画
void GuiSsg::updateGraph()
{
    GraphMode mode = currentGraphMode;

    // カーブモードが有効かどうかを判定
    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    bool isCurveMode = pluginOf(ctx).prCurve.getEnable();

    // =============================================================
    // Pitch Env
    // =============================================================
    if (mode == GraphMode::Pitch) {
        pitchEnvComponent.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // SSG SW Env 11
    // =============================================================
    else if (mode == GraphMode::SsgSw256) {
        ssgSwEnv256Component.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // SSG SW PEnv 11
    // =============================================================
    else if (mode == GraphMode::SsgSwP256) {
        ssgSwPEnv256Component.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // PARAM ENV[256] (4.3.0)
    // =============================================================
    else if (mode == GraphMode::ParamEnv256) {
        paramEnv.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // Amp Env
    // =============================================================
    else {
        ampEnvComponent.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
}

void GuiSsg::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiSsg::importToneNoiseParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultToneNoiseParamDir,
        { EditorGuiText::ParamBrowser::kindToneNoise },
        [this](const juce::File& file) { applyToneNoiseParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiSsg::applyToneNoiseParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(formCat, file, toneNoiseFormat.name);


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultToneNoiseParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingToneNoiseParams(lines, index);
        }

        Io::ParamWriter writer(toneNoiseFormat);

        writeToneNoiseParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, toneNoiseFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    toneSlider.setValue(reader->getFloat("tone", (float)toneSlider.getValue()), juce::sendNotification);
    noiseSlider.setValue(reader->getFloat("noise", (float)noiseSlider.getValue()), juce::sendNotification);
    noiseFreqSlider.setValue(reader->getFloat("noiseFreq", (float)noiseFreqSlider.getValue()), juce::sendNotification);
    toneNoiseValue.readParams(*reader);
    toneNoiseValue.readParams(*reader);
    mixSlider.setValue(reader->getFloat("mix", (float)mixSlider.getValue()), juce::sendNotification);
}

void GuiSsg::exportToneNoiseParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultToneNoiseParamDir,
        { EditorGuiText::ParamBrowser::kindToneNoise }, Io::Extension::ToneNoiseParam,
        [this](const juce::File& file) { writeToneNoiseParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiSsg::writeToneNoiseParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultToneNoiseParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(toneNoiseFormat);
    writeToneNoiseParams(writer);

    CategoryLabel::write(formCat, writer, file);
    writer.writeTo(file);
}

void GuiSsg::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiSsg::applyQualityParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(qualityComponent.category(), file, qualityFormat.name);


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingQualityParams(lines, index);
        }

        Io::ParamWriter writer(qualityFormat);

        writeQualityParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, qualityFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    qualityComponent.setBit(reader->getInt("bit", qualityComponent.getBit()));
    qualityComponent.setRate(reader->getInt("rate", qualityComponent.getRate()));
    qualityComponent.readOutputStage(*reader);
}

void GuiSsg::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality }, Io::Extension::QualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiSsg::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(qualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiSsg::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "SSG" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiSsg::applyChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingChParams(lines, index);
        }

        Io::ParamWriter writer(ssgFormat);

        presetName.clearCategoryLabels();
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, ssgFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    // Level
    levelComponent.readParams(*reader, "level");
    tapAmpSeq.readParams(*reader, "tapAmp");
    tapPitchSeq.readParams(*reader, "tapPitch");
    tapParamSeq.readParams(*reader, "tapParam");
    paramEnv.readParams(*reader, "paramEnv");
    speedSlider.setValue(reader->getFloat("speed", (float)speedSlider.getValue()), juce::sendNotification);
    waveHold.readParams(*reader);

    // Form / Tone / Noise
    waveSelector.setSelectedItemIndex(reader->getInt("wave", waveSelector.getSelectedItemIndex()), juce::sendNotification);
    toneSlider.setValue(reader->getFloat("tone", (float)toneSlider.getValue()), juce::sendNotification);
    noiseSlider.setValue(reader->getFloat("noise", (float)noiseSlider.getValue()), juce::sendNotification);
    noiseFreqSlider.setValue(reader->getFloat("noiseFreq", (float)noiseFreqSlider.getValue()), juce::sendNotification);
    noiseOnNoteButton.setToggleState(reader->getBool("noiseOnNote", noiseOnNoteButton.getToggleState()), juce::sendNotification);
    mixSlider.setValue(reader->getFloat("mix", (float)mixSlider.getValue()), juce::sendNotification);

    // Duty
    dutyModeSelector.setSelectedItemIndex(reader->getInt("dutyMode", dutyModeSelector.getSelectedItemIndex()), juce::sendNotification);
    dutyPresetSelector.setSelectedItemIndex(reader->getInt("dutyPreset", dutyPresetSelector.getSelectedItemIndex()), juce::sendNotification);
    dutyVarSlider.setValue(reader->getFloat("dutyVar", (float)dutyVarSlider.getValue()), juce::sendNotification);
    dutyInvertButton.setToggleState(reader->getBool("dutyInvert", dutyInvertButton.getToggleState()), juce::sendNotification);
    dutyFcButton.setToggleState(reader->getBool("dutyFc", dutyFcButton.getToggleState()), juce::sendNotification);
    dutyFcFlucSlider.setValue(reader->getFloat("dutyFcFluc", (float)dutyFcFlucSlider.getValue()), juce::sendNotification);
    // 4.0.0 で足した。古いファイルには無いので、無ければ切にする。
    dutyMoreFcButton.setToggleState(reader->getBool("dutyMoreFc", false), juce::sendNotification);
    dutyMoreNesButton.setToggleState(reader->getBool("dutyMoreNes", false), juce::sendNotification);
    // 4.3.0 で足した。古いファイルには無いので、無ければ切にする。
    dutyMoreSsgButton.setToggleState(reader->getBool("dutyMoreSsg", false), juce::sendNotification);

    // Triangle
    triKeyTrackButton.setToggleState(reader->getBool("triKeyTrack", triKeyTrackButton.getToggleState()), juce::sendNotification);
    triFreqSlider.setValue(reader->getFloat("triFreq", (float)triFreqSlider.getValue()), juce::sendNotification);
    triPeakSlider.setValue(reader->getFloat("triPeak", (float)triPeakSlider.getValue()), juce::sendNotification);
    triMoreFcButton.setToggleState(reader->getBool("triMoreFc", false), juce::sendNotification);

    // Noise (4.3.0 で足した。無ければ切にする)
    noiseMoreFcButton.setToggleState(reader->getBool("noiseMoreFc", false), juce::sendNotification);

    // Components
    ssgHwEnvComponent.readParams(*reader, "ssgHwEnv");
    ssgHwPEnvComponent.readParams(*reader, "ssgHwPEnv");
    fixComponent.readParams(*reader, "fix");
    ampEnvComponent.readParams(*reader, "ampEnv");
    pitchEnvComponent.readParams(*reader, "pitchEnv");
    ssgSwEnv256Component.readParams(*reader, "ssgSwEnv256");
    ssgSwPEnv256Component.readParams(*reader, "ssgSwPEnv256");
    dutyEnvComponent.readParams(*reader, "dutyEnv");
    peakEnvComponent.readParams(*reader, "peakEnv");
    mulDetuneComponent.readParams(*reader, "mulDetune");
    lfo.readParams(*reader, "lfo");
    qualityComponent.readParams(*reader, "quality");
    unisonComponent.readParams(*reader, "unison");

    modComponent.readParams(*reader, "wtMod");
    ampModComponent.readParams(*reader, "wtAmpMod");

    presetName.loadChannelLabel(file, &*reader);
}

void GuiSsg::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "SSG" }, Io::Extension::ssgParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiSsg::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(ssgFormat);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiSsg::setImportingChParams(juce::StringArray& lines, int& index) {
	// Level
	levelComponent.setImportingParams(lines, index);

	// Form / Tone / Noise
	waveSelector.setSelectedItemIndex(lines[index++].getIntValue(), juce::sendNotification);
	toneSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	noiseSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	noiseFreqSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	noiseOnNoteButton.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	mixSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

	// Duty
	dutyModeSelector.setSelectedItemIndex(lines[index++].getIntValue(), juce::sendNotification);
	dutyPresetSelector.setSelectedItemIndex(lines[index++].getIntValue(), juce::sendNotification);
	dutyVarSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	dutyInvertButton.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	dutyFcButton.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	dutyFcFlucSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

	// Triangle
	triKeyTrackButton.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	triFreqSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	triPeakSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

	// Components
	ssgHwEnvComponent.setImportingParams(lines, index);
	fixComponent.setImportingParams(lines, index);
	ampEnvComponent.setImportingParams(lines, index);
	pitchEnvComponent.setImportingParams(lines, index);
	ssgSwEnv256Component.setImportingParamsWithSixStep(lines, index);
	ssgSwPEnv256Component.setImportingParams(lines, index);
	mulDetuneComponent.setImportingParams(lines, index);
	lfo.setImportingParams(lines, index);
	qualityComponent.setImportingParams(lines, index);
	unisonComponent.setImportingParams(lines, index);

	// MODULATION は後から足したので、旧フォーマットとの互換のため
	// 行が無ければ既定のままにする。
	if (index < lines.size()) {
	    modComponent.setImportingBaseParams(lines, index);
	    modComponent.setImportingShapeParam(lines, index);
	}

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiSsg::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);

	// Level
	levelComponent.writeParams(writer, "level");
	tapAmpSeq.writeParams(writer, "tapAmp");
	tapPitchSeq.writeParams(writer, "tapPitch");
	tapParamSeq.writeParams(writer, "tapParam");
	paramEnv.writeParams(writer, "paramEnv");
	writer.set("speed", (float)speedSlider.getValue());
	waveHold.writeParams(writer);

	// Form / Tone / Noise
	writer.set("wave", waveSelector.getSelectedItemIndex());
	writer.set("tone", (float)toneSlider.getValue());
	writer.set("noise", (float)noiseSlider.getValue());
	writer.set("noiseFreq", (float)noiseFreqSlider.getValue());
	toneNoiseValue.writeParams(writer);
	toneNoiseValue.writeParams(writer);
	writer.set("noiseOnNote", noiseOnNoteButton.getToggleState());
	writer.set("mix", (float)mixSlider.getValue());

	// Duty
	writer.set("dutyMode", dutyModeSelector.getSelectedItemIndex());
	writer.set("dutyPreset", dutyPresetSelector.getSelectedItemIndex());
	writer.set("dutyVar", (float)dutyVarSlider.getValue());
	writer.set("dutyInvert", dutyInvertButton.getToggleState());
	writer.set("dutyFc", dutyFcButton.getToggleState());
	writer.set("dutyFcFluc", (float)dutyFcFlucSlider.getValue());
	writer.set("dutyMoreFc", dutyMoreFcButton.getToggleState());
	writer.set("dutyMoreNes", dutyMoreNesButton.getToggleState());
	writer.set("dutyMoreSsg", dutyMoreSsgButton.getToggleState());

	// Triangle
	writer.set("triKeyTrack", triKeyTrackButton.getToggleState());
	writer.set("triFreq", (float)triFreqSlider.getValue());
	writer.set("triPeak", (float)triPeakSlider.getValue());
	writer.set("triMoreFc", triMoreFcButton.getToggleState());

	// Noise
	writer.set("noiseMoreFc", noiseMoreFcButton.getToggleState());

	// Components
	ssgHwEnvComponent.writeParams(writer, "ssgHwEnv");
	ssgHwPEnvComponent.writeParams(writer, "ssgHwPEnv");
	fixComponent.writeParams(writer, "fix");
	ampEnvComponent.writeParams(writer, "ampEnv");
	pitchEnvComponent.writeParams(writer, "pitchEnv");
	ssgSwEnv256Component.writeParams(writer, "ssgSwEnv256");
	ssgSwPEnv256Component.writeParams(writer, "ssgSwPEnv256");
	dutyEnvComponent.writeParams(writer, "dutyEnv");
	peakEnvComponent.writeParams(writer, "peakEnv");
	mulDetuneComponent.writeParams(writer, "mulDetune");
	lfo.writeParams(writer, "lfo");
	qualityComponent.writeParams(writer, "quality");
	unisonComponent.writeParams(writer, "unison");

	// MODULATION (旧フォーマットと互換を保つため末尾に置く)
	modComponent.writeParams(writer, "wtMod");
	ampModComponent.writeParams(writer, "wtAmpMod");


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiSsg::setImportingToneNoiseParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 4) return;

	toneSlider.setValue(lines[0].getFloatValue(), juce::sendNotification);
	noiseSlider.setValue(lines[1].getFloatValue(), juce::sendNotification);
	noiseFreqSlider.setValue(lines[2].getFloatValue(), juce::sendNotification);
	mixSlider.setValue(lines[3].getFloatValue(), juce::sendNotification);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiSsg::writeToneNoiseParams(Io::ParamWriter& writer) {
	writer.set("tone", (float)toneSlider.getValue());
	writer.set("noise", (float)noiseSlider.getValue());
	writer.set("noiseFreq", (float)noiseFreqSlider.getValue());
	writer.set("mix", (float)mixSlider.getValue());


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiSsg::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 2) return;

	qualityComponent.setBit(lines[0].getIntValue());
	qualityComponent.setRate(lines[1].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiSsg::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("bit", qualityComponent.getBit());
	writer.set("rate", qualityComponent.getRate());
	qualityComponent.writeOutputStage(writer);


}

void GuiSsg::bypassHiddenCategories()
{
    // いま隠れている区分だけを切る。出したままの区分は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) ampModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod)) modComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Lfo)) lfo.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::MulDet)) mulDetuneComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Fix)) fixComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Unison)) unisonComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapSeq)) {
        tapAmpSeq.setCategoryBypassed(true);
        tapPitchSeq.setCategoryBypassed(true);
    }
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) tapParamSeq.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) paramEnv.setCategoryBypassed(true);
}

void GuiSsg::openEnabledCategories()
{
    // 効いている区分を開く。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && !ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(true);
    if (ssgSwEnv256Component.hasBypassSwitch() && !ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(true);
    if (ampModComponent.hasBypassSwitch() && !ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(true);
    if (pitchEnvComponent.hasBypassSwitch() && !pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(true);
    if (ssgHwPEnvComponent.hasBypassSwitch() && !ssgHwPEnvComponent.isCategoryBypassed()) ssgHwPEnvComponent.setCategoryOpen(true);
    if (ssgSwPEnv256Component.hasBypassSwitch() && !ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(true);
    if (modComponent.hasBypassSwitch() && !modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(true);
    if (lfo.hasBypassSwitch() && !lfo.isCategoryBypassed()) lfo.setCategoryOpen(true);
    if (mulDetuneComponent.hasBypassSwitch() && !mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(true);
    if (fixComponent.hasBypassSwitch() && !fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(true);
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);

    // 大区分は中の区分に合わせる。効いている区分があれば開く。
    if (anyCategoryEnabled(ampEnvComponent, ssgHwEnvComponent, ssgSwEnv256Component, ampModComponent)) ampMajorCat.setDetailVisible(true);
    if (anyCategoryEnabled(pitchEnvComponent, ssgHwPEnvComponent, ssgSwPEnv256Component, modComponent)) pitchMajorCat.setDetailVisible(true);
}

void GuiSsg::closeBypassedCategories()
{
    // 切ってある区分を閉じる。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(false);
    if (ssgSwEnv256Component.hasBypassSwitch() && ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(false);
    if (ampModComponent.hasBypassSwitch() && ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(false);
    if (pitchEnvComponent.hasBypassSwitch() && pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(false);
    if (ssgHwPEnvComponent.hasBypassSwitch() && ssgHwPEnvComponent.isCategoryBypassed()) ssgHwPEnvComponent.setCategoryOpen(false);
    if (ssgSwPEnv256Component.hasBypassSwitch() && ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(false);
    if (modComponent.hasBypassSwitch() && modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(false);
    if (lfo.hasBypassSwitch() && lfo.isCategoryBypassed()) lfo.setCategoryOpen(false);
    if (mulDetuneComponent.hasBypassSwitch() && mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(false);
    if (fixComponent.hasBypassSwitch() && fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(false);
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);

    // 大区分は中の区分に合わせる。どれも切ってあれば閉じる。
    if (allCategoriesBypassed(ampEnvComponent, ssgHwEnvComponent, ssgSwEnv256Component, ampModComponent)) ampMajorCat.setDetailVisible(false);
    if (allCategoriesBypassed(pitchEnvComponent, ssgHwPEnvComponent, ssgSwPEnv256Component, modComponent)) pitchMajorCat.setDetailVisible(false);
}
