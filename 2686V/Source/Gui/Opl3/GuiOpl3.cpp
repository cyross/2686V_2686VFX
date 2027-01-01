#include <vector>

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "./GuiOpl3.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat oplLfoFormat{ "oplLfo", 1 };
	const Io::ParamFormat qualityFormat{ "quality", 1 };
	const Io::ParamFormat opl3Format{ "opl3", 1 };
	const Io::ParamFormat opl3OpFormat{ "opl3Op", 1 };

	// 相手の音源のファイルを読み込む口があるため、その印も要る
	const Io::ParamFormat oplFormat{ "opl", 1 };
	const Io::ParamFormat oplOpFormat{ "oplOp", 1 };
}

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/Opl3/ProcessorOpl3Keys.h"
#include "Shared/Processor/Opl3/ProcessorOpl3Values.h"
#include "Shared/Processor/Opl/ProcessorOplValues.h"
#include "Shared/Core/Const/ConstMmlKeys.h"
#include "Shared/Core/Const/ConstMmlValues.h"
#include "Shared/Core/Const/ConstGlobal.h"

#include "../../Core/Fm/FmRegisterConverter.h"
#include "../../Core/Fm/FmMmlFormatter.h"

#include "Shared/Core/Gui/GuiGraphValues.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiOpl3Values.h"
#include "Shared/Gui/Const/GuiOpl3Text.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "../../Core/Gui/GuiPluginContext.h"

static std::vector<SelectItem> opl3AlgItems = {
    {.name = "00: <OPL3(OP4)-00>", .value = 1 },
    {.name = "01: <OPL3(OP4)-01> / OP2x2", .value = 2 },
    {.name = "02: <OPL3(OP4)-02>", .value = 3 },
    {.name = "03: <OPL3(OP4)-03>", .value = 4 },
    {.name = "04: <EX-00>", .value = 5 },
    {.name = "05: <EX-01>", .value = 6 },
    {.name = "06: <EX-02> / OP2x2", .value = 7 },
    {.name = "07: <EX-03> / OP2x2", .value = 8 },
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

static std::vector<SelectItem> kslItems = {
    {.name = "KSL: 0", .value = 1},
    {.name = "KSL: 1", .value = 2},
    {.name = "KSL: 2", .value = 3},
    {.name = "KSL: 3", .value = 4}
};

static std::vector<SelectItem> opl3EgItems = {
    {.name = "0: Sine",                 .value = 1},
    {.name = "1: Half Sine",            .value = 2},
    {.name = "2: Abs Sine",             .value = 3},
    {.name = "3: Pulse Sine",           .value = 4},
    {.name = "4: Alternative Sine",     .value = 5},
    {.name = "5: Alternative Abs Sine", .value = 6},
    {.name = "6: Square",               .value = 7},
    {.name = "7: Derived Square",       .value = 8},
    {.name = "8: [EX01]Round Square",    .value = 9},
    {.name = "9: [EX02]Log Saw",         .value = 10},
};

void GuiOpl3::setup()
{
    // このタブ(Component)がキーボードフォーカスを受け取れるようにする
    setWantsKeyboardFocus(true);

    p_curveCore = pluginOf(ctx).getCurveCore();

    const juce::String code = Opl3PrKey::prefix;
    int tabOrder = 1;

    mainGroup.setup(*this, Opl3GuiText::Group::mainGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    // CHIP DAC (実機の DAC を通す) の行も置く
    qualityComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, true);

    algFbCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = Opl3GuiText::Category::algFb, .detailVisible = true, .enableChangeDetailVisible = true });
    algSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::alg, .title = Opl3GuiText::Fm::alg, .items = opl3AlgItems, .isReset = true });
    algSelector.setWantsKeyboardFocus(true);
    algSelector.setExplicitFocusOrder(++tabOrder);
    algSelector.onChange = [this] {
        updateAlgorithmDisplay();
        };

    mainGroup.contentCanvas.addAndMakeVisible(&algStaticGraphComp);
    algStaticGraphComp.opTip = NameLabel::opTips(ctx, opLabels());

    algFbSep.setupComponent(mainGroup.contentCanvas);

    feedbackSlider.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Fm::fb, .title = Opl3GuiText::Fm::fb, .isReset = true });
    feedbackSlider.setWantsKeyboardFocus(true);
    feedbackSlider.setExplicitFocusOrder(++tabOrder);

    // ALG ENV。FEEDBACK の下
    algEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder, algEnv.spec(Opl3PrValue::algorithms).tableKey + "_ENABLE", "Enable", true);
    algEnv.category().onImport = [this] { algEnv.importParams(); };
    algEnv.category().onExport = [this] { algEnv.exportParams(); };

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
            ParamEdit::duplicateUnits(ctx, Opl3PrKey::prefix, "OP", from.first, to.first, from.size);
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

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = Opl3GuiText::Category::util, .enableChangeDetailVisible = true });
    opIeToggle.setupComponent(mainGroup.contentCanvas, "OP IM/EX", tabOrder);
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = Opl3GuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    initLfoToOplBtn.setup({ .parent = mainGroup.contentCanvas, .title = Opl3GuiText::Fm::initLfoToOpl });
    initLfoToOplBtn.setWantsKeyboardFocus(true);
    initLfoToOplBtn.setExplicitFocusOrder(++tabOrder);
    initLfoToOplBtn.onClick = [this] {
        for (int i = 0; i < Opl3PrValue::ops; i++)
        {
            ams.setValue(3.7, juce::sendNotification);
            amd.setValue(4.8, juce::sendNotification);

            pms.setValue(6.4, juce::sendNotification);
            pmd.setValue(14.0, juce::sendNotification);
        }
        };
    initLfoToOpllBtn.setup({ .parent = mainGroup.contentCanvas, .title = Opl3GuiText::Fm::initLfoToOpll });
    initLfoToOpllBtn.setWantsKeyboardFocus(true);
    initLfoToOpllBtn.setExplicitFocusOrder(++tabOrder);
    initLfoToOpllBtn.onClick = [this] {
        for (int i = 0; i < Opl3PrValue::ops; i++)
        {
            ams.setValue(6.06, juce::sendNotification);
            amd.setValue(1.2, juce::sendNotification);

            pms.setValue(6.06, juce::sendNotification);
            pmd.setValue(13.7, juce::sendNotification);
        }
        };

    uSep002.setupComponent(mainGroup.contentCanvas);

    copyOpParamToOplBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Params (OP 1/2) -> OPL", .bgColor = GuiColor::Button::CopyBg });
    copyOpParamToOplBtn.setWantsKeyboardFocus(true);
    copyOpParamToOplBtn.setExplicitFocusOrder(++tabOrder);
    copyOpParamToOplBtn.onClick = [this] {
        editorOf(ctx).copyOpl3ParamsToOpl();
        };

    copyOpParamToOpl12Btn.setup({ .parent = mainGroup.contentCanvas, .title = "1/2 OP Params -> OPL", .bgColor = GuiColor::Button::CopyBg });
    copyOpParamToOpl12Btn.setWantsKeyboardFocus(true);
    copyOpParamToOpl12Btn.setExplicitFocusOrder(++tabOrder);
    copyOpParamToOpl12Btn.onClick = [this] {
        editorOf(ctx).copyOpl312ParamsToOpl();
        };

    copyOpParamToOpl34Btn.setup({ .parent = mainGroup.contentCanvas, .title = "3/4 OP Params -> OPL", .bgColor = GuiColor::Button::CopyBg });
    copyOpParamToOpl34Btn.setWantsKeyboardFocus(true);
    copyOpParamToOpl34Btn.setExplicitFocusOrder(++tabOrder);
    copyOpParamToOpl34Btn.onClick = [this] {
        editorOf(ctx).copyOpl334ParamsToOpl();
        };

    uSep003.setupComponent(mainGroup.contentCanvas);

    copyOpParamBtn.setup({ .parent = mainGroup.contentCanvas, .title = "Duplicate Op Params", .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    copyOpParamBtn.setWantsKeyboardFocus(true);
    copyOpParamBtn.setExplicitFocusOrder(++tabOrder);
    copyOpParamBtn.onClick = [this] {
        int from = copyOpFromSlider.getValue() - 1;
        int to = copyOpToSlider.getValue() - 1;

        editorOf(ctx).copyOpl3OpParams(from, to);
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


    ieOpLfo.setupComponentOp(mainGroup.contentCanvas, tabOrder, "OP LFO");
    ieOpLfo.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importLfoParam(opIndex); };
    ieOpLfo.onClickExport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; exportLfoParam(opIndex); };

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

    imOplOpChParam.setupComponentOp(mainGroup.contentCanvas, tabOrder, "OPL OP Params");
    imOplOpChParam.onClickImport = [this] { int opIndex = (int)targerOpSlider.getValue() - 1; importOplOpChParam(opIndex); };

    uSep005.setupComponent(mainGroup.contentCanvas);

    // TARGET。設定ひとそろいの帯へ置く。値が動いたら束縛と枠線を付け替える。
    targerOpSlider.setup({ .parent = *this, .title = "TARGET", .isReset = false });
    targerOpSlider.setRange(1.0, (double)Opl3PrValue::ops, 1.0);
    targerOpSlider.setNumDecimalPlacesToDisplay(0);
    targerOpSlider.setWantsKeyboardFocus(true);
    targerOpSlider.setExplicitFocusOrder(++tabOrder);
    targerOpSlider.onValueChange = [this] { applyOpTarget(); };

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
    ieOpLfo.bindCategory(catLfo);

    imOplChParam.setupComponent(mainGroup.contentCanvas, tabOrder, "OPL CH Params");
    imOplChParam.onClickImport = [this] { importOplChParam(); };

    imOplChAllOpParam.setupComponent(mainGroup.contentCanvas, tabOrder, "OPL CH Params (All OP)");
    imOplChAllOpParam.onClickImport = [this] { importOplChAllOpParam(); };

    const juce::String opCode = code + CPK::op;

    // ---- 上の絵と、下の設定 ----
    //
    // 絵はオペレータの数だけ。設定はひとそろいだけ置き、TARGET で
    // 指し先を切り替える。
    // TARGET の大きな枠。押しても何もしない (見るだけ)
    bigCell.setup(*this, -1, "", false);
    bigCell.setActive(true);

    for (int i = 0; i < Opl3PrValue::ops; ++i)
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

    colAmp.setup(stripCanvas, juce::String("") + "AMP ENV / OPTIONAL / EG");
    colSsgHwEnv.setup(stripCanvas, juce::String("") + "SSG HW AMP ENV");
    colSsgSwEnv256.setup(stripCanvas, juce::String("") + "SSG SW AMP ENV[256]");
    colAmpMod.setup(stripCanvas, juce::String("") + "WT AMP MOD");
    colPitchEnv.setup(stripCanvas, juce::String("") + "PITCH ENV");
    colSsgHwPEnv.setup(stripCanvas, juce::String("") + "SSG HW PITCH ENV");
    colSsgSwPEnv256.setup(stripCanvas, juce::String("") + "SSG SW PITCH ENV[256]");
    colMod.setup(stripCanvas, juce::String("") + "WT PITCH MOD");
    colKs.setup(stripCanvas, juce::String("") + "KEY SCALE / MUL / LFO");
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

    catDet.setupHwCategory({ .parent = colKs.contentCanvas, .title = Opl3GuiText::Category::detune, .enableChangeDetailVisible = true });
    catAmp.setupHwCategory({ .parent = colAmp.contentCanvas, .title = Opl3GuiText::Category::ampEnv, .detailVisible = true, .enableChangeDetailVisible = true });

    mul.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::mul, .title = Opl3GuiText::Fm::Op::Mul, .items = multems, .isReset = true });
    mul.setWantsKeyboardFocus(true);
    mul.setExplicitFocusOrder(++tabOrder);

    rgAr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgAr, .title = Opl3GuiText::Fm::Op::Ar, .isReset = true });
    rgAr.setWantsKeyboardFocus(true);
    rgAr.setExplicitFocusOrder(++tabOrder);

    rgDr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgDr, .title = Opl3GuiText::Fm::Op::Dr, .isReset = true });
    rgDr.setWantsKeyboardFocus(true);
    rgDr.setExplicitFocusOrder(++tabOrder);

    rgSl.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgSl, .title = Opl3GuiText::Fm::Op::Sl, .isReset = true });
    rgSl.setWantsKeyboardFocus(true);
    rgSl.setExplicitFocusOrder(++tabOrder);

    rgRr.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgRr, .title = Opl3GuiText::Fm::Op::Rr, .isReset = true });
    rgRr.setWantsKeyboardFocus(true);
    rgRr.setExplicitFocusOrder(++tabOrder);

    rgTl.setup(GuiSlider::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::rgTl, .title = Opl3GuiText::Fm::Op::Tl, .isReset = true });
    rgTl.setWantsKeyboardFocus(true);
    rgTl.setExplicitFocusOrder(++tabOrder);

    egType.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::egType, .title = Opl3GuiText::Fm::Op::EgType, .isReset = true });
    egType.setWantsKeyboardFocus(true);
    egType.setExplicitFocusOrder(++tabOrder);

    ksCat.setupHwCategory({ .parent = colKs.contentCanvas, .title = Opl3GuiText::Category::ks, .enableChangeDetailVisible = true });

    ksr.setup(GuiToggleButton::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksr, .title = Opl3GuiText::Fm::Op::Ksr, .isReset = true });
    ksr.setWantsKeyboardFocus(true);
    ksr.setExplicitFocusOrder(++tabOrder);

    ksl.setup(GuiComboBox::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::ksl, .title = Opl3GuiText::Fm::Op::Ksl, .items = kslItems, .isReset = true });
    ksl.setWantsKeyboardFocus(true);
    ksl.setExplicitFocusOrder(++tabOrder);

    catOptional.setupSwCategory({ .parent = colAmp.contentCanvas, .title = Opl3GuiText::Category::optional, .enableChangeDetailVisible = true });

    opDelay.setupComponent(colAmp.contentCanvas, paramPrefix + CPK::delay, "DELAY", tabOrder, std::nullopt);

    opDelayNudge.setupComponent(colAmp.contentCanvas, opDelay.getSlider(), tabOrder);

    opDelaySeparator.setupComponent(colAmp.contentCanvas);

    xof.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::xof, .title = Opl3GuiText::Fm::Op::xof, .isReset = true });
    xof.setWantsKeyboardFocus(true);
    xof.setExplicitFocusOrder(++tabOrder);

    kor.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::kor, .title = Opl3GuiText::Fm::Op::kor, .isReset = true });
    kor.setWantsKeyboardFocus(true);
    kor.setExplicitFocusOrder(++tabOrder);

    bypass.setup(GuiToggleButton::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::bypass, .title = Opl3GuiText::Fm::Op::bypass, .isReset = true });
    bypass.setWantsKeyboardFocus(true);
    bypass.setExplicitFocusOrder(++tabOrder);

    pitchEnv.setupComponent(colPitchEnv.contentCanvas, paramPrefix, tabOrder, CPK::PitchAdsr::enable, Opl3GuiText::PitchAdsr::enable, true);


    ssgSwEnv256.setupComponent(colSsgSwEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwEnv256::enable, Opl3GuiText::SsgSwEnv256::enable, true);

    ssgSwPEnv256.setupComponent(colSsgSwPEnv256.contentCanvas, paramPrefix, tabOrder, CPK::SsgSwPEnv256::enable, Opl3GuiText::SsgSwPEnv256::enable, true);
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

    catShape.setupHwCategory({ .parent = colAmp.contentCanvas, .title = Opl3GuiText::Category::eg, .enableChangeDetailVisible = true });

    eg.setup(GuiComboBox::Config{ .parent = colAmp.contentCanvas, .id = paramPrefix + CPK::Fm::eg, .title = Opl3GuiText::Fm::Op::Eg, .items = opl3EgItems, .isReset = true });
    eg.setWantsKeyboardFocus(true);
    eg.setExplicitFocusOrder(++tabOrder);

    catLfo.setupHwCategory({ .parent = colKs.contentCanvas, .title = Opl3GuiText::Category::lfo, .enableChangeDetailVisible = true });

    am.setup(GuiToggleButton::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::am, .title = Opl3GuiText::Fm::Op::Am, .isReset = true });
    am.setWantsKeyboardFocus(true);
    am.setExplicitFocusOrder(++tabOrder);

    ams.setupComponent(colKs.contentCanvas, paramPrefix + CPK::Fm::ams, Opl3GuiText::Fm::Op::Ams, tabOrder, std::nullopt);

    amsTo37.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .title = "->3.7Hz", .isReset = false, .isResized = false });
    amsTo37.setWantsKeyboardFocus(true);
    amsTo37.setExplicitFocusOrder(++tabOrder);
    amsTo37.onClick = [this] { ams.setValue(3.7, juce::sendNotification); };

    amd.setupComponent(colKs.contentCanvas, paramPrefix + CPK::Fm::amd, Opl3GuiText::Fm::Op::Amd, tabOrder, std::nullopt);

    amdTo1.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .title = "->1dB", .isReset = false, .isResized = false });
    amdTo1.setWantsKeyboardFocus(true);
    amdTo1.setExplicitFocusOrder(++tabOrder);
    amdTo1.onClick = [this] { amd.setValue(1.0, juce::sendNotification); };

    amdTo48.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .title = "->4.8dB", .isReset = false, .isResized = false });
    amdTo48.setWantsKeyboardFocus(true);
    amdTo48.setExplicitFocusOrder(++tabOrder);
    amdTo48.onClick = [this] { amd.setValue(4.8, juce::sendNotification); };

    vib.setup(GuiToggleButton::Config{ .parent = colKs.contentCanvas, .id = paramPrefix + CPK::Fm::vib, .title = Opl3GuiText::Fm::Op::Vib, .isReset = true });
    vib.setWantsKeyboardFocus(true);
    vib.setExplicitFocusOrder(++tabOrder);

    pms.setupComponent(colKs.contentCanvas, paramPrefix + CPK::Fm::pms, Opl3GuiText::Fm::Op::Pms, tabOrder, std::nullopt);

    pmsTo64.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .title = "->6.4Hz", .isReset = false, .isResized = false });
    pmsTo64.setWantsKeyboardFocus(true);
    pmsTo64.setExplicitFocusOrder(++tabOrder);
    pmsTo64.onClick = [this] { pms.setValue(6.4, juce::sendNotification); };

    pmd.setupComponent(colKs.contentCanvas, paramPrefix + CPK::Fm::pmd, Opl3GuiText::Fm::Op::Pmd, tabOrder, std::nullopt);

    pmdTo7.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .title = "->7cent", .isReset = false, .isResized = false });
    pmdTo7.setWantsKeyboardFocus(true);
    pmdTo7.setExplicitFocusOrder(++tabOrder);
    pmdTo7.onClick = [this] { pmd.setValue(7.0, juce::sendNotification); };

    pmdTo14.setup(GuiTextButton::Config{ .parent = colKs.contentCanvas, .title = "->14cent", .isReset = false, .isResized = false });
    pmdTo14.setWantsKeyboardFocus(true);
    pmdTo14.setExplicitFocusOrder(++tabOrder);
    pmdTo14.onClick = [this] { pmd.setValue(14.0, juce::sendNotification); };

    lfoSep.setupComponent(colKs.contentCanvas);

    catMask.setupHwCategory({ .parent = colMask.contentCanvas, .title = Opl3GuiText::Category::mask, .enableChangeDetailVisible = true });

    mask.setup(GuiToggleButton::Config{ .parent = colMask.contentCanvas, .id = paramPrefix + CPK::Fm::mask, .title = Opl3GuiText::Fm::Op::Mask, .isReset = true });
    mask.setWantsKeyboardFocus(true);
    mask.setExplicitFocusOrder(++tabOrder);

    // TARGET で選んでいるオペレーターを単位にする
    opEditComponent.setupComponent(colMask.contentCanvas, Opl3PrKey::prefix,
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
        { &colAmp, "amp" }, { &colSsgHwEnv, "ssgHwEnv" },
        { &colSsgSwEnv256, "ssgSwEnv256" }, { &colAmpMod, "ampMod" }, { &colPitchEnv, "pitchEnv" }, { &colSsgHwPEnv, "ssgHwPEnv" },
        { &colSsgSwPEnv256, "ssgSwPEnv256" }, { &colMod, "mod" }, { &colKs, "ks" }, { &colParamEnv, "paramEnv" }, { &colTapParam, "tapParam" },
        { &colMask, "mask" },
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
    const int saved = (int)pluginOf(ctx).apvts.state.getProperty(ProcessorStateKey::oplTarget, 0);

    targerOpSlider.setValue(juce::jlimit(0, Opl3PrValue::ops - 1, saved) + 1, juce::dontSendNotification);

    applyOpTarget();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiOpl3::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(Opl3GuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(Opl3GuiValue::Group::Padding::width, Opl3GuiValue::Group::Padding::height);
    mmRect.removeFromTop(Opl3GuiValue::Group::TitlePaddingTop);

    presetName.layoutComponent(mmRect);

    // グラフはスクロールさせない固定ヘッダに置く。
    // 他のチャンネルやオペレータと同じく、プリセット名の下に来る。
    layoutGlobalGraph(mmRect);
    updateGlobalGraph();

    // 固定ヘッダーを配置して残った「mmRect」を、Viewportの領域としてセットする
    // (mainArea の左上座標を引いて、グループ内での相対座標に変換しています)
    mainGroup.setViewportCustomBounds(mmRect.translated(-mainArea.getX(), -mainArea.getY()));

    // キャンバスの中身のレイアウトは常に Y=0 からスタートさせる
    juce::Rectangle<int> mRect(0, 0, mainGroup.viewport.getMaximumVisibleWidth(), CoreGuiValue::Canvas::layoutHeight);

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

        mRect.removeFromTop(Opl3GuiValue::Category::paddingTop);

        auto graphArea = mRect.removeFromTop(GuiFmAlgGraph::preferredHeight(Opl3PrValue::ops)); // 描画領域確保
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
    GuiTargetCell::layoutBigAndSmall(pageArea, bigCell, cells, Opl3PrValue::ops, false, 2);

    for (int i = 0; i < Opl3PrValue::ops; ++i) {
        updateOpGraph(i);
    }

    bigCell.follow(&cells[(size_t)juce::jlimit(0, Opl3PrValue::ops - 1, currentOp())]);

    // 残りはすべて設定。
    layoutOpPanel(pageArea);
    updateAlgorithmDisplay();
}

// ==============================================================================
// MML Parsing Logic (Template to handle different GuiSets)
// ==============================================================================
void GuiOpl3::applyMmlString(const juce::String& mml)
{
    std::vector<RegisterUnit> units = RegisterConverter::convertToRegisterUnit(mml);

    // 文字列キーと、実行する処理(ラムダ式)とのマップ
    // 文字列キーと、実行する処理(ラムダ式)とのマップ
    std::map<juce::String, std::function<void(int)>> actionMap = {
        // --- 基本パラメータ ---
        { mmlPrefixMul,  [&](int v) { mul.setSelectedItemIndex(RegisterConverter::convertOplMul(v), juce::sendNotification); } },
        { mmlPrefixMl,   [&](int v) { mul.setSelectedItemIndex(RegisterConverter::convertOplMul(v), juce::sendNotification); } },
        { mmlPrefixMask, [&](int v) { mask.setToggleState(RegisterConverter::convertFmMask(v), juce::sendNotification); } },
        { mmlPrefixAm,   [&](int v) { am.setToggleState(RegisterConverter::convertOplAm(v), juce::sendNotification); } },
        { mmlPrefixVib,   [&](int v) { vib.setToggleState(RegisterConverter::convertOplVib(v), juce::sendNotification); } },
        { mmlPrefixVb,   [&](int v) { vib.setToggleState(RegisterConverter::convertOplVib(v), juce::sendNotification); } },
        { mmlPrefixPm,   [&](int v) { vib.setToggleState(RegisterConverter::convertOplVib(v), juce::sendNotification); } },
        { mmlPrefixEgType,   [&](int v) { egType.setToggleState(RegisterConverter::convertOplEgType(v), juce::sendNotification); } },
        { mmlPrefixEt,   [&](int v) { egType.setToggleState(RegisterConverter::convertOplEgType(v), juce::sendNotification); } },
        { mmlPrefixKsr,   [&](int v) { ksr.setToggleState(RegisterConverter::convertOplKsr(v), juce::sendNotification); } },
        { mmlPrefixKr,   [&](int v) { ksr.setToggleState(RegisterConverter::convertOplKsr(v), juce::sendNotification); } },
        { mmlPrefixKsl,   [&](int v) { ksl.setSelectedItemIndex(RegisterConverter::convertOplKsl(v), juce::sendNotification); } },
        { mmlPrefixKl,   [&](int v) { ksl.setSelectedItemIndex(RegisterConverter::convertOplKsl(v), juce::sendNotification); } },

        // --- TL系 (RGモードで分岐) ---
        { mmlPrefixTl,   [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg63(v), juce::sendNotification); }},
        { mmlPrefixO,    [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg63(v), juce::sendNotification); }},
        { mmlPrefixOl,   [&](int v) { rgTl.setDisplayedValue(RegisterConverter::convertFmRg63(v), juce::sendNotification); }},

        // --- エンベロープ系 (RGモードで分岐) ---
        { mmlPrefixAr,   [&](int v) { rgAr.setDisplayedValue(RegisterConverter::convertFmRg15(v), juce::sendNotification); }},
        { mmlPrefixDr,   [&](int v) { rgDr.setDisplayedValue(RegisterConverter::convertFmRg15(v), juce::sendNotification); }},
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
void GuiOpl3::updateOpEnable(int idx, bool enable)
{
    if (idx != currentOp()) return;

    mul.setEnabledWithLabel(enable);
    ksr.setEnabled(enable);
    ksl.setEnabledWithLabel(enable);
    egType.setEnabled(enable);
    catOptional.setEnabled(enable);
    opDelay.setEnabled(enable);
    opDelayNudge.setEnables(enable);
    xof.setEnabled(enable);
    kor.setEnabled(enable);
    bypass.setEnabled(enable);
    eg.setEnabledWithLabel(enable);
    catShape.setEnabled(enable);
    catLfo.setEnabled(enable);
    vib.setEnabled(enable);
    pms.setEnabledWithLabel(enable);
    pmsTo64.setEnabled(enable);
    pmd.setEnabledWithLabel(enable);
    pmdTo7.setEnabled(enable);
    pmdTo14.setEnabled(enable);
    am.setEnabled(enable);
    ams.setEnabledWithLabel(enable);
    amsTo37.setEnabled(enable);
    amd.setEnabledWithLabel(enable);
    amdTo1.setEnabled(enable);
    amdTo48.setEnabled(enable);
    catMask.setEnabled(enable);
    mask.setEnabled(enable);
    mmlSeparator.setEnabled(enable);
    mml.setEnabled(enable);
    pitchEnv.setEnabled(enable);
    opParamEnv.setEnabled(enable);
    opTapParam.setEnabled(enable);
}

void GuiOpl3::updateAlgorithmDisplay()
{
    int algIndex = algSelector.getSelectedItemIndex();

    if (algIndex < 0 || algIndex > Opl3PrValue::Alg::max) return;

    // Coreのルーティング情報から FmAlgState を生成
    const auto& routing = Opl3Core::routings[algIndex];
    FmAlgState s;
    s.numOps = Opl3PrValue::ops;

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

    for (int i = 0; i < Opl3PrValue::ops; ++i)
    {
        // 配列を使わず、到達可能性から判定したフラグをセット
        opActive[(size_t)i] = activeOps[i];

        updateOpEnable(i, activeOps[i]);
    }
}

void GuiOpl3::updateRgDisplayAsOp(bool rgMode)
{
    rgAr.setVisibleWithLabel(rgMode);
    rgDr.setVisibleWithLabel(rgMode);
    rgSl.setVisibleWithLabel(rgMode);
    rgRr.setVisibleWithLabel(rgMode);
    rgTl.setVisibleWithLabel(rgMode);
}

// TARGET が今どのオペレータを指しているか (0 から数える)。
int GuiOpl3::currentOp() const
{
    return juce::jlimit(0, Opl3PrValue::ops - 1, (int)targerOpSlider.getValue() - 1);
}

// TARGET が指すオペレータへ、設定の束縛を丸ごと移す。
//
// オペレータごとに部品を並べるのをやめたので、指し先はここで差し替える。
// 見た目は組み直さない。
void GuiOpl3::rebind(int opIndex)
{
    const juce::String code = Opl3PrKey::prefix + CPK::op + juce::String(opIndex);

    opNameLabel.setIndex(opIndex);

    mul.rebind(code + CPK::mul);
    ksr.rebind(code + CPK::Fm::ksr);
    ksl.rebind(code + CPK::Fm::ksl);

    rgAr.rebind(code + CPK::Fm::rgAr);
    rgDr.rebind(code + CPK::Fm::rgDr);
    rgSl.rebind(code + CPK::Fm::rgSl);
    rgRr.rebind(code + CPK::Fm::rgRr);
    rgTl.rebind(code + CPK::Fm::rgTl);

    egType.rebind(code + CPK::Fm::egType);

    opDelay.getSlider().rebind(code + CPK::delay);

    xof.rebind(code + CPK::Fm::xof);
    kor.rebind(code + CPK::Fm::kor);
    bypass.rebind(code + CPK::Fm::bypass);

    eg.rebind(code + CPK::Fm::eg);

    am.rebind(code + CPK::Fm::am);
    ams.getSlider().rebind(code + CPK::Fm::ams);
    amd.getSlider().rebind(code + CPK::Fm::amd);
    vib.rebind(code + CPK::Fm::vib);
    pms.getSlider().rebind(code + CPK::Fm::pms);
    pmd.getSlider().rebind(code + CPK::Fm::pmd);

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
}

// 指し先を切り替える。
//
// 設定の束縛を移し、枠線を付け替える。開き直したときに続きから
// 触れるよう、指し先は覚えておく。
void GuiOpl3::applyOpTarget()
{
    const int op = currentOp();

    pluginOf(ctx).apvts.state.setProperty(ProcessorStateKey::opl3Target, op, nullptr);

    rebind(op);

    for (int i = 0; i < Opl3PrValue::ops; ++i) cells[(size_t)i].setActive(i == op);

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
void GuiOpl3::withOp(int opIndex, const std::function<void()>& fn)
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
void GuiOpl3::setGraphMode(GuiEnvGraphMode mode)
{
    currentGraphMode = mode;

    // 札は排他。押したものだけを入れる。
    graphBtnAmp.setToggleState(mode == GuiEnvGraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GuiEnvGraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GuiEnvGraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GuiEnvGraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GuiEnvGraphMode::ParamEnv256, juce::dontSendNotification);

    for (int i = 0; i < Opl3PrValue::ops; ++i) updateOpGraph(i);
}

void GuiOpl3::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

bool GuiOpl3::keyPressed(const juce::KeyPress& key)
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

    const juce::String opPrefix = Opl3PrKey::prefix + CPK::op + juce::String(opIndex);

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

void GuiOpl3::copyFmParamsToString()
{
    // オペレータごとに部品を並べるのをやめたので、値はつまみからではなく
    // パラメータから直に採る。画面へ出ているのは TARGET の 1 本だけで、
    // MML には 4 本ぶんが要る。
    //
    // 選ぶ形のパラメータは、つまみの選択番号から 1 を引いたものと同じ値を
    // 持っている。以前 getSelectedId() - 1 と書いていたところがこれに当たる。
    auto& apvts = pluginOf(ctx).apvts;

    auto opRaw = [&apvts](int index, const juce::String& key) {
        return GuiGraphValues::value(apvts, Opl3PrKey::prefix + CPK::op + juce::String(index) + key);
        };

    auto opVal = [&opRaw](int index, const juce::String& key) {
        return (int)opRaw(index, key);
        };

    auto opFlag = [&apvts](int index, const juce::String& key) {
        return FmMml::bool2Int(GuiGraphValues::flag(apvts,
            Opl3PrKey::prefix + CPK::op + juce::String(index) + key));
        };

    auto opMask = [&apvts](int index) {
        return FmMml::bool2Int(!GuiGraphValues::flag(apvts,
            Opl3PrKey::prefix + CPK::op + juce::String(index) + CPK::Fm::mask));
        };

    int maskVal = FmMml::genMask4(opMask(0), opMask(1), opMask(2), opMask(3));

    auto formatCoreBasic = [this, maskVal]() {
        return juce::String::formatted(
            u8"    %1d,  %1d,  %2d\n",
            algSelector.getSelectedId() - 1, // ALG
            (int)feedbackSlider.getValue(),  // FB
            maskVal);                        // MASK
        };
    auto formatOpBasic = [&opRaw, &opVal, &opFlag](int index) {
        // ' MUL AR DR SL RR  TL KSR KSL AM VIB WS EGTYPE PMS PMD AMS AMD
        return juce::String::formatted(
            u8"  %3d, %2d, %2d, %2d, %2d, %3d,  %1d,  %1d, %1d,  %1d, %1d,     %1d, %5.2f, %5.2f, %5.2f, %5.2f\n",
            opVal(index, CPK::mul),            // MUL
            opVal(index, CPK::Fm::rgAr),       // AR
            opVal(index, CPK::Fm::rgDr),       // DR
            opVal(index, CPK::Fm::rgSl),       // SL
            opVal(index, CPK::Fm::rgRr),       // RR
            opVal(index, CPK::Fm::rgTl),       // TL
            opFlag(index, CPK::Fm::ksr),       // KSR
            opVal(index, CPK::Fm::ksl),        // KSL
            opFlag(index, CPK::Fm::am),        // AM
            opFlag(index, CPK::Fm::vib),       // VIB
            opVal(index, CPK::Fm::eg),         // WS
            opFlag(index, CPK::Fm::egType),    // EGTYPE
            opRaw(index, CPK::Fm::pms),        // PMS
            opRaw(index, CPK::Fm::pmd),        // PMD
            opRaw(index, CPK::Fm::ams),        // AMS
            opRaw(index, CPK::Fm::amd)         // AMD
        );
        };
    auto formatOpsBasic = [&formatOpBasic]() {
        return formatOpBasic(0) + formatOpBasic(1) + formatOpBasic(2) + formatOpBasic(3);
        };
    auto formatOpExt = [&opVal, &opFlag](int index) {
        // ' MUL AR DR SL RR TL KSR KSL
        return juce::String::formatted(
            u8"mul%d ar%d dr%d rr%d sl%d tl%d ksr%d ksl%d\n",
            opVal(index, CPK::mul),
            opVal(index, CPK::Fm::rgAr),
            opVal(index, CPK::Fm::rgDr),
            opVal(index, CPK::Fm::rgSl),
            opVal(index, CPK::Fm::rgRr),
            opVal(index, CPK::Fm::rgTl),
            opFlag(index, CPK::Fm::ksr),
            opVal(index, CPK::Fm::ksl)
        );
        };
    auto formatOpsExt = [&formatOpExt]() {
        return formatOpExt(0) + formatOpExt(1) + formatOpExt(2) + formatOpExt(3);
        };

    juce::String mml = juce::String("[OPL3]\n")
        + FmMml::basicMmlHeader
        + juce::String(u8"' ALG FB0 FB2 MASK\n")
        + formatCoreBasic()
        + juce::String(u8"' MUL  AR  DR  SL  RR   TL KSR KSL AM VIB WS EGTYPE    PMS    PMD    AMS    AMD\n")
        + formatOpsBasic()
        + juce::String(u8"\n")
        + FmMml::extMmlHeader
        + formatOpsExt();

    juce::SystemClipboard::copyTextToClipboard(mml);
}

void GuiOpl3::copyFmParamsToObject()
{

}

void GuiOpl3::pasteFmParamsFromObject()
{

}

void GuiOpl3::initParams()
{
    pluginOf(ctx).initParams("OPL3_");
}

// 設定ひとそろいの置き方。
//
// 一番上が TARGET の帯、その下に区切り線、そこから下が区分。
// 区分は縦に積まず横へ並べ、あふれたぶんは横の送り棒で送る。
void GuiOpl3::layoutOpPanel(juce::Rectangle<int> area)
{
    {
        auto row = area.removeFromTop(20);
        const auto rowAll = row;
        auto slot = row.removeFromLeft(Opl3GuiValue::Fm::Op::Col::targetWidth);

        layoutMain({ .mainRect = slot, .label = &targerOpSlider.label, .component = &targerOpSlider });

        row.removeFromLeft(Opl3GuiValue::Fm::Op::Col::targetGap);

        // TARGET のすぐ右が、いま指しているものの名前。
        opNameLabel.setBounds(row.removeFromLeft(Opl3GuiValue::Fm::Op::Col::nameWidth).withHeight(18));

        // 名前と切り替えの間だけを空ける。
        row.removeFromLeft(Opl3GuiValue::Fm::Op::Col::nameGap);

        // その右が、どのエンベロープを映すかの切り替え。
        {
            const int w = Opl3GuiValue::ParamGroup::Graph::ModeButtonWidth;

            auto btnRow = row.removeFromLeft(w * 5).withHeight(Opl3GuiValue::ParamGroup::Graph::ButtonHeight);

            graphBtnAmp.setBounds(btnRow.removeFromLeft(w));
            graphBtnPitch.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsg256.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsgP256.setBounds(btnRow.removeFromLeft(w));
            graphBtnParam.setBounds(btnRow);
        }

        // 少し空けて、枠を全て開く・全て閉じる
        groupFolds.layoutButtons(row, Opl3GuiValue::ParamGroup::Graph::ButtonHeight);

        // 帯の背後へ板を敷く。左端から切り替えの右端まで
        opTargetBoard.setBounds(rowAll.withRight(row.getX()).expanded(2, 1));
    }

    opTargetSeparator.layoutComponent(area);

    stripViewport.setBounds(area);

    const int colW = Opl3GuiValue::Fm::Op::Col::width;
    const int colGap = Opl3GuiValue::Fm::Op::Col::gap;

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

            auto inner = colArea.reduced(Opl3GuiValue::Group::Padding::width, Opl3GuiValue::Group::Padding::height);

            inner.removeFromTop(Opl3GuiValue::Group::TitlePaddingTop);

            group.setViewportCustomBounds(inner.translated(-colArea.getX(), -colArea.getY()));

            juce::Rectangle<int> rect(0, 0, group.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

            body(rect);

            group.setContentHeight(rect.getY() + 20);
        };

    const auto shown = [this](SimpleView::Cat cat) { return pluginOf(ctx).isSimpleShown(cat); };

    layoutCol(colAmp, true, [&](juce::Rectangle<int>& rect) {
        updateRgDisplayAsOp(true);
        layoutOpAmpCat(rect);

        layoutOpOptionalCat(rect);

        layoutOpEgCat(rect);
        });

    // OPL3 に DT は無いので、この列は KEY SCALE と MUL のふたつ。
    layoutCol(colKs, true, [&](juce::Rectangle<int>& rect) {
        layoutOpKsCat(rect);
        layoutOpDetCat(rect);

        layoutOpLfoCat(rect);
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

void GuiOpl3::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool opIeShown = visible && opIeToggle.isShown();
    const bool chIeShown = visible && chIeToggle.isShown();
    opIeToggle.setVisible(visible);
    chIeToggle.setVisible(visible);

    exportOpzx7Btn.setVisible(chIeShown);

    initLfoToOplBtn.setVisible(visible);
    initLfoToOpllBtn.setVisible(visible);
    uSep002.setVisible(visible);
    copyOpParamToOplBtn.setVisible(visible);
    copyOpParamToOpl12Btn.setVisible(visible);
    copyOpParamToOpl34Btn.setVisible(visible);
    uSep003.setVisible(visible);
    ieOpLfo.setVisible(opIeShown);
    ieOpPitchEnv.setVisible(opIeShown);
    ieOpSsgSwEnv256.setVisible(opIeShown);
    ieOpSsgSwPEnv256.setVisible(opIeShown);
    ieOpSsgHwPEnv.setVisible(opIeShown);
    ieOpWtAmpMod.setVisible(opIeShown);
    ieOpSsgHwEnv.setVisible(opIeShown);
    ieOpWtMod.setVisible(opIeShown);
    ieOpChParam.setVisible(opIeShown);
    imOplOpChParam.setVisible(opIeShown);
    uSep005.setVisible(visible);
    ieAmpEnvG.setVisible(chIeShown);
    ieSsgHwEnv.setVisible(chIeShown);
    ieSsgHwPEnv.setVisible(chIeShown);
    ieWtMod.setVisible(chIeShown);
    ieWtAmpMod.setVisible(chIeShown);
    ieSsgSwEnv256.setVisible(chIeShown);
    ieSsgSwPEnv256g.setVisible(chIeShown);
    ieUnison.setVisible(chIeShown);
    ieQuality.setVisible(chIeShown);
    ieChParam.setVisible(chIeShown);
    imOplChParam.setVisible(chIeShown);
    imOplChAllOpParam.setVisible(chIeShown);

    if (visible)
    {


        layoutMain({ .mainRect = rect, .component = &initLfoToOplBtn });
        layoutMain({ .mainRect = rect, .component = &initLfoToOpllBtn });

        uSep002.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &copyOpParamToOplBtn });
        layoutMain({ .mainRect = rect, .component = &copyOpParamToOpl12Btn });
        layoutMain({ .mainRect = rect, .component = &copyOpParamToOpl34Btn });

        // 出し入れのボタンは区切り線の下・中身の上
        uSep003.layoutComponent(rect);

        opIeToggle.layoutComponent(rect);

        if (opIeShown) {
            ieOpLfo.layoutComponent(rect);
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
            imOplOpChParam.layoutComponent(rect);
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
            ieUnison.layoutComponent(rect);
            rect.removeFromTop(4);
            ieQuality.layoutComponent(rect);
            rect.removeFromTop(4);
            ieChParam.layoutComponent(rect);
            rect.removeFromTop(4);
            imOplChParam.layoutComponent(rect);
            rect.removeFromTop(4);
            imOplChAllOpParam.layoutComponent(rect);

            rect.removeFromTop(4);

            layoutMain({ .mainRect = rect, .component = &exportOpzx7Btn });
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpl3::layoutOpMaskCat(juce::Rectangle<int>& rect) {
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

void GuiOpl3::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityComponent.layoutComponent(rect);
}

void GuiOpl3::layoutOpLfoCat(juce::Rectangle<int>& rect)
{
    layoutRowCategory({ .rowRect = rect, .component = &catLfo });

    bool visible = catLfo.isDetailVisible();

    am.setVisible(visible);
    ams.setVisibleWithLabel(visible);
    amsTo37.setVisible(visible && ams.isVisibleNudge());
    amd.setVisibleWithLabel(visible);
    amdTo1.setVisible(visible && amd.isVisibleNudge());
    amdTo48.setVisible(visible && amd.isVisibleNudge());
    lfoSep.setVisible(visible);
    vib.setVisible(visible);
    pms.setVisibleWithLabel(visible);
    pmsTo64.setVisible(visible && pms.isVisibleNudge());
    pmd.setVisibleWithLabel(visible);
    pmdTo14.setVisible(visible && pmd.isVisibleNudge());
    pmdTo7.setVisible(visible && pmd.isVisibleNudge());

    if (visible)
    {
        layoutRow({ .rowRect = rect, .component = &am });
        ams.layoutComponentRow(rect);
        if (ams.isVisibleNudge()) layoutRow({ .rowRect = rect, .component = &amsTo37 });
        amd.layoutComponentRow(rect);
        if (amd.isVisibleNudge()) layoutRowTwoComps({ .rect = rect, .comp1 = &amdTo1, .comp2 = &amdTo48 });
        lfoSep.layoutComponent(rect);
        layoutRow({ .rowRect = rect, .component = &vib });
        pms.layoutComponentRow(rect);
        if (pms.isVisibleNudge()) layoutRow({ .rowRect = rect, .component = &pmsTo64 });
        pmd.layoutComponentRow(rect);
        if (pmd.isVisibleNudge()) layoutRowTwoComps({ .rect = rect, .comp1 = &pmdTo7, .comp2 = &pmdTo14 });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpl3::layoutOpKsCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &ksCat });

    bool visible = ksCat.isDetailVisible();

    ksr.setVisible(visible);
    ksl.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .component = &ksr });
        layoutRow({ .rowRect = rect, .label = &ksl.label, .component = &ksl });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpl3::layoutOpDetCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catDet });

    bool visible = catDet.isDetailVisible();

    mul.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &mul.label, .component = &mul });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpl3::layoutOpAmpCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catAmp });

    bool visible = catAmp.isDetailVisible();

    rgAr.setVisibleWithLabel(visible);
    rgDr.setVisibleWithLabel(visible);
    rgSl.setVisibleWithLabel(visible);
    rgRr.setVisibleWithLabel(visible);
    rgTl.setVisibleWithLabel(visible);
    egType.setVisible(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &rgAr.label, .component = &rgAr });
        layoutRow({ .rowRect = rect, .label = &rgDr.label, .component = &rgDr });
        layoutRow({ .rowRect = rect, .label = &rgSl.label, .component = &rgSl });
        layoutRow({ .rowRect = rect, .label = &rgRr.label, .component = &rgRr });
        layoutRow({ .rowRect = rect, .label = &rgTl.label, .component = &rgTl });
        layoutRow({ .rowRect = rect, .component = &egType });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiOpl3::layoutOpEgCat(juce::Rectangle<int>& rect) {
    layoutRowCategory({ .rowRect = rect, .component = &catShape });

    bool visible = catShape.isDetailVisible();

    eg.setVisibleWithLabel(visible);

    if (visible) {
        layoutRow({ .rowRect = rect, .label = &eg.label, .component = &eg });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// ============================================================================
// チップ全体のエンベロープを見るグラフ
// ============================================================================
// オペレータごとのグラフと同じ作りで、対象がチップ全体の 3 つになる。
// 値が変わったときだけ描き直すので、常時の負荷は無い。
void GuiOpl3::setupGlobalGraph()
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

void GuiOpl3::layoutGlobalGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(Opl3GuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    gGraphSeparator.layoutComponentBottom(mainArea);

    auto btnArea = mainArea.removeFromBottom(Opl3GuiValue::MainGroup::Graph::ButtonHeight);
    int btnWidth = btnArea.getWidth() / 4;

    gGraphBtnAmp.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsg256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnSsgP256.setBounds(btnArea.removeFromLeft(btnWidth));
    gGraphBtnParam.setBounds(btnArea);

    gGraph.setBounds(mainArea);
}

void GuiOpl3::updateGlobalGraph()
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

void GuiOpl3::setGlobalGraphMode(GlobalGraphMode mode)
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
void GuiOpl3::setupOpGraphWiring()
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
void GuiOpl3::updateOpGraphs()
{
    for (int i = 0; i < Opl3PrValue::ops; ++i) updateOpGraph(i);
}

// 枠に出すエンベロープを描き直す。
//
// 枠はオペレータの数だけ同時に出るので、値をつまみから読むわけには
// いかない。接頭辞を頼りにパラメータから直に採る。
void GuiOpl3::updateOpGraph(int opIndex)
{
    auto& apvts = pluginOf(ctx).apvts;
    auto& graph = cells[(size_t)opIndex].graph();

    const juce::String code = Opl3PrKey::prefix + CPK::op + juce::String(opIndex);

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
        float slMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgSl);
        float rrMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgRr);
        float tlMax = GuiGraphValues::maxOf(apvts, code + CPK::Fm::rgTl);

        float arVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgAr);
        float drVal = GuiGraphValues::value(apvts, code + CPK::Fm::rgDr);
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

        // 2. Decay
        float decayWidth = rateToWidth(drVal, drMax);
        phases.push_back({
            .widthPx = decayWidth, .startLevel = 1.0f * tlScale, .endLevel = sl * tlScale, .color = color,
            .curveFunc = getCurveFunc(posIdx, targetIdx, (int)CurveParams::TargetAmpEnv::Dr),
            .phaseLineColor = GuiColor::FmEnvGraph::DecayLine, .liveStep = LivePosition::decay
            });
        currentTotalWidth += decayWidth;

        // 3. Sustain の実線部分 (キーオン中)
        float releaseStartLevel = sl;
        float keyOnWidth = 60.0f;

        phases.push_back({ .widthPx = keyOnWidth, .startLevel = sl * tlScale, .endLevel = sl * tlScale, .color = color, .phaseLineColor = GuiColor::FmEnvGraph::SustainLine, .liveStep = LivePosition::sustain });

        currentTotalWidth += keyOnWidth;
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
                .color = color,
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

void GuiOpl3::layoutOpOptionalCat(juce::Rectangle<int>& rect) {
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

void GuiOpl3::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiOpl3::copyParams(CopyOpl3& copyObj) {
    copyObj.quality.depth = qualityComponent.getBit();
    copyObj.quality.rate = qualityComponent.getRate();
    copyObj.fmBase.level = levelComponent.getLevel();
    copyObj.fmBase.algorithm = algSelector.getSelectedId();
    copyObj.fmBase.feedback = feedbackSlider.getValue();

    unisonComponent.copyParams(copyObj.unison);
}

void GuiOpl3::copyOpParams(int p, CopyOpl3Op& copyObj) {
    copyObj.detune.mul = mul.getSelectedId();
    copyObj.aAdsr.ar = rgAr.getValue();
    copyObj.aAdsr.dr = rgDr.getValue();
    copyObj.aAdsr.sl = rgSl.getValue();
    copyObj.aAdsr.rr = rgRr.getValue();
    copyObj.aAdsr.tl = rgTl.getValue();
    copyObj.aAdsr.ksr = ksr.getToggleState();
    copyObj.aAdsr.ksl = ksl.getSelectedId();
    copyObj.aAdsr.egType = egType.getToggleState();
    copyObj.aAdsr.bypass = bypass.getToggleState();
    copyObj.aAdsr.kor = kor.getToggleState();
    copyObj.aAdsr.xof = xof.getToggleState();
    copyObj.waveSelect = eg.getSelectedId();

    copyObj.lfo.am = am.getToggleState();
    copyObj.lfo.amd = amd.getValue();
    copyObj.lfo.ams = ams.getValue();
    copyObj.lfo.pm = vib.getToggleState();
    copyObj.lfo.pmd = pmd.getValue();
    copyObj.lfo.pms = pms.getValue();

    copyObj.mask.mask = mask.getToggleState();

    pitchEnv.copyParams(copyObj.pAdsr);
}

void GuiOpl3::pasteParams(CopyOpl3& copyObj) {
    qualityComponent.setBit(copyObj.quality.depth);
    qualityComponent.setRate(copyObj.quality.rate);
    levelComponent.setLevel(copyObj.fmBase.level);
    algSelector.setSelectedId(copyObj.fmBase.algorithm, juce::sendNotification);
    feedbackSlider.setValue(copyObj.fmBase.feedback, juce::sendNotification);

    unisonComponent.pasteParams(copyObj.unison);
}

void GuiOpl3::pasteOpParams(int p, CopyOpl3Op& copyObj) {
    mul.setSelectedId(copyObj.detune.mul, juce::sendNotification);
    rgAr.setValue(copyObj.aAdsr.ar, juce::sendNotification);
    rgDr.setValue(copyObj.aAdsr.dr, juce::sendNotification);
    rgSl.setValue(copyObj.aAdsr.sl, juce::sendNotification);
    rgRr.setValue(copyObj.aAdsr.rr, juce::sendNotification);
    rgTl.setValue(copyObj.aAdsr.tl, juce::sendNotification);
    ksr.setToggleState(copyObj.aAdsr.ksr, juce::sendNotification);
    ksl.setSelectedId(copyObj.aAdsr.ksl, juce::sendNotification);
    egType.setToggleState(copyObj.aAdsr.egType, juce::sendNotification);
    bypass.setToggleState(copyObj.aAdsr.bypass, juce::sendNotification);
    kor.setToggleState(copyObj.aAdsr.kor, juce::sendNotification);
    xof.setToggleState(copyObj.aAdsr.xof, juce::sendNotification);

    am.setToggleState(copyObj.lfo.am, juce::sendNotification);
    amd.setValue(copyObj.lfo.amd, juce::sendNotification);
    ams.setValue(copyObj.lfo.ams, juce::sendNotification);
    vib.setToggleState(copyObj.lfo.pm, juce::sendNotification);
    pmd.setValue(copyObj.lfo.pmd, juce::sendNotification);
    pms.setValue(copyObj.lfo.pms, juce::sendNotification);

    mask.setToggleState(copyObj.mask.mask, juce::sendNotification);

    pitchEnv.pasteParams(copyObj.pAdsr);
}

void GuiOpl3::importLfoParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindLfoOpl },
        [this, opIndex](const juce::File& file) { applyLfoParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpl3::applyLfoParamFile(int opIndex, const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(catLfo, file, oplLfoFormat.name);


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

            setImportingLfoParams(opIndex, lines, index);
        }

        Io::ParamWriter writer(oplLfoFormat);

        writeLfoParams(opIndex, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, oplLfoFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    vib.setToggleState(reader->getBool("vib", vib.getToggleState()), juce::sendNotification);
    pms.setValue(reader->getFloat("pms", (float)pms.getValue()), juce::sendNotification);
    pmd.setValue(reader->getFloat("pmd", (float)pmd.getValue()), juce::sendNotification);
    am.setToggleState(reader->getBool("am", am.getToggleState()), juce::sendNotification);
    ams.setValue(reader->getFloat("ams", (float)ams.getValue()), juce::sendNotification);
    amd.setValue(reader->getFloat("amd", (float)amd.getValue()), juce::sendNotification);
}

void GuiOpl3::exportLfoParam(int opIndex)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultLfoParamDir,
        { EditorGuiText::ParamBrowser::kindLfoOpl }, Io::Extension::OplLfoParam,
        [this, opIndex](const juce::File& file) { writeLfoParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpl3::writeLfoParamFile(int opIndex, const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultLfoParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(oplLfoFormat);
    writeLfoParams(opIndex, writer);

    CategoryLabel::write(catLfo, writer, file);
    writer.writeTo(file);
}

void GuiOpl3::importPitchEnvParam(int opIndex) {
    pitchEnv.importParams();
}

void GuiOpl3::exportPitchEnvParam(int opIndex) {
    pitchEnv.exportParams();
}

void GuiOpl3::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpl3::applyQualityParamFile(const juce::File& file)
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

void GuiOpl3::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality }, Io::Extension::QualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpl3::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(qualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiOpl3::importSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.importParams();
}

void GuiOpl3::exportSsgSwEnv256Param(int opIndex) {
    ssgSwEnv256.exportParams();
}

void GuiOpl3::importSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.importParams();
}

void GuiOpl3::exportSsgSwPEnv256Param(int opIndex) {
    ssgSwPEnv256.exportParams();
}

void GuiOpl3::importOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.importParams();
}

void GuiOpl3::exportOpSsgHwPEnvParam(int opIndex) {
    ssgHwPEnvOp.exportParams();
}

void GuiOpl3::importOpWtAmpModParam(int opIndex) {
    wtAmpModOp.importParams();
}

void GuiOpl3::exportOpWtAmpModParam(int opIndex) {
    wtAmpModOp.exportParams();
}

void GuiOpl3::importOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.importParams();
}

void GuiOpl3::exportOpSsgHwEnvParam(int opIndex) {
    ssgHwEnvOp.exportParams();
}

void GuiOpl3::importOpWtModParam(int opIndex) {
    wtModOp.importParams();
}

void GuiOpl3::exportOpWtModParam(int opIndex) {
    wtModOp.exportParams();
}

void GuiOpl3::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "OPL3" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiOpl3::applyChParamFile(const juce::File& file) {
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

        Io::ParamWriter writer(opl3Format);

        presetName.clearCategoryLabels();
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, opl3Format);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    readChParams(*reader);

    updateOpGraphs();

    presetName.loadChannelLabel(file, &*reader);
}

void GuiOpl3::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "OPL3" }, Io::Extension::opl3Param,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpl3::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(opl3Format);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

void GuiOpl3::importOpChParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpl3Op },
        [this, opIndex](const juce::File& file) { applyOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpl3::applyOpChParamFile(int opIndex, const juce::File& file)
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

        Io::ParamWriter writer(opl3OpFormat);

        CategoryLabel::clearAll(ctx, opLabels().key(opIndex) + "_");
        writeOpChFileParams(opIndex, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, opl3OpFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    const auto oldLabel = NameLabel::get(ctx, opLabels(), opIndex);

    readOpParams(opIndex, *reader);

    NameLabel::afterLoad(ctx, *this, opLabels(), opIndex, oldLabel);

    updateOpGraph(opIndex);
}

void GuiOpl3::exportOpChParam(int opIndex)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOpl3Op }, Io::Extension::opl3OpParam,
        [this, opIndex](const juce::File& file) { writeOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiOpl3::writeOpChParamFile(int opIndex, const juce::File& file)
{
    if (file == juce::File{}) return;

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

                    Io::ParamWriter writer(opl3OpFormat);
    writeOpChFileParams(opIndex, writer);

    writer.writeTo(file);
}


// チャンネル 1 つぶん。
void GuiOpl3::readChParams(const Io::ParamReader& reader) {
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

    // Components
    ssgHwEnv.readParams(reader, "ssgHwEnv");
    ssgHwPEnv.readParams(reader, "ssgHwPEnv");
    ssgSwEnv256g.readParams(reader, "ssgSwEnv256");
    algEnv.readParams(reader, "algEnv");
    qualityComponent.readParams(reader, "quality");
    unisonComponent.readParams(reader, "unison");

    for (int i = 0; i < Opl3PrValue::ops; i++) {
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
NameLabel::Group GuiOpl3::opLabels()
{
    return NameLabel::ops(Opl3PrKey::prefix, Opl3PrValue::ops);
}

void GuiOpl3::readOpParams(int opIndex, const Io::ParamReader& r) {
    NameLabel::read(ctx, r, opLabels(), opIndex);
    CategoryLabel::readAll(ctx, r, opLabels().key(opIndex) + "_");

    // Mul
    mul.setSelectedId(r.getInt("mul", mul.getSelectedId()), juce::sendNotification);

    // Env
    rgAr.setValue(r.getFloat("ar", (float)rgAr.getValue()), juce::sendNotification);
    rgDr.setValue(r.getFloat("dr", (float)rgDr.getValue()), juce::sendNotification);
    rgSl.setValue(r.getFloat("sl", (float)rgSl.getValue()), juce::sendNotification);
    rgRr.setValue(r.getFloat("rr", (float)rgRr.getValue()), juce::sendNotification);
    rgTl.setValue(r.getFloat("tl", (float)rgTl.getValue()), juce::sendNotification);

    // Key Scale & EG Type
    ksr.setToggleState(r.getBool("ksr", ksr.getToggleState()), juce::sendNotification);
    ksl.setSelectedId(r.getInt("ksl", ksl.getSelectedId()), juce::sendNotification);
    egType.setToggleState(r.getBool("egType", egType.getToggleState()), juce::sendNotification);

    // Optional / Mask
    bypass.setToggleState(r.getBool("bypass", bypass.getToggleState()), juce::sendNotification);
    kor.setToggleState(r.getBool("kor", kor.getToggleState()), juce::sendNotification);
    xof.setToggleState(r.getBool("xof", xof.getToggleState()), juce::sendNotification);
    mask.setToggleState(r.getBool("mask", mask.getToggleState()), juce::sendNotification);

    // Wave Shape
    eg.setSelectedId(r.getInt("eg", eg.getSelectedId()), juce::sendNotification);

    // LFO (AM / VIB)
    am.setToggleState(r.getBool("am", am.getToggleState()), juce::sendNotification);
    amd.setValue(r.getFloat("amd", (float)amd.getValue()), juce::sendNotification);
    ams.setValue(r.getFloat("ams", (float)ams.getValue()), juce::sendNotification);
    vib.setToggleState(r.getBool("vib", vib.getToggleState()), juce::sendNotification);
    pmd.setValue(r.getFloat("pmd", (float)pmd.getValue()), juce::sendNotification);
    pms.setValue(r.getFloat("pms", (float)pms.getValue()), juce::sendNotification);

    // Components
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

void GuiOpl3::writeOpParams(int opIndex, Io::ParamWriter& w) {
    NameLabel::write(ctx, w, opLabels(), opIndex);
    CategoryLabel::writeAll(ctx, w, opLabels().key(opIndex) + "_");

    // Mul
    w.set("mul", mul.getSelectedId());

    // Env
    w.set("ar", (float)rgAr.getValue());
    w.set("dr", (float)rgDr.getValue());
    w.set("sl", (float)rgSl.getValue());
    w.set("rr", (float)rgRr.getValue());
    w.set("tl", (float)rgTl.getValue());

    // Key Scale & EG Type
    w.set("ksr", ksr.getToggleState());
    w.set("ksl", ksl.getSelectedId());
    w.set("egType", egType.getToggleState());

    // Optional / Mask
    w.set("bypass", bypass.getToggleState());
    w.set("kor", kor.getToggleState());
    w.set("xof", xof.getToggleState());
    w.set("mask", mask.getToggleState());

    // Wave Shape
    w.set("eg", eg.getSelectedId());

    // LFO (AM / VIB)
    w.set("am", am.getToggleState());
    w.set("amd", (float)amd.getValue());
    w.set("ams", (float)ams.getValue());
    w.set("vib", vib.getToggleState());
    w.set("pmd", (float)pmd.getValue());
    w.set("pms", (float)pms.getValue());

    // Components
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

void GuiOpl3::importOplChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "OPL" },
        [this](const juce::File& file) { applyOplChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiOpl3::applyOplChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    // 相手の音源のファイル。名前で引くので、こちらに無い項目は
    // 読み飛ばされ、こちらにしか無い項目は今の値のまま残る。
    auto reader = Io::ParamReader::open(file, oplFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    readChParams(*reader);
    presetName.readCategoryLabels(*reader);
}

void GuiOpl3::importOplChAllOpParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "OPL" },
        [this](const juce::File& file) { applyOplChAllOpParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiOpl3::applyOplChAllOpParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    // OPL のファイル。名前で引くので、こちらに無い項目は読み飛ばされる。
    auto reader = Io::ParamReader::open(file, oplFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    // Level
    levelComponent.readParams(*reader, "level");
    tapAmpSeq.readParams(*reader, "tapAmp");
    tapPitchSeq.readParams(*reader, "tapPitch");

    // Algorithm & Feedback
    algSelector.setSelectedId(reader->getInt("alg", algSelector.getSelectedId()), juce::sendNotification);
    feedbackSlider.setValue(reader->getInt("feedback", (int)feedbackSlider.getValue()), juce::sendNotification);

    updateAlgorithmDisplay();

    // Components
    qualityComponent.readParams(*reader, "quality");
    unisonComponent.readParams(*reader, "unison");

    for (int i = 0; i < OplPrValue::ops; i++) {
        auto op = reader->arrayItem(Io::ParamKey::ops, i);

        // OPL は 2 つしか無いので、同じものを OPL3 の 3・4 番へも入れる
        withOp(i, [this, &op, i] { readOpParams(i, op); });
        withOp(i + OplPrValue::ops, [this, &op, i] { readOpParams(i + OplPrValue::ops, op); });

        // 名前まで同じにすると見分けが付かないので、写したほうには付けない
        ctx.audioProcessor.nameLabels.reset(opLabels().key(i + OplPrValue::ops));
    }
}

void GuiOpl3::importOplOpChParam(int opIndex)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindOplOp },
        [this, opIndex](const juce::File& file) { applyOplOpChParamFile(opIndex, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiOpl3::applyOplOpChParamFile(int opIndex, const juce::File& file)
{
    if (!file.existsAsFile()) return;


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    auto reader = Io::ParamReader::open(file, oplOpFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    const auto oldLabel = NameLabel::get(ctx, opLabels(), opIndex);

    readOpParams(opIndex, *reader);

    NameLabel::afterLoad(ctx, *this, opLabels(), opIndex, oldLabel);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiOpl3::setImportingChParams(juce::StringArray& lines, int& index) {
	// Level
	levelComponent.setImportingParams(lines, index);

	// Algorithm & Feedback
	algSelector.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
	feedbackSlider.setValue(lines[index++].getIntValue(), juce::sendNotification);

	updateAlgorithmDisplay();

	// Components
	ssgHwEnv.setImportingParams(lines, index);
	ssgSwEnv256g.setImportingParams(lines, index);
	qualityComponent.setImportingParams(lines, index);
	unisonComponent.setImportingParams(lines, index);

	for (int i = 0; i < Opl3PrValue::ops; i++) {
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
void GuiOpl3::writeChParams(Io::ParamWriter& writer) {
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

	// Components
	ssgHwEnv.writeParams(writer, "ssgHwEnv");
	ssgHwPEnv.writeParams(writer, "ssgHwPEnv");
	ssgSwEnv256g.writeParams(writer, "ssgSwEnv256");
	algEnv.writeParams(writer, "algEnv");
	qualityComponent.writeParams(writer, "quality");
	unisonComponent.writeParams(writer, "unison");

	for (int i = 0; i < Opl3PrValue::ops; i++) {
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
void GuiOpl3::getImportingOpParams(int opIndex, juce::StringArray& lines, int& index) {
    // Mul
    mul.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);

    // Env
    rgAr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgDr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgSl.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgRr.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    rgTl.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Key Scale & EG Type
    ksr.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    ksl.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);
    egType.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);

    // Optional / Mask
    bypass.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    kor.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    xof.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    mask.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);

    // Wave Shape
    eg.setSelectedId(lines[index++].getIntValue(), juce::sendNotification);

    // LFO (AM / VIB)
    am.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    amd.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    ams.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    vib.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    pmd.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    pms.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Components
    pitchEnv.setImportingParams(lines, index);
    ssgSwEnv256.setImportingParamsWithSixStep(lines, index);
    ssgSwPEnv256.setImportingParams(lines, index);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpl3::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 2) return;

	qualityComponent.setBit(lines[0].getIntValue());
	qualityComponent.setRate(lines[1].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpl3::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("bit", qualityComponent.getBit());
	writer.set("rate", qualityComponent.getRate());
	qualityComponent.writeOutputStage(writer);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpl3::setImportingOpChFileParams(int opIndex, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	updateAlgorithmDisplay();

	getImportingOpParams(opIndex, lines, index);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpl3::writeOpChFileParams(int opIndex, Io::ParamWriter& writer) {
	writeOpParams(opIndex, writer);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiOpl3::setImportingLfoParams(int opIndex, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 6) return;

	vib.setToggleState(lines[0].getIntValue() == 1, juce::sendNotification);
	pms.setValue(lines[1].getFloatValue(), juce::sendNotification);
	pmd.setValue(lines[2].getFloatValue(), juce::sendNotification);
	am.setToggleState(lines[3].getIntValue() == 1, juce::sendNotification);
	ams.setValue(lines[4].getFloatValue(), juce::sendNotification);
	amd.setValue(lines[5].getFloatValue(), juce::sendNotification);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiOpl3::writeLfoParams(int opIndex, Io::ParamWriter& writer) {
	writer.set("vib", vib.getToggleState());
	writer.set("pms", (float)pms.getValue());
	writer.set("pmd", (float)pmd.getValue());
	writer.set("am", am.getToggleState());
	writer.set("ams", (float)ams.getValue());
	writer.set("amd", (float)amd.getValue());


}

void GuiOpl3::bypassHiddenCategories()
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

void GuiOpl3::openEnabledCategories()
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

void GuiOpl3::closeBypassedCategories()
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
void GuiOpl3::exportOpzx7Params()
{
    FmToOpzx7::exportFile(ctx, FmToOpzx7::Source::opl3, [this](Io::ParamWriter& w) { writeChParams(w); });
}
