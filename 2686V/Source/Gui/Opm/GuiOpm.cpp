#include <vector>

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "./GuiOpm.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat qualityFormat{ "quality", 1 };
	const Io::ParamFormat opmLfoFormat{ "opmLfo", 1 };
	const Io::ParamFormat opmFormat{ "opm", 1 };
	const Io::ParamFormat opmOpFormat{ "opmOp", 1 };
}

#include "Shared/Gui/Components/WavePreview/WavePreviewSource.h"

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/Opm/ProcessorOpmKeys.h"
#include "Shared/Processor/Opm/ProcessorOpmValues.h"
#include "Shared/Effect/Envelope/Amp/FmRgAdddr/EnvFmRgAdddrParams.h"
#include "Shared/Core/Const/ConstMmlKeys.h"
#include "Shared/Core/Const/ConstMmlValues.h"
#include "Shared/Core/Const/ConstGlobal.h"

#include "../../Core/Fm/FmRegisterConverter.h"
#include "../../Core/Fm/FmMmlFormatter.h"

#include "Shared/Core/Gui/GuiGraphValues.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiOpmValues.h"
#include "Shared/Gui/Const/GuiOpmText.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "../../Core/Gui/GuiPluginContext.h"

static std::vector<SelectItem> opmAlgItems = {
    {.name = "00: <OPM-00>", .value = 1 },
    {.name = "01: <OPM-01>", .value = 2 },
    {.name = "02: <OPM-02>", .value = 3 },
    {.name = "03: <OPM-03>", .value = 4 },
    {.name = "04: <OPM-04>", .value = 5 },
    {.name = "05: <OPM-05>", .value = 6 },
    {.name = "06: <OPM-06>", .value = 7 },
    {.name = "07: <OPM-07>", .value = 8 },
};

static std::vector<SelectItem> multems = {
    {.name = " 0: x  0.5", .value = 1 },
    {.name = " 1: x  1", .value = 2 },
    {.name = " 2: x  2", .value = 3 },
    {.name = " 3: x  3", .value = 4 },
    {.name = " 4: x  4", .value = 5 },
    {.name = " 5: x  5", .value = 6 },
    {.name = " 6: x  6", .value = 7 },
    {.name = " 7: x  7", .value = 8 },
    {.name = " 8: x  8", .value = 9 },
    {.name = " 9: x  9", .value = 10 },
    {.name = "10: x 10", .value = 11 },
    {.name = "11: x 11", .value = 12 },
    {.name = "12: x 12", .value = 13 },
    {.name = "13: x 13", .value = 14 },
    {.name = "14: x 14", .value = 15 },
    {.name = "15: x 15", .value = 16 },
    {.name = "16: Use Ratio", .value = 17 }
};

static std::vector<SelectItem> ksItems = {
    {.name = "0 OFF",      .value = 1},
    {.name = "1 (Weak)",   .value = 2},
    {.name = "2 (Mid)",    .value = 3},
    {.name = "3 (Strong)", .value = 4}
};

static std::vector<SelectItem> lfoShapeItems = {
    {.name = "0: Sine",     .value = 1 },
    {.name = "1: Saw Down", .value = 2 },
    {.name = "2: Square",   .value = 3 },
    {.name = "3: Triangle", .value = 4 },
    {.name = "4: Noise",    .value = 5 },
};

static std::vector<SelectItem> lfoPgShapeItems = {
    {.name = "0: Saw Up",   .value = 1 },
    {.name = "1: Square",   .value = 2 },
    {.name = "2: Triangle", .value = 3 },
    {.name = "3: Noise",    .value = 4 },
};

static std::vector<SelectItem> lfoEgShapeItems = {
    {.name = "0: Saw Down", .value = 1 },
    {.name = "1: Square",   .value = 2 },
    {.name = "2: Triangle", .value = 3 },
    {.name = "3: Noise",    .value = 4 },
};

static std::vector<SelectItem> pmsItems = {
    {.name = "0: 0cent", .value = 1 },
    {.name = "1: +-5cent", .value = 2 },
    {.name = "2: +-10cent", .value = 3 },
    {.name = "3: +-20cent", .value = 4 },
    {.name = "4: +-50cent", .value = 5 },
    {.name = "5: +-100cent", .value = 6 },
    {.name = "6: +-400cent", .value = 7 },
    {.name = "7: +-700cent", .value = 8 },
};

static std::vector<SelectItem> amsItems = {
    {.name = "1: 0dB", .value = 1 },
    {.name = "2: 23.9dB", .value = 2 },
    {.name = "3: 47.8dB", .value = 3 },
    {.name = "4: 95.6dB", .value = 4 },
};

static std::vector<SelectItem> ksModeItems = {
    {.name = "0: OPM", .value = 1 },
    {.name = "1: OPP", .value = 2 }
};

void GuiOpm::setup()
{
    auto setupPanBtn = [this](GuiTextButton& btn, const juce::String& text, int& tabOrder)
        {
            mainGroup.contentCanvas.addAndMakeVisible(btn);
            btn.setButtonText(text);
            btn.setWantsKeyboardFocus(true);
            btn.setExplicitFocusOrder(++tabOrder);
        };

    // このタブ(Component)がキーボードフォーカスを受け取れるようにする
    setWantsKeyboardFocus(true);

    const juce::String code = OpmPrKey::prefix;
    int tabOrder = 1;

    p_curveCore = pluginOf(ctx).getCurveCore();

    mainGroup.setup(*this, OpmGuiText::Group::mainGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    // CHIP DAC (実機の DAC を通す) の行も置く
    qualityComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, true);

    algFbCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = OpmGuiText::Category::algFb, .detailVisible = true, .enableChangeDetailVisible = true });

    algSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::alg, .title = OpmGuiText::Fm::alg, .items = opmAlgItems, .isReset = true });
    algSelector.setWantsKeyboardFocus(true);
    algSelector.setExplicitFocusOrder(++tabOrder);
    algSelector.onChange = [this] {
        updateAlgorithmDisplay();
        };

    mainGroup.contentCanvas.addAndMakeVisible(&algStaticGraphComp);
    algStaticGraphComp.opTip = NameLabel::opTips(ctx, opLabels());

    algFbSep.setupComponent(mainGroup.contentCanvas);

    feedbackSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::fb, .title = OpmGuiText::Fm::fb, .isReset = true });
    feedbackSlider.setWantsKeyboardFocus(true);
    feedbackSlider.setExplicitFocusOrder(++tabOrder);

    // ALG ENV。FEEDBACK の下
    algEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder, algEnv.spec(OpmPrValue::algorithms).tableKey + "_ENABLE", "Enable", true);
    algEnv.category().onImport = [this] { algEnv.importParams(); };
    algEnv.category().onExport = [this] { algEnv.exportParams(); };

    panCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = OpmGuiText::Category::pan, .enableChangeDetailVisible = true });

    panSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::pan, .title = OpmGuiText::Fm::pan, .isReset = true });
    panSlider.setWantsKeyboardFocus(true);
    panSlider.setExplicitFocusOrder(++tabOrder);

    panToLBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = OpmGuiText::Fm::Pan::l, .isReset = false });
    panToLBtn.setWantsKeyboardFocus(true);
    panToLBtn.setExplicitFocusOrder(++tabOrder);
    panToLBtn.onClick = [this]() {
        panSlider.setValue(-1, juce::sendNotification);
        };

    panToCBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = OpmGuiText::Fm::Pan::c, .isReset = false });
    panToCBtn.setWantsKeyboardFocus(true);
    panToCBtn.setExplicitFocusOrder(++tabOrder);
    panToCBtn.onClick = [this]() {
        panSlider.setValue(0, juce::sendNotification);
        };

    panToRBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = OpmGuiText::Fm::Pan::r, .isReset = false });
    panToRBtn.setWantsKeyboardFocus(true);
    panToRBtn.setExplicitFocusOrder(++tabOrder);
    panToRBtn.onClick = [this]() {
        panSlider.setValue(1, juce::sendNotification);
        };

    lfoCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = OpmGuiText::Category::hwLfo, .enableChangeDetailVisible = true });

    lfoFreqSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::freq, .title = OpmGuiText::Fm::lfoFreq, .isReset = true });
    lfoFreqSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    lfoFreqSlider.setWantsKeyboardFocus(true);
    lfoFreqSlider.setExplicitFocusOrder(++tabOrder);

    lfoAmSmRtSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::amSmoothRatio, .title = OpmGuiText::Fm::amSmoothRatio, .isReset = true });
    lfoAmSmRtSlider.setWantsKeyboardFocus(true);
    lfoAmSmRtSlider.setExplicitFocusOrder(++tabOrder);


    lfoSyncDelaySlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::syncDelay, .title = OpmGuiText::Fm::lfoSyncDelay, .isReset = true });
    lfoSyncDelaySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    lfoSyncDelaySlider.setWantsKeyboardFocus(true);
    lfoSyncDelaySlider.setExplicitFocusOrder(++tabOrder);

    lfoSyncDelayToZeroBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Async", .isReset = false, .isResized = false });
    lfoSyncDelayToZeroBtn.setWantsKeyboardFocus(true);
    lfoSyncDelayToZeroBtn.setExplicitFocusOrder(++tabOrder);
    lfoSyncDelayToZeroBtn.onClick = [this] {
        lfoSyncDelaySlider.setValue(0.0f);
        };

    lfoSyncDelayToOneBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Sync", .isReset = false, .isResized = false });
    lfoSyncDelayToOneBtn.setWantsKeyboardFocus(true);
    lfoSyncDelayToOneBtn.setExplicitFocusOrder(++tabOrder);
    lfoSyncDelayToOneBtn.onClick = [this] {
        lfoSyncDelaySlider.setValue(1.0f);
        };

    lfoPmToggle.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::pm, .title = OpmGuiText::Fm::pmEn, .isReset = true });
    lfoPmToggle.setWantsKeyboardFocus(true);
    lfoPmToggle.setExplicitFocusOrder(++tabOrder);

    lfoPgShapeSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::pgShape, .title = OpmGuiText::Fm::lfoPgShape, .items = lfoPgShapeItems, .isReset = true });
    lfoPgShapeSelector.setWantsKeyboardFocus(true);
    lfoPgShapeSelector.setExplicitFocusOrder(++tabOrder);

    lfoPmsSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::pms, .title = OpmGuiText::Fm::pms, .items = pmsItems, .isReset = true });
    lfoPmsSelector.setWantsKeyboardFocus(true);
    lfoPmsSelector.setExplicitFocusOrder(++tabOrder);

    lfoPmdSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::pmd, .title = OpmGuiText::Fm::pmd, .isReset = true });
    lfoPmdSlider.setWantsKeyboardFocus(true);
    lfoPmdSlider.setExplicitFocusOrder(++tabOrder);

    lfoAmToggle.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::am, .title = OpmGuiText::Fm::amEn, .isReset = true });
    lfoAmToggle.setWantsKeyboardFocus(true);
    lfoAmToggle.setExplicitFocusOrder(++tabOrder);

    lfoEgShapeSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::egShape, .title = OpmGuiText::Fm::lfoEgShape, .items = lfoEgShapeItems, .isReset = true });
    lfoEgShapeSelector.setWantsKeyboardFocus(true);
    lfoEgShapeSelector.setExplicitFocusOrder(++tabOrder);

    lfoPmPreview.setup(mainGroup.contentCanvas, GuiColor::WavePreview::Lfo);
    lfoAmPreview.setup(mainGroup.contentCanvas, GuiColor::WavePreview::Lfo);

    // 各コンポーネントの setup() より後に付けること。setup() は APVTS との
    // 束縛を張り直すので、先に付けると束縛が壊れて操作できなくなる。
    auto refreshLfoPreviews = [this]() { this->updateLfoPreviews(); };

    lfoPgShapeSelector.onChange = refreshLfoPreviews;
    lfoEgShapeSelector.onChange = refreshLfoPreviews;
    lfoAmSmRtSlider.onValueChange = refreshLfoPreviews;

    updateLfoPreviews();

    lfoAmsSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::ams, .title = OpmGuiText::Fm::ams, .items = amsItems, .isReset = true });
    lfoAmsSelector.setWantsKeyboardFocus(true);
    lfoAmsSelector.setExplicitFocusOrder(++tabOrder);

    lfoAmdSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::OpmLfo::amd, .title = OpmGuiText::Fm::amd, .isReset = true });
    lfoAmdSlider.setWantsKeyboardFocus(true);
    lfoAmdSlider.setExplicitFocusOrder(++tabOrder);

	lfoSep1.setupComponent(mainGroup.contentCanvas);
    lfoSep2.setupComponent(mainGroup.contentCanvas);

    // 札の入り切りは、押したときだけでなくプリセットの読み込みでも
    // 変わる。どこから変わっても追えるよう、状態の変化を受ける。
    lfoPmToggle.watchToggle([this] { applyLfoActive(); });
    lfoAmToggle.watchToggle([this] { applyLfoActive(); });

    applyLfoActive();

    ampEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    modComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ampModComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgHwEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgHwPEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgSwEnv256g.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwEnv256 + CPK::bypass, "Bypass");
    ssgSwPEnv256g.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwPEnv256 + CPK::bypass, "Bypass");

    setupGlobalGraph();

    unisonComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    midiComponent.setupComponent(mainGroup.contentCanvas, tabOrder);

    // EDIT。Level -> All Ch などは UTILITY からここへ移した
    editComponent.setupComponent({
        .parent = mainGroup.contentCanvas,
        .code = code,
        .opGroups = GuiComponentEdit::fourOpGroups(),
        .onDuplicateOps = [this](const GuiComponentEdit::OpGroup& from, const GuiComponentEdit::OpGroup& to) {
            ParamEdit::duplicateUnits(ctx, OpmPrKey::prefix, "OP", from.first, to.first, from.size);
            },
        .setMovedVisible = [this](bool visible) {
            broadcastLevelButton.setVisible(visible);
            copyOpParamBtn.setVisible(visible);
            copyOpFromSlider.setVisibleWithLabel(visible);
            copyOpToSlider.setVisibleWithLabel(visible);
            },
        .layoutMoved = [this](juce::Rectangle<int>& r) {
            layoutMain({ .mainRect = r, .component = &broadcastLevelButton });
            layoutMain({ .mainRect = r, .component = &copyOpParamBtn });
            layoutMain({ .mainRect = r, .label = &copyOpFromSlider.label, .component = &copyOpFromSlider });
            layoutMain({ .mainRect = r, .label = &copyOpToSlider.label, .component = &copyOpToSlider });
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

    // チャンネルの設定を OPZX7S のパラメータファイルとして書き出す
    exportOpzx7Btn.setup({ .parent = mainGroup.contentCanvas, .title = "[EX]OPZX7S Params", .bgColor = GuiColor::Button::CopyBg });
    exportOpzx7Btn.setWantsKeyboardFocus(true);
    exportOpzx7Btn.setExplicitFocusOrder(++tabOrder);
    exportOpzx7Btn.onClick = [this] { exportOpzx7Params(); };

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = OpmGuiText::Category::util, .enableChangeDetailVisible = true });
    opIeToggle.setupComponent(mainGroup.contentCanvas, "OP IM/EX", tabOrder);
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = OpmGuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    copyParamsToOpnaBtn.setup({ .parent = mainGroup.contentCanvas, .title = "OP Params -> OPNA", .bgColor = GuiColor::Button::CopyBg });
    copyParamsToOpnaBtn.setWantsKeyboardFocus(true);
    copyParamsToOpnaBtn.setExplicitFocusOrder(++tabOrder);
    copyParamsToOpnaBtn.onClick = [this] {
        editorOf(ctx).copyOpmParamsToOpna();
        };

    copyParamsToOpnBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Params -> OPN", .bgColor = GuiColor::Button::CopyBg });
    copyParamsToOpnBtn.setWantsKeyboardFocus(true);
    copyParamsToOpnBtn.setExplicitFocusOrder(++tabOrder);
    copyParamsToOpnBtn.onClick = [this] {
        editorOf(ctx).copyOpmParamsToOpn();
        };

    uSep002.setupComponent(mainGroup.contentCanvas);

    copyOpParamBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Duplicate Op Params", .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    copyOpParamBtn.setWantsKeyboardFocus(true);
    copyOpParamBtn.setExplicitFocusOrder(++tabOrder);
    copyOpParamBtn.onClick = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        editorOf(ctx).copyOpmOpParams(from, to);
        };

    copyOpFromSlider.setup({ .parent = mainGroup.contentCanvas, .title = "FROM", .isReset = false });
    copyOpFromSlider.setRange(1.0, 4.0, 1.0);
    copyOpFromSlider.setNumDecimalPlacesToDisplay(0);
    copyOpFromSlider.setValue(1, juce::sendNotification);
    copyOpFromSlider.setWantsKeyboardFocus(true);
    copyOpFromSlider.setExplicitFocusOrder(++tabOrder);
    copyOpFromSlider.onValueChange = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        copyOpParamBtn.setEnabled(from != to);
        };

    copyOpToSlider.setup({ .parent = mainGroup.contentCanvas, .title = "TO", .isReset = false });
    copyOpToSlider.setRange(1.0, 4.0, 1.0);
    copyOpToSlider.setNumDecimalPlacesToDisplay(0);
    copyOpToSlider.setValue(2, juce::sendNotification);
    copyOpToSlider.setWantsKeyboardFocus(true);
    copyOpToSlider.setExplicitFocusOrder(++tabOrder);
    copyOpToSlider.onValueChange = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        copyOpParamBtn.setEnabled(from != to);
        };


    ieOpPitchEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Pitch Env");
    ieOpPitchEnv.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importPitchEnvParam(opIndex); };
    ieOpPitchEnv.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportPitchEnvParam(opIndex); };


    ieOpSsgSwEnv256.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG SW E256");
    ieOpSsgSwEnv256.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importSsgSwEnv256Param(opIndex); };
    ieOpSsgSwEnv256.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportSsgSwEnv256Param(opIndex); };

    ieOpSsgSwPEnv256.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG SW P256");
    ieOpSsgSwPEnv256.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importSsgSwPEnv256Param(opIndex); };
    ieOpSsgSwPEnv256.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportSsgSwPEnv256Param(opIndex); };
    ieOpSsgHwPEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv");
    ieOpSsgHwPEnv.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpSsgHwPEnvParam(opIndex); };
    ieOpSsgHwPEnv.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpSsgHwPEnvParam(opIndex); };
    ieOpWtAmpMod.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Amp Mod");
    ieOpWtAmpMod.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpWtAmpModParam(opIndex); };
    ieOpWtAmpMod.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpWtAmpModParam(opIndex); };
    ieOpSsgHwEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG HW Env");
    ieOpSsgHwEnv.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpSsgHwEnvParam(opIndex); };
    ieOpSsgHwEnv.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpSsgHwEnvParam(opIndex); };
    ieOpWtMod.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Modulation");
    ieOpWtMod.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpWtModParam(opIndex); };
    ieOpWtMod.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpWtModParam(opIndex); };

    ieOpChParam.setupComponentOp(mainGroup.contentCanvas, tabOrder, "OP Params");
    ieOpChParam.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpChParam(opIndex); };
    ieOpChParam.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportOpChParam(opIndex); };

    uSep004.setupComponent(mainGroup.contentCanvas);

    // TARGET。設定ひとそろいの帯へ置く。値が動いたら束縛と枠線を付け替える。
    targerOpSlider.setup({ .parent = *this, .title = "TARGET", .isReset = false });
    targerOpSlider.setRange(1.0, (double)OpmPrValue::ops, 1.0);
    targerOpSlider.setNumDecimalPlacesToDisplay(0);
    targerOpSlider.setWantsKeyboardFocus(true);
    targerOpSlider.setExplicitFocusOrder(++tabOrder);
    targerOpSlider.onValueChange = [this] { applyOpTarget(); };

    ieLfo.setupComponent(mainGroup.contentCanvas, tabOrder, "LFO");
    ieLfo.onClickImport = [this] { importLfoParam(); };
    ieLfo.onClickExport = [this] { exportLfoParam(); };

    ieAmpEnvG.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Env", ampEnvComponent);
    ieSsgHwEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW Env", ssgHwEnv);
    ieSsgHwPEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv", ssgHwPEnv);
    ieWtMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Modulation", modComponent);
    ieWtAmpMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Mod", ampModComponent);

    ieSsgSwEnv256.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW E256", ssgSwEnv256g);
    ieSsgSwPEnv256g.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW P256", ssgSwPEnv256g);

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
    ieOpPitchEnv.bindCategory(pitchEnv.category());
    ieOpSsgSwEnv256.bindCategory(ssgSwEnv256.category());
    ieOpSsgSwPEnv256.bindCategory(ssgSwPEnv256.category());
    ieOpSsgHwPEnv.bindCategory(ssgHwPEnvOp.category());
    ieOpWtAmpMod.bindCategory(wtAmpModOp.category());
    ieOpSsgHwEnv.bindCategory(ssgHwEnvOp.category());
    ieOpWtMod.bindCategory(wtModOp.category());
    ieLfo.bindCategory(lfoCat);

    // Operators
    const juce::String opCode = code + CPK::op;

    // ---- 上の絵と、下の設定 ----
    //
    // 絵はオペレータの数だけ。設定はひとそろいだけ置き、TARGET で
    // 指し先を切り替える。
    // TARGET の大きな枠。押しても何もしない (見るだけ)
    bigCell.setup(*this, -1, "", false);
    bigCell.setActive(true);

    for (int i = 0; i < OpmPrValue::ops; ++i)
    {
        cells[(size_t)i].setup(*this, i, "", false);
        cells[(size_t)i].useNameLabels(opLabels());
        cells[(size_t)i].onSelect = [this](int index) {
            targerOpSlider.setValue(index + 1, juce::sendNotification);
            };
    }

    // 区分は縦に積まず、横へ並べる。1 列 1 区分が基本。
    stripViewport.setViewedComponent(&stripCanvas, false);
    // 帯の枠の無いところを右クリックすると、枠のチェックリストを出す (4.5.0)
    groupFolds.attachStrip(stripViewport);
    stripViewport.setScrollBarsShown(false, true);
    stripViewport.setScrollBarThickness(CoreGuiValue::ScrollBar::horizontal);
    stripViewport.setOpaque(false);

    addAndMakeVisible(stripViewport);

    colAmp.setup(stripCanvas, juce::String("") + "AMP ENV / OPTIONAL");
    colSsgHwEnv.setup(stripCanvas, juce::String("") + "SSG HW AMP ENV");
    colSsgSwEnv256.setup(stripCanvas, juce::String("") + "SSG SW AMP ENV[256]");
    colAmpMod.setup(stripCanvas, juce::String("") + "WT AMP MOD");
    colPitchEnv.setup(stripCanvas, juce::String("") + "PITCH ENV");
    colSsgHwPEnv.setup(stripCanvas, juce::String("") + "SSG HW PITCH ENV");
    colSsgSwPEnv256.setup(stripCanvas, juce::String("") + "SSG SW PITCH ENV[256]");
    colMod.setup(stripCanvas, juce::String("") + "WT PITCH MOD");
    colKs.setup(stripCanvas, juce::String("") + "KEY SCALE / MUL/DET / FIX / HW LFO");
    colParamEnv.setup(stripCanvas, juce::String("") + "PARAM ENV");
    colTapParam.setup(stripCanvas, juce::String("") + "TAP PARAM SEQUENCER");
    colMask.setup(stripCanvas, juce::String("") + "MASK / MML");

    // 今どのオペレータを触っているか。名前は rebind で入れ替える。
    opNameLabel.setup(*this, opLabels(), true, tabOrder);

    opTargetSeparator.setupComponent(*this);
    opTargetBoard.setupComponent(*this);

    // どのエンベロープを映すかの切り替え。TARGET のすぐ右へ置く。
    auto setupModeBtn = [this, &tabOrder](GuiToggleButton& btn, const juce::String& text,
        GuiEnvGraphMode mode) {
        btn.setup({ .parent = *this, .title = text, .isReset = false, .isResized = false, .isRadio = true });
        btn.setWantsKeyboardFocus(true);
        btn.setExplicitFocusOrder(++tabOrder);
        btn.onClick = [this, mode] { this->setGraphMode(mode); };
        };

    setupModeBtn(graphBtnAmp, "AMP", GuiEnvGraphMode::Amp);
    setupModeBtn(graphBtnPitch, "PIT", GuiEnvGraphMode::Pitch);
    setupModeBtn(graphBtnSsg256, "S256", GuiEnvGraphMode::SsgSw256);
    setupModeBtn(graphBtnSsgP256, "P256", GuiEnvGraphMode::SsgSwP256);
    setupModeBtn(graphBtnParam, "PRM", GuiEnvGraphMode::ParamEnv256);

    // 枠を全て開く「<>」・全て閉じる「><」。切り替えの右に置く
    groupFolds.setupButtons(*this, tabOrder);

    graphBtnAmp.setToggleState(true, juce::dontSendNotification);

    // 組み立ての間だけ 1 番のオペレータへ繋いでおく。
    // 実際の指し先は、組み上がったあと rebind で入れ替える。
    const int i = 0;

    juce::String paramPrefix = opCode + juce::String(i);

    catDet.setupHwCategory({ .parent = colKs.contentCanvas, .title = OpmGuiText::Category::detune, .enableChangeDetailVisible = true });
    catAmp.setupHwCategory({ .parent = colAmp.contentCanvas, .title = OpmGuiText::Category::ampEnv, .detailVisible = true, .enableChangeDetailVisible = true });

    mul.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::mul, .title = OpmGuiText::Fm::Op::Mul, .items = multems, .isReset = true });
    mul.setWantsKeyboardFocus(true);
    mul.setExplicitFocusOrder(++tabOrder);
    mul.onChange = [this] {
        updateMulRatioEnable();
        };

    mulRatio.setupComponent(colKs.contentCanvas, paramPrefix + CPK::mulRatio, OpmGuiText::Fm::Op::MulRatio, tabOrder, std::nullopt);

    mulRatioTo001.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.01", .bgColor = GuiColor::MulRatio::Fraction, .isReset = false });
		mulRatioTo001.setWantsKeyboardFocus(true);
		mulRatioTo001.setExplicitFocusOrder(++tabOrder);
		mulRatioTo001.onClick = [this, i]() {
			mulRatio.setValue(0.01f, juce::sendNotification);
			};

    mulRatioTo005.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.05", .bgColor = GuiColor::MulRatio::Fraction, .isReset = false });
    mulRatioTo005.setWantsKeyboardFocus(true);
    mulRatioTo005.setExplicitFocusOrder(++tabOrder);
    mulRatioTo005.onClick = [this, i]() {
        mulRatio.setValue(0.05f, juce::sendNotification);
        };

    mulRatioTo1.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "1", .bgColor = GuiColor::MulRatio::Fraction, .isReset = false });
    mulRatioTo1.setWantsKeyboardFocus(true);
    mulRatioTo1.setExplicitFocusOrder(++tabOrder);
    mulRatioTo1.onClick = [this, i]() {
        mulRatio.setValue(1.0f, juce::sendNotification);
        };

    mulRatioTo10.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "10", .bgColor = GuiColor::MulRatio::Fraction, .isReset = false });
    mulRatioTo10.setWantsKeyboardFocus(true);
    mulRatioTo10.setExplicitFocusOrder(++tabOrder);
    mulRatioTo10.onClick = [this, i]() {
        mulRatio.setValue(10.0f, juce::sendNotification);
        };

    mulRatioTo2757.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "27.57", .bgColor = GuiColor::MulRatio::Fraction, .isReset = false });
    mulRatioTo2757.setWantsKeyboardFocus(true);
    mulRatioTo2757.setExplicitFocusOrder(++tabOrder);
    mulRatioTo2757.onClick = [this, i]() {
        mulRatio.setValue(27.57f, juce::sendNotification);
        };

    mulRatioTo02.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.2", .bgColor = GuiColor::MulRatio::Fifth, .isReset = false });
    mulRatioTo02.setWantsKeyboardFocus(true);
    mulRatioTo02.setExplicitFocusOrder(++tabOrder);
    mulRatioTo02.onClick = [this, i]() {
        mulRatio.setValue(0.2f, juce::sendNotification);
        };

    mulRatioTo025.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.25", .bgColor = GuiColor::MulRatio::Quarter, .isReset = false });
    mulRatioTo025.setWantsKeyboardFocus(true);
    mulRatioTo025.setExplicitFocusOrder(++tabOrder);
    mulRatioTo025.onClick = [this, i]() {
        mulRatio.setValue(0.25f, juce::sendNotification);
        };

    mulRatioTo04.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.4", .bgColor = GuiColor::MulRatio::Fifth, .isReset = false });
    mulRatioTo04.setWantsKeyboardFocus(true);
    mulRatioTo04.setExplicitFocusOrder(++tabOrder);
    mulRatioTo04.onClick = [this, i]() {
        mulRatio.setValue(0.4f, juce::sendNotification);
        };

    mulRatioTo05.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.5", .bgColor = GuiColor::MulRatio::Quarter, .isReset = false });
    mulRatioTo05.setWantsKeyboardFocus(true);
    mulRatioTo05.setExplicitFocusOrder(++tabOrder);
    mulRatioTo05.onClick = [this, i]() {
        mulRatio.setValue(0.5f, juce::sendNotification);
        };

    mulRatioTo06.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.6", .bgColor = GuiColor::MulRatio::Fifth, .isReset = false });
    mulRatioTo06.setWantsKeyboardFocus(true);
    mulRatioTo06.setExplicitFocusOrder(++tabOrder);
    mulRatioTo06.onClick = [this, i]() {
        mulRatio.setValue(0.6f, juce::sendNotification);
        };

    mulRatioTo075.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.75", .bgColor = GuiColor::MulRatio::Quarter, .isReset = false });
    mulRatioTo075.setWantsKeyboardFocus(true);
    mulRatioTo075.setExplicitFocusOrder(++tabOrder);
    mulRatioTo075.onClick = [this, i]() {
        mulRatio.setValue(0.75f, juce::sendNotification);
        };

    mulRatioTo08.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "0.8", .bgColor = GuiColor::MulRatio::Fifth, .isReset = false });
    mulRatioTo08.setWantsKeyboardFocus(true);
    mulRatioTo08.setExplicitFocusOrder(++tabOrder);
    mulRatioTo08.onClick = [this, i]() {
        mulRatio.setValue(0.8f, juce::sendNotification);
        };

    mulRatioPM10.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "-10", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioPM10.setWantsKeyboardFocus(true);
    mulRatioPM10.setExplicitFocusOrder(++tabOrder);
    mulRatioPM10.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() - 10.0f, juce::sendNotification);
        };

    mulRatioP10.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "+10", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioP10.setWantsKeyboardFocus(true);
    mulRatioP10.setExplicitFocusOrder(++tabOrder);
    mulRatioP10.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() + 10.0f, juce::sendNotification);
        };

    mulRatioPM1.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "-1", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioPM1.setWantsKeyboardFocus(true);
    mulRatioPM1.setExplicitFocusOrder(++tabOrder);
    mulRatioPM1.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() - 1.0f, juce::sendNotification);
        };

    mulRatioP1.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "+1", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioP1.setWantsKeyboardFocus(true);
    mulRatioP1.setExplicitFocusOrder(++tabOrder);
    mulRatioP1.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() + 1.0f, juce::sendNotification);
        };

    mulRatioPM01.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "-0.1", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioPM01.setWantsKeyboardFocus(true);
    mulRatioPM01.setExplicitFocusOrder(++tabOrder);
    mulRatioPM01.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() - 0.1f, juce::sendNotification);
        };

    mulRatioP01.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "+0.1", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioP01.setWantsKeyboardFocus(true);
    mulRatioP01.setExplicitFocusOrder(++tabOrder);
    mulRatioP01.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() + 0.1f, juce::sendNotification);
        };

    mulRatioPM001.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "-0.01", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioPM001.setWantsKeyboardFocus(true);
    mulRatioPM001.setExplicitFocusOrder(++tabOrder);
    mulRatioPM001.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() - 0.01f, juce::sendNotification);
        };

    mulRatioP001.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .id = "", .title = "+0.01", .bgColor = GuiColor::MulRatio::Step, .isReset = false });
    mulRatioP001.setWantsKeyboardFocus(true);
    mulRatioP001.setExplicitFocusOrder(++tabOrder);
    mulRatioP001.onClick = [this, i]() {
        mulRatio.setValue(mulRatio.getValue() + 0.01f, juce::sendNotification);
        };

    mulDetSep.setupComponent(colKs.contentCanvas);

    dt1.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::dt, .title = OpmGuiText::Fm::Op::Dt1, .isReset = true });
    dt1.setWantsKeyboardFocus(true);
    dt1.setExplicitFocusOrder(++tabOrder);

    dt2.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::dt2, .title = OpmGuiText::Fm::Op::Dt2, .isReset = true });
    dt2.setWantsKeyboardFocus(true);
    dt2.setExplicitFocusOrder(++tabOrder);

    rgAr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgAr, .title = OpmGuiText::Fm::Op::Ar, .isReset = true });
    rgAr.setWantsKeyboardFocus(true);
    rgAr.setExplicitFocusOrder(++tabOrder);

    rgD1r.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgD1r, .title = OpmGuiText::Fm::Op::D1r, .isReset = true });
    rgD1r.setWantsKeyboardFocus(true);
    rgD1r.setExplicitFocusOrder(++tabOrder);

    rgD1l.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgD1l, .title = OpmGuiText::Fm::Op::D1l, .isReset = true });
    rgD1l.setWantsKeyboardFocus(true);
    rgD1l.setExplicitFocusOrder(++tabOrder);

    rgD2r.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgD2r, .title = OpmGuiText::Fm::Op::D2r, .isReset = true });
    rgD2r.setWantsKeyboardFocus(true);
    rgD2r.setExplicitFocusOrder(++tabOrder);

    rgRr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgRr, .title = OpmGuiText::Fm::Op::Rr, .isReset = true });
    rgRr.setWantsKeyboardFocus(true);
    rgRr.setExplicitFocusOrder(++tabOrder);

    rgTl.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgTl, .title = OpmGuiText::Fm::Op::Tl, .isReset = true });
    rgTl.setWantsKeyboardFocus(true);
    rgTl.setExplicitFocusOrder(++tabOrder);

    ksCat.setupHwCategory({ .parent = colKs.contentCanvas, .title = OpmGuiText::Category::ks, .enableChangeDetailVisible = true });

    ksMode.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksMode, .title = "Mode", .items = ksModeItems, .isReset = true });
    ksMode.setWantsKeyboardFocus(true);
    ksMode.setExplicitFocusOrder(++tabOrder);
    ksMode.onChange = [this]() {
        editorOf(ctx).resized();
        };

    ks.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ks, .title = OpmGuiText::Fm::Op::Ks, .items = ksItems, .isReset = true });
    ks.setWantsKeyboardFocus(true);
    ks.setExplicitFocusOrder(++tabOrder);

    ksrOPP.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksrOPP, .title = OpmGuiText::Fm::Op::Ksr, .isReset = true });
    ksrOPP.setWantsKeyboardFocus(true);
    ksrOPP.setExplicitFocusOrder(++tabOrder);

    kslOPP.setup(GuiSlider::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::kslOPP, .title = OpmGuiText::Fm::Op::Ksl, .isReset = true });
    kslOPP.setWantsKeyboardFocus(true);
    kslOPP.setExplicitFocusOrder(++tabOrder);

    catOptional.setupSwCategory({ .parent = colAmp.contentCanvas, .title = OpmGuiText::Category::optional, .enableChangeDetailVisible = true });

    opDelay.setupComponent(colAmp.contentCanvas, paramPrefix + CPK::delay, "DELAY", tabOrder, std::nullopt);

    opDelayNudge.setupComponent(colAmp.contentCanvas, opDelay.getSlider(), tabOrder);

    opDelaySeparator.setupComponent(colAmp.contentCanvas);

    xof.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::xof, .title = OpmGuiText::Fm::Op::xof, .isReset = true });
    xof.setWantsKeyboardFocus(true);
    xof.setExplicitFocusOrder(++tabOrder);

    kor.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::kor, .title = OpmGuiText::Fm::Op::kor, .isReset = true });
    kor.setWantsKeyboardFocus(true);
    kor.setExplicitFocusOrder(++tabOrder);

    bypass.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::bypass, .title = OpmGuiText::Fm::Op::bypass, .isReset = true });
    bypass.setWantsKeyboardFocus(true);
    bypass.setExplicitFocusOrder(++tabOrder);

    pitchEnv.setupComponent(colPitchEnv.contentCanvas, paramPrefix, tabOrder, CPK::PitchAdsr::enable, OpmGuiText::PitchAdsr::enable, true);


    ssgSwEnv256.setupComponent(colSsgSwEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwEnv256::enable, OpmGuiText::SsgSwEnv256::enable, true);

    ssgSwPEnv256.setupComponent(colSsgSwPEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwPEnv256::enable, OpmGuiText::SsgSwPEnv256::enable, true);
    ssgHwPEnvOp.setupComponent(colSsgHwPEnv.contentCanvas, paramPrefix, tabOrder);
    wtAmpModOp.setupComponent(colAmpMod.contentCanvas, paramPrefix, tabOrder);

    opParamEnv.setupComponent(colParamEnv.contentCanvas, paramPrefix, tabOrder, ParamEnv::keys().enable, "Enable", true);
    opParamEnv.category().onImport = [this] { opParamEnv.importParams(); };
    opParamEnv.category().onExport = [this] { opParamEnv.exportParams(); };

    opTapParam.setupComponent(colTapParam.contentCanvas, paramPrefix, tabOrder);
    opTapParam.category().onImport = [this] { opTapParam.importParams(); };
    opTapParam.category().onExport = [this] { opTapParam.exportParams(); };
    ssgHwEnvOp.setupComponent(colSsgHwEnv.contentCanvas, paramPrefix, tabOrder);
    wtModOp.setupComponent(colMod.contentCanvas, paramPrefix, tabOrder);

    cafLfo.setupHwCategory({ .parent = colKs.contentCanvas, .title = OpmGuiText::Category::hwLfo, .enableChangeDetailVisible = true });

    amsEnable.setup(GuiToggleButton::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::OpmLfo::amsEn, .title = OpmGuiText::Fm::Op::AmsEn, .isReset = true });
    amsEnable.setWantsKeyboardFocus(true);
    amsEnable.setExplicitFocusOrder(++tabOrder);

    fix.setupComponent(colKs.contentCanvas, paramPrefix, tabOrder, OpmGuiText::Fm::Op::Opzx7FreqTo440, 440, true);

    catMask.setupHwCategory({ .parent = colMask.contentCanvas, .title = OpmGuiText::Category::mask, .enableChangeDetailVisible = true });

    mask.setup(GuiToggleButton::Config{ .parent = colMask.contentCanvas, .id = paramPrefix + CPK::Fm::mask, .title = OpmGuiText::Fm::Op::Mask, .isReset = true });
    mask.setWantsKeyboardFocus(true);
    mask.setExplicitFocusOrder(++tabOrder);

    // TARGET で選んでいるオペレーターを単位にする
    opEditComponent.setupComponent(colMask.contentCanvas, OpmPrKey::prefix,
        [this] { return "OP" + juce::String((int)targerOpSlider.getValue() - 1); }, tabOrder);

    mmlSeparator.setupComponent(colMask.contentCanvas);

    mml.setup({ .parent = colMask.contentCanvas, .title = I18n::pick(u8"MML風入力", u8"MML-style input"), .isReset = false, .isResized = false });
    mml.setWantsKeyboardFocus(true);
    mml.setExplicitFocusOrder(++tabOrder);
    // 札は TARGET が指しているオペレータへ入れる。番号は rebind で
    // 入れ替わるので、ここでは押されたときに引き直す。
    mml.onClick = [this] {
        const int op = currentOp();

        GuiMml::openDialog(this, op, mmlHint,
            [this](juce::String text) { this->applyMmlString(text); });
        };

    setupOpGraphWiring();

    // 区分の中身は最初から開いておく。1 列 1 区分にしたので、
    // 畳んだままだと見出しだけの列が並ぶことになる。
    for (auto [group, foldName] : std::initializer_list<std::pair<GuiScrollGroup*, const char*>>{
        { &colAmp, "amp" }, { &colSsgHwEnv, "ssgHwEnv" }, { &colSsgSwEnv256, "ssgSwEnv256" },
        { &colAmpMod, "ampMod" }, { &colPitchEnv, "pitchEnv" }, { &colSsgHwPEnv, "ssgHwPEnv" }, { &colSsgSwPEnv256, "ssgSwPEnv256" },
        { &colMod, "mod" }, { &colKs, "ks" }, { &colParamEnv, "paramEnv" }, { &colTapParam, "tapParam" }, { &colMask, "mask" },
        })
    {
        // 畳み具合は見出しの文字ではなく、決まった名前で覚える (見出しを直しても消えない)
        groupFolds.add(*group, foldName);

        for (auto* child : group->contentCanvas.getChildren())
        {
            if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child)) cat->setDetailVisible(true);
        }
    }

    // 前に開いていたときの指し先から始める。
    const int saved = (int)pluginOf(ctx).apvts.state.getProperty(ProcessorStateKey::opmTarget, 0);

    targerOpSlider.setValue(juce::jlimit(0, OpmPrValue::ops - 1, saved) + 1, juce::dontSendNotification);

    applyOpTarget();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiOpm::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(OpmGuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(OpmGuiValue::Group::Padding::width, OpmGuiValue::Group::Padding::height);
    mmRect.removeFromTop(OpmGuiValue::Group::TitlePaddingTop);

    presetName.layoutComponent(mmRect);

    // グラフはスクロールさせない固定ヘッダに置く。
    // 他のチャンネルやオペレータと同じく、プリセット名の下に来る。
    layoutGlobalGraph(mmRect);
    updateGlobalGraph();

    // 固定ヘッダーを配置して残った「mmRect」を、Viewportの領域としてセットする
    // (mainArea の左上座標を引いて、グループ内での相対座標に変換しています)
    mainGroup.setViewportCustomBounds(mmRect.translated(-mainArea.getX(), -mainArea.getY()));

    // キャンバスの中身のレイアウトは常に Y=0 からスタートさせる
    juce::Rectangle<int> mRect(0, 0, mainGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    levelComponent.layoutComponent(mRect);

    layoutMainCategory({ .mainRect = mRect, .label = &algFbCat });

    // 開閉できる。閉じているあいだは中身を出さず、縦の場所も取らない。
    const bool algFbOpen = algFbCat.isDetailVisible();

    algSelector.setVisibleWithLabel(algFbOpen);
    algStaticGraphComp.setVisible(algFbOpen);
    algFbSep.setVisible(algFbOpen);
    feedbackSlider.setVisibleWithLabel(algFbOpen);

    if (algFbOpen)
    {
        layoutMain({ .mainRect = mRect, .label = &algSelector.label, .component = &algSelector });

        mRect.removeFromTop(OpmGuiValue::Category::paddingTop);

        auto graphArea = mRect.removeFromTop(GuiFmAlgGraph::preferredHeight(OpmPrValue::ops)); // 描画領域確保
        algStaticGraphComp.setBounds(graphArea.reduced(10));

        algFbSep.layoutComponent(mRect);

        layoutMain({ .mainRect = mRect, .label = &feedbackSlider.label, .component = &feedbackSlider });

        mRect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }

    // ALG ENV。FEEDBACK の下。ALGORITHM/FEEDBACK を閉じているあいだは出さない
    algEnv.setCategoryVisible(algFbOpen);
    algEnv.layoutComponent(mRect);

    // [[AMP ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool ampOpen = layoutMajorCategory(ampMajorCat, mRect,
        pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)
        || pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod));

    ampEnvComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv));
    ampEnvComponent.layoutComponent(mRect);
    ssgHwEnv.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv));
    ssgHwEnv.layoutComponent(mRect);
    ssgSwEnv256g.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256));
    ssgSwEnv256g.layoutComponent(mRect);
    ampModComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod));
    ampModComponent.layoutComponent(mRect);

    ampMajorCat.endMajor(mRect);

    // [[PITCH ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool pitchOpen = layoutMajorCategory(pitchMajorCat, mRect,
        pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)
        || pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod));

    ssgHwPEnv.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv));
    ssgHwPEnv.layoutComponent(mRect);
    ssgSwPEnv256g.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256));
    ssgSwPEnv256g.layoutComponent(mRect);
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

    layoutHwLfoCat(mRect);

    layoutPanCat(mRect);

    unisonComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Unison));
    unisonComponent.layoutComponent(mRect);

    layoutQualityCat(mRect);

    midiComponent.layoutComponent(mRect);

    editComponent.layoutComponent(mRect);

    layoutUtilityCat(mRect);

    int usedHeight = CoreGuiValue::Canvas::layoutHeight - mRect.getHeight();

    // 下部の余白を足して、キャンバスの最終的な高さをセット
    mainGroup.setContentHeight(usedHeight + 20);

    // ---- 上は絵、下は設定 ----
    //
    // 絵は横 4 枚ずつ並べる。オペレータが 4 の倍数でないときは、
    // 足りないところを空けたままにする (詰めると番号と場所がずれる)。
    // 4.0.0: 左に TARGET の大きな枠、右に全部の小さな枠 (横 2 枚ずつ) を並べる。
    GuiTargetCell::layoutBigAndSmall(pageArea, bigCell, cells, OpmPrValue::ops, false, 2);

    for (int i = 0; i < OpmPrValue::ops; ++i) {
        updateOpGraph(i);
    }

    bigCell.follow(&cells[(size_t)juce::jlimit(0, OpmPrValue::ops - 1, currentOp())]);

    // 残りはすべて設定。
    layoutOpPanel(pageArea);
    updateAlgorithmDisplay();
}

// ==============================================================================
// MML Parsing Logic (Template to handle different GuiSets)
// ==============================================================================
void GuiOpm::applyMmlString(const juce::String& mml)
{
    std::vector<RegisterUnit> units = RegisterConverter::convertToRegisterUnit(mml);

    // 文字列キーと、実行する処理(ラムダ式)とのマップ
    std::map<juce::String, std::function<void(int)>> actionMap = {
        // --- 基本パラメータ ---
        { mmlPrefixMul,  [&](int v) { mul.setSelectedItemIndex(RegisterConverter::convertOplMul(v), juce::sendNotification); } },
        { mmlPrefixMl,   [&](int v) { mul.setSelectedItemIndex(RegisterConverter::convertOplMul(v), juce::sendNotification); } },
        { mmlPrefixDt,   [&](int v) { dt1.setValue(RegisterConverter::convertMmlDtToReg(v), juce::sendNotification); } },
        { mmlPrefixDt1,   [&](int v) { dt1.setValue(RegisterConverter::convertMmlDtToReg(v), juce::sendNotification); } },
        { mmlPrefixDto,   [&](int v) { dt1.setValue(RegisterConverter::convertMmlDtToReg(v), juce::sendNotification); } },
        { mmlPrefixDt2,  [&](int v) { dt2.setValue(RegisterConverter::convertMmlDt2ToReg(v), juce::sendNotification); } },
        { mmlPrefixDtt,  [&](int v) { dt2.setValue(RegisterConverter::convertMmlDt2ToReg(v), juce::sendNotification); } },
        { mmlPrefixKs,   [&](int v) { ks.setSelectedItemIndex(RegisterConverter::convertFmKs(v), juce::sendNotification); } },
        { mmlPrefixMask, [&](int v) { mask.setToggleState(RegisterConverter::convertFmMask(v), juce::sendNotification); } },

        // --- TL系 (RGモードで分岐) ---
        { mmlPrefixTl,   [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification); }},
        { mmlPrefixO,    [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification); }},
        { mmlPrefixOl,   [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification); }},

        // --- エンベロープ系 (RGモードで分岐) ---
        { mmlPrefixAr,   [&](int v) { rgAr.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification); }},
        { mmlPrefixD1r,   [&](int v) { rgD1r.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification); }},
        { mmlPrefixD2r,   [&](int v) { rgD2r.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification); }},
        { mmlPrefixD1l,   [&](int v) { rgD1l.setDisplayedValue(RegisterConverter::convertFmRg15(v), juce::sendNotification); }},
        { mmlPrefixRr,   [&](int v) { rgRr.setDisplayedValue(RegisterConverter::convertFmRg15(v), juce::sendNotification); }}
    };

    for (const auto& rUnit : units)
    {
        // actionMapの中に rUnit.key と一致するものがあるか検索
        auto it = actionMap.find(rUnit.key);

        if (it != actionMap.end())
        {
            // 見つかったら、そこに登録されたラムダ式(関数)に value を渡して実行
            it->second(rUnit.value);
        }
    }
}

// 鳴っていないオペレータは触れないようにする。
//
// つまみは TARGET のぶんしか無いので、指しているオペレータの話で
// なければ何もしない。指し先を変えたときに引き直す。
void GuiOpm::updateOpEnable(int idx, bool enable)
{
    if (idx != currentOp()) return;

    mul.setEnabledWithLabel(enable);
    dt1.setEnabledWithLabel(enable);
    dt2.setEnabledWithLabel(enable);
    ks.setEnabledWithLabel(enable);
    catOptional.setEnabled(enable);
    opDelay.setEnabled(enable);
    opDelayNudge.setEnables(enable);
    xof.setEnabled(enable);
    kor.setEnabled(enable);
    bypass.setEnabled(enable);
    fix.setEnables(enable);
    catMask.setEnabled(enable);
    mask.setEnabled(enable);
    mmlSeparator.setEnabled(enable);
    mml.setEnabled(enable);
    pitchEnv.setEnabled(enable);
    opParamEnv.setEnabled(enable);
    opTapParam.setEnabled(enable);
}

// MUL が Ratio のときだけ、比率のつまみを触れるようにする。
//
// つまみは TARGET のぶんしか無いので、指し先を変えるたびに引き直す。
void GuiOpm::updateMulRatioEnable()
{
    const bool enableMulRatio = (mul.getSelectedId() - 1) == 16; // mul = Ratio

    mulRatio.setEnabledWithLabel(enableMulRatio);
}

void GuiOpm::updateAlgorithmDisplay()
{
    int algIndex = algSelector.getSelectedItemIndex();

    if (algIndex < 0 || algIndex > OpmPrValue::Alg::max) return;

    // Coreのルーティング情報から FmAlgState を生成
    const auto& routing = OpmCore::routings[algIndex];
    FmAlgState s;
    s.numOps = OpmPrValue::ops;

    for (int i = 0; i < s.numOps; ++i) { // i = src
        s.isCarrier[i] = (routing.out[i] > 0.0f);
        for (int j = 0; j < s.numOps; ++j) { // j = dest
            s.mod[i][j] = (routing.mod[j][i] > 0.0f);
            s.fbMod[i][j] = (routing.fbMod[j][i] > 0.0f);
        }
    }

    // 生成したステートでグラフを描画
    algStaticGraphComp.updateState(s);

    // AlgRouting から出力に到達可能なオペレータを動的に判定
    auto activeOps = s.getActiveOperators();

    for (int i = 0; i < OpmPrValue::ops; ++i)
    {
        // 配列を使わず、到達可能性から判定したフラグをセット
        opActive[(size_t)i] = activeOps[i];

        updateOpEnable(i, activeOps[i]);
    }
}

void GuiOpm::updateRgDisplayAsOp(bool rgMode)
{
    rgAr.setVisibleWithLabel(rgMode);
    rgD1r.setVisibleWithLabel(rgMode);
    rgD1l.setVisibleWithLabel(rgMode);
    rgD2r.setVisibleWithLabel(rgMode);
    rgRr.setVisibleWithLabel(rgMode);
    rgTl.setVisibleWithLabel(rgMode);
}

// TARGET が今どのオペレータを指しているか (0 から数える)。
int GuiOpm::currentOp() const
{
    return juce::jlimit(0, OpmPrValue::ops - 1, (int)targerOpSlider.getValue() - 1);
}

// TARGET が指すオペレータへ、設定の束縛を丸ごと移す。
//
// オペレータごとに部品を並べるのをやめたので、指し先はここで差し替える。
// 見た目は組み直さない。
void GuiOpm::rebind(int opIndex)
{
    const juce::String code = OpmPrKey::prefix + CPK::op + juce::String(opIndex);

    opNameLabel.setIndex(opIndex);

    mul.rebind(code + CPK::mul);
    mulRatio.getSlider().rebind(code + CPK::mulRatio);
    dt1.rebind(code + CPK::dt);
    dt2.rebind(code + CPK::dt2);

    ksMode.rebind(code + CPK::Fm::ksMode);
    ks.rebind(code + CPK::Fm::ks);
    ksrOPP.rebind(code + CPK::Fm::ksrOPP);
    kslOPP.rebind(code + CPK::Fm::kslOPP);

    rgAr.rebind(code + CPK::Fm::rgAr);
    rgD1r.rebind(code + CPK::Fm::rgD1r);
    rgD1l.rebind(code + CPK::Fm::rgD1l);
    rgD2r.rebind(code + CPK::Fm::rgD2r);
    rgRr.rebind(code + CPK::Fm::rgRr);
    rgTl.rebind(code + CPK::Fm::rgTl);

    opDelay.getSlider().rebind(code + CPK::delay);

    xof.rebind(code + CPK::Fm::xof);
    kor.rebind(code + CPK::Fm::kor);
    bypass.rebind(code + CPK::Fm::bypass);

    amsEnable.rebind(code + CPK::OpmLfo::amsEn);

    mask.rebind(code + CPK::Fm::mask);

    pitchEnv.rebind(code);
    ssgSwEnv256.rebind(code);
    ssgSwPEnv256.rebind(code);
    ssgHwPEnvOp.rebind(code);
    wtAmpModOp.rebind(code);
    opParamEnv.rebind(code);
    opTapParam.rebind(code);
    ssgHwEnvOp.rebind(code);
    wtModOp.rebind(code);
    fix.rebind(code);

    updateMulRatioEnable();
}

// 指し先を切り替える。
//
// 設定の束縛を移し、枠線を付け替える。開き直したときに続きから
// 触れるよう、指し先は覚えておく。
void GuiOpm::applyOpTarget()
{
    const int op = currentOp();

    pluginOf(ctx).apvts.state.setProperty(ProcessorStateKey::opmTarget, op, nullptr);

    rebind(op);

    for (int i = 0; i < OpmPrValue::ops; ++i) cells[(size_t)i].setActive(i == op);

    // 大きな枠は指した枠を写す
    bigCell.follow(&cells[(size_t)op]);

    // 鳴っていないオペレータは触れないようにしてある。指し先が変わったので
    // 入り切りを引き直す。
    updateAlgorithmDisplay();
}

// 指し先を一時的に動かして何かをする。
//
// 設定はひとそろいしか無いので、TARGET が指していないオペレータを
// 読み書きするには、いったんそこへ繋ぎ替えるしかない。
// 終わったら必ず元へ戻す。
void GuiOpm::withOp(int opIndex, const std::function<void()>& fn)
{
    const int keep = currentOp();

    if (opIndex != keep) rebind(opIndex);

    fn();

    if (opIndex != keep) rebind(keep);
}

// 絵をまとめて切り替える。
//
// どれを映すかは絵ごとではなく、全部そろえる。並べた絵を見比べる
// ためのものなので、一枚ずつ違うものを映しても比べようがない。
void GuiOpm::setGraphMode(GuiEnvGraphMode mode)
{
    currentGraphMode = mode;

    // 札は排他。押したものだけを入れる。
    graphBtnAmp.setToggleState(mode == GuiEnvGraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GuiEnvGraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GuiEnvGraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GuiEnvGraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GuiEnvGraphMode::ParamEnv256, juce::dontSendNotification);

    for (int i = 0; i < OpmPrValue::ops; ++i) updateOpGraph(i);
}

void GuiOpm::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

bool GuiOpm::keyPressed(const juce::KeyPress& key)
{
    // Ctrl を押しているときは TARGET を動かす。数字だけを押したときの
    // MML より先に見ること。あちらは修飾キーを見ていないので、
    // 後ろへ置くと Ctrl + 数字まで MML が食べてしまう。
    if (moveTargetByKey(targerOpSlider, key)) return true;

    int opIndex = -1;
    int code = key.getKeyCode();
    juce::ModifierKeys metaKeys = key.getModifiers();

    // 通常の 1〜4キー、または テンキーの 1〜4 を判定
    if (code == '1' || code == juce::KeyPress::numberPad1) opIndex = 0;
    else if (code == '2' || code == juce::KeyPress::numberPad2) opIndex = 1;
    else if (code == '3' || code == juce::KeyPress::numberPad3) opIndex = 2;
    else if (code == '4' || code == juce::KeyPress::numberPad4) opIndex = 3;

    if (opIndex == -1) return false; // 他のキーなら無視（通常処理へ）

    // 数字はそのままオペレータ番号を指す。TARGET は動かさない。
    //
    // 設定はひとそろいしか無いので、ここで指し先を動かすと、MML を
    // 入れるつもりで押しただけで今見ているオペレータが入れ替わる。
    //
    // 鳴っていないオペレータには何もしない。以前はつまみが押せるかどうかで
    // 見ていたが、つまみは TARGET のぶんしか無くなったので、
    // アルゴリズムから出した表を見る。
    if (!opActive[(size_t)opIndex]) return true;

    const juce::String opPrefix = OpmPrKey::prefix + CPK::op + juce::String(opIndex);

    // Altキーを押しながら -> マスクのON/OFF、それ以外 -> MML の窓
    if (metaKeys.isAltDown()) {
        const juce::String id = opPrefix + CPK::Fm::mask;

        setParamValue(id, getParamValue(id) >= 0.5f ? 0.0f : 1.0f);
    }
    else {
        GuiMml::openDialog(this, opIndex, mmlHint,
            [this, opIndex](juce::String mml) {
                // 書き込む先は押された番号のオペレータ。TARGET は元へ戻す。
                withOp(opIndex, [this, mml] { this->applyMmlString(mml); });
            });
    }

    return true; // キー入力を消費したことをJUCEに伝える
}

void GuiOpm::copyFmParamsToString()
{
    // オペレータごとに部品を並べるのをやめたので、値はつまみからではなく
    // パラメータから直に採る。画面へ出ているのは TARGET の 1 本だけで、
    // MML には 4 本ぶんが要る。
    //
    // 選ぶ形のパラメータは、つまみの選択番号から 1 を引いたものと同じ値を
    // 持っている。以前 getSelectedId() - 1 と書いていたところがこれに当たる。
    auto& apvts = pluginOf(ctx).apvts;

    auto opVal = [&apvts](int index, const juce::String& key) {
        return (int)GuiGraphValues::value(apvts, OpmPrKey::prefix + CPK::op + juce::String(index) + key);
        };

    auto opMask = [&apvts](int index) {
        return FmMml::bool2Int(!GuiGraphValues::flag(apvts,
            OpmPrKey::prefix + CPK::op + juce::String(index) + CPK::Fm::mask));
        };

    auto opFlag = [&apvts](int index, const juce::String& key) {
        return FmMml::bool2Int(GuiGraphValues::flag(apvts,
            OpmPrKey::prefix + CPK::op + juce::String(index) + key));
        };

    int maskVal = FmMml::genMask4(opMask(0), opMask(1), opMask(2), opMask(3));

    auto formatCoreBasic = [this, maskVal]() {
        return juce::String::formatted(
            //     ALG    FB   MSK  FRQ  SYC   PG   EG  PMS  PMD  AMS  AMD
            u8"    %1d,  %1d,  %2d, %3d, %3d, %1d, %1d, %1d, %3d, %1d, %3d\n",
            algSelector.getSelectedId() - 1,        // ALG
            (int)feedbackSlider.getValue(),         // FB
            maskVal,                                // MASK
            (int)lfoFreqSlider.getValue(),          // FREQ
            (int)lfoSyncDelaySlider.getValue(),     // SYNC
            lfoPgShapeSelector.getSelectedId() - 1, // PG
            lfoEgShapeSelector.getSelectedId() - 1, // EG
            lfoPmsSelector.getSelectedId() - 1,     // PMS
            (int)lfoPmdSlider.getValue(),           // PMD
            lfoAmsSelector.getSelectedId() - 1,     // AMS
            (int)lfoAmdSlider.getValue()            // AMD
            );
        };
    auto formatOpBasic = [&opVal, &opFlag](int index) {
        return juce::String::formatted(
            // ' MUL     DT   DT2   AR  D1R  D1L  D2R   RR   TL   KS   AMSEN
            u8"   %2d, %+1d,  %1d, %2d, %2d, %2d, %2d, %2d, %3d, %1d,    %1d\n",
            opVal(index, CPK::mul),                 // MUL
            opVal(index, CPK::dt) - 1,              // DT
            opVal(index, CPK::dt2),                 // DT2
            opVal(index, CPK::Fm::rgAr),            // AR
            opVal(index, CPK::Fm::rgD1r),           // D1R
            opVal(index, CPK::Fm::rgD1l),           // D1L
            opVal(index, CPK::Fm::rgD2r),           // D2R
            opVal(index, CPK::Fm::rgRr),            // RR
            opVal(index, CPK::Fm::rgTl),            // TL
            opVal(index, CPK::Fm::ks),              // KS
            opFlag(index, CPK::OpmLfo::amsEn)       // AM
        );
        };
    auto formatOpsBasic = [&formatOpBasic]() {
        return formatOpBasic(0) + formatOpBasic(1) + formatOpBasic(2) + formatOpBasic(3);
        };
    auto formatOpExt = [&opVal](int index) {
        // ' MUL AR DR SL RR TL KSR KSL
        return juce::String::formatted(
            u8"MUL%d DT1%+d DT2+%d AR%d D1R%d D1L%d D2R%d RR%d TL%d KS%d\n",
            opVal(index, CPK::mul),
            opVal(index, CPK::dt) - 1,
            opVal(index, CPK::dt2),
            opVal(index, CPK::Fm::rgAr),
            opVal(index, CPK::Fm::rgD1r),
            opVal(index, CPK::Fm::rgD1l),
            opVal(index, CPK::Fm::rgD2r),
            opVal(index, CPK::Fm::rgRr),
            opVal(index, CPK::Fm::rgTl),
            opVal(index, CPK::Fm::ks)
        );
        };
    auto formatOpsExt = [&formatOpExt]() {
        return formatOpExt(0) + formatOpExt(1) + formatOpExt(2) + formatOpExt(3);
        };

    juce::String mml = juce::String("[OPM]\n")
        + FmMml::basicMmlHeader
        + juce::String(u8"' ALG FB0 FB2 MASK FREQ SYNC PG EG PMS PMD AMS AMD\n")
        + formatCoreBasic()
        + juce::String(u8"' MUL  DT  DT2  AR D1R D1L D2R  RR   TL KS AMSEN\n")
        + formatOpsBasic()
        + juce::String(u8"\n")
        + FmMml::extMmlHeader
        + formatOpsExt();
    juce::SystemClipboard::copyTextToClipboard(mml);
}

void GuiOpm::copyFmParamsToObject()
{

}

void GuiOpm::pasteFmParamsFromObject()
{

}

void GuiOpm::initParams()
{
    pluginOf(ctx).initParams("OPM_");
}

// 設定ひとそろいの置き方。
//
// 一番上が TARGET の帯、その下に区切り線、そこから下が区分。
// 区分は縦に積まず横へ並べ、あふれたぶんは横の送り棒で送る。
void GuiOpm::layoutOpPanel(juce::Rectangle<int> area)
{
    {
        auto row = area.removeFromTop(20);
        const auto rowAll = row;
        auto slot = row.removeFromLeft(OpmGuiValue::Fm::Op::Col::targetWidth);

        layoutMain({ .mainRect = slot, .label = &targerOpSlider.label, .component = &targerOpSlider });

        row.removeFromLeft(OpmGuiValue::Fm::Op::Col::targetGap);

        // TARGET のすぐ右が、いま指しているものの名前。
        opNameLabel.setBounds(row.removeFromLeft(OpmGuiValue::Fm::Op::Col::nameWidth).withHeight(18));

        // 名前と切り替えの間だけを空ける。
        row.removeFromLeft(OpmGuiValue::Fm::Op::Col::nameGap);

        // その右が、どのエンベロープを映すかの切り替え。
        {
            const int w = OpmGuiValue::ParamGroup::Graph::ModeButtonWidth;

            auto btnRow = row.removeFromLeft(w * 5).withHeight(OpmGuiValue::ParamGroup::Graph::ButtonHeight);

            graphBtnAmp.setBounds(btnRow.removeFromLeft(w));
            graphBtnPitch.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsg256.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsgP256.setBounds(btnRow.removeFromLeft(w));
            graphBtnParam.setBounds(btnRow);
        }

        // 少し空けて、枠を全て開く・全て閉じる
        groupFolds.layoutButtons(row, OpmGuiValue::ParamGroup::Graph::ButtonHeight);

        // 帯の背後へ板を敷く。左端から切り替えの右端まで
        opTargetBoard.setBounds(rowAll.withRight(row.getX()).expanded(2, 1));
    }

    opTargetSeparator.layoutComponent(area);

    stripViewport.setBounds(area);

    const int colW = OpmGuiValue::Fm::Op::Col::width;
    const int colGap = OpmGuiValue::Fm::Op::Col::gap;

    // 横の送り棒が出るぶんだけ、中身の丈を短くする。
    const int colH = juce::jmax(1, area.getHeight() - stripViewport.getScrollBarThickness());

    int x = 0;

    // 1 列を切り出して、中身を上から積む。
    // 簡易表示モードで隠す区分は、列ごと出さない。隠したぶんだけ
    // 右の列が左へ詰まる。
    auto layoutCol = [&](GuiScrollGroup& group, bool show, auto&& body)
        {
            // 非表示にした枠 (4.5.0) も列ごと出さない
            if (!show || group.isGroupHidden()) {
                group.setVisible(false);

                return;
            }

            group.setVisible(true);

            juce::Rectangle<int> colArea(x, 0, colW, colH);

            x += group.columnWidth(colW) + colGap;

            group.setBounds(colArea.withWidth(group.columnWidth(colW)));

            auto inner = colArea.reduced(OpmGuiValue::Group::Padding::width, OpmGuiValue::Group::Padding::height);

            inner.removeFromTop(OpmGuiValue::Group::TitlePaddingTop);

            group.setViewportCustomBounds(inner.translated(-colArea.getX(), -colArea.getY()));

            juce::Rectangle<int> rect(0, 0, group.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

            body(rect);

            group.setContentHeight(rect.getY() + 20);
        };

    const auto shown = [this](SimpleView::Cat cat) { return pluginOf(ctx).isSimpleShown(cat); };

    // 1 区分ずつでは丈が余るので、いくつかの区分は 1 列へ積んである。
    layoutCol(colAmp, true, [&](juce::Rectangle<int>& rect) {
        updateRgDisplayAsOp(true);
        layoutOpAmpCat(rect);

        layoutOpOptionalCat(rect);
        });

    layoutCol(colKs, true, [&](juce::Rectangle<int>& rect) {
        layoutOpKsCat(rect);
        layoutOpDetCat(rect);

        fix.setCategoryVisible(shown(SimpleView::Fix));
        fix.layoutComponent(rect);

        layoutOpHwLfoCat(rect);
        });

    // PARAM ENV[256] (4.0.0 の TL ENV の代わり)。KEY SCALE / MUL/DET / FIX の右に、独立した列で置く
    layoutCol(colParamEnv, pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv), [&](juce::Rectangle<int>& rect) {
        opParamEnv.setCategoryVisible(true);
        opParamEnv.layoutComponent(rect);
        });

    // TAP PARAM SEQUENCER (オペレーター)。PARAM ENV の右
    layoutCol(colTapParam, pluginOf(ctx).isSimpleShown(SimpleView::TapParam), [&](juce::Rectangle<int>& rect) {
        opTapParam.setCategoryVisible(true);
        opTapParam.layoutComponent(rect);
        });

    layoutCol(colSsgHwEnv, shown(SimpleView::SsgHwAmpEnv), [&](juce::Rectangle<int>& rect) {
        ssgHwEnvOp.setCategoryVisible(true);
        ssgHwEnvOp.layoutComponent(rect);
        });

    layoutCol(colSsgSwEnv256, shown(SimpleView::SsgSwAmpEnv256), [&](juce::Rectangle<int>& rect) {
        ssgSwEnv256.setCategoryVisible(true);
        ssgSwEnv256.layoutComponent(rect);
        });

    layoutCol(colAmpMod, shown(SimpleView::WtAmpMod), [&](juce::Rectangle<int>& rect) {
        wtAmpModOp.setCategoryVisible(true);
        wtAmpModOp.layoutComponent(rect);
        });

    layoutCol(colPitchEnv, shown(SimpleView::PitchEnv), [&](juce::Rectangle<int>& rect) {
        pitchEnv.setCategoryVisible(true);
        pitchEnv.layoutComponent(rect);
        });

    layoutCol(colSsgHwPEnv, shown(SimpleView::SsgHwPitchEnv), [&](juce::Rectangle<int>& rect) {
        ssgHwPEnvOp.setCategoryVisible(true);
        ssgHwPEnvOp.layoutComponent(rect);
        });

    layoutCol(colSsgSwPEnv256, shown(SimpleView::SsgSwPitchEnv256), [&](juce::Rectangle<int>& rect) {
        ssgSwPEnv256.setCategoryVisible(true);
        ssgSwPEnv256.layoutComponent(rect);
        });

    layoutCol(colMod, shown(SimpleView::WtPitchMod), [&](juce::Rectangle<int>& rect) {
        wtModOp.setCategoryVisible(true);
        wtModOp.layoutComponent(rect);
        });

    // MASK と MML の札も 1 列へまとめてある。
    layoutCol(colMask, true, [&](juce::Rectangle<int>& rect) {
        layoutOpMaskCat(rect);

        mmlSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &mml, .paddingBottom = 0 });
        });

    stripCanvas.setSize(juce::jmax(1, x - colGap), colH);
}

void GuiOpm::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool opIeShown = visible && opIeToggle.isShown();
    const bool chIeShown = visible && chIeToggle.isShown();
    opIeToggle.setVisible(visible);
    chIeToggle.setVisible(visible);

    exportOpzx7Btn.setVisible(chIeShown);

    copyParamsToOpnaBtn.setVisible(visible);
    copyParamsToOpnBtn.setVisible(visible);
    uSep002.setVisible(visible);
    ieOpPitchEnv.setVisible(opIeShown);
    ieOpSsgSwEnv256.setVisible(opIeShown);
    ieOpSsgSwPEnv256.setVisible(opIeShown);
    ieOpSsgHwPEnv.setVisible(opIeShown);
    ieOpWtAmpMod.setVisible(opIeShown);
    ieOpSsgHwEnv.setVisible(opIeShown);
    ieOpWtMod.setVisible(opIeShown);
    ieOpChParam.setVisible(opIeShown);
    uSep004.setVisible(visible);
    ieAmpEnvG.setVisible(chIeShown);
    ieSsgHwEnv.setVisible(chIeShown);
    ieSsgHwPEnv.setVisible(chIeShown);
    ieWtMod.setVisible(chIeShown);
    ieWtAmpMod.setVisible(chIeShown);
    ieSsgSwEnv256.setVisible(chIeShown);
    ieSsgSwPEnv256g.setVisible(chIeShown);
    ieLfo.setVisible(chIeShown);
    ieUnison.setVisible(chIeShown);
    ieQuality.setVisible(chIeShown);
    ieChParam.setVisible(chIeShown);

    if (visible)
    {


        layoutMain({ .mainRect = rect, .component = &copyParamsToOpnaBtn });
        layoutMain({ .mainRect = rect, .component = &copyParamsToOpnBtn });

        // 出し入れのボタンは区切り線の下・中身の上
        uSep002.layoutComponent(rect);

        opIeToggle.layoutComponent(rect);

        if (opIeShown) {
            ieOpPitchEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpSsgSwEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpSsgSwPEnv256.layoutComponent(rect);
            ieOpSsgHwPEnv.layoutComponent(rect);
            ieOpWtAmpMod.layoutComponent(rect);
            ieOpSsgHwEnv.layoutComponent(rect);
            ieOpWtMod.layoutComponent(rect);
            rect.removeFromTop(4);
            ieOpChParam.layoutComponent(rect);
        }
        rect.removeFromTop(4);

        // 出し入れのボタンは区切り線の下・中身の上
        uSep004.layoutComponent(rect);

        chIeToggle.layoutComponent(rect);

        if (chIeShown) {
            ieAmpEnvG.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgHwEnv.layoutComponent(rect);
            ieSsgHwPEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieWtMod.layoutComponent(rect);
            ieWtAmpMod.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwPEnv256g.layoutComponent(rect);
            rect.removeFromTop(4);
            ieLfo.layoutComponent(rect);
            rect.removeFromTop(4);
            ieUnison.layoutComponent(rect);
            rect.removeFromTop(4);
            ieQuality.layoutComponent(rect);
            rect.removeFromTop(4);
            ieChParam.layoutComponent(rect);

            rect.removeFromTop(4);

            layoutMain({ .mainRect = rect, .component = &exportOpzx7Btn });
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpm::layoutOpMaskCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catMask });

    bool visibleMask = catMask.isDetailVisible();

    mask.setVisible(visibleMask);

    if (visibleMask)
    {
        layoutRow({ .rowRect = rect, .component = &mask });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }

    // MASK の下に EDIT
    opEditComponent.layoutComponentRow(rect);

    // EDIT の後ろには分類の外の行 (セパレータや MML) が続くので、
    // 板をここで閉じないと 1 行ぶん下まで伸びてしまう。
    closeCategoryBackdrops(opEditComponent.category().getParentComponent(), rect.getY());
}

void GuiOpm::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityComponent.layoutComponent(rect);
}

void GuiOpm::layoutPanCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &panCat });

    bool visible = panCat.isDetailVisible();

    panSlider.setVisibleWithLabel(visible);
    panToLBtn.setVisible(visible);
    panToCBtn.setVisible(visible);
    panToRBtn.setVisible(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &panSlider.label, .component = &panSlider });
        layoutMainThreeComps({ .rect = rect, .comp1 = &panToLBtn, .comp2 = &panToCBtn, .comp3 = &panToRBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// 選んだ Shape を実際の LFO で走らせ、折れ線にして渡す。
// 値が変わったときだけ通るので、常時の負荷は無い。
// LFO の札に合わせて、効いていないつまみを押せなくする。触れて
// しまうと、動かしたのに音が変わらない、という形で迷う。
//
// PM / AM それぞれ専用のもの (形・深さ・感度・波形) はその札に従う。
// 両方で使うもの (速さ・同期) は、どちらかが入っているあいだだけ押せる。
void GuiOpm::applyLfoActive()
{
    const bool pm = lfoPmToggle.getToggleState();
    const bool am = lfoAmToggle.getToggleState();
    const bool any = pm || am;

    lfoFreqSlider.setEnabledWithLabel(any);
    lfoSyncDelaySlider.setEnabledWithLabel(any);
    lfoSyncDelayToZeroBtn.setEnabled(any);
    lfoSyncDelayToOneBtn.setEnabled(any);
    lfoSep1.setEnabled(any);
    lfoSep2.setEnabled(any);

    lfoPgShapeSelector.setEnabledWithLabel(pm);
    lfoPmPreview.setEnabled(pm);
    lfoPmsSelector.setEnabledWithLabel(pm);
    lfoPmdSlider.setEnabledWithLabel(pm);

    lfoEgShapeSelector.setEnabledWithLabel(am);
    lfoAmSmRtSlider.setEnabledWithLabel(am);
    lfoAmPreview.setEnabled(am);
    lfoAmsSelector.setEnabledWithLabel(am);
    lfoAmdSlider.setEnabledWithLabel(am);
}

void GuiOpm::updateLfoPreviews()
{
    // 読み込み中は溜めておき、読み終えてから 1 度だけ作り直す
    if (GuiRefresh::defer(this, [this] { updateLfoPreviews(); })) return;

    // PM は -1.0〜1.0 の両振り
    lfoPmPreview.setPoints(WavePreviewSource::opmLfoPm(lfoPgShapeSelector.getSelectedItemIndex()), true);

    // AM は 0.0〜1.0 の片側。スムースの効きも見えるよう実際の値を渡す。
    lfoAmPreview.setPoints(WavePreviewSource::opmLfoAm(lfoEgShapeSelector.getSelectedItemIndex(), (float)lfoAmSmRtSlider.getValue()), false);
}

void GuiOpm::layoutHwLfoCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &lfoCat });

    bool visible = lfoCat.isDetailVisible();

    lfoFreqSlider.setVisibleWithLabel(visible);
    lfoAmSmRtSlider.setVisibleWithLabel(visible);
    lfoSyncDelaySlider.setVisibleWithLabel(visible);
    lfoSyncDelayToZeroBtn.setVisible(visible);
    lfoSyncDelayToOneBtn.setVisible(visible);
    lfoSep1.setVisible(visible);
    lfoPmToggle.setVisible(visible);
    lfoPgShapeSelector.setVisibleWithLabel(visible);
    lfoPmPreview.setVisible(visible);
    lfoPmsSelector.setVisibleWithLabel(visible);
    lfoPmdSlider.setVisibleWithLabel(visible);
    lfoSep2.setVisible(visible);
    lfoAmToggle.setVisible(visible);
    lfoEgShapeSelector.setVisibleWithLabel(visible);
    lfoAmPreview.setVisible(visible);
    lfoAmsSelector.setVisibleWithLabel(visible);
    lfoAmdSlider.setVisibleWithLabel(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &lfoFreqSlider.label, .component = &lfoFreqSlider });
        layoutMain({ .mainRect = rect, .label = &lfoAmSmRtSlider.label, .component = &lfoAmSmRtSlider });
        layoutMain({ .mainRect = rect, .label = &lfoSyncDelaySlider.label, .component = &lfoSyncDelaySlider });
        layoutMainTwoComps({ .rect = rect, .comp1 = &lfoSyncDelayToZeroBtn, .comp2 = &lfoSyncDelayToOneBtn });
		lfoSep1.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .component = &lfoPmToggle });
        layoutMain({ .mainRect = rect, .label = &lfoPgShapeSelector.label, .component = &lfoPgShapeSelector });
        lfoPmPreview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(2);

        layoutMain({ .mainRect = rect, .label = &lfoPmsSelector.label, .component = &lfoPmsSelector });
        layoutMain({ .mainRect = rect, .label = &lfoPmdSlider.label, .component = &lfoPmdSlider });
        lfoSep2.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .component = &lfoAmToggle });
        layoutMain({ .mainRect = rect, .label = &lfoEgShapeSelector.label, .component = &lfoEgShapeSelector });
        lfoAmPreview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(2);

        layoutMain({ .mainRect = rect, .label = &lfoAmsSelector.label, .component = &lfoAmsSelector });
        layoutMain({ .mainRect = rect, .label = &lfoAmdSlider.label, .component = &lfoAmdSlider });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpm::layoutOpHwLfoCat(juce::Rectangle<int>& rect)
{
    layoutRowCategory({ .rowRect = rect, .component = &cafLfo });

    bool visible = cafLfo.isDetailVisible();

    amsEnable.setVisible(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .component = &amsEnable });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpm::layoutOpKsCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &ksCat });

    bool visible = ksCat.isDetailVisible();
    FmRgAdddrKeyScaleMode mode = (FmRgAdddrKeyScaleMode)(ksMode.getSelectedItemIndex());

    ksMode.setVisibleWithLabel(visible);
    ks.setVisibleWithLabel(visible && mode == FmRgAdddrKeyScaleMode::OPM);
    ksrOPP.setVisibleWithLabel(visible && mode == FmRgAdddrKeyScaleMode::OPP);
    kslOPP.setVisibleWithLabel(visible && mode == FmRgAdddrKeyScaleMode::OPP);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &ksMode.label, .component = &ksMode });

        switch (mode) {
        case FmRgAdddrKeyScaleMode::OPM:
            layoutRow({ .rowRect = rect, .label = &ks.label, .component = &ks });
            break;
        case FmRgAdddrKeyScaleMode::OPP:
            layoutRow({ .rowRect = rect, .label = &ksrOPP.label, .component = &ksrOPP });
            layoutRow({ .rowRect = rect, .label = &kslOPP.label, .component = &kslOPP });
            break;
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpm::layoutOpDetCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catDet });

    bool visible = catDet.isDetailVisible();

    mul.setVisibleWithLabel(visible);
    mulRatio.setVisibleWithLabel(visible);
    mulRatioTo001.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo005.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo1.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo10.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo2757.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo02.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo025.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo04.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo05.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo06.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo075.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioTo08.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioPM10.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioP10.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioPM1.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioP1.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioPM01.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioP01.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioPM001.setVisible(visible && mulRatio.isVisibleNudge());
    mulRatioP001.setVisible(visible && mulRatio.isVisibleNudge());
    mulDetSep.setVisible(visible);
    dt1.setVisibleWithLabel(visible);
    dt2.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &mul.label, .component = &mul });
        mulRatio.layoutComponentRow(rect);
		if (mulRatio.isVisibleNudge())
		{
            layoutRowFiveComps({ .rect = rect, .comp1 = &mulRatioTo001, .comp2 = &mulRatioTo005, .comp3 = &mulRatioTo1, .comp4 = &mulRatioTo10, .comp5 = &mulRatioTo2757 });
            layoutRowThreeComps({ .rect = rect, .comp1 = &mulRatioTo025, .comp2 = &mulRatioTo05, .comp3 = &mulRatioTo075 });
            layoutRowFourComps({ .rect = rect, .comp1 = &mulRatioTo02, .comp2 = &mulRatioTo04, .comp3 = &mulRatioTo06, .comp4 = &mulRatioTo08 });
            layoutRowFourComps({ .rect = rect, .comp1 = &mulRatioPM10, .comp2 = &mulRatioPM1, .comp3 = &mulRatioP1, .comp4 = &mulRatioP10 });
            layoutRowFourComps({ .rect = rect, .comp1 = &mulRatioPM001, .comp2 = &mulRatioPM01, .comp3 = &mulRatioP01, .comp4 = &mulRatioP001 });
		}
        mulDetSep.layoutComponent(rect);
        layoutRow({ .rowRect = rect, .label = &dt1.label, .component = &dt1 });
        layoutRow({ .rowRect = rect, .label = &dt2.label, .component = &dt2 });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpm::layoutOpAmpCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catAmp });

    bool visible = catAmp.isDetailVisible();

    rgAr.setVisibleWithLabel(visible);
    rgD1r.setVisibleWithLabel(visible);
    rgD2r.setVisibleWithLabel(visible);
    rgD1l.setVisibleWithLabel(visible);
    rgRr.setVisibleWithLabel(visible);
    rgTl.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &rgAr.label, .component = &rgAr });
        layoutRow({ .rowRect = rect, .label = &rgD1r.label, .component = &rgD1r });
        layoutRow({ .rowRect = rect, .label = &rgD1l.label, .component = &rgD1l });
        layoutRow({ .rowRect = rect, .label = &rgD2r.label, .component = &rgD2r });
        layoutRow({ .rowRect = rect, .label = &rgRr.label, .component = &rgRr });
        layoutRow({ .rowRect = rect, .label = &rgTl.label, .component = &rgTl });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// ============================================================================
// チップ全体のエンベロープを見るグラフ
// ============================================================================
// オペレータごとのグラフと同じ作りで、対象がチップ全体の 3 つになる。
// 値が変わったときだけ描き直すので、常時の負荷は無い。
void GuiOpm::setupGlobalGraph()
{
    addAndMakeVisible(&gGraph);

    // 4.0.0: 横方向の拡大 (x1〜x32、ホイール、右ボタンで送る)
    gGraph.setZoomable(true);

    gGraphBtnAmp.setup({ .parent = *this, .title = "AMP", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnAmp.setToggleState(true, juce::dontSendNotification);
    gGraphBtnAmp.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::Amp); };

    gGraphBtnSsg256.setup({ .parent = *this, .title = "S256", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnSsg256.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::SsgSw256); };

    gGraphBtnSsgP256.setup({ .parent = *this, .title = "P256", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnSsgP256.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::SsgSwP256); };

    // PARAM ENV[256] (4.3.0)。鳴っている位置も出す
    gGraphBtnParam.setup({ .parent = *this, .title = "PRM", .isReset = false, .isResized = false, .isRadio = true });
    gGraphBtnParam.onClick = [this] { setGlobalGraphMode(GlobalGraphMode::ParamEnv256); };

    auto repaintGraph = [this]() {
        if (this->isUpdatingGraph) return;

        // 旗は必ず下ろす。途中で抜けたときに立ちっぱなしになると、
        // 以後グラフの更新が全部素通りしてしまうため。
        const juce::ScopedValueSetter<bool> guard(this->isUpdatingGraph, true);

        this->updateGlobalGraph();
        };

    ampEnvComponent.setupGraph(repaintGraph);
    ssgSwEnv256g.setupGraph(repaintGraph);
    ssgSwPEnv256g.setupGraph(repaintGraph);
    paramEnv.setupGraph(repaintGraph);

    gGraphSeparator.setupComponent(*this);
}

void GuiOpm::layoutGlobalGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(OpmGuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    gGraphSeparator.layoutComponentBottom(mainArea);

    auto btnArea = mainArea.removeFromBottom(OpmGuiValue::MainGroup::Graph::ButtonHeight);
    int btnWidth = btnArea.getWidth() / 4;

    gGraphBtnAmp.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsg256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsgP256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnParam.setBounds(btnArea);

    gGraph.setBounds(mainArea);
}

void GuiOpm::updateGlobalGraph()
{
    // カーブモードが有効かどうかを判定
    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    bool isCurveMode = pluginOf(ctx).prCurve.getEnable();
    if (currentGlobalGraphMode == GlobalGraphMode::SsgSw256) {
        ssgSwEnv256g.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
    else if (currentGlobalGraphMode == GlobalGraphMode::SsgSwP256) {
        ssgSwPEnv256g.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
    else if (currentGlobalGraphMode == GlobalGraphMode::ParamEnv256) {
        paramEnv.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
    else {
        ampEnvComponent.updateGraph(gGraph, p_curveCore, isCurveMode, 0);
    }
}

void GuiOpm::setGlobalGraphMode(GlobalGraphMode mode)
{
    currentGlobalGraphMode = mode;

    // ラジオボタン的な排他制御
    gGraphBtnAmp.setToggleState(mode == GlobalGraphMode::Amp, juce::dontSendNotification);
    gGraphBtnSsg256.setToggleState(mode == GlobalGraphMode::SsgSw256, juce::dontSendNotification);
    gGraphBtnSsgP256.setToggleState(mode == GlobalGraphMode::SsgSwP256, juce::dontSendNotification);
    gGraphBtnParam.setToggleState(mode == GlobalGraphMode::ParamEnv256, juce::dontSendNotification);

    updateGlobalGraph();
}

// つまみが動いたら、上の絵を描き直してもらうためのつなぎ。
//
// グラフそのものはここには無い。オペレータの数だけ同時に出るので、
// 設定の側で持つわけにいかない。描き直すのは TARGET が指している
// 1 枚だけでよい。ほかのオペレータの値は変わっていない。
void GuiOpm::setupOpGraphWiring()
{
    auto repaintGraph = [this]() {
        if (this->isUpdatingGraph) return; // 既に更新中なら無視

        // 旗は必ず下ろす。途中で抜けたときに立ちっぱなしになると、
        // 以後グラフの更新が全部素通りしてしまうため。
        const juce::ScopedValueSetter<bool> guard(this->isUpdatingGraph, true);

        this->updateOpGraph(this->currentOp());
        };

    bypass.onStateChange = repaintGraph;
    xof.onStateChange = repaintGraph;
    kor.onStateChange = repaintGraph;

    rgAr.onValueChange = repaintGraph;
    rgD1r.onValueChange = repaintGraph;
    rgD2r.onValueChange = repaintGraph;
    rgD1l.onValueChange = repaintGraph;
    rgRr.onValueChange = repaintGraph;
    rgTl.onValueChange = repaintGraph;

    pitchEnv.setupGraph(repaintGraph);
    ssgSwEnv256.setupGraph(repaintGraph);
    ssgSwPEnv256.setupGraph(repaintGraph);
    opParamEnv.setupGraph(repaintGraph);
}

// すべてのオペレータの枠を描き直す。
//
// つまみから描き直すのは TARGET で選んでいるオペレータだけなので、
// ファイルを読み込んだあとは、ほかの枠が前の値のまま残っていた。
void GuiOpm::updateOpGraphs()
{
    for (int i = 0; i < OpmPrValue::ops; ++i) updateOpGraph(i);
}

// 枠に出すエンベロープを描き直す。
//
// 枠はオペレータの数だけ同時に出るので、値をつまみから読むわけには
// いかない。接頭辞を頼りにパラメータから直に採る。
void GuiOpm::updateOpGraph(int opIndex)
{
    auto& apvts = pluginOf(ctx).apvts;
    auto& graph = cells[(size_t)opIndex].graph();

    const juce::String code = OpmPrKey::prefix + CPK::op + juce::String(opIndex);

    // カーブモードが有効かどうかを判定
    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    bool isCurveMode = pluginOf(ctx).prCurve.getEnable();

    int posIdx = opIndex + 1; // Position::Op1 = 1, Op2 = 2 ... (Common=0) に合わせる

    // -------------------------------------------------------------
    // Helper: 幅の計算 (Amp 用)
    // -------------------------------------------------------------
    auto rateToWidth = [](float rateValue, float maxRate, float maxWidth = 150.0f) {
        if (maxRate <= 0.0001f) return maxWidth;

        if (rateValue <= 0.0f) return maxWidth;

        float norm = 1.0f - (rateValue / maxRate);

        return maxWidth * norm;
        };

    // -------------------------------------------------------------
    // Helper: カーブ関数を生成する
    // -------------------------------------------------------------
    auto getCurveFunc = [this, isCurveMode](int posIdx, int targetIdx, int prmIdx) {
        return [this, isCurveMode, posIdx, targetIdx, prmIdx](float progress) -> float {
            if (!isCurveMode || p_curveCore == nullptr) return progress;
            return p_curveCore->process(posIdx, targetIdx, prmIdx, progress);
            };
        };

    // =============================================================
    // Pitch Env
    // =============================================================
    if (currentGraphMode == GuiEnvGraphMode::Pitch) {
        // KEEP のときはカーブを効かせない。音の側も補間そのものを止めてある。
        const bool keepOn = GuiGraphValues::pitchEnvKeep(apvts, code);

        // オペレータの区分は「入れる」札なので、切ってあるときが素通し。
        graph.updateBypass(!GuiGraphValues::flag(apvts, code + CPK::PitchAdsr::enable));
        graph.setKeepLevels(keepOn);
        graph.updatePitchEnv(GuiGraphValues::pitchEnv(apvts, code),
            keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, posIdx);
        graph.setLiveSource(GuiGraphValues::liveOf(ctx.audioProcessor.stepTables, code + LiveKey::pitchEnv), ctx.audioProcessor.envLiveRate());
    }
    // =============================================================
    // SSG SW Env 11
    // =============================================================
    else if (currentGraphMode == GuiEnvGraphMode::SsgSw256) {
        const auto v = GuiGraphValues::ssgSwEnv256(apvts, ctx.audioProcessor.stepTables, code);
        const bool keepOn = GuiGraphValues::ssgSwEnv256Keep(apvts, code);

        graph.updateBypass(!GuiGraphValues::flag(apvts, code + CPK::SsgSwEnv256::enable));
        graph.setKeepLevels(keepOn);
        graph.updateSsgSwEnv256(v,
            keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, posIdx);
        graph.setLiveSource(GuiGraphValues::liveOfTable(ctx.audioProcessor.stepTables, ctx.audioProcessor.patterns.tableKeyFor(code + CPK::ssgSwEnv256)), ctx.audioProcessor.envLiveRate());
    }
    // =============================================================
    // SSG SW PEnv 11
    // =============================================================
    else if (currentGraphMode == GuiEnvGraphMode::SsgSwP256) {
        const auto v = GuiGraphValues::ssgSwPEnv256(apvts, ctx.audioProcessor.stepTables, code);
        const bool keepOn = GuiGraphValues::ssgSwPEnv256Keep(apvts, code);

        graph.updateBypass(!GuiGraphValues::flag(apvts, code + CPK::SsgSwPEnv256::enable));
        graph.setKeepLevels(keepOn);
        graph.updateSsgSwPEnv256(v,
            keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, posIdx);
        graph.setLiveSource(GuiGraphValues::liveOfTable(ctx.audioProcessor.stepTables, ctx.audioProcessor.patterns.tableKeyFor(code + CPK::ssgSwPEnv256)), ctx.audioProcessor.envLiveRate());
    }
    // =============================================================
    // PARAM ENV[256] (4.3.0)。値は TARGET の組から。鳴っている位置も出す
    // =============================================================
    else if (currentGraphMode == GuiEnvGraphMode::ParamEnv256) {
        GuiComponentStepEnv::drawParamGraph(graph, ctx, opParamEnv.getSpec(), code);
    }
    // =============================================================
    // Amp Env
    // =============================================================
    else {
        bool isBypass = GuiGraphValues::flag(apvts, code + CPK::Fm::bypass);

        graph.updateBypass(isBypass);

        if (isBypass) {
            graph.repaint();

            return;
        }

        bool isXof = GuiGraphValues::flag(apvts, code + CPK::Fm::xof);
        bool isKor = GuiGraphValues::flag(apvts, code + CPK::Fm::kor);

        float arMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgAr);
        float d1rMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgD1r);
        float d2rMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgD2r);
        float d1lMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgD1l);
        float rrMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgRr);
        float tlMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgTl);

        float arVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgAr);
        float d1rVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgD1r);
        float d2rVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgD2r);
        float d1lVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgD1l);
        float rrVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgRr);
        float tlVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgTl);

        float sl = (d1lMax - d1lVal) / d1lMax; // 15=0.0, 0=1.0
        float tlScale = 1.0f - (tlVal / tlMax); // TL=127で無音

        std::vector<GuiEnvelopeGraph::PhaseDef> phases;
        GuiColor::Ref color = GuiColor::FmEnvGraph::Fill;
        int targetIdx = (int)CurveParams::Target::AmpEnv; // または RegValue

        float currentTotalWidth = 0.0f;

        // 1. Attack
        float attackWidth = rateToWidth(arVal, arMax);
        phases.push_back({
            .widthPx = attackWidth, .startLevel = 0.0f, .endLevel = 1.0f * tlScale, .color = color,
            .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Ar),
            .phaseLineColor = GuiColor::FmEnvGraph::AttackLine, .liveStep = LivePosition::attack
            });
        currentTotalWidth += attackWidth;

        // 2. Decay 1
        float decayWidth = rateToWidth(d1rVal, d1rMax);
        phases.push_back({
            .widthPx = decayWidth, .startLevel = 1.0f * tlScale, .endLevel = sl * tlScale, .color = color,
            .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Dr),
            .phaseLineColor = GuiColor::FmEnvGraph::DecayLine, .liveStep = LivePosition::decay
            });
        currentTotalWidth += decayWidth;

        // 3. Sustain (D2R) の実線部分 (キーオン中)
        float releaseStartLevel = sl;
        float keyOnWidth = 60.0f;
        float sustainTotalWidth = 0.0f;

        if (d2rVal > 0.0f && d2rVal < d2rMax) {
            sustainTotalWidth = rateToWidth(d2rVal, d2rMax, 300.0f);

            // カーブを加味したレベル計算
            auto curveFunce = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Sr);
            float rrCurvedRatio = curveFunce(0.5f);
            releaseStartLevel = sl - (sl * rrCurvedRatio);

            phases.push_back({
                .widthPx = sustainTotalWidth, .startLevel = sl * tlScale, .endLevel = 0.0f, .color = color,
                .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Sr),
                .phaseLineColor = GuiColor::FmEnvGraph::SustainLine, .liveStep = LivePosition::sustain
                });

            currentTotalWidth += sustainTotalWidth * 0.5f;
        }
        else {
            phases.push_back({ .widthPx = keyOnWidth, .startLevel = sl * tlScale, .endLevel = sl * tlScale, .color = color, .phaseLineColor = GuiColor::FmEnvGraph::SustainLine, .liveStep = LivePosition::sustain });

            currentTotalWidth += keyOnWidth;
        }
        float noteOffPositionX = currentTotalWidth;

        // 4. Release
        if (isXof) {
            phases.push_back({
                .widthPx = 100.0f,
                .startLevel = releaseStartLevel * tlScale,
                .endLevel = releaseStartLevel * tlScale,
                .isDashed = true,
                .color = GuiColor::FmEnvGraph::Release,
                .moveToStart = true,
                .startXOffsetPx = noteOffPositionX, .liveStep = LivePosition::release
                });
        }
        else if (isKor) {
            phases.push_back({
                .widthPx = rateToWidth(rrVal, rrMax),
                .startLevel = releaseStartLevel * tlScale,
                .endLevel = releaseStartLevel * tlScale,
                .color = GuiColor::FmEnvGraph::Release,
                .moveToStart = true,
                .startXOffsetPx = noteOffPositionX, .liveStep = LivePosition::release
                });
        }
        else {
            phases.push_back({
                .widthPx = rateToWidth(rrVal, rrMax),
                .startLevel = releaseStartLevel * tlScale,
                .endLevel = 0.0f,
                .color = d2rVal > 0.0f ? GuiColor::Ref(GuiColor::FmEnvGraph::Release) : color,
                .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Rr),
                .moveToStart = true,
                .startXOffsetPx = noteOffPositionX,
                .isMax = (rrVal == rrMax), .liveStep = LivePosition::release
                });
        }

        graph.setEnvelope(GuiEnvelopeGraph::EnvType::Amp, "Amp Env", phases);

        // 鳴っている位置 (グラフの縦線)
        graph.setLiveSource(GuiGraphValues::liveOf(ctx.audioProcessor.stepTables, code + LiveKey::eg), ctx.audioProcessor.envLiveRate());
    }

    graph.repaint();
}

void GuiOpm::layoutOpOptionalCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catOptional });

    bool visible = catOptional.isDetailVisible();

    opDelay.setVisibles(visible);
    opDelayNudge.setVisibles(visible && opDelay.isVisibleNudge());
    opDelaySeparator.setVisible(visible);
    xof.setVisible(visible);
    kor.setVisible(visible);
    bypass.setVisible(visible);

    if (visible)
    {
        opDelay.layoutComponentRow(rect);

        if (opDelay.isVisibleNudge()) opDelayNudge.layoutComponentRow(rect);

        opDelaySeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &xof });
        layoutRow({ .rowRect = rect, .component = &kor });
        layoutRow({ .rowRect = rect, .component = &bypass });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpm::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiOpm::copyParams(CopyOpm& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback = feedbackSlider.getValue();
    copyObj.pan.pan = panSlider.getValue();

    copyObj.lfo.freq = lfoFreqSlider.getValue();
    copyObj.lfo.syncDelay = lfoSyncDelaySlider.getValue();
    copyObj.lfo.pgIndex = lfoPgShapeSelector.getSelectedId();
    copyObj.lfo.egIndex = lfoEgShapeSelector.getSelectedId();
    copyObj.lfo.amSmoothRate = lfoAmSmRtSlider.getValue();
    copyObj.lfo.pm = lfoPmToggle.getToggleState();
    copyObj.lfo.am = lfoAmToggle.getToggleState();
    copyObj.lfo.pmd = lfoPmdSlider.getValue();
    copyObj.lfo.pmsIndex = lfoPmsSelector.getSelectedId();
    copyObj.lfo.amd = lfoAmdSlider.getValue();
    copyObj.lfo.amsIndex = lfoAmsSelector.getSelectedId();

    unisonComponent.copyParams(copyObj.unison);
}

void GuiOpm::copyOpParams(int p, CopyOpmOp& copyObj) {
    copyObj.detune.mul = mul.getSelectedId();
    copyObj.detune.mulRatio = mulRatio.getValue();
    copyObj.detune.dt = dt1.getValue();
    copyObj.detune.dt2 = dt2.getValue();
    copyObj.aAdsr.ar = rgAr.getValue();
    copyObj.aAdsr.d1r = rgD1r.getValue();
    copyObj.aAdsr.d1l = rgD1l.getValue();
    copyObj.aAdsr.d2r = rgD2r.getValue();
    copyObj.aAdsr.rr = rgRr.getValue();
    copyObj.aAdsr.tl = rgTl.getValue();
    copyObj.aAdsr.bypass = bypass.getToggleState();
    copyObj.aAdsr.kor = kor.getToggleState();
    copyObj.aAdsr.xof = xof.getToggleState();
    copyObj.aAdsr.mode = (FmRgAdddrKeyScaleMode)ksMode.getSelectedId();
    copyObj.aAdsr.ks = ks.getSelectedId();
    copyObj.aAdsr.ksrOPP = ksrOPP.getValue();
    copyObj.aAdsr.kslOPP = kslOPP.getValue();
    copyObj.lfo.amsEn = amsEnable.getToggleState();

    copyObj.mask.mask = mask.getToggleState();

    fix.copyParams(copyObj.fix);
    pitchEnv.copyParams(copyObj.pAdsr);
}

void GuiOpm::pasteParams(CopyOpm& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    feedbackSlider.setValue(copyObj.fmBase.feedback, juce::sendNotification);
    panSlider.setValue(copyObj.pan.pan, juce::sendNotification);

    lfoFreqSlider.setValue(copyObj.lfo.freq, juce::sendNotification);
    lfoSyncDelaySlider.setValue(copyObj.lfo.syncDelay, juce::sendNotification);
    lfoPgShapeSelector.setSelectedId(copyObj.lfo.pgIndex, juce::sendNotification);
    lfoEgShapeSelector.setSelectedId(copyObj.lfo.egIndex, juce::sendNotification);
    lfoAmSmRtSlider.setValue(copyObj.lfo.amSmoothRate, juce::sendNotification);
    lfoPmToggle.setToggleState(copyObj.lfo.pm, juce::sendNotification);
    lfoAmToggle.setToggleState(copyObj.lfo.am, juce::sendNotification);
    lfoPmdSlider.setValue(copyObj.lfo.pmd, juce::sendNotification);
    lfoPmsSelector.setSelectedId(copyObj.lfo.pmsIndex, juce::sendNotification);
    lfoAmdSlider.setValue(copyObj.lfo.amd, juce::sendNotification);
    lfoAmsSelector.setSelectedId(copyObj.lfo.amsIndex, juce::sendNotification);

    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpm::pasteOpParams(int p, CopyOpmOp& copyObj) {
    mul.setSelectedId(copyObj.detune.mul, juce::sendNotification);
    mulRatio.setValue(copyObj.detune.mulRatio, juce::sendNotification);
    dt1.setValue(copyObj.detune.dt, juce::sendNotification);
    dt2.setValue(copyObj.detune.dt2, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    rgD1r.setValue(copyObj.aAdsr.d1r, juce::sendNotification);
    rgD1l.setValue(copyObj.aAdsr.d1l, juce::sendNotification);
    rgD2r.setValue(copyObj.aAdsr.d2r, juce::sendNotification);
    rgRr.setValue(copyObj.aAdsr.rr, juce::sendNotification);
    rgTl.setValue(copyObj.aAdsr.tl, juce::sendNotification);
    bypass.setToggleState(copyObj.aAdsr.bypass, juce::sendNotification);
    kor.setToggleState(copyObj.aAdsr.kor, juce::sendNotification);
    xof.setToggleState(copyObj.aAdsr.xof, juce::sendNotification);
    ksMode.setSelectedId((int)copyObj.aAdsr.mode, juce::sendNotification);
    ks.setSelectedId(copyObj.aAdsr.ks, juce::sendNotification);
    ksrOPP.setValue(copyObj.aAdsr.ksrOPP, juce::sendNotification);
    kslOPP.setValue(copyObj.aAdsr.kslOPP, juce::sendNotification);
    amsEnable.setToggleState(copyObj.lfo.amsEn, juce::sendNotification);

    mask.setToggleState(copyObj.mask.mask, juce::sendNotification);

    fix.pasteParams(copyObj.fix);
    pitchEnv.pasteParams(copyObj.pAdsr);
}

void GuiOpm::copyParamsOpn(CopyOpnOpm& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback = feedbackSlider.getValue();

    unisonComponent.copyParams(copyObj.unison);
}

void GuiOpm::copyOpParamsOpn(int p, CopyOpnOpmOp& copyObj) {
    copyObj.detune.mul = mul.getSelectedId();
    copyObj.detune.dt = dt1.getValue();
    copyObj.aAdsr.ar = rgAr.getValue();
    copyObj.aAdsr.dr = rgD1r.getValue();
    copyObj.aAdsr.sl = rgD1l.getValue();
    copyObj.aAdsr.sr = rgD2r.getValue();
    copyObj.aAdsr.rr = rgRr.getValue();
    copyObj.aAdsr.tl = rgTl.getValue();
    copyObj.aAdsr.bypass = bypass.getToggleState();
    copyObj.aAdsr.kor = kor.getToggleState();
    copyObj.aAdsr.xof = xof.getToggleState();
    copyObj.aAdsr.ks = ks.getSelectedId();

    copyObj.mask.mask = mask.getToggleState();

    fix.copyParams(copyObj.fix);
    pitchEnv.copyParams(copyObj.pAdsr);
}

void GuiOpm::pasteParamsOpn(CopyOpnOpm& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    feedbackSlider.setValue(copyObj.fmBase.feedback, juce::sendNotification);

    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpm::pasteOpParamsOpn(int p, CopyOpnOpmOp& copyObj) {
    mul.setSelectedId(copyObj.detune.mul, juce::sendNotification);
    dt1.setValue(copyObj.detune.dt, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    rgD1r.setValue(copyObj.aAdsr.dr, juce::sendNotification);
    rgD1l.setValue(copyObj.aAdsr.sl, juce::sendNotification);
    rgD2r.setValue(copyObj.aAdsr.sr, juce::sendNotification);
    rgRr.setValue(copyObj.aAdsr.rr, juce::sendNotification);
    rgTl.setValue(copyObj.aAdsr.tl, juce::sendNotification);
    bypass.setToggleState(copyObj.aAdsr.bypass, juce::sendNotification);
    kor.setToggleState(copyObj.aAdsr.kor, juce::sendNotification);
    xof.setToggleState(copyObj.aAdsr.xof, juce::sendNotification);
    ks.setSelectedId(copyObj.aAdsr.ks, juce::sendNotification);

    mask.setToggleState(copyObj.mask.mask, juce::sendNotification);

    fix.pasteParams(copyObj.fix);
    pitchEnv.pasteParams(copyObj.pAdsr);
}

void GuiOpm::copyParamsOpnaOpn(CopyOpnaOpnOpm& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback = feedbackSlider.getValue();

    unisonComponent.copyParams(copyObj.unison);
}

void GuiOpm::copyOpParamsOpnaOpn(int p, CopyOpnaOpnOpmOp& copyObj) {
    copyObj.detune.mul = mul.getSelectedItemIndex();
    copyObj.detune.dt = dt1.getValue();
    copyObj.aAdsr.ar = rgAr.getValue();
    copyObj.aAdsr.dr = rgD1r.getValue();
    copyObj.aAdsr.sl = rgD1l.getValue();
    copyObj.aAdsr.sr = rgD2r.getValue();
    copyObj.aAdsr.rr = rgRr.getValue();
    copyObj.aAdsr.tl = rgTl.getValue();
    copyObj.aAdsr.bypass = bypass.getToggleState();
    copyObj.aAdsr.kor = kor.getToggleState();
    copyObj.aAdsr.xof = xof.getToggleState();
    copyObj.aAdsr.ks = ks.getSelectedId();

    copyObj.mask.mask = mask.getToggleState();

    fix.copyParams(copyObj.fix);
    pitchEnv.copyParams(copyObj.pAdsr);
}

void GuiOpm::pasteParamsOpnaOpn(CopyOpnaOpnOpm& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    feedbackSlider.setValue(copyObj.fmBase.feedback, juce::sendNotification);

    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpm::pasteOpParamsOpnaOpn(int p, CopyOpnaOpnOpmOp& copyObj) {
    mul.setSelectedItemIndex(copyObj.detune.mul, juce::sendNotification);
    dt1.setValue(copyObj.detune.dt, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    rgD1r.setValue(copyObj.aAdsr.dr, juce::sendNotification);
    rgD1l.setValue(copyObj.aAdsr.sl, juce::sendNotification);
    rgD2r.setValue(copyObj.aAdsr.sr, juce::sendNotification);
    rgRr.setValue(copyObj.aAdsr.rr, juce::sendNotification);
    rgTl.setValue(copyObj.aAdsr.tl, juce::sendNotification);
    bypass.setToggleState(copyObj.aAdsr.bypass, juce::sendNotification);
    kor.setToggleState(copyObj.aAdsr.kor, juce::sendNotification);
    xof.setToggleState(copyObj.aAdsr.xof, juce::sendNotification);
    ks.setSelectedId(copyObj.aAdsr.ks, juce::sendNotification);

    mask.setToggleState(copyObj.mask.mask, juce::sendNotification);

    fix.pasteParams(copyObj.fix);
    pitchEnv.pasteParams(copyObj.pAdsr);
}

void GuiOpm::importPitchEnvParam(int opIndex) {
    pitchEnv.importParams();
}

void GuiOpm::exportPitchEnvParam(int opIndex) {
    pitchEnv.exportParams();
}

void GuiOpm::importLfoParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindLfoOpm },
        [this](const juce::File& file) { applyLfoParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpm::applyLfoParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(lfoCat, file, opmLfoFormat.name);


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultLfoParamDir = file.getParentDirectory().getFullPathName();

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

            setImportingLfoParams(lines, index);
        }

        Io::ParamWriter writer(opmLfoFormat);

        writeLfoParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, opmLfoFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    lfoFreqSlider.setValue(reader->getInt("lfoFreq", (int)lfoFreqSlider.getValue()), juce::sendNotification);
    lfoSyncDelaySlider.setValue(reader->getInt("lfoSyncDelay", (int)lfoSyncDelaySlider.getValue()), juce::sendNotification);
    lfoPmToggle.setToggleState(reader->getBool("lfoPm", lfoPmToggle.getToggleState()), juce::sendNotification);
    lfoPgShapeSelector.setSelectedItemIndex(reader->getInt("lfoPgShape", lfoPgShapeSelector.getSelectedItemIndex()), juce::sendNotification);
    lfoPmsSelector.setSelectedItemIndex(reader->getInt("lfoPms", lfoPmsSelector.getSelectedItemIndex()), juce::sendNotification);
    lfoPmdSlider.setValue(reader->getInt("lfoPmd", (int)lfoPmdSlider.getValue()), juce::sendNotification);
    lfoAmToggle.setToggleState(reader->getBool("lfoAm", lfoAmToggle.getToggleState()), juce::sendNotification);
    lfoAmSmRtSlider.setValue(reader->getFloat("lfoAmSmRt", (float)lfoAmSmRtSlider.getValue()), juce::sendNotification);
    lfoEgShapeSelector.setSelectedItemIndex(reader->getInt("lfoEgShape", lfoEgShapeSelector.getSelectedItemIndex()), juce::sendNotification);
    lfoAmsSelector.setSelectedItemIndex(reader->getInt("lfoAms", lfoAmsSelector.getSelectedItemIndex()), juce::sendNotification);
    lfoAmdSlider.setValue(reader->getInt("lfoAmd", (int)lfoAmdSlider.getValue()), juce::sendNotification);

    auto amsValues = reader->getIntArray("amsEnable");

    for (int i = 0; i < OpmPrValue::ops && i < (int)amsValues.size(); i++) {
        amsEnable.setToggleState(amsValues[(size_t)i] != 0, juce::sendNotification);
    }
}

void GuiOpm::exportLfoParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindLfoOpm }, Io::Extension::OpmLfoParam,
        [this](const juce::File& file) { writeLfoParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpm::writeLfoParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultLfoParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opmLfoFormat);
    writeLfoParams(writer);

    CategoryLabel::write(lfoCat, writer, file);
    writer.writeTo(file);
}

void GuiOpm::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpm::applyQualityParamFile(const juce::File& file)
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

void GuiOpm::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality }, Io::Extension::QualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpm::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(qualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiOpm::importSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.importParams();
}

void GuiOpm::exportSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.exportParams();
}

void GuiOpm::importSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.importParams();
}

void GuiOpm::exportSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.exportParams();
}

void GuiOpm::importOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.importParams();
}

void GuiOpm::exportOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.exportParams();
}

void GuiOpm::importOpWtAmpModParam(int opIndex) {
    wtAmpModOp.importParams();
}

void GuiOpm::exportOpWtAmpModParam(int opIndex) {
    wtAmpModOp.exportParams();
}

void GuiOpm::importOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.importParams();
}

void GuiOpm::exportOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.exportParams();
}

void GuiOpm::importOpWtModParam(int opIndex) {
    wtModOp.importParams();
}

void GuiOpm::exportOpWtModParam(int opIndex) {
    wtModOp.exportParams();
}

void GuiOpm::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "OPM" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiOpm::applyChParamFile(const juce::File& file) {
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

        updateOpGraphs();

        Io::ParamWriter writer(opmFormat);

        presetName.clearCategoryLabels();
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, opmFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    readChParams(*reader);

    updateOpGraphs();

    presetName.loadChannelLabel(file, &*reader);
}

void GuiOpm::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "OPM" }, Io::Extension::opmParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpm::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opmFormat);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

void GuiOpm::importOpChParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpmOp },
        [this, opIndex](const juce::File& file) { applyOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpm::applyOpChParamFile(int opIndex, const juce::File& file)
{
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

            setImportingOpChFileParams(opIndex, lines, index);
        }

        updateOpGraph(opIndex);

        Io::ParamWriter writer(opmOpFormat);

        CategoryLabel::clearAll(ctx, opLabels().key(opIndex) + "_");
        writeOpChFileParams(opIndex, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, opmOpFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    const auto oldLabel = NameLabel::get(ctx, opLabels(), opIndex);

    readOpParams(opIndex, *reader);

    NameLabel::afterLoad(ctx, *this, opLabels(), opIndex, oldLabel);

    updateOpGraph(opIndex);
}

void GuiOpm::exportOpChParam(int opIndex)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpmOp }, Io::Extension::opmOpParam,
        [this, opIndex](const juce::File& file) { writeOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpm::writeOpChParamFile(int opIndex, const juce::File& file)
{
    if (file == juce::File{}) return;

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opmOpFormat);
    writeOpChFileParams(opIndex, writer);

    writer.writeTo(file);
}


// チャンネル 1 つぶん。
void GuiOpm::readChParams(const Io::ParamReader& reader) {
    // Level
    levelComponent.readParams(reader, "level");
    tapAmpSeq.readParams(reader, "tapAmp");
    tapPitchSeq.readParams(reader, "tapPitch");
    tapParamSeq.readParams(reader, "tapParam");
    paramEnv.readParams(reader, "paramEnv");

    // Algorithm & Feedback
    algSelector.setSelectedId(reader.getInt("alg", algSelector.getSelectedId()), juce::sendNotification);
    feedbackSlider.setValue(reader.getInt("feedback", (int)feedbackSlider.getValue()), juce::sendNotification);

    updateAlgorithmDisplay();

    // Panpot
    panSlider.setValue(reader.getFloat("pan", (float)panSlider.getValue()), juce::sendNotification);

    // OPM LFO
    lfoFreqSlider.setValue(reader.getFloat("lfoFreq", (float)lfoFreqSlider.getValue()), juce::sendNotification);
    lfoSyncDelaySlider.setValue(reader.getFloat("lfoSyncDelay", (float)lfoSyncDelaySlider.getValue()), juce::sendNotification);
    lfoPmToggle.setToggleState(reader.getBool("lfoPm", lfoPmToggle.getToggleState()), juce::sendNotification);
    lfoPgShapeSelector.setSelectedId(reader.getInt("lfoPgShape", lfoPgShapeSelector.getSelectedId()), juce::sendNotification);
    lfoPmsSelector.setSelectedId(reader.getInt("lfoPms", lfoPmsSelector.getSelectedId()), juce::sendNotification);
    lfoPmdSlider.setValue(reader.getFloat("lfoPmd", (float)lfoPmdSlider.getValue()), juce::sendNotification);
    lfoAmToggle.setToggleState(reader.getBool("lfoAm", lfoAmToggle.getToggleState()), juce::sendNotification);
    lfoAmSmRtSlider.setValue(reader.getFloat("lfoAmSmRt", (float)lfoAmSmRtSlider.getValue()), juce::sendNotification);
    lfoEgShapeSelector.setSelectedId(reader.getInt("lfoEgShape", lfoEgShapeSelector.getSelectedId()), juce::sendNotification);
    lfoAmsSelector.setSelectedId(reader.getInt("lfoAms", lfoAmsSelector.getSelectedId()), juce::sendNotification);
    lfoAmdSlider.setValue(reader.getFloat("lfoAmd", (float)lfoAmdSlider.getValue()), juce::sendNotification);

    // Components (Global)
    ssgHwEnv.readParams(reader, "ssgHwEnv");
    ssgHwPEnv.readParams(reader, "ssgHwPEnv");
    ssgSwEnv256g.readParams(reader, "ssgSwEnv256");
    algEnv.readParams(reader, "algEnv");
    qualityComponent.readParams(reader, "quality");
    unisonComponent.readParams(reader, "unison");

    for (int i = 0; i < OpmPrValue::ops; i++) {
        withOp(i, [this, &reader, i] { readOpParams(i, reader.arrayItem(Io::ParamKey::ops, i)); });
    }

    ampEnvComponent.readParams(reader, "ampEnv");

    ssgSwPEnv256g.readParams(reader, "ssgSwPEnv256");

    modComponent.readParams(reader, "wtMod");
    ampModComponent.readParams(reader, "wtAmpMod");
}

// オペレータ 1 つぶん。並びの中のひとつを渡してもらう。
//
// 名前で引くので、他の音源のファイルを読ませても、こちらに無い
// 項目は勝手に読み飛ばされる。行数を数えて飛ばす細工が要らない。
// オペレーターに付ける名前のまとまり (4.5.0)
NameLabel::Group GuiOpm::opLabels()
{
    return NameLabel::ops(OpmPrKey::prefix, OpmPrValue::ops);
}

void GuiOpm::readOpParams(int opIndex, const Io::ParamReader& r) {
    NameLabel::read(ctx, r, opLabels(), opIndex);
    CategoryLabel::readAll(ctx, r, opLabels().key(opIndex) + "_");

    // Mul / Dt
    mul.setSelectedId(r.getInt("mul", mul.getSelectedId()), juce::sendNotification);
    mulRatio.setValue(r.getFloat("mulRatio", (float)mulRatio.getValue()), juce::sendNotification);
    dt1.setValue(r.getFloat("dt1", (float)dt1.getValue()), juce::sendNotification);
    dt2.setValue(r.getFloat("dt2", (float)dt2.getValue()), juce::sendNotification);

    // Env
    rgAr.setValue(r.getFloat("ar", (float)rgAr.getValue()), juce::sendNotification);
    rgD1r.setValue(r.getFloat("d1r", (float)rgD1r.getValue()), juce::sendNotification);
    rgD1l.setValue(r.getFloat("d1l", (float)rgD1l.getValue()), juce::sendNotification);
    rgD2r.setValue(r.getFloat("d2r", (float)rgD2r.getValue()), juce::sendNotification);
    rgRr.setValue(r.getFloat("rr", (float)rgRr.getValue()), juce::sendNotification);
    rgTl.setValue(r.getFloat("tl", (float)rgTl.getValue()), juce::sendNotification);

    // Key Scale
    ksMode.setSelectedId(r.getInt("ksMode", ksMode.getSelectedId()), juce::sendNotification);
    ks.setSelectedId(r.getInt("ks", ks.getSelectedId()), juce::sendNotification);
    ksrOPP.setValue(r.getFloat("ksrOPP", (float)ksrOPP.getValue()), juce::sendNotification);
    kslOPP.setValue(r.getFloat("kslOPP", (float)kslOPP.getValue()), juce::sendNotification);

    // Optional / AM / Mask
    amsEnable.setToggleState(r.getBool("amsEnable", amsEnable.getToggleState()), juce::sendNotification);
    bypass.setToggleState(r.getBool("bypass", bypass.getToggleState()), juce::sendNotification);
    xof.setToggleState(r.getBool("xof", xof.getToggleState()), juce::sendNotification);
    kor.setToggleState(r.getBool("kor", kor.getToggleState()), juce::sendNotification);
    mask.setToggleState(r.getBool("mask", mask.getToggleState()), juce::sendNotification);

    // Components
    fix.readParams(r, "fix");
    pitchEnv.readParams(r, "pitchEnv");
    ssgSwEnv256.readParams(r, "ssgSwEnv256");
    ssgSwPEnv256.readParams(r, "ssgSwPEnv256");
    ssgHwPEnvOp.readParams(r, "ssgHwPEnv");
    wtAmpModOp.readParams(r, "wtAmpMod");
    opParamEnv.readParams(r, "paramEnv");
    opTapParam.readParams(r, "tapParam");
    ssgHwEnvOp.readParams(r, "ssgHwEnv");
    wtModOp.readParams(r, "wtMod");
}

void GuiOpm::writeOpParams(int opIndex, Io::ParamWriter& w) {
    NameLabel::write(ctx, w, opLabels(), opIndex);
    CategoryLabel::writeAll(ctx, w, opLabels().key(opIndex) + "_");

    // Mul / Dt
    w.set("mul", mul.getSelectedId());
    w.set("mulRatio", (float)mulRatio.getValue());
    w.set("dt1", (float)dt1.getValue());
    w.set("dt2", (float)dt2.getValue());

    // Env
    w.set("ar", (float)rgAr.getValue());
    w.set("d1r", (float)rgD1r.getValue());
    w.set("d1l", (float)rgD1l.getValue());
    w.set("d2r", (float)rgD2r.getValue());
    w.set("rr", (float)rgRr.getValue());
    w.set("tl", (float)rgTl.getValue());

    // Key Scale
    w.set("ksMode", ksMode.getSelectedId());
    w.set("ks", ks.getSelectedId());
    w.set("ksrOPP", (float)ksrOPP.getValue());
    w.set("kslOPP", (float)kslOPP.getValue());

    // Optional / AM / Mask
    w.set("amsEnable", amsEnable.getToggleState());
    w.set("bypass", bypass.getToggleState());
    w.set("xof", xof.getToggleState());
    w.set("kor", kor.getToggleState());
    w.set("mask", mask.getToggleState());

    // Components
    fix.writeParams(w, "fix");
    pitchEnv.writeParams(w, "pitchEnv");
    ssgSwEnv256.writeParams(w, "ssgSwEnv256");
    ssgSwPEnv256.writeParams(w, "ssgSwPEnv256");
    ssgHwPEnvOp.writeParams(w, "ssgHwPEnv");
    wtAmpModOp.writeParams(w, "wtAmpMod");
    opParamEnv.writeParams(w, "paramEnv");
    opTapParam.writeParams(w, "tapParam");
    ssgHwEnvOp.writeParams(w, "ssgHwEnv");
    wtModOp.writeParams(w, "wtMod");
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiOpm::setImportingChParams(juce::StringArray& lines, int& index) {
	// Level
	levelComponent.setImportingParams(lines, index);

	// Algorithm & Feedback
	algSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
	feedbackSlider.setValue(lines[index++].getIntValue(), juce::sendNotification);

	updateAlgorithmDisplay();

	// Panpot
	panSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

	// OPM LFO
	lfoFreqSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	lfoSyncDelaySlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	lfoPmToggle.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	lfoPgShapeSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
	lfoPmsSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
	lfoPmdSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	lfoAmToggle.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	lfoAmSmRtSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	lfoEgShapeSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
	lfoAmsSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
	lfoAmdSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

	// Components (Global)
	ssgHwEnv.setImportingParams(lines, index);
	ssgSwEnv256g.setImportingParams(lines, index);
	qualityComponent.setImportingParams(lines, index);
	unisonComponent.setImportingParams(lines, index);

	for (int i = 0; i < OpmPrValue::ops; i++) {
	    withOp(i, [this, &lines, &index, i] { getImportingOpParams(i, lines, index); });
	}

	// AMP ENV は後から足したので、旧フォーマットとの互換のため
	// ファイル末尾から読む。行が無ければ既定のままにする。
	if (index < lines.size()) {
	    ampEnvComponent.setImportingParams(lines, index);
	}

	if (index < lines.size()) {
	    ssgSwPEnv256g.setImportingParams(lines, index);
	}

	if (index < lines.size()) {
	    modComponent.setImportingBaseParams(lines, index);
	    modComponent.setImportingShapeParam(lines, index);
	}

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpm::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);

	// Level
	levelComponent.writeParams(writer, "level");
	tapAmpSeq.writeParams(writer, "tapAmp");
	tapPitchSeq.writeParams(writer, "tapPitch");
	tapParamSeq.writeParams(writer, "tapParam");
	paramEnv.writeParams(writer, "paramEnv");

	// Algorithm & Feedback
	writer.set("alg", algSelector.getSelectedId());
	writer.set("feedback", (float)feedbackSlider.getValue());

	// Panpot
	writer.set("pan", (float)panSlider.getValue());

	// OPM LFO
	writer.set("lfoFreq", (float)lfoFreqSlider.getValue());
	writer.set("lfoSyncDelay", (float)lfoSyncDelaySlider.getValue());
	writer.set("lfoPm", lfoPmToggle.getToggleState());
	writer.set("lfoPgShape", lfoPgShapeSelector.getSelectedId());
	writer.set("lfoPms", lfoPmsSelector.getSelectedId());
	writer.set("lfoPmd", (float)lfoPmdSlider.getValue());
	writer.set("lfoAm", lfoAmToggle.getToggleState());
	writer.set("lfoAmSmRt", (float)lfoAmSmRtSlider.getValue());
	writer.set("lfoEgShape", lfoEgShapeSelector.getSelectedId());
	writer.set("lfoAms", lfoAmsSelector.getSelectedId());
	writer.set("lfoAmd", (float)lfoAmdSlider.getValue());

	// Components (Global)
	ssgHwEnv.writeParams(writer, "ssgHwEnv");
	ssgHwPEnv.writeParams(writer, "ssgHwPEnv");
	ssgSwEnv256g.writeParams(writer, "ssgSwEnv256");
	algEnv.writeParams(writer, "algEnv");
	qualityComponent.writeParams(writer, "quality");
	unisonComponent.writeParams(writer, "unison");

	for (int i = 0; i < OpmPrValue::ops; i++) {
	    auto op = writer.arrayItem(Io::ParamKey::ops, i);

	    withOp(i, [this, &op, i] { writeOpParams(i, op); });
	}

	// 名前で持つので、置き場所に意味は無い
	ampEnvComponent.writeParams(writer, "ampEnv");
	ssgSwPEnv256g.writeParams(writer, "ssgSwPEnv256");
	modComponent.writeParams(writer, "wtMod");
	ampModComponent.writeParams(writer, "wtAmpMod");


}

// 3.0.0 より前の形式を読むための補助。履歴から戻したもの。
void GuiOpm::getImportingOpParams(int opIndex, juce::StringArray& lines, int& index) {
    // Mul / Dt
    mul.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    mulRatio.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    dt1.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    dt2.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Env
    rgAr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgD1r.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgD1l.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgD2r.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgRr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgTl.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Key Scale
    ksMode.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    ks.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    ksrOPP.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    kslOPP.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Optional / AM / Mask
    amsEnable.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    bypass.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    xof.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    kor.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    mask.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);

    // Components
    fix.setImportingParams(lines, index);
    pitchEnv.setImportingParams(lines, index);
    ssgSwEnv256.setImportingParamsWithSixStep(lines, index);
    ssgSwPEnv256.setImportingParams(lines, index);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpm::setImportingLfoParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 15) return;

	lfoFreqSlider.setValue(lines[0].getIntValue(), juce::sendNotification);
	lfoSyncDelaySlider.setValue(lines[1].getIntValue(), juce::sendNotification);
	lfoPmToggle.setToggleState(lines[2].getIntValue() == 1, juce::sendNotification);
	lfoPgShapeSelector.setSelectedItemIndex(lines[3].getIntValue(), juce::sendNotification);
	lfoPmsSelector.setSelectedItemIndex(lines[4].getIntValue(), juce::sendNotification);
	lfoPmdSlider.setValue(lines[5].getIntValue(), juce::sendNotification);
	lfoAmToggle.setToggleState(lines[6].getIntValue() == 1, juce::sendNotification);
	lfoAmSmRtSlider.setValue(lines[7].getFloatValue(), juce::sendNotification);
	lfoEgShapeSelector.setSelectedItemIndex(lines[8].getIntValue(), juce::sendNotification);
	lfoAmsSelector.setSelectedItemIndex(lines[9].getIntValue(), juce::sendNotification);
	lfoAmdSlider.setValue(lines[10].getIntValue(), juce::sendNotification);

	for (int i = 0; i < OpmPrValue::ops; i++) {
	    amsEnable.setToggleState(lines[11 + i].getIntValue() == 1, juce::sendNotification);
	}

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpm::writeLfoParams(Io::ParamWriter& writer) {
	writer.set("lfoFreq", (int)lfoFreqSlider.getValue());
	writer.set("lfoSyncDelay", (int)lfoSyncDelaySlider.getValue());
	writer.set("lfoPm", lfoPmToggle.getToggleState());
	writer.set("lfoPgShape", lfoPgShapeSelector.getSelectedItemIndex());
	writer.set("lfoPms", lfoPmsSelector.getSelectedItemIndex());
	writer.set("lfoPmd", (int)lfoPmdSlider.getValue());
	writer.set("lfoAm", lfoAmToggle.getToggleState());
	writer.set("lfoAmSmRt", (float)lfoAmSmRtSlider.getValue());
	writer.set("lfoEgShape", lfoEgShapeSelector.getSelectedItemIndex());
	writer.set("lfoAms", lfoAmsSelector.getSelectedItemIndex());
	writer.set("lfoAmd", (int)lfoAmdSlider.getValue());

	std::vector<int> amsValues;

	for (int i = 0; i < OpmPrValue::ops; i++) {
	    amsValues.push_back(amsEnable.getToggleState() ? 1 : 0);
	}

	writer.setArray("amsEnable", amsValues);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpm::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 2) return;

	qualityComponent.setBit(lines[0].getIntValue());
	qualityComponent.setRate(lines[1].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpm::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("bit", qualityComponent.getBit());
	writer.set("rate", qualityComponent.getRate());
	qualityComponent.writeOutputStage(writer);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpm::setImportingOpChFileParams(int opIndex, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	getImportingOpParams(opIndex, lines, index);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpm::writeOpChFileParams(int opIndex, Io::ParamWriter& writer) {
	writeOpParams(opIndex, writer);


}

void GuiOpm::bypassHiddenCategories()
{
    // いま隠れている区分だけを切る。出したままの区分は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256g.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) ampModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256g.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod)) modComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Unison)) unisonComponent.setCategoryBypassed(true);

    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnvOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) wtAmpModOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnvOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod)) wtModOp.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapSeq)) {
        tapAmpSeq.setCategoryBypassed(true);
        tapPitchSeq.setCategoryBypassed(true);
    }
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) tapParamSeq.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) paramEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) opParamEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) opTapParam.setCategoryBypassed(true);
}

void GuiOpm::openEnabledCategories()
{
    // 効いている区分を開く。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && !ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(true);
    if (ssgHwEnv.hasBypassSwitch() && !ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(true);
    if (ssgSwEnv256g.hasBypassSwitch() && !ssgSwEnv256g.isCategoryBypassed()) ssgSwEnv256g.setCategoryOpen(true);
    if (ampModComponent.hasBypassSwitch() && !ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(true);
    if (ssgHwPEnv.hasBypassSwitch() && !ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(true);
    if (ssgSwPEnv256g.hasBypassSwitch() && !ssgSwPEnv256g.isCategoryBypassed()) ssgSwPEnv256g.setCategoryOpen(true);
    if (modComponent.hasBypassSwitch() && !modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(true);
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);

    if (ssgHwEnvOp.hasBypassSwitch() && !ssgHwEnvOp.isCategoryBypassed()) ssgHwEnvOp.setCategoryOpen(true);
    if (ssgSwEnv256.hasBypassSwitch() && !ssgSwEnv256.isCategoryBypassed()) ssgSwEnv256.setCategoryOpen(true);
    if (wtAmpModOp.hasBypassSwitch() && !wtAmpModOp.isCategoryBypassed()) wtAmpModOp.setCategoryOpen(true);
    if (pitchEnv.hasBypassSwitch() && !pitchEnv.isCategoryBypassed()) pitchEnv.setCategoryOpen(true);
    if (ssgHwPEnvOp.hasBypassSwitch() && !ssgHwPEnvOp.isCategoryBypassed()) ssgHwPEnvOp.setCategoryOpen(true);
    if (ssgSwPEnv256.hasBypassSwitch() && !ssgSwPEnv256.isCategoryBypassed()) ssgSwPEnv256.setCategoryOpen(true);
    if (wtModOp.hasBypassSwitch() && !wtModOp.isCategoryBypassed()) wtModOp.setCategoryOpen(true);

    // 大区分は中の区分に合わせる。効いている区分があれば開く。
    if (anyCategoryEnabled(ampEnvComponent, ssgHwEnv, ssgSwEnv256g, ampModComponent)) ampMajorCat.setDetailVisible(true);
    if (anyCategoryEnabled(ssgHwPEnv, ssgSwPEnv256g, modComponent)) pitchMajorCat.setDetailVisible(true);
}

void GuiOpm::closeBypassedCategories()
{
    // 切ってある区分を閉じる。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(false);
    if (ssgHwEnv.hasBypassSwitch() && ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(false);
    if (ssgSwEnv256g.hasBypassSwitch() && ssgSwEnv256g.isCategoryBypassed()) ssgSwEnv256g.setCategoryOpen(false);
    if (ampModComponent.hasBypassSwitch() && ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(false);
    if (ssgHwPEnv.hasBypassSwitch() && ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(false);
    if (ssgSwPEnv256g.hasBypassSwitch() && ssgSwPEnv256g.isCategoryBypassed()) ssgSwPEnv256g.setCategoryOpen(false);
    if (modComponent.hasBypassSwitch() && modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(false);
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);

    if (ssgHwEnvOp.hasBypassSwitch() && ssgHwEnvOp.isCategoryBypassed()) ssgHwEnvOp.setCategoryOpen(false);
    if (ssgSwEnv256.hasBypassSwitch() && ssgSwEnv256.isCategoryBypassed()) ssgSwEnv256.setCategoryOpen(false);
    if (wtAmpModOp.hasBypassSwitch() && wtAmpModOp.isCategoryBypassed()) wtAmpModOp.setCategoryOpen(false);
    if (pitchEnv.hasBypassSwitch() && pitchEnv.isCategoryBypassed()) pitchEnv.setCategoryOpen(false);
    if (ssgHwPEnvOp.hasBypassSwitch() && ssgHwPEnvOp.isCategoryBypassed()) ssgHwPEnvOp.setCategoryOpen(false);
    if (ssgSwPEnv256.hasBypassSwitch() && ssgSwPEnv256.isCategoryBypassed()) ssgSwPEnv256.setCategoryOpen(false);
    if (wtModOp.hasBypassSwitch() && wtModOp.isCategoryBypassed()) wtModOp.setCategoryOpen(false);

    // 大区分は中の区分に合わせる。どれも切ってあれば閉じる。
    if (allCategoriesBypassed(ampEnvComponent, ssgHwEnv, ssgSwEnv256g, ampModComponent)) ampMajorCat.setDetailVisible(false);
    if (allCategoriesBypassed(ssgHwPEnv, ssgSwPEnv256g, modComponent)) pitchMajorCat.setDetailVisible(false);
}

// ----------------------------------------------------------------------------
// OPZX7S のパラメータファイルへ書き出す
// ----------------------------------------------------------------------------
// 書き出すのは CH Params と同じ中身。直し方は OPZX7S の [IM]FM Params と同じ
void GuiOpm::exportOpzx7Params()
{
    FmToOpzx7::exportFile(ctx, FmToOpzx7::Source::opm, [this](Io::ParamWriter& w) { writeChParams(w); });
}
