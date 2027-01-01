#include <vector>

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "./GuiOpna.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat opnaFormat{ "opna", 1 };
	const Io::ParamFormat opnaOpFormat{ "opnaOp", 1 };

	// OPN のファイルを読み込む口があるため、その印も要る
	const Io::ParamFormat opnFormat{ "opn", 1 };
	const Io::ParamFormat opnOpFormat{ "opnOp", 1 };
	const Io::ParamFormat n88LfoFormat{ "n88Lfo", 1 };
	const Io::ParamFormat opnaHwLfoFormat{ "opnaHwLfo", 1 };
	const Io::ParamFormat qualityFormat{ "quality", 1 };
}

#include "Shared/Gui/Components/WavePreview/WavePreviewSource.h"

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Const/ConstFileValues.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/Opna/ProcessorOpnaKeys.h"
#include "Shared/Processor/Opna/ProcessorOpnaValues.h"
#include "Shared/Processor/Opn/ProcessorOpnValues.h"
#include "Shared/Core/Const/ConstMmlKeys.h"
#include "Shared/Core/Const/ConstMmlValues.h"
#include "Shared/Core/Const/ConstGlobal.h"

#include "../../Core/Fm/FmRegisterConverter.h"
#include "../../Core/Fm/FmMmlFormatter.h"

#include "Shared/Core/Gui/GuiGraphValues.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiOpnaValues.h"
#include "Shared/Gui/Const/GuiOpnaText.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "../../Core/Gui/GuiPluginContext.h"

static std::vector<SelectItem> opnaAlgItems = {
    {.name = "00: <OPNA-00>", .value = 1 },
    {.name = "01: <OPNA-01>", .value = 2 },
    {.name = "02: <OPNA-02>", .value = 3 },
    {.name = "03: <OPNA-03>", .value = 4 },
    {.name = "04: <OPNA-04>", .value = 5 },
    {.name = "05: <OPNA-05>", .value = 6 },
    {.name = "06: <OPNA-06>", .value = 7 },
    {.name = "07: <OPNA-07>", .value = 8 },
};

static std::vector<SelectItem> pmsItems = {
    {.name = "1: Pms 0", .value = 1 },
    {.name = "2: Pms 1", .value = 2 },
    {.name = "3: Pms 2", .value = 3 },
    {.name = "4: Pms 3", .value = 4 },
    {.name = "5: Pms 4", .value = 5 },
    {.name = "6: Pms 5", .value = 6 },
    {.name = "7: Pms 6", .value = 7 },
    {.name = "8: Pms 7", .value = 8 },
};

static std::vector<SelectItem> amsItems = {
    {.name = "1: Ams 0", .value = 1 },
    {.name = "2: Ams 1", .value = 2 },
    {.name = "3: Ams 2", .value = 3 },
    {.name = "4: Ams 3", .value = 4 },
};

static std::vector<SelectItem> ksItems = {
    {.name = "0 OFF",      .value = 1},
    {.name = "1 (Weak)",   .value = 2},
    {.name = "2 (Mid)",    .value = 3},
    {.name = "3 (Strong)", .value = 4}
};

static std::vector<SelectItem> opnaLfoShapeItems = {
    {.name = "0: Saw Up",   .value = 1 },
    {.name = "1: Square",   .value = 2 },
    {.name = "2: Triangle", .value = 3 },
    {.name = "3: Noise",    .value = 4 },
};

static std::vector<SelectItem> opnaSeItems = {
    {.name = "0: Normal",                      .value = 1 },
    {.name = "1: Saw Down",                    .value = 2 },
    {.name = "2: Saw Down & Hold",             .value = 3 },
    {.name = "3: Triangle",                    .value = 4 },
    {.name = "4: Alternative Saw Down & Hold", .value = 5 },
    {.name = "5: Saw Up",                      .value = 6 },
    {.name = "6: Saw Up & Hold",               .value = 7 },
    {.name = "7: Triangle Invert",             .value = 8 },
    {.name = "8: Alternative Saw Up & Hold",   .value = 9 },
};

static std::vector<SelectItem> ssgEnvItems = {
    {.name = "0: Saw Down",                    .value = 1 },
    {.name = "1: Saw Down & Hold",             .value = 2 },
    {.name = "2: Triangle",                    .value = 3 },
    {.name = "3: Alternative Saw Down & Hold", .value = 4 },
    {.name = "4: Saw Up",                      .value = 5 },
    {.name = "5: Saw Up & Hold",               .value = 6 },
    {.name = "6: Triangle Invert",             .value = 7 },
    {.name = "7: Alternative Saw Up & Hold",   .value = 8 },
};

static std::vector<SelectItem> multems = {
    {.name = " 0:   0.5x", .value = 1 },
    {.name = " 1:   1x", .value = 2 },
    {.name = " 2:   2x", .value = 3 },
    {.name = " 3:   3x", .value = 4 },
    {.name = " 4:   4x", .value = 5 },
    {.name = " 5:   5x", .value = 6 },
    {.name = " 6:   6x", .value = 7 },
    {.name = " 7:   7x", .value = 8 },
    {.name = " 8:   8x", .value = 9 },
    {.name = " 9:   9x", .value = 10 },
    {.name = "10:  10x", .value = 11 },
    {.name = "11:  11x", .value = 12 },
    {.name = "12:  12x", .value = 13 },
    {.name = "13:  13x", .value = 14 },
    {.name = "14:  14x", .value = 15 },
    {.name = "15:  15x", .value = 16 }
};

// DT (デチューン1) 用のコンボボックスアイテム
// レジスタ仕様: 0=0, 1=+1, 2=+2, 3=+3, 4=0, 5=-1, 6=-2, 7=-3
static std::vector<SelectItem> dtItems = {
    {.name = " 0", .value = 1 },
    {.name = "-3", .value = 2 },
    {.name = "-2", .value = 3 },
    {.name = "-1", .value = 4 },
    {.name = " 0", .value = 5 }, // 実質0ですが、レジスタ4として一応用意
    {.name = "+1", .value = 6 },
    {.name = "+2", .value = 7 },
    {.name = "+3", .value = 8 }
};

static std::vector<SelectItem> lfoFreqsItems = {
    {.name = "0: 3.98Hz", .value = 1 },
    {.name = "1: 5.56Hz", .value = 2 },
    {.name = "2: 6.02Hz", .value = 3 },
    {.name = "3: 6.37Hz", .value = 4 },
    {.name = "4: 6.88Hz", .value = 5 },
    {.name = "5: 9.63Hz", .value = 6 },
    {.name = "6: 48.1Hz", .value = 7 },
    {.name = "7: 72.2Hz", .value = 8 }
};

static std::vector<SelectItem> hwPmsItems = {
    {.name = "0: 0cent",   .value = 1 },
    {.name = "1: +-3.4cent", .value = 2 },
    {.name = "2: +-6.7cent", .value = 3 },
    {.name = "3: +-10cent",  .value = 4 },
    {.name = "4: +-14cent",  .value = 5 },
    {.name = "5: +-20cent",  .value = 6 },
    {.name = "6: +-40cent",  .value = 7 },
    {.name = "7: +-80cent",  .value = 8 },
};

static std::vector<SelectItem> hwAmsItems = {
    {.name = "0: 0dB", .value = 1 },
    {.name = "1: 1.4dB", .value = 2 },
    {.name = "2: 5.9dB", .value = 3 },
    {.name = "3: 11.8dB", .value = 4 },
};

void GuiOpna::setup()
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

    const juce::String code = OpnaPrKey::prefix;
    int tabOrder = 1;

    p_curveCore = pluginOf(ctx).getCurveCore();

    mainGroup.setup(*this, OpnaGuiText::Group::mainGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    // CHIP DAC (実機の DAC を通す) の行も置く
    qualityComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, true);

    algFbCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = OpnaGuiText::Category::algFb, .detailVisible = true, .enableChangeDetailVisible = true });

    algSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::alg, .title = OpnaGuiText::Fm::alg, .items = opnaAlgItems, .isReset = true });
    algSelector.setWantsKeyboardFocus(true);
    algSelector.setExplicitFocusOrder(++tabOrder);
    algSelector.onChange = [this] {
        updateAlgorithmDisplay();
    };

    mainGroup.contentCanvas.addAndMakeVisible(&algStaticGraphComp);
    algStaticGraphComp.opTip = NameLabel::opTips(ctx, opLabels());

    algFbSep.setupComponent(mainGroup.contentCanvas);

    feedbackSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::fb, .title = OpnaGuiText::Fm::fb, .isReset = true });
    feedbackSlider.setWantsKeyboardFocus(true);
    feedbackSlider.setExplicitFocusOrder(++tabOrder);

    // ALG ENV。FEEDBACK の下
    algEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder, algEnv.spec(OpnaPrValue::algorithms).tableKey + "_ENABLE", "Enable", true);
    algEnv.category().onImport = [this] { algEnv.importParams(); };
    algEnv.category().onExport = [this] { algEnv.exportParams(); };

    panCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = OpnaGuiText::Category::pan, .enableChangeDetailVisible = true });

    panSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::pan, .title = OpnaGuiText::Fm::pan, .isReset = true });
    panSlider.setWantsKeyboardFocus(true);
    panSlider.setExplicitFocusOrder(++tabOrder);

    panToLBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = OpnaGuiText::Fm::Pan::l, .isReset = false });
    panToLBtn.setWantsKeyboardFocus(true);
    panToLBtn.setExplicitFocusOrder(++tabOrder);
    panToLBtn.onClick = [this]() {
        panSlider.setValue(-1, juce::sendNotification);
        };

    panToCBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = OpnaGuiText::Fm::Pan::c, .isReset = false });
    panToCBtn.setWantsKeyboardFocus(true);
    panToCBtn.setExplicitFocusOrder(++tabOrder);
    panToCBtn.onClick = [this]() {
        panSlider.setValue(0, juce::sendNotification);
        };

    panToRBtn.setup(GuiTextButton::Config{ .parent = mainGroup.contentCanvas, .id = "", .title = OpnaGuiText::Fm::Pan::r, .isReset = false });
    panToRBtn.setWantsKeyboardFocus(true);
    panToRBtn.setExplicitFocusOrder(++tabOrder);
    panToRBtn.onClick = [this]() {
        panSlider.setValue(1, juce::sendNotification);
        };

    n88Lfo.setupComponent(mainGroup.contentCanvas, code, tabOrder);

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
            ParamEdit::duplicateUnits(ctx, OpnaPrKey::prefix, "OP", from.first, to.first, from.size);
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

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = OpnaGuiText::Category::util, .enableChangeDetailVisible = true });
    opIeToggle.setupComponent(mainGroup.contentCanvas, "OP IM/EX", tabOrder);
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = OpnaGuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    copyHwLfoParamsBtn.setup({ .parent = mainGroup.contentCanvas, .title = "HW LFO Params -> OPs", .bgColor = GuiColor::Button::CopyBg });
    copyHwLfoParamsBtn.setWantsKeyboardFocus(true);
    copyHwLfoParamsBtn.setExplicitFocusOrder(++tabOrder);
    copyHwLfoParamsBtn.onClick = [this] {
        // 元のオペレータの値をパラメータから読んで、ほかへ配る。
        // つまみは TARGET のぶんしか無いので、つまみ越しには写せない。
        const int from = juce::jlimit(0, OpnaPrValue::ops - 1, (int)copyHwLfoFromSlider.getValue() - 1);
        const juce::String fromCode = OpnaPrKey::prefix + CPK::op + juce::String(from);

        const juce::String keys[] = {
            CPK::Fm::freqs, CPK::Fm::syncDelay, CPK::Fm::vib,
            CPK::Fm::pms, CPK::Fm::am, CPK::Fm::ams
            };

        for (int i = 0; i < OpnaPrValue::ops; i++) {
            if (i == from) continue;

            const juce::String code = OpnaPrKey::prefix + CPK::op + juce::String(i);

            for (const auto& key : keys) setParamValue(code + key, getParamValue(fromCode + key));
        }

        // 指しているオペレータの値も変わっているので、映し直す。
        rebind(currentOp());
        };

    copyHwLfoFromSlider.setup({ .parent = mainGroup.contentCanvas, .title = "FROM", .isReset = false });
    copyHwLfoFromSlider.setRange(1.0, 4.0, 1.0);
    copyHwLfoFromSlider.setNumDecimalPlacesToDisplay(0);
    copyHwLfoFromSlider.setWantsKeyboardFocus(true);
    copyHwLfoFromSlider.setExplicitFocusOrder(++tabOrder);

    uSep002.setupComponent(mainGroup.contentCanvas);

    copyParamsToOpnBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Params -> OPN", .bgColor = GuiColor::Button::CopyBg });
    copyParamsToOpnBtn.setWantsKeyboardFocus(true);
    copyParamsToOpnBtn.setExplicitFocusOrder(++tabOrder);
    copyParamsToOpnBtn.onClick = [this] {
        editorOf(ctx).copyOpnaParamsToOpn();
        };

    copyParamsToOpmBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Params -> OPM", .bgColor = GuiColor::Button::CopyBg });
    copyParamsToOpmBtn.setWantsKeyboardFocus(true);
    copyParamsToOpmBtn.setExplicitFocusOrder(++tabOrder);
    copyParamsToOpmBtn.onClick = [this] {
        editorOf(ctx).copyOpnaParamsToOpm();
        };

    uSep003.setupComponent(mainGroup.contentCanvas);

    copyOpParamBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Duplicate Op Params", .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    copyOpParamBtn.setWantsKeyboardFocus(true);
    copyOpParamBtn.setExplicitFocusOrder(++tabOrder);
    copyOpParamBtn.onClick = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        editorOf(ctx).copyOpnaOpParams(from, to);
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


    ieHwLfo.setupComponentOp(mainGroup.contentCanvas, tabOrder, "HW LFO");
    ieHwLfo.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importHwLfoParam(opIndex); };
    ieHwLfo.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportHwLfoParam(opIndex); };

    ieOpPitchEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "HW LFO");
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

    imOpnOpChParam.setupComponentOp(mainGroup.contentCanvas, tabOrder, "OPN OP Params");
    imOpnOpChParam.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOpnOpChParam(opIndex); };

    // TARGET。設定ひとそろいの帯へ置く。値が動いたら束縛と枠線を付け替える。
    targerOpSlider.setup({ .parent = *this, .title = "TARGET", .isReset = false });
    targerOpSlider.setRange(1.0, (double)OpnaPrValue::ops, 1.0);
    targerOpSlider.setNumDecimalPlacesToDisplay(0);
    targerOpSlider.setWantsKeyboardFocus(true);
    targerOpSlider.setExplicitFocusOrder(++tabOrder);
    targerOpSlider.onValueChange = [this] { applyOpTarget(); };

    uSep005.setupComponent(mainGroup.contentCanvas);

    ieOpPitchEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Pitch Env");
    ieOpPitchEnv.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importPitchEnvParam(opIndex); };
    ieOpPitchEnv.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportPitchEnvParam(opIndex); };


    ieLfo.setupComponent(mainGroup.contentCanvas, tabOrder, "N88 LFO");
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
    ieHwLfo.bindCategory(catLfo);
    ieLfo.bindCategory(n88Lfo.category());

    imOpnChParam.setupComponent(mainGroup.contentCanvas, tabOrder, "OPN CH Params");
    imOpnChParam.onClickImport = [this] { importOpnChParam(); };

    const juce::String opCode = code + CPK::op;

    // ---- 上の絵と、下の設定 ----
    //
    // 絵はオペレータの数だけ。設定はひとそろいだけ置き、TARGET で
    // 指し先を切り替える。
    // TARGET の大きな枠。押しても何もしない (見るだけ)
    bigCell.setup(*this, -1, "", false);
    bigCell.setActive(true);

    for (int i = 0; i < OpnaPrValue::ops; ++i)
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

    colAmp.setup(stripCanvas, juce::String("") + "AMP ENV / OPTIONAL / SSG ENVELOPE");
    colSsgHwEnv.setup(stripCanvas, juce::String("") + "SSG HW AMP ENV");
    colSsgSwEnv256.setup(stripCanvas, juce::String("") + "SSG SW AMP ENV[256]");
    colAmpMod.setup(stripCanvas, juce::String("") + "WT AMP MOD");
    colPitchEnv.setup(stripCanvas, juce::String("") + "PITCH ENV");
    colSsgHwPEnv.setup(stripCanvas, juce::String("") + "SSG HW PITCH ENV");
    colSsgSwPEnv256.setup(stripCanvas, juce::String("") + "SSG SW PITCH ENV[256]");
    colMod.setup(stripCanvas, juce::String("") + "WT PITCH MOD");
    colKs.setup(stripCanvas, juce::String("") + "KEY SCALE / MUL/DET / FIX");
    colParamEnv.setup(stripCanvas, juce::String("") + "PARAM ENV");
    colTapParam.setup(stripCanvas, juce::String("") + "TAP PARAM SEQUENCER");
    colHwLfo.setup(stripCanvas, juce::String("") + "HW LFO / N88 LFO");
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

    catDet.setupHwCategory({ .parent = colKs.contentCanvas, .title = OpnaGuiText::Category::detune, .enableChangeDetailVisible = true });
    catAmp.setupHwCategory({ .parent = colAmp.contentCanvas, .title = OpnaGuiText::Category::ampEnv, .detailVisible = true, .enableChangeDetailVisible = true });

    mul.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::mul, .title = OpnaGuiText::Fm::Op::Mul, .items = multems, .isReset = true });
    mul.setWantsKeyboardFocus(true);
    mul.setExplicitFocusOrder(++tabOrder);

    dt.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::dt, .title = OpnaGuiText::Fm::Op::Dt, .items = dtItems, .isReset = true });
    dt.setWantsKeyboardFocus(true);
    dt.setExplicitFocusOrder(++tabOrder);

    rgAr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgAr, .title = OpnaGuiText::Fm::Op::Ar, .isReset = true });
    rgAr.setWantsKeyboardFocus(true);
    rgAr.setExplicitFocusOrder(++tabOrder);

    rgDr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgDr, .title = OpnaGuiText::Fm::Op::Dr, .isReset = true });
    rgDr.setWantsKeyboardFocus(true);
    rgDr.setExplicitFocusOrder(++tabOrder);

    rgSl.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgSl, .title = OpnaGuiText::Fm::Op::Sl, .isReset = true });
    rgSl.setWantsKeyboardFocus(true);
    rgSl.setExplicitFocusOrder(++tabOrder);

    rgSr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgSr, .title = OpnaGuiText::Fm::Op::Sr, .isReset = true });
    rgSr.setWantsKeyboardFocus(true);
    rgSr.setExplicitFocusOrder(++tabOrder);

    rgRr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgRr, .title = OpnaGuiText::Fm::Op::Rr, .isReset = true });
    rgRr.setWantsKeyboardFocus(true);
    rgRr.setExplicitFocusOrder(++tabOrder);

    rgTl.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgTl, .title = OpnaGuiText::Fm::Op::Tl, .isReset = true });
    rgTl.setWantsKeyboardFocus(true);
    rgTl.setExplicitFocusOrder(++tabOrder);

    ksCat.setupHwCategory({ .parent = colKs.contentCanvas, .title = OpnaGuiText::Category::ks, .enableChangeDetailVisible = true });

    ks.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ks, .title = OpnaGuiText::Fm::Op::Ks, .items = ksItems, .isReset = true });
    ks.setWantsKeyboardFocus(true);
    ks.setExplicitFocusOrder(++tabOrder);

    catOptional.setupSwCategory({ .parent = colAmp.contentCanvas, .title = OpnaGuiText::Category::optional, .enableChangeDetailVisible = true });

    opDelay.setupComponent(colAmp.contentCanvas, paramPrefix + CPK::delay, "DELAY", tabOrder, std::nullopt);

    opDelayNudge.setupComponent(colAmp.contentCanvas, opDelay.getSlider(), tabOrder);

    opDelaySeparator.setupComponent(colAmp.contentCanvas);

    xof.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::xof, .title = OpnaGuiText::Fm::Op::xof, .isReset = true });
    xof.setWantsKeyboardFocus(true);
    xof.setExplicitFocusOrder(++tabOrder);

    kor.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::kor, .title = OpnaGuiText::Fm::Op::kor, .isReset = true });
    kor.setWantsKeyboardFocus(true);
    kor.setExplicitFocusOrder(++tabOrder);

    bypass.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::bypass, .title = OpnaGuiText::Fm::Op::bypass, .isReset = true });
    bypass.setWantsKeyboardFocus(true);
    bypass.setExplicitFocusOrder(++tabOrder);

    pitchEnv.setupComponent(colPitchEnv.contentCanvas, paramPrefix, tabOrder, CPK::PitchAdsr::enable, OpnaGuiText::PitchAdsr::enable, true);


    ssgSwEnv256.setupComponent(colSsgSwEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwEnv256::enable, OpnaGuiText::SsgSwEnv256::enable, true);

    ssgSwPEnv256.setupComponent(colSsgSwPEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwPEnv256::enable, OpnaGuiText::SsgSwPEnv256::enable, true);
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

    catSsgEnv.setupHwCategory({ .parent = colAmp.contentCanvas, .title = OpnaGuiText::Category::ssgEnv, .enableChangeDetailVisible = true });

    se.setup(GuiComboBox::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::se, .title = OpnaGuiText::Fm::Op::SEnv, .items = opnaSeItems, .isReset = true });
    se.setWantsKeyboardFocus(true);
    se.setExplicitFocusOrder(++tabOrder);

    seFreq.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::seFreq, .title = OpnaGuiText::Fm::Op::SFreq, .isReset = true });
    seFreq.setWantsKeyboardFocus(true);
    seFreq.setExplicitFocusOrder(++tabOrder);

    sePreview.setup(colAmp.contentCanvas, GuiColor::WavePreview::AmpEnv);

    // 形と周期のどちらが変わっても描き直す
    se.onChange = [this] { updateSePreview(); };
    seFreq.onValueChange = [this] { updateSePreview(); };

    updateSePreview();

    catLfo.setupHwCategory({ .parent = colHwLfo.contentCanvas, .title = OpnaGuiText::Category::hwLfo, .enableChangeDetailVisible = true });

    freqs.setup(GuiComboBox::Config{ .parent = colHwLfo.contentCanvas, .id = paramPrefix + CPK::Fm::freqs, .title = OpnaGuiText::Fm::Op::Freqs, .items = lfoFreqsItems, .isReset = true });
    freqs.setWantsKeyboardFocus(true);
    freqs.setExplicitFocusOrder(++tabOrder);

    syncDelay.setup({.parent = colHwLfo.contentCanvas, .id = paramPrefix + CPK::Fm::syncDelay, .title = OpnaGuiText::Fm::Op::SyncDelay, .isReset = true});
    syncDelay.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    syncDelay.setWantsKeyboardFocus(true);
    syncDelay.setExplicitFocusOrder(++tabOrder);

    syncDelayToZero.setup({ .parent = colHwLfo.contentCanvas, .title = "Async", .isReset = false, .isResized = false });
    syncDelayToZero.setWantsKeyboardFocus(true);
    syncDelayToZero.setExplicitFocusOrder(++tabOrder);
    syncDelayToZero.onClick = [this, i] {
        syncDelay.setValue(0.0f);
        };

    syncDelayToOne.setup({ .parent = colHwLfo.contentCanvas, .title = "Sync", .isReset = false, .isResized = false });
    syncDelayToOne.setWantsKeyboardFocus(true);
    syncDelayToOne.setExplicitFocusOrder(++tabOrder);
    syncDelayToOne.onClick = [this, i] {
        syncDelay.setValue(1.0f);
        };

    pm.setup(GuiToggleButton::Config{ .parent = colHwLfo.contentCanvas, .id = paramPrefix + CPK::Fm::vib, .title = OpnaGuiText::Fm::Op::PmEn, .isReset = true });
    pm.setWantsKeyboardFocus(true);
    pm.setExplicitFocusOrder(++tabOrder);

    pms.setup(GuiComboBox::Config{ .parent = colHwLfo.contentCanvas, .id = paramPrefix + CPK::Fm::pms, .title = OpnaGuiText::Fm::Op::Pms, .items = hwPmsItems, .isReset = true });
    pms.setWantsKeyboardFocus(true);
    pms.setExplicitFocusOrder(++tabOrder);

    am.setup(GuiToggleButton::Config{ .parent = colHwLfo.contentCanvas, .id = paramPrefix + CPK::Fm::am, .title = OpnaGuiText::Fm::Op::AmEn, .isReset = true });
    am.setWantsKeyboardFocus(true);
    am.setExplicitFocusOrder(++tabOrder);

    ams.setup(GuiComboBox::Config{ .parent = colHwLfo.contentCanvas, .id = paramPrefix + CPK::Fm::ams, .title = OpnaGuiText::Fm::Op::Ams, .items = hwAmsItems, .isReset = true });
    ams.setWantsKeyboardFocus(true);
    ams.setExplicitFocusOrder(++tabOrder);

    n88LfoOp.setupComponent(colHwLfo.contentCanvas, paramPrefix, tabOrder);

    fix.setupComponent(colKs.contentCanvas, paramPrefix, tabOrder, OpnaGuiText::Fm::Op::Opzx7FreqTo440, 440, true);

    catMask.setupHwCategory({ .parent = colMask.contentCanvas, .title = OpnaGuiText::Category::mask, .enableChangeDetailVisible = true });

    mask.setup(GuiToggleButton::Config{ .parent = colMask.contentCanvas, .id = paramPrefix + CPK::Fm::mask, .title = OpnaGuiText::Fm::Op::Mask, .isReset = true });
    mask.setWantsKeyboardFocus(true);
    mask.setExplicitFocusOrder(++tabOrder);

    // TARGET で選んでいるオペレーターを単位にする
    opEditComponent.setupComponent(colMask.contentCanvas, OpnaPrKey::prefix,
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
        { &colMod, "mod" }, { &colKs, "ks" }, { &colParamEnv, "paramEnv" }, { &colTapParam, "tapParam" }, { &colHwLfo, "hwLfo" }, { &colMask, "mask" },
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
    const int saved = (int)pluginOf(ctx).apvts.state.getProperty(ProcessorStateKey::opnaTarget, 0);

    targerOpSlider.setValue(juce::jlimit(0, OpnaPrValue::ops - 1, saved) + 1, juce::dontSendNotification);

    applyOpTarget();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiOpna::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(OpnaGuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(OpnaGuiValue::Group::Padding::width, OpnaGuiValue::Group::Padding::height);

    mmRect.removeFromTop(OpnaGuiValue::Group::TitlePaddingTop);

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

        mRect.removeFromTop(OpnaGuiValue::Category::paddingTop);

        auto graphArea = mRect.removeFromTop(GuiFmAlgGraph::preferredHeight(OpnaPrValue::ops)); // 描画領域確保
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

    n88Lfo.layoutComponent(mRect);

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
    GuiTargetCell::layoutBigAndSmall(pageArea, bigCell, cells, OpnaPrValue::ops, false, 2);

    for (int i = 0; i < OpnaPrValue::ops; ++i) {
        updateOpGraph(i);
    }

    bigCell.follow(&cells[(size_t)juce::jlimit(0, OpnaPrValue::ops - 1, currentOp())]);

    // 残りはすべて設定。
    layoutOpPanel(pageArea);
    updateAlgorithmDisplay();
}

// ==============================================================================
// MML Parsing Logic (Template to handle different GuiSets)
// ==============================================================================
void GuiOpna::applyMmlString(const juce::String& mml)
{
    std::vector<RegisterUnit> units = RegisterConverter::convertToRegisterUnit(mml);

    // 文字列キーと、実行する処理(ラムダ式)とのマップ
    std::map<juce::String, std::function<void(int)>> actionMap = {
        // --- 基本パラメータ ---
        { mmlPrefixMul,  [&](int v) { mul.setSelectedItemIndex(RegisterConverter::convertOplMul(v), juce::sendNotification); } },
        { mmlPrefixMl,   [&](int v) { mul.setSelectedItemIndex(RegisterConverter::convertOplMul(v), juce::sendNotification); } },
        { mmlPrefixDt,   [&](int v) { dt.setSelectedItemIndex(RegisterConverter::convertMmlDtToReg(v), juce::sendNotification); } },
        { mmlPrefixKs,   [&](int v) { ks.setSelectedItemIndex(RegisterConverter::convertFmKs(v), juce::sendNotification); } },
        { mmlPrefixMask, [&](int v) { mask.setToggleState(RegisterConverter::convertFmMask(v), juce::sendNotification); } },

        // --- TL系 (RGモードで分岐) ---
        { mmlPrefixTl,   [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification); }},
        { mmlPrefixO,    [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification); }},
        { mmlPrefixOl,   [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg127(v), juce::sendNotification); }},

        // --- エンベロープ系 (RGモードで分岐) ---
        { mmlPrefixAr,   [&](int v) { rgAr.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification); }},
        { mmlPrefixDr,   [&](int v) { rgDr.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification); }},
        { mmlPrefixSr,   [&](int v) { rgSr.setDisplayedValue(RegisterConverter::convertFmRg31(v), juce::sendNotification); }},
        { mmlPrefixSl,   [&](int v) { rgSl.setDisplayedValue(RegisterConverter::convertFmRg15(v), juce::sendNotification); }},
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
void GuiOpna::updateOpEnable(int idx, bool enable)
{
    if (idx != currentOp()) return;

    mul.setEnabledWithLabel(enable);
    dt.setEnabledWithLabel(enable);
    ks.setEnabledWithLabel(enable);
    catOptional.setEnabled(enable);
    opDelay.setEnabled(enable);
    opDelayNudge.setEnables(enable);
    xof.setEnabled(enable);
    kor.setEnabled(enable);
    bypass.setEnabled(enable);
    catSsgEnv.setEnabled(enable);
    se.setEnabledWithLabel(enable);
    seFreq.setEnabledWithLabel(enable);
    fix.setEnables(enable);
    catLfo.setEnabled(enable);
    pm.setEnabled(enable);
    pms.setEnabledWithLabel(enable);
    am.setEnabled(enable);
    ams.setEnabledWithLabel(enable);
    catMask.setEnabled(enable);
    mask.setEnabled(enable);
    mmlSeparator.setEnabled(enable);
    mml.setEnabled(enable);
    pitchEnv.setEnabled(enable);
    opParamEnv.setEnabled(enable);
    opTapParam.setEnabled(enable);
}

void GuiOpna::updateRgDisplayAsOp(bool rgMode)
{
    rgAr.setVisibleWithLabel(rgMode);
    rgDr.setVisibleWithLabel(rgMode);
    rgSl.setVisibleWithLabel(rgMode);
    rgSr.setVisibleWithLabel(rgMode);
    rgRr.setVisibleWithLabel(rgMode);
    rgTl.setVisibleWithLabel(rgMode);
}

// TARGET が今どのオペレータを指しているか (0 から数える)。
int GuiOpna::currentOp() const
{
    return juce::jlimit(0, OpnaPrValue::ops - 1, (int)targerOpSlider.getValue() - 1);
}

// TARGET が指すオペレータへ、設定の束縛を丸ごと移す。
//
// オペレータごとに部品を並べるのをやめたので、指し先はここで差し替える。
// 見た目は組み直さない。
void GuiOpna::rebind(int opIndex)
{
    const juce::String code = OpnaPrKey::prefix + CPK::op + juce::String(opIndex);

    opNameLabel.setIndex(opIndex);

    mul.rebind(code + CPK::mul);
    dt.rebind(code + CPK::dt);
    ks.rebind(code + CPK::Fm::ks);

    rgAr.rebind(code + CPK::Fm::rgAr);
    rgDr.rebind(code + CPK::Fm::rgDr);
    rgSl.rebind(code + CPK::Fm::rgSl);
    rgSr.rebind(code + CPK::Fm::rgSr);
    rgRr.rebind(code + CPK::Fm::rgRr);
    rgTl.rebind(code + CPK::Fm::rgTl);

    opDelay.getSlider().rebind(code + CPK::delay);

    xof.rebind(code + CPK::Fm::xof);
    kor.rebind(code + CPK::Fm::kor);
    bypass.rebind(code + CPK::Fm::bypass);

    se.rebind(code + CPK::Fm::se);
    seFreq.rebind(code + CPK::Fm::seFreq);

    freqs.rebind(code + CPK::Fm::freqs);
    syncDelay.rebind(code + CPK::Fm::syncDelay);
    pm.rebind(code + CPK::Fm::vib);
    pms.rebind(code + CPK::Fm::pms);
    am.rebind(code + CPK::Fm::am);
    ams.rebind(code + CPK::Fm::ams);

    n88LfoOp.rebind(code);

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

    updateSePreview();
}

// 指し先を切り替える。
//
// 設定の束縛を移し、枠線を付け替える。開き直したときに続きから
// 触れるよう、指し先は覚えておく。
void GuiOpna::applyOpTarget()
{
    const int op = currentOp();

    pluginOf(ctx).apvts.state.setProperty(ProcessorStateKey::opnaTarget, op, nullptr);

    rebind(op);

    for (int i = 0; i < OpnaPrValue::ops; ++i) cells[(size_t)i].setActive(i == op);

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
void GuiOpna::withOp(int opIndex, const std::function<void()>& fn)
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
void GuiOpna::setGraphMode(GuiEnvGraphMode mode)
{
    currentGraphMode = mode;

    // 札は排他。押したものだけを入れる。
    graphBtnAmp.setToggleState(mode == GuiEnvGraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GuiEnvGraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GuiEnvGraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GuiEnvGraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GuiEnvGraphMode::ParamEnv256, juce::dontSendNotification);

    for (int i = 0; i < OpnaPrValue::ops; ++i) updateOpGraph(i);
}

void GuiOpna::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

void GuiOpna::updateAlgorithmDisplay()
{
    int algIndex = algSelector.getSelectedItemIndex();

    if (algIndex < 0 || algIndex > OpnaPrValue::Alg::max) return;

    // Coreのルーティング情報から FmAlgState を生成
    const auto& routing = OpnaCore::routings[algIndex];
    FmAlgState s;
    s.numOps = OpnaPrValue::ops;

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

    for (int i = 0; i < OpnaPrValue::ops; ++i)
    {
        // 配列を使わず、到達可能性から判定したフラグをセット
        opActive[(size_t)i] = activeOps[i];

        updateOpEnable(i, activeOps[i]);
    }
}

bool GuiOpna::keyPressed(const juce::KeyPress& key)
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

    const juce::String opPrefix = OpnaPrKey::prefix + CPK::op + juce::String(opIndex);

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

void GuiOpna::copyFmParamsToString()
{
    // オペレータごとに部品を並べるのをやめたので、値はつまみからではなく
    // パラメータから直に採る。画面へ出ているのは TARGET の 1 本だけで、
    // MML には 4 本ぶんが要る。
    //
    // 選ぶ形のパラメータは、つまみの選択番号から 1 を引いたものと同じ値を
    // 持っている。以前 getSelectedId() - 1 と書いていたところがこれに当たる。
    auto& apvts = pluginOf(ctx).apvts;

    auto opVal = [&apvts](int index, const juce::String& key) {
        return (int)GuiGraphValues::value(apvts, OpnaPrKey::prefix + CPK::op + juce::String(index) + key);
        };

    auto opMask = [&apvts](int index) {
        return FmMml::bool2Int(!GuiGraphValues::flag(apvts,
            OpnaPrKey::prefix + CPK::op + juce::String(index) + CPK::Fm::mask));
        };

    int maskVal = FmMml::genMask4(opMask(0), opMask(1), opMask(2), opMask(3));

    CopyLfoN88 lfo{};
    n88Lfo.copyParams(lfo);

    auto formatCoreBasic = [this, maskVal, lfo]() {
        return juce::String::formatted(
            // '   ALG    FB   MSK    SHP  SPD  SYC  PMD  PMS  AMD
            u8"    %1d,  %1d,  %2d,   %2d, %5d, %3d,  %d, %+d,  %d\n",
            algSelector.getSelectedId() - 1,      // ALG
            (int)feedbackSlider.getValue(),       // FB
            maskVal,                              // MASK
            lfo.wave - 1,                         // SHAPE
            (int)lfo.freq,                        // SPEED
            lfo.syncDelay,                        // SYNC
            (int)lfo.pmd,                         // PMD
            (int)lfo.pms,                         // PMS
            (int)lfo.amd                          // AMD
        );
        };
    auto formatOpBasic = [&opVal](int index) {
        return juce::String::formatted(
            // ' MUL    DT   AR   DR   SL   RR   SR   TL   KS  AMS
            u8"  %2d, %+1d, %2d, %2d, %2d, %2d, %2d, %3d, %1d, %+d\n",
            opVal(index, CPK::mul),                    // MUL
            FmMml::int2dt(opVal(index, CPK::dt)),      // DT
            opVal(index, CPK::Fm::rgAr),               // AR
            opVal(index, CPK::Fm::rgDr),               // DR
            opVal(index, CPK::Fm::rgSl),               // SL
            opVal(index, CPK::Fm::rgSr),               // SR
            opVal(index, CPK::Fm::rgRr),               // RR
            opVal(index, CPK::Fm::rgTl),               // TL
            opVal(index, CPK::Fm::ks),                 // KS
            opVal(index, CPK::N88Lfo::ams)             // AMS
        );
        };
    auto formatOpsBasic = [&formatOpBasic]() {
        return formatOpBasic(0) + formatOpBasic(1) + formatOpBasic(2) + formatOpBasic(3);
        };
    auto formatOpExt = [&opVal](int index) {
        return juce::String::formatted(
            // ' MUL    DT   AR   DR   SL   SR   RR   TL   KS
            u8"MUL%d DT%+d AR%d DR%d SL%d SR%d RR%d TL%d KS%d\n",
            opVal(index, CPK::mul),
            FmMml::int2dt(opVal(index, CPK::dt)),
            opVal(index, CPK::Fm::rgAr),
            opVal(index, CPK::Fm::rgDr),
            opVal(index, CPK::Fm::rgSl),
            opVal(index, CPK::Fm::rgSr),
            opVal(index, CPK::Fm::rgRr),
            opVal(index, CPK::Fm::rgTl),
            opVal(index, CPK::Fm::ks)
        );
        };
    auto formatOpsExt = [&formatOpExt]() {
        return formatOpExt(0) + formatOpExt(1) + formatOpExt(2) + formatOpExt(3);
        };

    juce::String mml = juce::String("[OPNA]\n")
        + FmMml::basicMmlHeader
        + juce::String(u8"' ALG FB0 FB2 MASK SHAPE  SPEED SYNC PMD PMS AMD\n")
        + formatCoreBasic()
        + juce::String(u8"' MUL DT  AR  DR  SL  SR  RR   TL KS AMS\n")
        + formatOpsBasic()
        + juce::String(u8"\n")
        + FmMml::extMmlHeader
        + formatOpsExt();
    juce::SystemClipboard::copyTextToClipboard(mml);
}

void GuiOpna::copyFmParamsToObject()
{

}

void GuiOpna::pasteFmParamsFromObject()
{

}

void GuiOpna::initParams()
{
    pluginOf(ctx).initParams("OPNA_");
}

// オペレータの設定ひとそろい。
//
// 一番上の帯に TARGET、映すものの切り替え、指しているオペレータの名前。
// その下は区分を横へ並べ、あふれたぶんは横へ送る。
//
// 縦に積むと、下のほうの区分が畳まれた見出しの列に埋もれて見つけられない。
// 横に並べれば、どの区分も丈をいっぱいに使える。
void GuiOpna::layoutOpPanel(juce::Rectangle<int> area)
{
    {
        auto row = area.removeFromTop(20);
        const auto rowAll = row;
        auto slot = row.removeFromLeft(OpnaGuiValue::Fm::Op::Col::targetWidth);

        layoutMain({ .mainRect = slot, .label = &targerOpSlider.label, .component = &targerOpSlider });

        row.removeFromLeft(OpnaGuiValue::Fm::Op::Col::targetGap);

        // TARGET のすぐ右が、いま指しているものの名前。
        opNameLabel.setBounds(row.removeFromLeft(OpnaGuiValue::Fm::Op::Col::nameWidth).withHeight(18));

        // 名前と切り替えの間だけを空ける。
        row.removeFromLeft(OpnaGuiValue::Fm::Op::Col::nameGap);

        // その右が、どのエンベロープを映すかの切り替え。
        {
            const int w = OpnaGuiValue::ParamGroup::Graph::ModeButtonWidth;

            auto btnRow = row.removeFromLeft(w * 5).withHeight(OpnaGuiValue::ParamGroup::Graph::ButtonHeight);

            graphBtnAmp.setBounds(btnRow.removeFromLeft(w));
            graphBtnPitch.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsg256.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsgP256.setBounds(btnRow.removeFromLeft(w));
            graphBtnParam.setBounds(btnRow);
        }

        // 少し空けて、枠を全て開く・全て閉じる
        groupFolds.layoutButtons(row, OpnaGuiValue::ParamGroup::Graph::ButtonHeight);

        // 帯の背後へ板を敷く。左端から切り替えの右端まで
        opTargetBoard.setBounds(rowAll.withRight(row.getX()).expanded(2, 1));
    }

    opTargetSeparator.layoutComponent(area);

    stripViewport.setBounds(area);

    const int colW = OpnaGuiValue::Fm::Op::Col::width;
    const int colGap = OpnaGuiValue::Fm::Op::Col::gap;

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

            auto inner = colArea.reduced(OpnaGuiValue::Group::Padding::width, OpnaGuiValue::Group::Padding::height);

            inner.removeFromTop(OpnaGuiValue::Group::TitlePaddingTop);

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
        layoutOpSsgEnvelopeCat(rect);
        });

    layoutCol(colKs, true, [&](juce::Rectangle<int>& rect) {
        layoutOpKsCat(rect);
        layoutOpDetCat(rect);

        fix.setCategoryVisible(shown(SimpleView::Fix));
        fix.layoutComponent(rect);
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

    layoutCol(colHwLfo, true, [&](juce::Rectangle<int>& rect) {
        layoutOpHwLfoCat(rect);
        n88LfoOp.layoutComponentRow(rect);
        });

    // MASK と MML の札も 1 列へまとめてある。
    layoutCol(colMask, true, [&](juce::Rectangle<int>& rect) {
        layoutOpMaskCat(rect);

        mmlSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &mml, .paddingBottom = 0 });
        });

    stripCanvas.setSize(juce::jmax(1, x - colGap), colH);
}

void GuiOpna::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool opIeShown = visible && opIeToggle.isShown();
    const bool chIeShown = visible && chIeToggle.isShown();
    opIeToggle.setVisible(visible);
    chIeToggle.setVisible(visible);

    exportOpzx7Btn.setVisible(chIeShown);

    copyParamsToOpnBtn.setVisible(visible);
    copyParamsToOpmBtn.setVisible(visible);
    uSep002.setVisible(visible);
    copyHwLfoParamsBtn.setVisible(visible);
    copyHwLfoFromSlider.setVisibleWithLabel(visible);
    uSep003.setVisible(visible);
    ieHwLfo.setVisible(opIeShown);
    ieOpPitchEnv.setVisible(opIeShown);
    ieOpSsgSwEnv256.setVisible(opIeShown);
    ieOpSsgSwPEnv256.setVisible(opIeShown);
    ieOpSsgHwPEnv.setVisible(opIeShown);
    ieOpWtAmpMod.setVisible(opIeShown);
    ieOpSsgHwEnv.setVisible(opIeShown);
    ieOpWtMod.setVisible(opIeShown);
    ieOpChParam.setVisible(opIeShown);
    imOpnOpChParam.setVisible(opIeShown);
    uSep005.setVisible(visible);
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
    imOpnChParam.setVisible(chIeShown);

    if (visible)
    {


        layoutMain({ .mainRect = rect, .component = &copyHwLfoParamsBtn });
        layoutMain({ .mainRect = rect, .label = &copyHwLfoFromSlider.label, .component = &copyHwLfoFromSlider });

        uSep002.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &copyParamsToOpnBtn });
        layoutMain({ .mainRect = rect, .component = &copyParamsToOpmBtn });

        // 出し入れのボタンは区切り線の下・中身の上
        uSep003.layoutComponent(rect);

        opIeToggle.layoutComponent(rect);

        if (opIeShown) {
            ieHwLfo.layoutComponent(rect);
            rect.removeFromTop(4);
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
            rect.removeFromTop(4);
            imOpnOpChParam.layoutComponent(rect);
        }
        rect.removeFromTop(4);

        // 出し入れのボタンは区切り線の下・中身の上
        uSep005.layoutComponent(rect);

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
            imOpnChParam.layoutComponent(rect);

            rect.removeFromTop(4);

            layoutMain({ .mainRect = rect, .component = &exportOpzx7Btn });
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpna::layoutOpMaskCat(juce::Rectangle<int>& rect) {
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

void GuiOpna::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityComponent.layoutComponent(rect);
}

void GuiOpna::layoutPanCat(juce::Rectangle<int>& rect)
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

// オペレータの SSG HW ENV の形を描き直す。
//
// 選べる並びは先頭が「掛けない」で、そのあとに実機の 8 種類が続く。
// 実際の形の番号は 1 つずれるので、そのぶんを引いて渡す。
void GuiOpna::updateSePreview()
{
    int selected = se.getSelectedItemIndex();

    if (selected <= 0)
    {
        // 掛けないときは平らな線にする
        sePreview.setPoints(std::vector<float>(2, 1.0f), false);

        return;
    }

    sePreview.setPoints(
        WavePreviewSource::ssgHwEnv(selected - 1, 0.0f, 1.0f, false), false);
}

void GuiOpna::layoutOpSsgEnvelopeCat(juce::Rectangle<int>& rect)
{
    layoutRowCategory({ .rowRect = rect, .component = &catSsgEnv });

    bool visible = catSsgEnv.isDetailVisible();

    se.setVisibleWithLabel(visible);
    seFreq.setVisibleWithLabel(visible);
    sePreview.setVisible(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .label = &se.label, .component = &se });
        layoutRow({ .rowRect = rect, .label = &seFreq.label, .component = &seFreq });

        sePreview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(3);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpna::layoutOpHwLfoCat(juce::Rectangle<int>& rect)
{
    layoutRowCategory({ .rowRect = rect, .component = &catLfo });

    bool visible = catLfo.isDetailVisible();

    freqs.setVisibleWithLabel(visible);
    syncDelay.setVisibleWithLabel(visible);
    syncDelayToZero.setVisible(visible);
    syncDelayToOne.setVisible(visible);
    pm.setVisible(visible);
    pms.setVisibleWithLabel(visible);
    am.setVisible(visible);
    ams.setVisibleWithLabel(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .label = &freqs.label, .component = &freqs });
        layoutRow({ .rowRect = rect, .label = &syncDelay.label, .component = &syncDelay });
        layoutRowTwoComps({ .rect = rect, .comp1 = &syncDelayToZero, .comp2 = &syncDelayToOne });
        layoutRow({ .rowRect = rect, .component = &pm });
        layoutRow({ .rowRect = rect, .label = &pms.label, .component = &pms });
        layoutRow({ .rowRect = rect, .component = &am });
        layoutRow({ .rowRect = rect, .label = &ams.label, .component = &ams });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpna::layoutOpKsCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &ksCat });

    bool visible = ksCat.isDetailVisible();

    ks.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &ks.label, .component = &ks });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpna::layoutOpDetCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catDet });

    bool visible = catDet.isDetailVisible();

    mul.setVisibleWithLabel(visible);
    dt.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &mul.label, .component = &mul });
        layoutRow({ .rowRect = rect, .label = &dt.label, .component = &dt });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpna::layoutOpAmpCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catAmp });

    bool visible = catAmp.isDetailVisible();

    rgAr.setVisibleWithLabel(visible);
    rgDr.setVisibleWithLabel(visible);
    rgSr.setVisibleWithLabel(visible);
    rgSl.setVisibleWithLabel(visible);
    rgRr.setVisibleWithLabel(visible);
    rgTl.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &rgAr.label, .component = &rgAr });
        layoutRow({ .rowRect = rect, .label = &rgDr.label, .component = &rgDr });
        layoutRow({ .rowRect = rect, .label = &rgSr.label, .component = &rgSr });
        layoutRow({ .rowRect = rect, .label = &rgSl.label, .component = &rgSl });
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
void GuiOpna::setupGlobalGraph()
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

void GuiOpna::layoutGlobalGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(OpnaGuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    gGraphSeparator.layoutComponentBottom(mainArea);

    auto btnArea = mainArea.removeFromBottom(OpnaGuiValue::MainGroup::Graph::ButtonHeight);
    int btnWidth = btnArea.getWidth() / 4;

    gGraphBtnAmp.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsg256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsgP256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnParam.setBounds(btnArea);

    gGraph.setBounds(mainArea);
}

void GuiOpna::updateGlobalGraph()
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

void GuiOpna::setGlobalGraphMode(GlobalGraphMode mode)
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
void GuiOpna::setupOpGraphWiring()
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
    rgDr.onValueChange = repaintGraph;
    rgSr.onValueChange = repaintGraph;
    rgSl.onValueChange = repaintGraph;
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
void GuiOpna::updateOpGraphs()
{
    for (int i = 0; i < OpnaPrValue::ops; ++i) updateOpGraph(i);
}

// 枠に出すエンベロープを描き直す。
//
// 枠はオペレータの数だけ同時に出るので、値をつまみから読むわけには
// いかない。接頭辞を頼りにパラメータから直に採る。
void GuiOpna::updateOpGraph(int opIndex)
{
    auto& apvts = pluginOf(ctx).apvts;
    auto& graph = cells[(size_t)opIndex].graph();

    const juce::String code = OpnaPrKey::prefix + CPK::op + juce::String(opIndex);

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
        float drMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgDr);
        float srMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgSr);
        float slMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgSl);
        float rrMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgRr);
        float tlMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgTl);

        float arVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgAr);
        float drVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgDr);
        float srVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgSr);
        float slVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgSl);
        float rrVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgRr);
        float tlVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgTl);

        float sl = (slMax - slVal) / slMax; // 15=0.0, 0=1.0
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
        float decayWidth = rateToWidth(drVal, drMax);
        phases.push_back({
            .widthPx = decayWidth, .startLevel = 1.0f * tlScale, .endLevel = sl * tlScale, .color = color,
            .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Dr),
            .phaseLineColor = GuiColor::FmEnvGraph::DecayLine, .liveStep = LivePosition::decay
            });
        currentTotalWidth += decayWidth;

        // 3. Sustain (SR) の実線部分 (キーオン中)
        float releaseStartLevel = sl;
        float keyOnWidth = 60.0f;
        float sustainTotalWidth = 0.0f;

        if (srVal > 0.0f && srVal < srMax) {
            sustainTotalWidth = rateToWidth(srVal, srMax, 300.0f);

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
                .color = srVal > 0.0f ? GuiColor::Ref(GuiColor::FmEnvGraph::Release) : color,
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

void GuiOpna::layoutOpOptionalCat(juce::Rectangle<int>& rect) {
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

void GuiOpna::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiOpna::copyParams(CopyOpna& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback = feedbackSlider.getValue();
    copyObj.pan.pan = panSlider.getValue();

    n88Lfo.copyParams(copyObj.n88Lfo);

    unisonComponent.copyParams(copyObj.unison);
}

// 指しているオペレータとは限らない番号が来るので、いったんそこへ
// 繋ぎ替えてから読む。設定はひとそろいしか無いため。
void GuiOpna::copyOpParams(int p, CopyOpnaOp& copyObj) {
    withOp(p, [this, &copyObj] { copyOpParamsHere(copyObj); });
}

void GuiOpna::copyOpParamsHere(CopyOpnaOp& copyObj) {
    copyObj.detune.mul = mul.getSelectedId();
    copyObj.detune.dt = dt.getSelectedId();
    copyObj.aAdsr.ar = rgAr.getValue();
    copyObj.aAdsr.dr = rgDr.getValue();
    copyObj.aAdsr.sl = rgSl.getValue();
    copyObj.aAdsr.sr = rgSr.getValue();
    copyObj.aAdsr.rr = rgRr.getValue();
    copyObj.aAdsr.tl = rgTl.getValue();
    copyObj.ssgEg.ssgEg = se.getSelectedId();
    copyObj.ssgEg.fmSsgEgFreq = seFreq.getValue();
    copyObj.aAdsr.bypass = bypass.getToggleState();
    copyObj.aAdsr.kor = kor.getToggleState();
    copyObj.aAdsr.xof = xof.getToggleState();
    copyObj.aAdsr.ks = ks.getSelectedId();

    copyObj.opnaLfo.freqsIndex = freqs.getSelectedId();
    copyObj.opnaLfo.syncDelay = syncDelay.getValue();
    copyObj.opnaLfo.pm = pm.getToggleState();
    copyObj.opnaLfo.pms = pms.getSelectedId();
    copyObj.opnaLfo.am = am.getToggleState();
    copyObj.opnaLfo.ams = ams.getSelectedId();

    n88LfoOp.copyParams(copyObj.n88Lfo);

    copyObj.mask.mask = mask.getToggleState();
        
    fix.copyParams(copyObj.fix);
    pitchEnv.copyParams(copyObj.pAdsr);
}

void GuiOpna::pasteParams(CopyOpna& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    feedbackSlider.setValue(copyObj.fmBase.feedback, juce::sendNotification);
    panSlider.setValue(copyObj.pan.pan, juce::sendNotification);

    n88Lfo.pasteParams(copyObj.n88Lfo);

    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpna::pasteOpParams(int p, CopyOpnaOp& copyObj) {
    withOp(p, [this, &copyObj] { pasteOpParamsHere(copyObj); });
}

void GuiOpna::pasteOpParamsHere(CopyOpnaOp& copyObj) {
    mul.setSelectedId(copyObj.detune.mul, juce::sendNotification);
    dt.setSelectedId(copyObj.detune.dt, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    rgDr.setValue(copyObj.aAdsr.dr, juce::sendNotification);
    rgSl.setValue(copyObj.aAdsr.sl, juce::sendNotification);
    rgSr.setValue(copyObj.aAdsr.sr, juce::sendNotification);
    rgRr.setValue(copyObj.aAdsr.rr, juce::sendNotification);
    rgTl.setValue(copyObj.aAdsr.tl, juce::sendNotification);
    bypass.setToggleState(copyObj.aAdsr.bypass, juce::sendNotification);
    kor.setToggleState(copyObj.aAdsr.kor, juce::sendNotification);
    xof.setToggleState(copyObj.aAdsr.xof, juce::sendNotification);
    ks.setSelectedId(copyObj.aAdsr.ks, juce::sendNotification);
    se.setSelectedId(copyObj.ssgEg.ssgEg, juce::sendNotification);
    seFreq.setValue(copyObj.ssgEg.fmSsgEgFreq, juce::sendNotification);

    freqs.setSelectedId(copyObj.opnaLfo.freqsIndex, juce::sendNotification);
    syncDelay.setValue(copyObj.opnaLfo.syncDelay, juce::sendNotification);
    pm.setToggleState(copyObj.opnaLfo.pm, juce::sendNotification);
    pms.setSelectedId(copyObj.opnaLfo.pms, juce::sendNotification);
    am.setToggleState(copyObj.opnaLfo.am, juce::sendNotification);
    ams.setSelectedId(copyObj.opnaLfo.ams, juce::sendNotification);

    n88LfoOp.pasteParams(copyObj.n88Lfo);

    mask.setToggleState(copyObj.mask.mask, juce::sendNotification);

    fix.pasteParams(copyObj.fix);
    pitchEnv.pasteParams(copyObj.pAdsr);
}

void GuiOpna::copyParamsOpm(CopyOpnOpm& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback = feedbackSlider.getValue();

    unisonComponent.copyParams(copyObj.unison);
}

void GuiOpna::copyOpParamsOpm(int p, CopyOpnOpmOp& copyObj) {
    withOp(p, [this, &copyObj] { copyOpParamsOpmHere(copyObj); });
}

void GuiOpna::copyOpParamsOpmHere(CopyOpnOpmOp& copyObj) {
    copyObj.detune.mul = mul.getSelectedId();
    copyObj.detune.dt = dt.getSelectedId();
    copyObj.aAdsr.ar = rgAr.getValue();
    copyObj.aAdsr.dr = rgDr.getValue();
    copyObj.aAdsr.sl = rgSl.getValue();
    copyObj.aAdsr.sr = rgSr.getValue();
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

void GuiOpna::pasteParamsOpm(CopyOpnOpm& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    feedbackSlider.setValue(copyObj.fmBase.feedback, juce::sendNotification);

    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpna::pasteOpParamsOpm(int p, CopyOpnOpmOp& copyObj) {
    withOp(p, [this, &copyObj] { pasteOpParamsOpmHere(copyObj); });
}

void GuiOpna::pasteOpParamsOpmHere(CopyOpnOpmOp& copyObj) {
    mul.setSelectedId(copyObj.detune.mul, juce::sendNotification);
    dt.setSelectedId(copyObj.detune.dt, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    rgDr.setValue(copyObj.aAdsr.dr, juce::sendNotification);
    rgSl.setValue(copyObj.aAdsr.sl, juce::sendNotification);
    rgSr.setValue(copyObj.aAdsr.sr, juce::sendNotification);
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

void GuiOpna::copyParamsOpnOpm(CopyOpnaOpnOpm& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback = feedbackSlider.getValue();

    unisonComponent.copyParams(copyObj.unison);
}

void GuiOpna::copyOpParamsOpnOpm(int p, CopyOpnaOpnOpmOp& copyObj) {
    withOp(p, [this, &copyObj] { copyOpParamsOpnOpmHere(copyObj); });
}

void GuiOpna::copyOpParamsOpnOpmHere(CopyOpnaOpnOpmOp& copyObj) {
    copyObj.detune.mul = mul.getSelectedItemIndex();
    copyObj.detune.dt = dt.getSelectedItemIndex();
    copyObj.aAdsr.ar = rgAr.getValue();
    copyObj.aAdsr.dr = rgDr.getValue();
    copyObj.aAdsr.sl = rgSl.getValue();
    copyObj.aAdsr.sr = rgSr.getValue();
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

void GuiOpna::pasteParamsOpnOpm(CopyOpnaOpnOpm& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    feedbackSlider.setValue(copyObj.fmBase.feedback, juce::sendNotification);

    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpna::pasteOpParamsOpnOpm(int p, CopyOpnaOpnOpmOp& copyObj) {
    withOp(p, [this, &copyObj] { pasteOpParamsOpnOpmHere(copyObj); });
}

void GuiOpna::pasteOpParamsOpnOpmHere(CopyOpnaOpnOpmOp& copyObj) {
    mul.setSelectedItemIndex(copyObj.detune.mul, juce::sendNotification);
    dt.setSelectedItemIndex(copyObj.detune.dt, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    rgDr.setValue(copyObj.aAdsr.dr, juce::sendNotification);
    rgSl.setValue(copyObj.aAdsr.sl, juce::sendNotification);
    rgSr.setValue(copyObj.aAdsr.sr, juce::sendNotification);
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

void GuiOpna::importHwLfoParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindHwLfo },
        [this, opIndex](const juce::File& file) { applyHwLfoParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpna::applyHwLfoParamFile(int opIndex, const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(catLfo, file, opnaHwLfoFormat.name);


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

            setImportingHwLfoParams(opIndex, lines, index);
        }

        Io::ParamWriter writer(opnaHwLfoFormat);

        writeHwLfoParams(opIndex, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, opnaHwLfoFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    freqs.setSelectedItemIndex(reader->getInt("freq", freqs.getSelectedItemIndex()), juce::sendNotification);
    syncDelay.setValue(reader->getInt("syncDelay", (int)syncDelay.getValue()), juce::sendNotification);
    pm.setToggleState(reader->getBool("pm", pm.getToggleState()), juce::sendNotification);
    pms.setSelectedItemIndex(reader->getInt("pms", pms.getSelectedItemIndex()), juce::sendNotification);
    am.setToggleState(reader->getBool("am", am.getToggleState()), juce::sendNotification);
    ams.setSelectedItemIndex(reader->getInt("ams", ams.getSelectedItemIndex()), juce::sendNotification);
}

void GuiOpna::exportHwLfoParam(int opIndex)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindHwLfo }, Io::Extension::OpnaHwLfoParam,
        [this, opIndex](const juce::File& file) { writeHwLfoParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpna::writeHwLfoParamFile(int opIndex, const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultLfoParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opnaHwLfoFormat);
    writeHwLfoParams(opIndex, writer);

    CategoryLabel::write(catLfo, writer, file);
    writer.writeTo(file);
}

void GuiOpna::importPitchEnvParam(int opIndex) {
    pitchEnv.importParams();
}

void GuiOpna::exportPitchEnvParam(int opIndex) {
    pitchEnv.exportParams();
}

void GuiOpna::importLfoParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindLfoN88 },
        [this](const juce::File& file) { applyLfoParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpna::applyLfoParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(n88Lfo.category(), file, n88LfoFormat.name);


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

        Io::ParamWriter writer(n88LfoFormat);

        writeLfoParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, n88LfoFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    n88Lfo.readFileParams(*reader);

    auto amsValues = reader->getIntArray("n88Ams");

    for (int i = 0; i < OpnaPrValue::ops && i < (int)amsValues.size(); i++) {
        n88LfoOp.setAms(amsValues[(size_t)i]);
    }
}

void GuiOpna::exportLfoParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindLfoN88 }, Io::Extension::N88LfoParam,
        [this](const juce::File& file) { writeLfoParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpna::writeLfoParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultLfoParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(n88LfoFormat);
    writeLfoParams(writer);

    CategoryLabel::write(n88Lfo.category(), writer, file);
    writer.writeTo(file);
}

void GuiOpna::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpna::applyQualityParamFile(const juce::File& file)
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

void GuiOpna::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality }, Io::Extension::QualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpna::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(qualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiOpna::importSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.importParams();
}

void GuiOpna::exportSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.exportParams();
}

void GuiOpna::importSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.importParams();
}

void GuiOpna::exportSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.exportParams();
}

void GuiOpna::importOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.importParams();
}

void GuiOpna::exportOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.exportParams();
}

void GuiOpna::importOpWtAmpModParam(int opIndex) {
    wtAmpModOp.importParams();
}

void GuiOpna::exportOpWtAmpModParam(int opIndex) {
    wtAmpModOp.exportParams();
}

void GuiOpna::importOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.importParams();
}

void GuiOpna::exportOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.exportParams();
}

void GuiOpna::importOpWtModParam(int opIndex) {
    wtModOp.importParams();
}

void GuiOpna::exportOpWtModParam(int opIndex) {
    wtModOp.exportParams();
}

void GuiOpna::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "OPNA" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiOpna::applyChParamFile(const juce::File& file) {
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

        Io::ParamWriter writer(opnaFormat);

        presetName.clearCategoryLabels();
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, opnaFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    readChParams(*reader);

    updateOpGraphs();

    presetName.loadChannelLabel(file, &*reader);
}

void GuiOpna::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "OPNA" }, Io::Extension::opnaParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpna::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opnaFormat);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

void GuiOpna::importOpChParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpnaOp },
        [this, opIndex](const juce::File& file) { applyOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpna::applyOpChParamFile(int opIndex, const juce::File& file)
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

        Io::ParamWriter writer(opnaOpFormat);

        CategoryLabel::clearAll(ctx, opLabels().key(opIndex) + "_");
        writeOpChFileParams(opIndex, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, opnaOpFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    updateAlgorithmDisplay();

    const auto oldLabel = NameLabel::get(ctx, opLabels(), opIndex);

    readOpParams(opIndex, *reader);

    NameLabel::afterLoad(ctx, *this, opLabels(), opIndex, oldLabel);

    updateOpGraph(opIndex);
}

void GuiOpna::exportOpChParam(int opIndex)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpnaOp }, Io::Extension::opnaOpParam,
        [this, opIndex](const juce::File& file) { writeOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpna::writeOpChParamFile(int opIndex, const juce::File& file)
{
    if (file == juce::File{}) return;

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opnaOpFormat);
    writeOpChFileParams(opIndex, writer);

    writer.writeTo(file);
}


// チャンネル 1 つぶん。OPN のファイルを読むときにも使う。
void GuiOpna::readChParams(const Io::ParamReader& reader) {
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

    // Pan
    panSlider.setValue(reader.getFloat("pan", (float)panSlider.getValue()), juce::sendNotification);

    // N88 LFO
    n88Lfo.readChParams(reader);

    // Components (Global)
    ssgHwEnv.readParams(reader, "ssgHwEnv");
    ssgHwPEnv.readParams(reader, "ssgHwPEnv");
    ssgSwEnv256g.readParams(reader, "ssgSwEnv256");
    algEnv.readParams(reader, "algEnv");
    qualityComponent.readParams(reader, "quality");
    unisonComponent.readParams(reader, "unison");
    ampEnvComponent.readParams(reader, "ampEnv");
    ssgSwPEnv256g.readParams(reader, "ssgSwPEnv256");
    modComponent.readParams(reader, "wtMod");
    ampModComponent.readParams(reader, "wtAmpMod");

    for (int i = 0; i < OpnaPrValue::ops; i++) {
        withOp(i, [this, &reader, i] { readOpParams(i, reader.arrayItem(Io::ParamKey::ops, i)); });
}
}

// オペレータ 1 つぶん。並びの中のひとつを渡してもらう。
// オペレーターに付ける名前のまとまり (4.5.0)
NameLabel::Group GuiOpna::opLabels()
{
    return NameLabel::ops(OpnaPrKey::prefix, OpnaPrValue::ops);
}

void GuiOpna::readOpParams(int opIndex, const Io::ParamReader& r) {
    NameLabel::read(ctx, r, opLabels(), opIndex);
    CategoryLabel::readAll(ctx, r, opLabels().key(opIndex) + "_");

    // Mul / Dt
    mul.setSelectedId(r.getInt("mul", mul.getSelectedId()), juce::sendNotification);
    dt.setSelectedId(r.getInt("dt", dt.getSelectedId()), juce::sendNotification);

    // Env
    rgAr.setValue(r.getFloat("ar", (float)rgAr.getValue()), juce::sendNotification);
    rgDr.setValue(r.getFloat("dr", (float)rgDr.getValue()), juce::sendNotification);
    rgSl.setValue(r.getFloat("sl", (float)rgSl.getValue()), juce::sendNotification);
    rgSr.setValue(r.getFloat("sr", (float)rgSr.getValue()), juce::sendNotification);
    rgRr.setValue(r.getFloat("rr", (float)rgRr.getValue()), juce::sendNotification);
    rgTl.setValue(r.getFloat("tl", (float)rgTl.getValue()), juce::sendNotification);

    // Key Scale
    ks.setSelectedId(r.getInt("ks", ks.getSelectedId()), juce::sendNotification);

    // HW LFO (単体のファイルと同じ名前にしてある)
    freqs.setSelectedId(r.getInt("freq", freqs.getSelectedId()), juce::sendNotification);
    syncDelay.setValue(r.getFloat("syncDelay", (float)syncDelay.getValue()), juce::sendNotification);
    pm.setToggleState(r.getBool("pm", pm.getToggleState()), juce::sendNotification);
    pms.setSelectedId(r.getInt("pms", pms.getSelectedId()), juce::sendNotification);
    am.setToggleState(r.getBool("am", am.getToggleState()), juce::sendNotification);
    ams.setSelectedId(r.getInt("ams", ams.getSelectedId()), juce::sendNotification);

    // N88 AMS
    n88LfoOp.readParams(r);

    // SSG Env
    se.setSelectedId(r.getInt("ssgEnv", se.getSelectedId()), juce::sendNotification);
    seFreq.setValue(r.getFloat("ssgEnvFreq", (float)seFreq.getValue()), juce::sendNotification);

    // Optional / Mask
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

void GuiOpna::writeOpParams(int opIndex, Io::ParamWriter& w) {
    NameLabel::write(ctx, w, opLabels(), opIndex);
    CategoryLabel::writeAll(ctx, w, opLabels().key(opIndex) + "_");

    // Mul / Dt
    w.set("mul", mul.getSelectedId());
    w.set("dt", dt.getSelectedId());

    // Env
    w.set("ar", (float)rgAr.getValue());
    w.set("dr", (float)rgDr.getValue());
    w.set("sl", (float)rgSl.getValue());
    w.set("sr", (float)rgSr.getValue());
    w.set("rr", (float)rgRr.getValue());
    w.set("tl", (float)rgTl.getValue());

    // Key Scale
    w.set("ks", ks.getSelectedId());

    // HW LFO
    w.set("freq", freqs.getSelectedId());
    w.set("syncDelay", (float)syncDelay.getValue());
    w.set("pm", pm.getToggleState());
    w.set("pms", pms.getSelectedId());
    w.set("am", am.getToggleState());
    w.set("ams", ams.getSelectedId());

    // N88 AMS
    n88LfoOp.writeParams(w);

    // SSG Env
    w.set("ssgEnv", se.getSelectedId());
    w.set("ssgEnvFreq", (float)seFreq.getValue());

    // Optional / Mask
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

void GuiOpna::importOpnChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "OPN" },
        [this](const juce::File& file) { applyOpnChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiOpna::applyOpnChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    // OPN のファイル。こちらにしか無い項目は名前で引けないので
    // 今の値のまま残る。
    auto reader = Io::ParamReader::open(file, opnFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    readChParams(*reader);
    presetName.readCategoryLabels(*reader);
}

void GuiOpna::importOpnOpChParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpnOp },
        [this, opIndex](const juce::File& file) { applyOpnOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpna::applyOpnOpChParamFile(int opIndex, const juce::File& file)
{
    if (!file.existsAsFile()) return;


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    auto reader = Io::ParamReader::open(file, opnOpFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    updateAlgorithmDisplay();

    const auto oldLabel = NameLabel::get(ctx, opLabels(), opIndex);

    readOpParams(opIndex, *reader);

    NameLabel::afterLoad(ctx, *this, opLabels(), opIndex, oldLabel);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiOpna::setImportingChParams(juce::StringArray& lines, int& index) {
	// Level
	levelComponent.setImportingParams(lines, index);

	// Algorithm & Feedback
	algSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
	feedbackSlider.setValue(lines[index++].getIntValue(), juce::sendNotification);

	updateAlgorithmDisplay();

	// Pan
	panSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

	// N88 LFO
	n88Lfo.setImportingChParams(lines, index);

	// Components (Global)
	ssgHwEnv.setImportingParams(lines, index);
	ssgSwEnv256g.setImportingParams(lines, index);
	qualityComponent.setImportingParams(lines, index);
	unisonComponent.setImportingParams(lines, index);

	for (int i = 0; i < OpnaPrValue::ops; i++) {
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
void GuiOpna::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);

	// Level
	levelComponent.writeParams(writer, "level");
	tapAmpSeq.writeParams(writer, "tapAmp");
	tapPitchSeq.writeParams(writer, "tapPitch");
	tapParamSeq.writeParams(writer, "tapParam");
	paramEnv.writeParams(writer, "paramEnv");

	// Algorithm & Feedback
	writer.set("alg", algSelector.getSelectedId());
	writer.set("feedback", (int)feedbackSlider.getValue());

	// Pan
	writer.set("pan", (float)panSlider.getValue());

	// N88 LFO
	n88Lfo.writeChParams(writer);

	// Components (Global)
	// 名前で持つので、後から足した項目を末尾へ置く必要はない。
	ssgHwEnv.writeParams(writer, "ssgHwEnv");
	ssgHwPEnv.writeParams(writer, "ssgHwPEnv");
	ssgSwEnv256g.writeParams(writer, "ssgSwEnv256");
	algEnv.writeParams(writer, "algEnv");
	qualityComponent.writeParams(writer, "quality");
	unisonComponent.writeParams(writer, "unison");
	ampEnvComponent.writeParams(writer, "ampEnv");
	ssgSwPEnv256g.writeParams(writer, "ssgSwPEnv256");
	modComponent.writeParams(writer, "wtMod");
	ampModComponent.writeParams(writer, "wtAmpMod");

	for (int i = 0; i < OpnaPrValue::ops; i++) {
	    auto op = writer.arrayItem(Io::ParamKey::ops, i);

        withOp(i, [this, &op, i] { writeOpParams(i, op); });
	}


}

// 3.0.0 より前の形式を読むための補助。履歴から戻したもの。
void GuiOpna::getImportingOpParams(int opIndex, juce::StringArray& lines, int& index) {
    // Mul / Dt
    mul.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    dt.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);

    // Env
    rgAr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgDr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgSl.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgSr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgRr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgTl.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Key Scale
    ks.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);

    // HW LFO
    freqs.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    syncDelay.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    pm.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    pms.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    am.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    ams.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);

    // N88 AMS
    n88LfoOp.setImportingParams(lines, index);

    // SSG Env
    se.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    seFreq.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Optional / Mask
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
void GuiOpna::setImportingLfoParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 13) return;

	n88Lfo.setImportingFileParams(lines);

	for (int i = 0; i < OpnaPrValue::ops; i++) {
	    n88LfoOp.setAms(lines[9 + i].getIntValue());
	}

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpna::writeLfoParams(Io::ParamWriter& writer) {
	n88Lfo.writeFileParams(writer);

	std::vector<int> amsValues;

	for (int i = 0; i < OpnaPrValue::ops; i++) {
	    amsValues.push_back(n88LfoOp.getAms());
	}

	writer.setArray("n88Ams", amsValues);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpna::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 2) return;

	qualityComponent.setBit(lines[0].getIntValue());
	qualityComponent.setRate(lines[1].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpna::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("bit", qualityComponent.getBit());
	writer.set("rate", qualityComponent.getRate());
	qualityComponent.writeOutputStage(writer);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpna::setImportingHwLfoParams(int opIndex, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 6) return;

	freqs.setSelectedItemIndex(lines[0].getIntValue(), juce::sendNotification);
	syncDelay.setValue(lines[1].getIntValue(), juce::sendNotification);
	pm.setToggleState(lines[2].getIntValue() == 1, juce::sendNotification);
	pms.setSelectedItemIndex(lines[3].getIntValue(), juce::sendNotification);
	am.setToggleState(lines[4].getIntValue() == 1, juce::sendNotification);
	ams.setSelectedItemIndex(lines[5].getIntValue(), juce::sendNotification);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpna::writeHwLfoParams(int opIndex, Io::ParamWriter& writer) {
	writer.set("freq", freqs.getSelectedItemIndex());
	writer.set("syncDelay", (int)syncDelay.getValue());
	writer.set("pm", pm.getToggleState());
	writer.set("pms", pms.getSelectedItemIndex());
	writer.set("am", am.getToggleState());
	writer.set("ams", ams.getSelectedItemIndex());


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpna::setImportingOpChFileParams(int opIndex, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	updateAlgorithmDisplay();

	getImportingOpParams(opIndex, lines, index);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpna::writeOpChFileParams(int opIndex, Io::ParamWriter& writer) {
	writeOpParams(opIndex, writer);


}

void GuiOpna::bypassHiddenCategories()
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

void GuiOpna::openEnabledCategories()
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

void GuiOpna::closeBypassedCategories()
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
void GuiOpna::exportOpzx7Params()
{
    FmToOpzx7::exportFile(ctx, FmToOpzx7::Source::opna, [this](Io::ParamWriter& w) { writeChParams(w); });
}
