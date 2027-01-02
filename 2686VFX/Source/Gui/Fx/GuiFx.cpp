#include "Shared/Core/Gui/GuiI18n.h"

#include "Shared/Core/Io/IoFxOrder.h"
#include "Shared/Core/Editor/EditorGuiValues.h"
#include "../../Processor/Mod/ProcessorModKeys.h"
#include <algorithm>
#include "./GuiFx.h"
#include "../../Effect/Fx/FxOrder.h"

#include <functional>

#include "../../Core/Processor/PluginProcessor.h"

#include "../../Processor/Fx/ProcessorFxKeys.h"
#include "../../Processor/Fx/ProcessorFxValues.h"
#include "Shared/Core/Const/ConstFileValues.h"
#include "Shared/Core/Const/ConstGlobal.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "./GuiFxValues.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Gui/GuiRefresh.h"
#include "Shared/Core/Io/ParamFile.h"
#include "../../Core/Gui/GuiPluginContext.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat fxOrderFormat{ "fxOrder", 1 };
	const Io::ParamFormat fxParamFormat{ "fxParam", 1 };
}

static std::vector<SelectItem> flTypeItems = {
    {.name = "LPF", .value = 1 },
    {.name = "HPF", .value = 2 },
    {.name = "BPF", .value = 3 }
};

// QUALITY のビット一覧から、流れてくる音でも扱える頭の 12 個だけを採る。
//
// 借りてくる QualityPcm::qualityItems は別のファイルにある静的な変数で、
// どちらが先に作られるかは決まっていない。ここを静的な変数にすると、
// 相手がまだ空のうちに絞り込んでしまい、一覧が空になる。
// 最初に呼ばれたときに作れば、相手は必ずできあがっている。
std::vector<SelectItem>& GuiFx::getPcmBitItems() {
    static std::vector<SelectItem> items = [] {
        std::vector<SelectItem> list;

        for (const auto& item : QualityPcm::qualityItems)
        {
            if (item.value > FxPrValue::Pcm::Bit::max) continue;

            list.push_back(item);
        }

        return list;
    }();

    return items;
}

GuiFx::GuiFx(const GuiContext& context) :
    GuiBase(context),
    mainGroup(context),
    effectLabel(context, GuiColor::EffectLabel::Bg),
    fxOrderLabel(context, GuiColor::FxOrderLabel::Bg),
    modSwitchSeparator(context),
    envBypassToggle(context),
    lfoBypassToggle(context),
    pitchBypassToggle(context),
    shiftBypassToggle(context),
    modAmpEnvGroup(context),
    modSsgHwEnvGroup(context),
    modWtAmpModGroup(context),
    modSsgSwEnv256Group(context),
    modLfoGroup(context),
    modPitchEnvGroup(context),
    modSsgSwPEnv256Group(context),
    modTapAmpGroup(context),
    modTapPitchGroup(context),
    modWtModGroup(context),
    modSsgHwPEnvGroup(context),
    modMulDetuneGroup(context),
    modUnisonGroup(context),
    ampEnvComponent(context),
    ssgHwEnvComponent(context),
    wtAmpModComponent(context),
    ssgSwEnv256Component(context),
    lfoComponent(context),
    pitchEnvComponent(context),
    ssgSwPEnv256Component(context),
    tapAmpSeq(context, GuiComponentTapSeq::Kind::Amp),
    tapPitchSeq(context, GuiComponentTapSeq::Kind::Pitch),
    wtModComponent(context),
    ssgHwPEnvComponent(context),
    mulDetuneComponent(context),
    unisonComponent(context),
    wtModBaseFreqSlider(context),
    fxGroup(context),
    tremCat(context),
    vibCat(context),
    mbcCat(context),
    delayCat(context),
    reverbCat(context),
    filterCat(context),
    eq3bCat(context),
    sfceCat(context),
    pcmCat(context),
    nrCat(context),
    pcmBypassBtn(context),
    pcmSeparator(context),
    pcmDac(context),
    pcmBitSelector(context),
    pcmRateSelector(context),
    pcmInterpSelector(context),
    pcmMixSlider(context),
    pcmDryBtn(context),
    pcmHalfBtn(context),
    pcmWetBtn(context),
    pcmNrResampleToggle(context),
    nrBypassBtn(context),
    nrSeparator(context),
    nrRateSelector(context),
    nrRateBypassToggle(context),
    nrGateToggle(context),
    nrGateLevelSlider(context),
    nrLpfSelector(context),
    nrMixSlider(context),
    nrDryBtn(context),
    nrHalfBtn(context),
    nrWetBtn(context),
    bypassToggle(context),
    levelComponent(context),
    mainSeparator(context),
    resetBtn(context),
    routeSeparator(context),
    showRouteBtn(context),
    routeFx{ GuiLabel(context), GuiLabel(context), GuiLabel(context), GuiLabel(context), GuiLabel(context), GuiLabel(context), GuiLabel(context), GuiLabel(context), GuiLabel(context), GuiLabel(context) },
    routeUp{ GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context) },
    routeDown{ GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context), GuiTextButton(context) },
    keyAssign(context),
    fileSeparator(context),
    importFxOrderBtn(context),
    exportFxOrderBtn(context),
    importFxParamBtn(context),
    exportFxParamBtn(context),
    tBypassBtn(context),
    tSeparator(context),
    tRateSlider(context),
    tDepthSlider(context),
    tMixSlider(context),
    tDryBtn(context),
    tHalfBtn(context),
    tWetBtn(context),
    vBypassBtn(context),
    vSeparator(context),
    vRateSlider(context),
    vDepthSlider(context),
    vMixSlider(context),
    vDryBtn(context),
    vHalfBtn(context),
    vWetBtn(context),
    mbcBypassBtn(context),
    mbcSeparator(context),
    mbcRateSlider(context),
    mbcBitsSlider(context),
    mbcMixSlider(context),
    mbcDryBtn(context),
    mbcHalfBtn(context),
    mbcWetBtn(context),
    dBypassBtn(context),
    dSeparator(context),
    dTimeSlider(context),
    dFbSlider(context),
    dMixSlider(context),
    dDryBtn(context),
    dHalfBtn(context),
    dWetBtn(context),
    rBypassBtn(context),
    rSeparator(context),
    rSizeSlider(context),
    rDampSlider(context),
    rMixSlider(context),
    rDryBtn(context),
    rHalfBtn(context),
    rWetBtn(context),
    flBypassBtn(context),
    flSeparator(context),
    flTypeSelector(context),
    flFreqSlider(context),
    flQSlider(context),
    flMixSlider(context),
    flDryBtn(context),
    flHalfBtn(context),
    flWetBtn(context),
    eq3bBypassBtn(context),
    eq3bSeparator(context),
    eq3bLowGainDbSlider(context),
    eq3bMidFreqSlider(context),
    eq3bMidGainDbSlider(context),
    eq3bHighGainDbSlider(context),
    eq3bMixSlider(context),
    eq3bDryBtn(context),
    eq3bHalfBtn(context),
    eq3bWetBtn(context),
    sfceBypassBtn(context),
    sfceSeparator(context),
    sfceTimeSlider(context),
    sfceFbSlider(context),
    sfceFirCoef0Slider(context),
    sfceFirCoef1Slider(context),
    sfceFirCoef2Slider(context),
    sfceFirCoef3Slider(context),
    sfceFirCoef4Slider(context),
    sfceFirCoef5Slider(context),
    sfceFirCoef6Slider(context),
    sfceFirCoef7Slider(context),
    sfceMixSlider(context),
    sfceDryBtn(context),
    sfceHalfBtn(context),
    sfceWetBtn(context)
{
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    order = pluginOf(ctx).getFxOrder();
}

void GuiFx::setup()
{
    const juce::String code = FxPrKey::prefix;
    int tabOrder = 1;
    // 枠の地色は系統ごとに分ける。実体は GuiColor にあり、SETTINGS から差し替えられる。
    const GuiColor::Ref groupBgColour = GuiColor::FxGroup::Fx;
    const GuiColor::Ref modBgColour = GuiColor::FxGroup::Mod;
    const GuiColor::Ref lfoBgColour = GuiColor::FxGroup::Lfo;
    const GuiColor::Ref otherBgColour = GuiColor::FxGroup::Other;

    // MainGroup
    mainGroup.setup(*this, FxGuiText::Group::mainGroup);

    // ファイルの名前を持つラベル (4.5.0)
    addAndMakeVisible(effectLabel);
    effectLabel.setup(NameLabel::effect(), I18n::pick(u8"エフェクトラベル", u8"Effect label"), tabOrder);
    addAndMakeVisible(fxOrderLabel);
    fxOrderLabel.setup(NameLabel::fxOrder(), I18n::pick(u8"FX 順番ラベル", u8"FX order label"), tabOrder);


    // 出力へ掛ける変調。音源ではチャンネルごとに持っていたものを、
    // ここでは出力に対して 1 組だけ持つ。
    //
    // エンベロープは MIDI の押し離しで動くので、鍵盤を触らなければ
    // 素通しになる。LFO は押さなくても回るため、札を分けてある。
    // 変調の入り切りは、効果と同じくバイパス。エフェクターの枠へ一緒に置く。
    modSwitchSeparator.setupComponent(*this);

    envBypassToggle.setup({ .parent = *this,
        .id = ModPrKey::prefix + ModPrKey::Env::bypass,
        .title = I18n::pick(u8"エンベロープをバイパス", u8"Bypass the envelope"),
        .isReset = true });
    envBypassToggle.setWantsKeyboardFocus(true);
    envBypassToggle.setExplicitFocusOrder(++tabOrder);

    lfoBypassToggle.setup({ .parent = *this,
        .id = ModPrKey::prefix + ModPrKey::Lfo::bypass,
        .title = I18n::pick(u8"LFO をバイパス", u8"Bypass the LFO"),
        .isReset = true });
    lfoBypassToggle.setWantsKeyboardFocus(true);
    lfoBypassToggle.setExplicitFocusOrder(++tabOrder);

    modAmpEnvGroup.setup(*this, juce::String("") + "AMP ENV");
    modSsgHwEnvGroup.setup(*this, juce::String("") + "SSG HW AMP ENV");
    modWtAmpModGroup.setup(*this, juce::String("") + "WT AMP MOD");
    modSsgSwEnv256Group.setup(*this, juce::String("") + "SSG SW AMP ENV[256]");
    modTapAmpGroup.setup(*this, juce::String("") + "AMP SEQUENCER");
    modLfoGroup.setup(*this, juce::String("") + "LFO");

    // 変調の枠は赤系統。効果の青と見分けが付くようにする。
    for (auto* group : {
        &modAmpEnvGroup, &modSsgHwEnvGroup, &modSsgSwEnv256Group, &modWtAmpModGroup, &modTapAmpGroup })
    {
        group->setBackgroundColor(modBgColour);
    }

    // LFO は音量と音程の両方へ掛かるので、変調とも別の緑系統にする。
    modLfoGroup.setBackgroundColor(lfoBgColour);

    // AL (4.5.0) は音源だけに足したので、MOD の AMP ENV には置かない
    ampEnvComponent.setupComponent(modAmpEnvGroup.contentCanvas, ModPrKey::prefix, tabOrder,
        FxGuiText::Fx::bypass, false);

    // 見出しの色は、実機の機能か独自の機能かで塗り分けている。
    // ここは SSG チャンネルではなく出力へ借りて置くので、既定のままにする。
    ssgHwEnvComponent.setupComponent(modSsgHwEnvGroup.contentCanvas, ModPrKey::prefix, tabOrder);
    wtAmpModComponent.setupComponent(modWtAmpModGroup.contentCanvas, ModPrKey::prefix, tabOrder);


    ssgSwEnv256Component.setupComponent(modSsgSwEnv256Group.contentCanvas, ModPrKey::prefix, tabOrder,
        CPK::ssgSwEnv256 + CPK::bypass, FxGuiText::Mod::SsgSwEnv256::bypass);

    // AMP SEQUENCER。押すたびに段を進め、押しているあいだだけ段の割合で鳴らす
    tapAmpSeq.setupComponent(modTapAmpGroup.contentCanvas, ModPrKey::prefix, tabOrder);
    tapAmpSeq.category().onImport = [this] { tapAmpSeq.importParams(); };
    tapAmpSeq.category().onExport = [this] { tapAmpSeq.exportParams(); };

    lfoComponent.setupComponent(modLfoGroup.contentCanvas, ModPrKey::prefix, tabOrder);

    // 音程側。入ってきた音を溜めてから読み出す速さを変えるので、
    // 音量側とは別に入り切りできるようにしてある。
    pitchBypassToggle.setup({ .parent = *this,
        .id = ModPrKey::prefix + ModPrKey::Pitch::bypass,
        .title = I18n::pick(u8"ピッチ変調をバイパス", u8"Bypass the pitch modulation"),
        .isReset = true });
    pitchBypassToggle.setWantsKeyboardFocus(true);
    pitchBypassToggle.setExplicitFocusOrder(++tabOrder);

    modPitchEnvGroup.setup(*this, juce::String("") + "PITCH ENV");
    modSsgSwPEnv256Group.setup(*this, juce::String("") + "SSG SW PITCH ENV[256]");
    modTapPitchGroup.setup(*this, juce::String("") + "PITCH SEQUENCER");
    modWtModGroup.setup(*this, juce::String("") + "WT PITCH MOD");
    modSsgHwPEnvGroup.setup(*this, juce::String("") + "SSG HW PITCH ENV");

    for (auto* group : { &modPitchEnvGroup, &modSsgHwPEnvGroup, &modSsgSwPEnv256Group, &modWtModGroup, &modTapPitchGroup })
    {
        group->setBackgroundColor(modBgColour);
    }

    pitchEnvComponent.setupComponent(modPitchEnvGroup.contentCanvas, ModPrKey::prefix, tabOrder,
        CPK::pitchAdsr + CPK::bypass, FxGuiText::Mod::PitchEnv::bypass);

    ssgSwPEnv256Component.setupComponent(modSsgSwPEnv256Group.contentCanvas, ModPrKey::prefix, tabOrder,
        CPK::ssgSwPEnv256 + CPK::bypass, FxGuiText::Mod::SsgSwPEnv256::bypass);

    // PITCH SEQUENCER。押すたびに段を進め、押しているあいだだけ段のセントずらす
    tapPitchSeq.setupComponent(modTapPitchGroup.contentCanvas, ModPrKey::prefix, tabOrder);
    tapPitchSeq.category().onImport = [this] { tapPitchSeq.importParams(); };
    tapPitchSeq.category().onExport = [this] { tapPitchSeq.exportParams(); };

    wtModComponent.setupComponent(modWtModGroup.contentCanvas, ModPrKey::prefix, tabOrder);
    ssgHwPEnvComponent.setupComponent(modSsgHwPEnvGroup.contentCanvas, ModPrKey::prefix, tabOrder);

    wtModBaseFreqSlider.setup({ .parent = modWtModGroup.contentCanvas,
        .id = ModPrKey::prefix + ModPrKey::WtMod::baseFreq,
        .title = FxGuiText::Mod::WtMod::baseFreq,
        .isReset = true });
    wtModBaseFreqSlider.setWantsKeyboardFocus(true);
    wtModBaseFreqSlider.setExplicitFocusOrder(++tabOrder);

    // 音程を一定量ずらすもの。鍵盤を押さなくても掛かるので、
    // 押し離しで動くエンベロープとは別の札にしてある。
    shiftBypassToggle.setup({ .parent = *this,
        .id = ModPrKey::prefix + ModPrKey::Shift::bypass,
        .title = I18n::pick(u8"音程ずらしをバイパス", u8"Bypass the detune"),
        .isReset = true });
    shiftBypassToggle.setWantsKeyboardFocus(true);
    shiftBypassToggle.setExplicitFocusOrder(++tabOrder);

    modMulDetuneGroup.setup(*this, I18n::pick(u8"MUL・DET", u8"MUL/DET"));
    modUnisonGroup.setup(*this, I18n::pick(u8"UNISON・HARMONY", u8"UNISON/HARMONY"));

    // 音程を一定量ずらすものは変調とも LFO とも違うので、シアン系統にする。
    for (auto* group : { &modMulDetuneGroup, &modUnisonGroup })
    {
        group->setBackgroundColor(otherBgColour);
    }

    mulDetuneComponent.setupComponent(modMulDetuneGroup.contentCanvas, ModPrKey::prefix, tabOrder);
    unisonComponent.setupComponent(modUnisonGroup.contentCanvas, ModPrKey::prefix, tabOrder);
    mainGroup.setBackgroundColor(groupBgColour);

	bypassToggle.setup({ .parent = *this, .id = code + FxPrKey::bypass, .title = FxGuiText::Fx::masterBypass, .isReset = true });
    bypassToggle.setWantsKeyboardFocus(true);
    bypassToggle.setExplicitFocusOrder(++tabOrder);

    // 全体のバイパスの下に、出力の音量を置く。
    {
        const int before = getNumChildComponents();

        levelComponent.setupComponent(*this, tabOrder, FxPrKey::prefix, false);

        for (int i = before; i < getNumChildComponents(); ++i) levelParts.push_back(getChildComponent(i));
    }

	mainSeparator.setupComponent(*this);

    resetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::reset, .textColor = GuiColor::FxTab::ButtonText, .bgColor = GuiColor::FxTab::ResetBg });
    resetBtn.setWantsKeyboardFocus(true);
    resetBtn.setExplicitFocusOrder(++tabOrder);
    resetBtn.onClick = [&] {
        // 変調もこのタブの一部なので一緒に戻す。効果とは接頭辞が違うため、
        // まとめて 1 回では拾えず、二度に分けて呼ぶ。
        pluginOf(ctx).initParams(FxPrKey::prefix + "_");
        pluginOf(ctx).initParams(ModPrKey::prefix + "_");
    };

    routeSeparator.setupComponent(*this);

    showRouteBtn.setup({ .parent = *this, .title = FxGuiText::Fx::showRoute, .textColor = GuiColor::FxTab::ButtonText, .bgColor = GuiColor::FxTab::RouteBg, .isReset = false });
    showRouteBtn.setWantsKeyboardFocus(true);
    showRouteBtn.setExplicitFocusOrder(++tabOrder);
    showRouteBtn.onClick = [this] {
        isShowRoute = !isShowRoute;

        editorOf(ctx).resized();
        };

    for (int fxr = 0; fxr < NumEffects; fxr++) {
        routeFx[fxr].setup({.parent = *this, .title = effectNames()[order[fxr]]});
        routeFx[fxr].setWantsKeyboardFocus(true);
        routeFx[fxr].setExplicitFocusOrder(++tabOrder);

        routeUp[fxr].setup({ .parent = *this, .title = juce::String("") + "▲", .isReset = false});
        routeUp[fxr].setEnabled(fxr != 0);
        routeUp[fxr].setWantsKeyboardFocus(true);
        routeUp[fxr].setExplicitFocusOrder(++tabOrder);
        routeUp[fxr].onClick = [this, fxr] {
            int org = order[fxr - 1];

            order[fxr - 1] = order[fxr];
            order[fxr] = org;

            for (int i = 0; i < NumEffects; i++) {
                routeFx[i].setText(effectNames()[order[i]], juce::sendNotification);
            }

            pluginOf(ctx).updateFxOrder(order);

            editorOf(ctx).resized();
            };

        routeDown[fxr].setup({ .parent = *this, .title = juce::String("") + "▼", .isReset = false });
        routeDown[fxr].setEnabled(fxr != NumEffects - 1);
        routeDown[fxr].setWantsKeyboardFocus(true);
        routeDown[fxr].setExplicitFocusOrder(++tabOrder);
        routeDown[fxr].onClick = [this, fxr] {
            int org = order[fxr + 1];

            order[fxr + 1] = order[fxr];
            order[fxr] = org;

            for (int i = 0; i < NumEffects; i++) {
                routeFx[i].setText(effectNames()[order[i]], juce::sendNotification);
            }

            pluginOf(ctx).updateFxOrder(order);

            editorOf(ctx).resized();
            };
    }

    keyAssign.setup(*this, tabOrder);

    // 一覧が出たり消えたりするので、選び直したら並べ直す。
    // 見出しの色もモードで変わるので、待たずに塗り直す。
    keyAssign.onModeChanged = [this] {
        editorOf(ctx).resized();
        updateKeyAssignTitles();
        };

    updateKeyAssignTitles();
    startTimerHz(keyAssignTitleHz);

    fileSeparator.setupComponent(*this);

    importFxOrderBtn.setup({ .parent = *this, .title = FxGuiText::Fx::orderFileImport, .textColor = GuiColor::FileButton::Text, .textOnColor = GuiColor::FileButton::TextOn, .bgColor = GuiColor::FxTab::OrderImportBg, .isReset = false, .isResized = false });
    importFxOrderBtn.setWantsKeyboardFocus(true);
    importFxOrderBtn.setExplicitFocusOrder(++tabOrder);
    importFxOrderBtn.onClick = [this] { importFxOrder(); };

    exportFxOrderBtn.setup({ .parent = *this, .title = FxGuiText::Fx::orderFileExport, .textColor = GuiColor::FileButton::Text, .textOnColor = GuiColor::FileButton::TextOn, .bgColor = GuiColor::FxTab::OrderExportBg, .isReset = false, .isResized = false});
    exportFxOrderBtn.setWantsKeyboardFocus(true);
    exportFxOrderBtn.setExplicitFocusOrder(++tabOrder);
    exportFxOrderBtn.onClick = [this] { exportFxOrder(); };

    importFxParamBtn.setup({ .parent = *this, .title = FxGuiText::Fx::paramFileImport, .textColor = GuiColor::FileButton::Text, .textOnColor = GuiColor::FileButton::TextOn, .bgColor = GuiColor::FxTab::ParamImportBg, .isReset = false, .isResized = false });
    importFxParamBtn.setWantsKeyboardFocus(true);
    importFxParamBtn.setExplicitFocusOrder(++tabOrder);
    importFxParamBtn.onClick = [this] { importFxParam(); };

    exportFxParamBtn.setup({ .parent = *this, .title = FxGuiText::Fx::paramFileExport, .textColor = GuiColor::FileButton::Text, .textOnColor = GuiColor::FileButton::TextOn, .bgColor = GuiColor::FxTab::ParamExportBg, .isReset = false, .isResized = false });
    exportFxParamBtn.setWantsKeyboardFocus(true);
    exportFxParamBtn.setExplicitFocusOrder(++tabOrder);
    exportFxParamBtn.onClick = [this] { exportFxParam(); };

    // 「エフェクト」の枠 (4.5.0)。効果の部品は *this へ作ってから、最後に中身へ移す
    fxGroup.setup(*this, FxGuiText::Group::effectGroup);
    fxGroup.setBackgroundColor(groupBgColour);

    // ここまでに作った部品の控え。番号で覚えると、区分の板が背面 (先頭) へ
    // 回るたびにずれて、メインの部品を巻き込んでしまう
    const juce::Array<juce::Component*> beforeEffects = getChildren();

    // Filter Group
    filterCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxFilter, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String filterPrefix = code + FxPrKey::fil;

    flBypassBtn.setup({ .parent = *this, .id = filterPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    flBypassBtn.setWantsKeyboardFocus(true);
    flBypassBtn.setExplicitFocusOrder(++tabOrder);
    flBypassBtn.onStateChange = [this] {
        updateFilterEnabled();
        };

    flSeparator.setupComponent(*this);

    flTypeSelector.setup({ .parent = *this, .id = filterPrefix + FxPrKey::Filter::type, .title = FxGuiText::Fx::Filter::type, .items = flTypeItems, .isReset = true });
    flTypeSelector.setWantsKeyboardFocus(true);
    flTypeSelector.setExplicitFocusOrder(++tabOrder);

    flFreqSlider.setup({ .parent = *this, .id = filterPrefix + FxPrKey::Filter::freq, .title = FxGuiText::Fx::Filter::freq, .isReset = true });
    flFreqSlider.setWantsKeyboardFocus(true);
    flFreqSlider.setExplicitFocusOrder(++tabOrder);

    flQSlider.setup({ .parent = *this, .id = filterPrefix + FxPrKey::Filter::q, .title = FxGuiText::Fx::Filter::q, .isReset = true });
    flQSlider.setWantsKeyboardFocus(true);
    flQSlider.setExplicitFocusOrder(++tabOrder);

    flMixSlider.setup({ .parent = *this, .id = filterPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    flMixSlider.setWantsKeyboardFocus(true);
    flMixSlider.setExplicitFocusOrder(++tabOrder);

    flDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    flDryBtn.onClick = [&] { flMixSlider.setValue(0.0f); };
    flDryBtn.setWantsKeyboardFocus(true);
    flDryBtn.setExplicitFocusOrder(++tabOrder);

    flHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    flHalfBtn.onClick = [&] { flMixSlider.setValue(0.5f); };
    flHalfBtn.setWantsKeyboardFocus(true);
    flHalfBtn.setExplicitFocusOrder(++tabOrder);

    flWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    flWetBtn.onClick = [&] { flMixSlider.setValue(1.0f); };
    flWetBtn.setWantsKeyboardFocus(true);
    flWetBtn.setExplicitFocusOrder(++tabOrder);

    // 3Band EQ Group
    eq3bCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxEq3B, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String eq3bPrefix = code + FxPrKey::eq3b;

    eq3bBypassBtn.setup({ .parent = *this, .id = eq3bPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    eq3bBypassBtn.setWantsKeyboardFocus(true);
    eq3bBypassBtn.setExplicitFocusOrder(++tabOrder);
    eq3bBypassBtn.onStateChange = [this] {
        updateEq3bEnabled();
        };

    eq3bSeparator.setupComponent(*this);

    eq3bLowGainDbSlider.setup({ .parent = *this, .id = eq3bPrefix + FxPrKey::Eq3b::lowGainDb, .title = FxGuiText::Fx::Eq3b::lowGainDb, .isReset = true });
    eq3bLowGainDbSlider.setWantsKeyboardFocus(true);
    eq3bLowGainDbSlider.setExplicitFocusOrder(++tabOrder);

    eq3bMidFreqSlider.setup({ .parent = *this, .id = eq3bPrefix + FxPrKey::Eq3b::midFreq, .title = FxGuiText::Fx::Eq3b::midFreq, .isReset = true });
    eq3bMidFreqSlider.setWantsKeyboardFocus(true);
    eq3bMidFreqSlider.setExplicitFocusOrder(++tabOrder);

    eq3bMidGainDbSlider.setup({ .parent = *this, .id = eq3bPrefix + FxPrKey::Eq3b::midGainDb, .title = FxGuiText::Fx::Eq3b::midGainDb, .isReset = true });
    eq3bMidGainDbSlider.setWantsKeyboardFocus(true);
    eq3bMidGainDbSlider.setExplicitFocusOrder(++tabOrder);

    eq3bHighGainDbSlider.setup({ .parent = *this, .id = eq3bPrefix + FxPrKey::Eq3b::highGainDb, .title = FxGuiText::Fx::Eq3b::highGainDb, .isReset = true });
    eq3bHighGainDbSlider.setWantsKeyboardFocus(true);
    eq3bHighGainDbSlider.setExplicitFocusOrder(++tabOrder);

    eq3bMixSlider.setup({ .parent = *this, .id = eq3bPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    eq3bMixSlider.setWantsKeyboardFocus(true);
    eq3bMixSlider.setExplicitFocusOrder(++tabOrder);

    eq3bDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    eq3bDryBtn.onClick = [&] { eq3bMixSlider.setValue(0.0f); };
    eq3bDryBtn.setWantsKeyboardFocus(true);
    eq3bDryBtn.setExplicitFocusOrder(++tabOrder);

    eq3bHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    eq3bHalfBtn.onClick = [&] { eq3bMixSlider.setValue(0.5f); };
    eq3bHalfBtn.setWantsKeyboardFocus(true);
    eq3bHalfBtn.setExplicitFocusOrder(++tabOrder);

    eq3bWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    eq3bWetBtn.onClick = [&] { eq3bMixSlider.setValue(1.0f); };
    eq3bWetBtn.setWantsKeyboardFocus(true);
    eq3bWetBtn.setExplicitFocusOrder(++tabOrder);

    // Tremolo Group
    tremCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxTremolo, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String trmPrefix = code + FxPrKey::trm;

    tBypassBtn.setup({ .parent = *this, .id = trmPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    tBypassBtn.setWantsKeyboardFocus(true);
    tBypassBtn.setExplicitFocusOrder(++tabOrder);
    tBypassBtn.onStateChange = [this] {
        updateTremoloEnabled();
        };

    tSeparator.setupComponent(*this);

    tRateSlider.setup({ .parent = *this, .id = trmPrefix + FxPrKey::Tremolo::rate, .title = FxGuiText::Fx::Tremolo::rate, .isReset = true });
    tRateSlider.setWantsKeyboardFocus(true);
    tRateSlider.setExplicitFocusOrder(++tabOrder);

    tDepthSlider.setup({ .parent = *this, .id = trmPrefix + FxPrKey::Tremolo::depth, .title = FxGuiText::Fx::Tremolo::depth, .isReset = true });
    tDepthSlider.setWantsKeyboardFocus(true);
    tDepthSlider.setExplicitFocusOrder(++tabOrder);

    tMixSlider.setup({ .parent = *this, .id = trmPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    tMixSlider.setWantsKeyboardFocus(true);
    tMixSlider.setExplicitFocusOrder(++tabOrder);

    tDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    tDryBtn.setWantsKeyboardFocus(true);
    tDryBtn.setExplicitFocusOrder(++tabOrder);
    tDryBtn.onClick = [&] { tMixSlider.setValue(0.0f); };

    tHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    tHalfBtn.setWantsKeyboardFocus(true);
    tHalfBtn.setExplicitFocusOrder(++tabOrder);
    tHalfBtn.onClick = [&] { tMixSlider.setValue(0.5f); };

    tWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    tWetBtn.setWantsKeyboardFocus(true);
    tWetBtn.setExplicitFocusOrder(++tabOrder);
    tWetBtn.onClick = [&] { tMixSlider.setValue(1.0f); };

    // Vibrato Group
    vibCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxVibrato, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String vibPrefix = code + FxPrKey::vib;

    vBypassBtn.setup({ .parent = *this, .id = vibPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    vBypassBtn.setWantsKeyboardFocus(true);
    vBypassBtn.setExplicitFocusOrder(++tabOrder);
    vBypassBtn.onStateChange = [this] {
        updateVibratoEnabled();
        };

    vSeparator.setupComponent(*this);

    vRateSlider.setup({ .parent = *this, .id = vibPrefix + FxPrKey::Vibrato::rate, .title = FxGuiText::Fx::Vibrate::rate, .isReset = true });
    vRateSlider.setWantsKeyboardFocus(true);
    vRateSlider.setExplicitFocusOrder(++tabOrder);

    vDepthSlider.setup({ .parent = *this, .id = vibPrefix + FxPrKey::Vibrato::depth, .title = FxGuiText::Fx::Vibrate::depth, .isReset = true });
    vDepthSlider.setWantsKeyboardFocus(true);
    vDepthSlider.setExplicitFocusOrder(++tabOrder);

    vMixSlider.setup({ .parent = *this, .id = vibPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    vMixSlider.setWantsKeyboardFocus(true);
    vMixSlider.setExplicitFocusOrder(++tabOrder);

    vDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    vDryBtn.setWantsKeyboardFocus(true);
    vDryBtn.setExplicitFocusOrder(++tabOrder);
    vDryBtn.onClick = [&] { vMixSlider.setValue(0.0f); };

    vHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    vHalfBtn.setWantsKeyboardFocus(true);
    vHalfBtn.setExplicitFocusOrder(++tabOrder);
    vHalfBtn.onClick = [&] { vMixSlider.setValue(0.5f); };

    vWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    vWetBtn.setWantsKeyboardFocus(true);
    vWetBtn.setExplicitFocusOrder(++tabOrder);
    vWetBtn.onClick = [&] { vMixSlider.setValue(1.0f); };

    // Modern Bit Crusher Group
    mbcCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxMbc, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String mbcPrefix = code + FxPrKey::mbc;

    mbcBypassBtn.setup({ .parent = *this, .id = mbcPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    mbcBypassBtn.setWantsKeyboardFocus(true);
    mbcBypassBtn.setExplicitFocusOrder(++tabOrder);
    mbcBypassBtn.onStateChange = [this] {
        updateMBCEnabled();
        };

    mbcSeparator.setupComponent(*this);

    mbcBitsSlider.setup({ .parent = *this, .id = mbcPrefix + FxPrKey::Mbc::bit, .title = FxGuiText::Fx::Mbc::bit, .isReset = true });
    mbcBitsSlider.setWantsKeyboardFocus(true);
    mbcBitsSlider.setExplicitFocusOrder(++tabOrder);

    mbcRateSlider.setup({ .parent = *this, .id = mbcPrefix + FxPrKey::Mbc::rate, .title = FxGuiText::Fx::Mbc::rate, .isReset = true });
    mbcRateSlider.setWantsKeyboardFocus(true);
    mbcRateSlider.setExplicitFocusOrder(++tabOrder);

    mbcMixSlider.setup({ .parent = *this, .id = mbcPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    mbcMixSlider.setWantsKeyboardFocus(true);
    mbcMixSlider.setExplicitFocusOrder(++tabOrder);

    mbcDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    mbcDryBtn.setWantsKeyboardFocus(true);
    mbcDryBtn.setExplicitFocusOrder(++tabOrder);

    mbcDryBtn.onClick = [&] { mbcMixSlider.setValue(0.0f); };
    mbcDryBtn.setWantsKeyboardFocus(true);
    mbcDryBtn.setExplicitFocusOrder(++tabOrder);

    mbcHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    mbcHalfBtn.setWantsKeyboardFocus(true);
    mbcHalfBtn.setExplicitFocusOrder(++tabOrder);
    mbcHalfBtn.onClick = [&] { mbcMixSlider.setValue(0.5f); };

    mbcWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    mbcWetBtn.setWantsKeyboardFocus(true);
    mbcWetBtn.setExplicitFocusOrder(++tabOrder);
    mbcWetBtn.onClick = [&] { mbcMixSlider.setValue(1.0f); };

    // Delay Group
    delayCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxDelay, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String dlyPrefix = code + FxPrKey::dly;

    dBypassBtn.setup({ .parent = *this, .id = dlyPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    dBypassBtn.setWantsKeyboardFocus(true);
    dBypassBtn.setExplicitFocusOrder(++tabOrder);
    dBypassBtn.onStateChange = [this] {
        updateDelayEnabled();
        };

    dSeparator.setupComponent(*this);

    dTimeSlider.setup({ .parent = *this, .id = dlyPrefix + FxPrKey::Delay::time, .title = FxGuiText::Fx::Delay::time, .isReset = true });
    dTimeSlider.setWantsKeyboardFocus(true);
    dTimeSlider.setExplicitFocusOrder(++tabOrder);

    dFbSlider.setup({ .parent = *this, .id = dlyPrefix + FxPrKey::Delay::fb, .title = FxGuiText::Fx::Delay::fb, .isReset = true });
    dFbSlider.setWantsKeyboardFocus(true);
    dFbSlider.setExplicitFocusOrder(++tabOrder);

    dMixSlider.setup({ .parent = *this, .id = dlyPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    dMixSlider.setWantsKeyboardFocus(true);
    dMixSlider.setExplicitFocusOrder(++tabOrder);

    dDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    dDryBtn.setWantsKeyboardFocus(true);
    dDryBtn.setExplicitFocusOrder(++tabOrder);
    dDryBtn.onClick = [&] { dMixSlider.setValue(0.0f); };

    dHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    dHalfBtn.setWantsKeyboardFocus(true);
    dHalfBtn.setExplicitFocusOrder(++tabOrder);
    dHalfBtn.onClick = [&] { dMixSlider.setValue(0.5f); };

    dWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    dWetBtn.setWantsKeyboardFocus(true);
    dWetBtn.setExplicitFocusOrder(++tabOrder);
    dWetBtn.onClick = [&] { dMixSlider.setValue(1.0f); };

    // Reverb Group
    reverbCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxReverb, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String rvbPrefix = code + FxPrKey::rvb;

    rBypassBtn.setup({ .parent = *this, .id = rvbPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    rBypassBtn.setWantsKeyboardFocus(true);
    rBypassBtn.setExplicitFocusOrder(++tabOrder);
    rBypassBtn.onStateChange = [this] {
        updateReverbEnabled();
        };

    rSeparator.setupComponent(*this);

    rSizeSlider.setup({ .parent = *this, .id = rvbPrefix + FxPrKey::Reverb::size, .title = FxGuiText::Fx::Reverb::size, .isReset = true });
    rSizeSlider.setWantsKeyboardFocus(true);
    rSizeSlider.setExplicitFocusOrder(++tabOrder);

    rDampSlider.setup({ .parent = *this, .id = rvbPrefix + FxPrKey::Reverb::damp, .title = FxGuiText::Fx::Reverb::damp, .isReset = true });
    rDampSlider.setWantsKeyboardFocus(true);
    rDampSlider.setExplicitFocusOrder(++tabOrder);

    rMixSlider.setup({ .parent = *this, .id = rvbPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    rMixSlider.setWantsKeyboardFocus(true);
    rMixSlider.setExplicitFocusOrder(++tabOrder);

    rDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    rDryBtn.setWantsKeyboardFocus(true);
    rDryBtn.setExplicitFocusOrder(++tabOrder);
    rDryBtn.onClick = [&] { rMixSlider.setValue(0.0f); };

    rHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    rHalfBtn.setWantsKeyboardFocus(true);
    rHalfBtn.setExplicitFocusOrder(++tabOrder);
    rHalfBtn.onClick = [&] { rMixSlider.setValue(0.5f); };

    rWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    rWetBtn.setWantsKeyboardFocus(true);
    rWetBtn.setExplicitFocusOrder(++tabOrder);
    rWetBtn.onClick = [&] { rMixSlider.setValue(1.0f); };

    // SFC Echo Group
    sfceCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::sfcEcho, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String sfcePrefix = code + FxPrKey::sfcEcho;

    sfceBypassBtn.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    sfceBypassBtn.setWantsKeyboardFocus(true);
    sfceBypassBtn.setExplicitFocusOrder(++tabOrder);
    sfceBypassBtn.onStateChange = [this] {
        updateSfcEchoEnabled();
        };

    sfceSeparator.setupComponent(*this);

    sfceTimeSlider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::time, .title = FxGuiText::Fx::SfcEcho::time, .isReset = true });
    sfceTimeSlider.setWantsKeyboardFocus(true);
    sfceTimeSlider.setExplicitFocusOrder(++tabOrder);

    sfceFbSlider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::fb, .title = FxGuiText::Fx::SfcEcho::fb, .isReset = true });
    sfceFbSlider.setWantsKeyboardFocus(true);
    sfceFbSlider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef0Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef0, .title = FxGuiText::Fx::SfcEcho::firCoef0, .isReset = true });
    sfceFirCoef0Slider.setWantsKeyboardFocus(true);
    sfceFirCoef0Slider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef1Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef1, .title = FxGuiText::Fx::SfcEcho::firCoef1, .isReset = true });
    sfceFirCoef1Slider.setWantsKeyboardFocus(true);
    sfceFirCoef1Slider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef2Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef2, .title = FxGuiText::Fx::SfcEcho::firCoef2, .isReset = true });
    sfceFirCoef2Slider.setWantsKeyboardFocus(true);
    sfceFirCoef2Slider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef3Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef3, .title = FxGuiText::Fx::SfcEcho::firCoef3, .isReset = true });
    sfceFirCoef3Slider.setWantsKeyboardFocus(true);
    sfceFirCoef3Slider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef4Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef4, .title = FxGuiText::Fx::SfcEcho::firCoef4, .isReset = true });
    sfceFirCoef4Slider.setWantsKeyboardFocus(true);
    sfceFirCoef4Slider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef5Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef5, .title = FxGuiText::Fx::SfcEcho::firCoef5, .isReset = true });
    sfceFirCoef5Slider.setWantsKeyboardFocus(true);
    sfceFirCoef5Slider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef6Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef6, .title = FxGuiText::Fx::SfcEcho::firCoef6, .isReset = true });
    sfceFirCoef6Slider.setWantsKeyboardFocus(true);
    sfceFirCoef6Slider.setExplicitFocusOrder(++tabOrder);

    sfceFirCoef7Slider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::SfcEcho::firCoef7, .title = FxGuiText::Fx::SfcEcho::firCoef7, .isReset = true });
    sfceFirCoef7Slider.setWantsKeyboardFocus(true);
    sfceFirCoef7Slider.setExplicitFocusOrder(++tabOrder);

    sfceMixSlider.setup({ .parent = *this, .id = sfcePrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    sfceMixSlider.setWantsKeyboardFocus(true);
    sfceMixSlider.setExplicitFocusOrder(++tabOrder);

    sfceDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    sfceDryBtn.setWantsKeyboardFocus(true);
    sfceDryBtn.setExplicitFocusOrder(++tabOrder);
    sfceDryBtn.onClick = [&] { sfceMixSlider.setValue(0.0f); };

    sfceHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    sfceHalfBtn.setWantsKeyboardFocus(true);
    sfceHalfBtn.setExplicitFocusOrder(++tabOrder);
    sfceHalfBtn.onClick = [&] { sfceMixSlider.setValue(0.5f); };

    sfceWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    sfceWetBtn.setWantsKeyboardFocus(true);
    sfceWetBtn.setExplicitFocusOrder(++tabOrder);
    sfceWetBtn.onClick = [&] { sfceMixSlider.setValue(1.0f); };

    // 2686V PCM Bit Crusher
    pcmCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxPcm, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String pcmPrefix = code + FxPrKey::pcm;

    pcmBypassBtn.setup({ .parent = *this, .id = pcmPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    pcmBypassBtn.setWantsKeyboardFocus(true);
    pcmBypassBtn.setExplicitFocusOrder(++tabOrder);
    pcmBypassBtn.onStateChange = [this] {
        updatePcmEnabled();
    };

    pcmSeparator.setupComponent(*this);

    // 機種を選んで「適応」を押すと、下の 3 つへまとめて入れる
    pcmDac.setupComponent(*this, GuiComponentDac::Kind::FxPcm, tabOrder, [this](const GuiComponentDac::Values& v) {
        pcmBitSelector.setSelectedItemIndex(v.bit, juce::sendNotification);
        pcmRateSelector.setSelectedItemIndex(v.rate, juce::sendNotification);
        pcmInterpSelector.setSelectedItemIndex(v.interp, juce::sendNotification);
    });

    pcmBitSelector.setup({ .parent = *this, .id = pcmPrefix + FxPrKey::Pcm::bit, .title = FxGuiText::Fx::Pcm::bit, .items = getPcmBitItems(), .isReset = true });
    pcmBitSelector.setWantsKeyboardFocus(true);
    pcmBitSelector.setExplicitFocusOrder(++tabOrder);

    pcmRateSelector.setup({ .parent = *this, .id = pcmPrefix + FxPrKey::Pcm::rate, .title = FxGuiText::Fx::Pcm::rate, .items = QualityPcm::rateItems, .isReset = true });
    pcmRateSelector.setWantsKeyboardFocus(true);
    pcmRateSelector.setExplicitFocusOrder(++tabOrder);

    pcmInterpSelector.setup({ .parent = *this, .id = pcmPrefix + FxPrKey::Pcm::interp, .title = FxGuiText::Fx::Pcm::interp, .items = QualityPcm::interpItems(), .isReset = true });
    pcmInterpSelector.setWantsKeyboardFocus(true);
    pcmInterpSelector.setExplicitFocusOrder(++tabOrder);

    // 間引く前に高域を切る。既定は切れている。
    pcmNrResampleToggle.setup({ .parent = *this, .id = pcmPrefix + FxPrKey::Pcm::nrResample, .title = FxGuiText::Fx::Pcm::nrResample, .isReset = true });
    pcmNrResampleToggle.setWantsKeyboardFocus(true);
    pcmNrResampleToggle.setExplicitFocusOrder(++tabOrder);

    pcmMixSlider.setup({ .parent = *this, .id = pcmPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    pcmMixSlider.setWantsKeyboardFocus(true);
    pcmMixSlider.setExplicitFocusOrder(++tabOrder);

    pcmDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    pcmDryBtn.setWantsKeyboardFocus(true);
    pcmDryBtn.setExplicitFocusOrder(++tabOrder);
    pcmDryBtn.onClick = [&] { pcmMixSlider.setValue(0.0f); };

    pcmHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    pcmHalfBtn.setWantsKeyboardFocus(true);
    pcmHalfBtn.setExplicitFocusOrder(++tabOrder);
    pcmHalfBtn.onClick = [&] { pcmMixSlider.setValue(0.5f); };

    pcmWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    pcmWetBtn.setWantsKeyboardFocus(true);
    pcmWetBtn.setExplicitFocusOrder(++tabOrder);
    pcmWetBtn.onClick = [&] { pcmMixSlider.setValue(1.0f); };

    // ノイズリダクション
    nrCat.setupFxCategory({ .parent = *this, .title = FxGuiText::Group::fxNr, .detailVisible = false, .enableChangeDetailVisible = true });
    const juce::String nrPrefix = code + FxPrKey::nr;

    nrBypassBtn.setup({ .parent = *this, .id = nrPrefix + FxPrKey::bypass, .title = FxGuiText::Fx::bypass, .isReset = true });
    nrBypassBtn.setWantsKeyboardFocus(true);
    nrBypassBtn.setExplicitFocusOrder(++tabOrder);
    nrBypassBtn.onStateChange = [this] {
        updateNrEnabled();
    };

    nrSeparator.setupComponent(*this);

    // LPF がどこで切るかの基準。PCM ビットクラッシャーと同じ一覧。
    nrRateSelector.setup({ .parent = *this, .id = nrPrefix + FxPrKey::Nr::rate, .title = FxGuiText::Fx::Nr::rate, .items = QualityPcm::rateItems, .isReset = true });
    nrRateSelector.setWantsKeyboardFocus(true);
    nrRateSelector.setExplicitFocusOrder(++tabOrder);

    // RATE を通さない。入れると LPF はホストのレートを基準にする。
    nrRateBypassToggle.setup({ .parent = *this, .id = nrPrefix + FxPrKey::Nr::rateBypass, .title = FxGuiText::Fx::Nr::rateBypass, .isReset = true });
    nrRateBypassToggle.setWantsKeyboardFocus(true);
    nrRateBypassToggle.setExplicitFocusOrder(++tabOrder);

    nrGateToggle.setup({ .parent = *this, .id = nrPrefix + FxPrKey::Nr::gate, .title = FxGuiText::Fx::Nr::gate, .isReset = true });
    nrGateToggle.setWantsKeyboardFocus(true);
    nrGateToggle.setExplicitFocusOrder(++tabOrder);

    nrGateLevelSlider.setup({ .parent = *this, .id = nrPrefix + FxPrKey::Nr::gateLevel, .title = FxGuiText::Fx::Nr::gateLevel, .isReset = true });
    nrGateLevelSlider.setTextValueSuffix(" dB");
    nrGateLevelSlider.setWantsKeyboardFocus(true);
    nrGateLevelSlider.setExplicitFocusOrder(++tabOrder);

    nrLpfSelector.setup({ .parent = *this, .id = nrPrefix + FxPrKey::Nr::lpf, .title = FxGuiText::Fx::Nr::lpf, .items = QualityPcm::nrLpfItems(), .isReset = true });
    nrLpfSelector.setWantsKeyboardFocus(true);
    nrLpfSelector.setExplicitFocusOrder(++tabOrder);

    nrMixSlider.setup({ .parent = *this, .id = nrPrefix + FxPrKey::mix, .title = FxGuiText::Fx::mix, .isReset = true });
    nrMixSlider.setWantsKeyboardFocus(true);
    nrMixSlider.setExplicitFocusOrder(++tabOrder);

    nrDryBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::dry });
    nrDryBtn.setWantsKeyboardFocus(true);
    nrDryBtn.setExplicitFocusOrder(++tabOrder);
    nrDryBtn.onClick = [&] { nrMixSlider.setValue(0.0f); };

    nrHalfBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::mix });
    nrHalfBtn.setWantsKeyboardFocus(true);
    nrHalfBtn.setExplicitFocusOrder(++tabOrder);
    nrHalfBtn.onClick = [&] { nrMixSlider.setValue(0.5f); };

    nrWetBtn.setup({ .parent = *this, .title = FxGuiText::Fx::Mix::wet });
    nrWetBtn.setWantsKeyboardFocus(true);
    nrWetBtn.setExplicitFocusOrder(++tabOrder);
    nrWetBtn.onClick = [&] { nrMixSlider.setValue(1.0f); };

    // GATE.LV はゲートを入れたときだけ効く。どこから切り替わっても追う。
    nrGateToggle.watchToggle([this] { updateNrEnabled(); });

    // RATE は通しているときだけ効く
    nrRateBypassToggle.watchToggle([this] { updateNrEnabled(); });

    // 効果の部品 = 控えに無いもの。区分の板も入る。並びはいまの重なりのまま
    juce::Array<juce::Component*> fxChildren;

    for (auto* child : getChildren()) {
        if (!beforeEffects.contains(child)) fxChildren.add(child);
    }

    // 変調の中身は最初から開いておく。FX タブでは 1 枠が小さく、
    // たたまれていると何が入っているのか分からないため。
    for (auto* group : {
        &modAmpEnvGroup, &modSsgHwEnvGroup, &modSsgSwEnv256Group, &modWtAmpModGroup, &modLfoGroup,
        &modPitchEnvGroup, &modSsgHwPEnvGroup, &modSsgSwPEnv256Group, &modWtModGroup,
        &modTapAmpGroup, &modTapPitchGroup,
        &modMulDetuneGroup, &modUnisonGroup })
    {
        for (auto* child : group->contentCanvas.getChildren())
        {
            if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child)) cat->setDetailVisible(true);
        }
    }

    updateFilterEnabled();
    updateTremoloEnabled();
    updateVibratoEnabled();
    updateMBCEnabled();
    updateDelayEnabled();
    updateReverbEnabled();
    updateEq3bEnabled();
    updateSfcEchoEnabled();
    updatePcmEnabled();
    updateNrEnabled();

    // 横へ送る板を用意して、メイン以外をその中へ移す。
    stripViewport.setViewedComponent(&stripCanvas, false);
    stripViewport.setScrollBarsShown(false, true);
    stripViewport.setScrollBarThickness(CoreGuiValue::ScrollBar::horizontal);
    stripViewport.setOpaque(false);

    addAndMakeVisible(stripViewport);

    // 効果の部品を「エフェクト」の枠の中身へ移す (4.5.0)。見えているかどうかは
    // そのまま (区分の板は隠れたまま移す)。並びも保つので、板は部品の後ろに残る
    for (auto* child : fxChildren) {
        removeChildComponent(child);
        fxGroup.contentCanvas.addChildComponent(child);
    }

    moveToStrip();

    // 区分のラベル (4.5.0)
    CategoryLabel::attachAll(ctx, *this, nullptr, ModPrKey::prefix + "_");

    // 帯の枠の無いところを右クリックすると、枠のチェックリストを出す (4.5.0)
    groupFolds.attachStrip(stripViewport);

    // 見出しを押して幅を畳めるようにする。メインは BYPASS と順番を持つので畳まない。
    // 名前は覚えるときに使う。見出しは言語で変わるので、名前を決めて渡す
    groupFolds.add(fxGroup, "effects");

    groupFolds.add(modAmpEnvGroup, "ampEnv");
    groupFolds.add(modSsgHwEnvGroup, "ssgHwAmpEnv");
    groupFolds.add(modWtAmpModGroup, "wtAmpMod");
    groupFolds.add(modSsgSwEnv256Group, "ssgSwAmpEnv256");
    groupFolds.add(modTapAmpGroup, "ampSeq");
    groupFolds.add(modPitchEnvGroup, "pitchEnv");
    groupFolds.add(modSsgHwPEnvGroup, "ssgHwPitchEnv");
    groupFolds.add(modSsgSwPEnv256Group, "ssgSwPitchEnv256");
    groupFolds.add(modWtModGroup, "wtPitchMod");
    groupFolds.add(modTapPitchGroup, "pitchSeq");
    groupFolds.add(modLfoGroup, "lfo");
    groupFolds.add(modMulDetuneGroup, "mulDet");
    groupFolds.add(modUnisonGroup, "unison");
}

// メインに残すもの以外を、横へ送る板の子にする。
//
// つまみ類はどれもこの画面の直接の子として作られている。作り終えてから
// まとめて移すほうが、作るところを一つずつ書き換えるより取りこぼしが無い。
void GuiFx::moveToStrip()
{
    std::set<juce::Component*> keep = {
        &mainGroup, &effectLabel, &fxOrderLabel, &bypassToggle, &mainSeparator, &resetBtn,
        &modSwitchSeparator, &envBypassToggle, &lfoBypassToggle,
        &pitchBypassToggle, &shiftBypassToggle,
        &routeSeparator, &showRouteBtn, &fileSeparator,
        &importFxOrderBtn, &exportFxOrderBtn, &importFxParamBtn, &exportFxParamBtn,
        &stripViewport };

    keyAssign.collectComponents(keep);

    keep.insert(levelParts.begin(), levelParts.end());

    for (int i = 0; i < NumEffects; ++i)
    {
        keep.insert(&routeFx[i]);
        keep.insert(&routeUp[i]);
        keep.insert(&routeDown[i]);
    }

    // 移すと子の一覧が変わるので、控えを取ってから回す。
    juce::Array<juce::Component*> children = getChildren();

    for (auto* child : children)
    {
        if (keep.find(child) == keep.end()) stripCanvas.addAndMakeVisible(child);
    }
}

void GuiFx::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    pageArea.removeFromLeft(FxGuiValue::Fx::SideMargin);
    pageArea.removeFromRight(FxGuiValue::Fx::SideMargin);

    // 一番左がメイン。順番の一覧が縦に伸びるので、丈をいっぱいに使う。
    auto mainArea = pageArea.removeFromLeft(FxGuiValue::Fx::ColWidth);

    pageArea.removeFromLeft(FxGuiValue::Fx::ColGap);

    // その右はまとめて横へ送る。効果も変調も 1 つずつ、上下いっぱいの
    // 縦長の枠にして横へ並べるので、縦には送らない。
    stripViewport.setBounds(pageArea);

    // 変調の列は簡易表示モードで隠れることがある。出す列の幅をここで足して、
    // 送り台の幅をそれに合わせる。
    //
    // 以前は決め打ちの ModPanels (9) から出していた。実際の列は 11 あるので
    // 右端の MUL/DET と UNISON/HARMONY が送り台からはみ出して出てこず、
    // 逆に列を隠したときは、隠したぶんの空きが右に残っていた。
    //
    // AMP / PITCH SEQUENCER の 2 列は、まとめて TAP SEQUENCER として隠す
    const std::pair<GuiScrollGroup*, SimpleView::Cat> modCols[] = {
        { &modAmpEnvGroup, SimpleView::AmpEnv }, { &modSsgHwEnvGroup, SimpleView::SsgHwAmpEnv },
        { &modWtAmpModGroup, SimpleView::WtAmpMod }, { &modSsgSwEnv256Group, SimpleView::SsgSwAmpEnv256 },
        { &modTapAmpGroup, SimpleView::TapSeq }, { &modPitchEnvGroup, SimpleView::PitchEnv },
        { &modSsgHwPEnvGroup, SimpleView::SsgHwPitchEnv }, { &modSsgSwPEnv256Group, SimpleView::SsgSwPitchEnv256 },
        { &modWtModGroup, SimpleView::WtPitchMod }, { &modTapPitchGroup, SimpleView::TapSeq },
        { &modLfoGroup, SimpleView::Lfo }, { &modMulDetuneGroup, SimpleView::MulDet },
        { &modUnisonGroup, SimpleView::Unison },
    };

    // 効果は「エフェクト」の枠 1 列 (4.5.0)。隠していれば列ごと出さない
    const bool showEffects = !fxGroup.isGroupHidden();

    const int effectsWidth = showEffects ? fxGroup.columnWidth(FxGuiValue::Fx::ColWidth) + FxGuiValue::Fx::ColGap : 0;

    int canvasWidth = effectsWidth;

    for (const auto& [group, cat] : modCols) {
        if (pluginOf(ctx).isSimpleShown(cat) && !group->isGroupHidden()) canvasWidth += group->columnWidth(FxGuiValue::Fx::ColWidth) + FxGuiValue::Fx::ColGap;
    }

    // 最後の列の右には隙間を置かない
    canvasWidth = juce::jmax(1, canvasWidth - FxGuiValue::Fx::ColGap);

    // 横の送り棒が出るぶんだけ、中身の丈を短くする。
    int canvasHeight = juce::jmax(1, pageArea.getHeight() - stripViewport.getScrollBarThickness());

    stripCanvas.setSize(canvasWidth, canvasHeight);

    juce::Rectangle<int> strip(0, 0, canvasWidth, canvasHeight);

    // 変調は効果の右へ続くので、そのぶんだけ進めた位置から始める。
    juce::Rectangle<int> modStrip = strip;

    modStrip.removeFromLeft(effectsWidth);

    // 変調は効果の右へ続けて並べる。
    {
        auto modArea = modStrip;
        // 列を 1 つ切り出して、中身を上から積む。積んだ高さをそのまま
        // キャンバスの高さにするので、はみ出したぶんはスクロールで届く。
        // 簡易表示モードで隠す枠は、列ごと出さない。
        // 隠した枠のぶんだけ右の枠が左へ詰まる。
        auto layoutModColumn = [&](juce::Rectangle<int>& row, GuiScrollGroup& group, auto&& layoutBody,
            SimpleView::Cat cat)
        {
            // SimpleView::Size は簡易表示の対象でない (いつも出す) 枠
            // 非表示にした枠 (4.5.0) も列ごと出さない
            if ((cat != SimpleView::Size && !pluginOf(ctx).isSimpleShown(cat)) || group.isGroupHidden()) {
                group.setVisible(false);

                return;
            }

            group.setVisible(true);

            // 畳んだ列は 30px。中身は開いているときの幅で並べたまま隠す
            auto colArea = row.removeFromLeft(group.columnWidth(FxGuiValue::Fx::ColWidth));

            row.removeFromLeft(FxGuiValue::Fx::ColGap);

            group.setBounds(colArea);

            colArea.setWidth(FxGuiValue::Fx::ColWidth);

            auto inner = colArea.reduced(FxGuiValue::Group::Padding::width, FxGuiValue::Group::Padding::height);

            inner.removeFromTop(FxGuiValue::Group::TitlePaddingTop);

            group.setViewportCustomBounds(inner.translated(-colArea.getX(), -colArea.getY()));

            juce::Rectangle<int> rect(0, 0, group.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

            layoutBody(rect);

            group.setContentHeight(rect.getY() + categoryContentTrailingPadding);
        };

        layoutModColumn(modArea, modAmpEnvGroup, [&](juce::Rectangle<int>& rect) { ampEnvComponent.layoutComponent(rect); }, SimpleView::AmpEnv);
        layoutModColumn(modArea, modSsgHwEnvGroup, [&](juce::Rectangle<int>& rect) { ssgHwEnvComponent.layoutComponent(rect); }, SimpleView::SsgHwAmpEnv);
        layoutModColumn(modArea, modWtAmpModGroup, [&](juce::Rectangle<int>& rect) { wtAmpModComponent.layoutComponent(rect); }, SimpleView::WtAmpMod);
        layoutModColumn(modArea, modSsgSwEnv256Group, [&](juce::Rectangle<int>& rect) { ssgSwEnv256Component.layoutComponent(rect); }, SimpleView::SsgSwAmpEnv256);
        layoutModColumn(modArea, modTapAmpGroup, [&](juce::Rectangle<int>& rect) { tapAmpSeq.layoutComponent(rect); }, SimpleView::TapSeq);

        layoutModColumn(modArea, modPitchEnvGroup, [&](juce::Rectangle<int>& rect) { pitchEnvComponent.layoutComponent(rect); }, SimpleView::PitchEnv);
        layoutModColumn(modArea, modSsgHwPEnvGroup, [&](juce::Rectangle<int>& rect) { ssgHwPEnvComponent.layoutComponent(rect); }, SimpleView::SsgHwPitchEnv);
        layoutModColumn(modArea, modSsgSwPEnv256Group, [&](juce::Rectangle<int>& rect) { ssgSwPEnv256Component.layoutComponent(rect); }, SimpleView::SsgSwPitchEnv256);
        layoutModColumn(modArea, modTapPitchGroup, [&](juce::Rectangle<int>& rect) { tapPitchSeq.layoutComponent(rect); }, SimpleView::TapSeq);
        layoutModColumn(modArea, modWtModGroup, [&](juce::Rectangle<int>& rect)
        {
            wtModComponent.layoutComponent(rect);

            // このつまみだけは部品の外に足したものなので、見出しを閉じても
            // 一緒に隠れてくれない。見出しの開き具合を見て自分で消す。
            bool opened = true;

            for (auto* child : modWtModGroup.contentCanvas.getChildren())
            {
                if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child)) opened = cat->isOpen();
            }

            wtModBaseFreqSlider.setVisible(opened);
            wtModBaseFreqSlider.label.setVisible(opened);

            if (opened)
            {
                wtModBaseFreqSlider.setBounds(rect.removeFromTop(FxGuiValue::Fx::ModBaseFreqHeight));
            }
        }, SimpleView::WtPitchMod);

        // LFO は音の高さにも音量にも効くので、どちらの並びにも属さない。
        // MUL/DET と UNISON/HARMONY の手前へ置いて、その 3 つでひとまとまりにする。
        layoutModColumn(modArea, modLfoGroup, [&](juce::Rectangle<int>& rect) { lfoComponent.layoutComponent(rect); }, SimpleView::Lfo);

        layoutModColumn(modArea, modMulDetuneGroup, [&](juce::Rectangle<int>& rect) { mulDetuneComponent.layoutComponent(rect); }, SimpleView::MulDet);
        layoutModColumn(modArea, modUnisonGroup, [&](juce::Rectangle<int>& rect) { unisonComponent.layoutComponent(rect); }, SimpleView::Unison);
    }

    mainGroup.setBounds(mainArea);

    auto mRect = mainArea.reduced(FxGuiValue::Group::Padding::width, FxGuiValue::Group::Padding::height);

    mRect.removeFromTop(FxGuiValue::Group::TitlePaddingTop);

    effectLabel.place(mRect, FxGuiValue::Fx::LabelGap);
    fxOrderLabel.place(mRect, FxGuiValue::Fx::LabelGap);

    layoutMain({ .mainRect = mRect, .component = &bypassToggle });

    levelComponent.layoutComponent(mRect);

    mainSeparator.layoutComponent(mRect);

    layoutMain({ .mainRect = mRect, .component = &resetBtn });

    // 変調の入り切り。効果と同じくバイパスなので、ここへ一緒に置く。
    modSwitchSeparator.layoutComponent(mRect);

    layoutMain({ .mainRect = mRect, .component = &envBypassToggle });
    layoutMain({ .mainRect = mRect, .component = &lfoBypassToggle });
    layoutMain({ .mainRect = mRect, .component = &pitchBypassToggle });
    layoutMain({ .mainRect = mRect, .component = &shiftBypassToggle });

    layoutFxOrder(mRect);



    // 「エフェクト」の枠 (4.5.0)。いちばん左の列に置き、効果の区分をかける順に縦に積む。
    // 順番を変えたらすぐ並べ直す
    if (showEffects) {
        fxGroup.setVisible(true);

        auto colArea = strip.removeFromLeft(fxGroup.columnWidth(FxGuiValue::Fx::ColWidth));

        strip.removeFromLeft(FxGuiValue::Fx::ColGap);

        fxGroup.setBounds(colArea);

        colArea.setWidth(FxGuiValue::Fx::ColWidth);

        auto inner = colArea.reduced(FxGuiValue::Group::Padding::width, FxGuiValue::Group::Padding::height);

        inner.removeFromTop(FxGuiValue::Group::TitlePaddingTop);

        fxGroup.setViewportCustomBounds(inner.translated(-colArea.getX(), -colArea.getY()));

        juce::Rectangle<int> rect(0, 0, fxGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

        for (const int type : order) layoutEffectCat(rect, type);

        fxGroup.setContentHeight(rect.getY() + categoryContentTrailingPadding);
    }
    else {
        fxGroup.setVisible(false);
    }
}

void GuiFx::layoutEffectCat(juce::Rectangle<int>& rect, int type)
{
    switch (type) {
    case 0: {
        layoutMainCategory({ .mainRect = rect, .label = &filterCat });

        const bool visible = filterCat.isDetailVisible();

        flBypassBtn.setVisible(visible);
        flSeparator.setVisible(visible);
        flTypeSelector.setVisibleWithLabel(visible);
        flFreqSlider.setVisibleWithLabel(visible);
        flQSlider.setVisibleWithLabel(visible);
        flMixSlider.setVisibleWithLabel(visible);
        flDryBtn.setVisible(visible);
        flHalfBtn.setVisible(visible);
        flWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &flBypassBtn });

        flSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &flTypeSelector.label, .component = &flTypeSelector, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &flFreqSlider.label, .component = &flFreqSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &flQSlider.label, .component = &flQSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &flMixSlider.label, .component = &flMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &flDryBtn, .comp2 = &flHalfBtn, .comp3 = &flWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 1: {
        layoutMainCategory({ .mainRect = rect, .label = &eq3bCat });

        const bool visible = eq3bCat.isDetailVisible();

        eq3bBypassBtn.setVisible(visible);
        eq3bSeparator.setVisible(visible);
        eq3bLowGainDbSlider.setVisibleWithLabel(visible);
        eq3bMidFreqSlider.setVisibleWithLabel(visible);
        eq3bMidGainDbSlider.setVisibleWithLabel(visible);
        eq3bHighGainDbSlider.setVisibleWithLabel(visible);
        eq3bMixSlider.setVisibleWithLabel(visible);
        eq3bDryBtn.setVisible(visible);
        eq3bHalfBtn.setVisible(visible);
        eq3bWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &eq3bBypassBtn });

        eq3bSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &eq3bLowGainDbSlider.label, .component = &eq3bLowGainDbSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &eq3bMidFreqSlider.label, .component = &eq3bMidFreqSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &eq3bMidGainDbSlider.label, .component = &eq3bMidGainDbSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &eq3bHighGainDbSlider.label, .component = &eq3bHighGainDbSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &eq3bMixSlider.label, .component = &eq3bMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &eq3bDryBtn, .comp2 = &eq3bHalfBtn, .comp3 = &eq3bWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 2: {
        layoutMainCategory({ .mainRect = rect, .label = &tremCat });

        const bool visible = tremCat.isDetailVisible();

        tBypassBtn.setVisible(visible);
        tSeparator.setVisible(visible);
        tRateSlider.setVisibleWithLabel(visible);
        tDepthSlider.setVisibleWithLabel(visible);
        tMixSlider.setVisibleWithLabel(visible);
        tDryBtn.setVisible(visible);
        tHalfBtn.setVisible(visible);
        tWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &tBypassBtn });

        tSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &tRateSlider.label, .component = &tRateSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &tDepthSlider.label, .component = &tDepthSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &tMixSlider.label, .component = &tMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &tDryBtn, .comp2 = &tHalfBtn, .comp3 = &tWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 3: {
        layoutMainCategory({ .mainRect = rect, .label = &vibCat });

        const bool visible = vibCat.isDetailVisible();

        vBypassBtn.setVisible(visible);
        vSeparator.setVisible(visible);
        vRateSlider.setVisibleWithLabel(visible);
        vDepthSlider.setVisibleWithLabel(visible);
        vMixSlider.setVisibleWithLabel(visible);
        vDryBtn.setVisible(visible);
        vHalfBtn.setVisible(visible);
        vWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &vBypassBtn });

        vSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &vRateSlider.label, .component = &vRateSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &vDepthSlider.label, .component = &vDepthSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &vMixSlider.label, .component = &vMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &vDryBtn, .comp2 = &vHalfBtn, .comp3 = &vWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 4: {
        layoutMainCategory({ .mainRect = rect, .label = &mbcCat });

        const bool visible = mbcCat.isDetailVisible();

        mbcBypassBtn.setVisible(visible);
        mbcSeparator.setVisible(visible);
        mbcBitsSlider.setVisibleWithLabel(visible);
        mbcRateSlider.setVisibleWithLabel(visible);
        mbcMixSlider.setVisibleWithLabel(visible);
        mbcDryBtn.setVisible(visible);
        mbcHalfBtn.setVisible(visible);
        mbcWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &mbcBypassBtn });

        mbcSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &mbcBitsSlider.label, .component = &mbcBitsSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &mbcRateSlider.label, .component = &mbcRateSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &mbcMixSlider.label, .component = &mbcMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &mbcDryBtn, .comp2 = &mbcHalfBtn, .comp3 = &mbcWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 5: {
        layoutMainCategory({ .mainRect = rect, .label = &delayCat });

        const bool visible = delayCat.isDetailVisible();

        dBypassBtn.setVisible(visible);
        dSeparator.setVisible(visible);
        dTimeSlider.setVisibleWithLabel(visible);
        dFbSlider.setVisibleWithLabel(visible);
        dMixSlider.setVisibleWithLabel(visible);
        dDryBtn.setVisible(visible);
        dHalfBtn.setVisible(visible);
        dWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &dBypassBtn });

        dSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &dTimeSlider.label, .component = &dTimeSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &dFbSlider.label, .component = &dFbSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &dMixSlider.label, .component = &dMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &dDryBtn, .comp2 = &dHalfBtn, .comp3 = &dWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 6: {
        layoutMainCategory({ .mainRect = rect, .label = &reverbCat });

        const bool visible = reverbCat.isDetailVisible();

        rBypassBtn.setVisible(visible);
        rSeparator.setVisible(visible);
        rSizeSlider.setVisibleWithLabel(visible);
        rDampSlider.setVisibleWithLabel(visible);
        rMixSlider.setVisibleWithLabel(visible);
        rDryBtn.setVisible(visible);
        rHalfBtn.setVisible(visible);
        rWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &rBypassBtn });

        rSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &rSizeSlider.label, .component = &rSizeSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &rDampSlider.label, .component = &rDampSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &rMixSlider.label, .component = &rMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &rDryBtn, .comp2 = &rHalfBtn, .comp3 = &rWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 7: {
        layoutMainCategory({ .mainRect = rect, .label = &sfceCat });

        const bool visible = sfceCat.isDetailVisible();

        sfceBypassBtn.setVisible(visible);
        sfceSeparator.setVisible(visible);
        sfceTimeSlider.setVisibleWithLabel(visible);
        sfceFbSlider.setVisibleWithLabel(visible);
        sfceFirCoef0Slider.setVisibleWithLabel(visible);
        sfceFirCoef1Slider.setVisibleWithLabel(visible);
        sfceFirCoef2Slider.setVisibleWithLabel(visible);
        sfceFirCoef3Slider.setVisibleWithLabel(visible);
        sfceFirCoef4Slider.setVisibleWithLabel(visible);
        sfceFirCoef5Slider.setVisibleWithLabel(visible);
        sfceFirCoef6Slider.setVisibleWithLabel(visible);
        sfceFirCoef7Slider.setVisibleWithLabel(visible);
        sfceMixSlider.setVisibleWithLabel(visible);
        sfceDryBtn.setVisible(visible);
        sfceHalfBtn.setVisible(visible);
        sfceWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &sfceBypassBtn });

        sfceSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &sfceTimeSlider.label, .component = &sfceTimeSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFbSlider.label, .component = &sfceFbSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef0Slider.label, .component = &sfceFirCoef0Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef1Slider.label, .component = &sfceFirCoef1Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef2Slider.label, .component = &sfceFirCoef2Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef3Slider.label, .component = &sfceFirCoef3Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef4Slider.label, .component = &sfceFirCoef4Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef5Slider.label, .component = &sfceFirCoef5Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef6Slider.label, .component = &sfceFirCoef6Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &sfceFirCoef7Slider.label, .component = &sfceFirCoef7Slider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &sfceMixSlider.label, .component = &sfceMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &sfceDryBtn, .comp2 = &sfceHalfBtn, .comp3 = &sfceWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 8: {
        layoutMainCategory({ .mainRect = rect, .label = &pcmCat });

        const bool visible = pcmCat.isDetailVisible();

        pcmBypassBtn.setVisible(visible);
        pcmSeparator.setVisible(visible);
        pcmDac.setVisibles(visible);
        pcmBitSelector.setVisibleWithLabel(visible);
        pcmRateSelector.setVisibleWithLabel(visible);
        pcmInterpSelector.setVisibleWithLabel(visible);
        pcmNrResampleToggle.setVisible(visible);
        pcmMixSlider.setVisibleWithLabel(visible);
        pcmDryBtn.setVisible(visible);
        pcmHalfBtn.setVisible(visible);
        pcmWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &pcmBypassBtn });

        pcmSeparator.layoutComponent(rect);

        // 右端に「適応」を置くぶん、コンボボックスを狭める
        pcmDac.layoutComponent(rect, CoreGuiValue::ParamGroup::Row::height,
            CoreGuiValue::ParamGroup::Row::paddingTop, CoreGuiValue::ParamGroup::Row::paddingBottom,
            FxGuiValue::Fx::AreaLabelWidth,
            FxGuiValue::Fx::AreaValueWidth - CoreGuiValue::MainGroup::Row::Dac::ApplyBtn::width,
            CoreGuiValue::MainGroup::Row::Dac::ApplyBtn::width);

        layoutRow({ .rowRect = rect, .label = &pcmBitSelector.label, .component = &pcmBitSelector, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &pcmRateSelector.label, .component = &pcmRateSelector, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &pcmInterpSelector.label, .component = &pcmInterpSelector, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .component = &pcmNrResampleToggle });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &pcmMixSlider.label, .component = &pcmMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &pcmDryBtn, .comp2 = &pcmHalfBtn, .comp3 = &pcmWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    case 9: {
        layoutMainCategory({ .mainRect = rect, .label = &nrCat });

        const bool visible = nrCat.isDetailVisible();

        nrBypassBtn.setVisible(visible);
        nrSeparator.setVisible(visible);
        nrRateSelector.setVisibleWithLabel(visible);
        nrRateBypassToggle.setVisible(visible);
        nrGateToggle.setVisible(visible);
        nrGateLevelSlider.setVisibleWithLabel(visible);
        nrLpfSelector.setVisibleWithLabel(visible);
        nrMixSlider.setVisibleWithLabel(visible);
        nrDryBtn.setVisible(visible);
        nrHalfBtn.setVisible(visible);
        nrWetBtn.setVisible(visible);

        if (!visible) break;

        layoutRow({ .rowRect = rect, .component = &nrBypassBtn });

        nrSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &nrRateSelector.label, .component = &nrRateSelector, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .component = &nrRateBypassToggle });
        layoutRow({ .rowRect = rect, .component = &nrGateToggle });
        layoutRow({ .rowRect = rect, .label = &nrGateLevelSlider.label, .component = &nrGateLevelSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRow({ .rowRect = rect, .label = &nrLpfSelector.label, .component = &nrLpfSelector, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        rect.removeFromTop(FxGuiValue::Padding::space);
        layoutRow({ .rowRect = rect, .label = &nrMixSlider.label, .component = &nrMixSlider, .labelWidth = FxGuiValue::Fx::AreaLabelWidth, .compWidth = FxGuiValue::Fx::AreaValueWidth });
        layoutRowThreeComps({ .rect = rect, .comp1 = &nrDryBtn, .comp2 = &nrHalfBtn, .comp3 = &nrWetBtn });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        break;
    }
    default:
        break;
    }
}

void GuiFx::layoutFxOrder(juce::Rectangle<int> rect) {
    routeSeparator.layoutComponent(rect);

    layoutMain({ .mainRect = rect, .component = &showRouteBtn });

    for (int fxr = 0; fxr < NumEffects; fxr++) {
        routeFx[fxr].setVisible(isShowRoute);
        routeUp[fxr].setVisible(isShowRoute);
        routeDown[fxr].setVisible(isShowRoute);
    }

    fileSeparator.setVisible(isShowRoute);
    importFxOrderBtn.setVisible(isShowRoute);
    exportFxOrderBtn.setVisible(isShowRoute);
    importFxParamBtn.setVisible(isShowRoute);
    exportFxParamBtn.setVisible(isShowRoute);

    if (isShowRoute) {
        for (int fxr = 0; fxr < NumEffects; fxr++) {
            layoutMainFxOrder({ .rect = rect, .comp1 = &routeFx[fxr], .comp2 = &routeUp[fxr], .comp3 = &routeDown[fxr] });
        }
    }

    // キーアサインは順番の設定を閉じていても出しておく。鍵盤で動かす
    // 変調の決まりなので、順番とは関係がない。
    keyAssign.layout(rect);

    if (!isShowRoute) {
        return;
    }

    fileSeparator.layoutComponent(rect);

    layoutMainTwoComps({ .rect = rect, .comp1 = &importFxOrderBtn, .comp2 = &exportFxOrderBtn, .paddingBottom = 0 });
    rect.removeFromTop(4);
    layoutMainTwoComps({ .rect = rect, .comp1 = &importFxParamBtn, .comp2 = &exportFxParamBtn, .paddingBottom = 0 });
}

void GuiFx::updateFxOrder() {
    order = pluginOf(ctx).getFxOrder();

    for (int i = 0; i < NumEffects; i++) {
        routeFx[i].setText(effectNames()[order[i]], juce::sendNotification);
    }

    editorOf(ctx).resized();
}

void GuiFx::updateFilterEnabled() {
    bool bypassed = flBypassBtn.getToggleState();

    flSeparator.setEnabled(!bypassed);
    flTypeSelector.setEnabledWithLabel(!bypassed);
    flFreqSlider.setEnabledWithLabel(!bypassed);
    flQSlider.setEnabledWithLabel(!bypassed);
    flMixSlider.setEnabledWithLabel(!bypassed);
    flDryBtn.setEnabled(!bypassed);
    flHalfBtn.setEnabled(!bypassed);
    flWetBtn.setEnabled(!bypassed);
}
void GuiFx::updateTremoloEnabled() {
    bool bypassed = tBypassBtn.getToggleState();

    tSeparator.setEnabled(!bypassed);
    tRateSlider.setEnabledWithLabel(!bypassed);
    tDepthSlider.setEnabledWithLabel(!bypassed);
    tMixSlider.setEnabledWithLabel(!bypassed);
    tDryBtn.setEnabled(!bypassed);
    tHalfBtn.setEnabled(!bypassed);
    tWetBtn.setEnabled(!bypassed);
}
void GuiFx::updateVibratoEnabled() {
    bool bypassed = vBypassBtn.getToggleState();

    vSeparator.setEnabled(!bypassed);
    vRateSlider.setEnabledWithLabel(!bypassed);
    vDepthSlider.setEnabledWithLabel(!bypassed);
    vMixSlider.setEnabledWithLabel(!bypassed);
    vDryBtn.setEnabled(!bypassed);
    vHalfBtn.setEnabled(!bypassed);
    vWetBtn.setEnabled(!bypassed);
}
void GuiFx::updateMBCEnabled() {
    bool bypassed = mbcBypassBtn.getToggleState();

    mbcSeparator.setEnabled(!bypassed);
    mbcRateSlider.setEnabledWithLabel(!bypassed);
    mbcBitsSlider.setEnabledWithLabel(!bypassed);
    mbcMixSlider.setEnabledWithLabel(!bypassed);
    mbcDryBtn.setEnabled(!bypassed);
    mbcHalfBtn.setEnabled(!bypassed);
    mbcWetBtn.setEnabled(!bypassed);
}
void GuiFx::updatePcmEnabled() {
    bool bypassed = pcmBypassBtn.getToggleState();

    pcmSeparator.setEnabled(!bypassed);
    pcmDac.setEnableds(!bypassed);
    pcmBitSelector.setEnabledWithLabel(!bypassed);
    pcmRateSelector.setEnabledWithLabel(!bypassed);
    pcmInterpSelector.setEnabledWithLabel(!bypassed);
    pcmMixSlider.setEnabledWithLabel(!bypassed);
    pcmDryBtn.setEnabled(!bypassed);
    pcmHalfBtn.setEnabled(!bypassed);
    pcmWetBtn.setEnabled(!bypassed);
    pcmNrResampleToggle.setEnabled(!bypassed);
}

void GuiFx::updateNrEnabled() {
    bool bypassed = nrBypassBtn.getToggleState();

    nrSeparator.setEnabled(!bypassed);
    nrRateBypassToggle.setEnabled(!bypassed);

    // RATE は通しているときだけ効く
    nrRateSelector.setEnabledWithLabel(!bypassed && !nrRateBypassToggle.getToggleState());
    nrGateToggle.setEnabled(!bypassed);

    // GATE.LV はゲートを入れたときだけ効く
    nrGateLevelSlider.setEnabledWithLabel(!bypassed && nrGateToggle.getToggleState());
    nrLpfSelector.setEnabledWithLabel(!bypassed);
    nrMixSlider.setEnabledWithLabel(!bypassed);
    nrDryBtn.setEnabled(!bypassed);
    nrHalfBtn.setEnabled(!bypassed);
    nrWetBtn.setEnabled(!bypassed);
}

void GuiFx::updateDelayEnabled() {
    bool bypassed = dBypassBtn.getToggleState();

    dSeparator.setEnabled(!bypassed);
    dTimeSlider.setEnabledWithLabel(!bypassed);
    dFbSlider.setEnabledWithLabel(!bypassed);
    dMixSlider.setEnabledWithLabel(!bypassed);
    dDryBtn.setEnabled(!bypassed);
    dHalfBtn.setEnabled(!bypassed);
    dWetBtn.setEnabled(!bypassed);
}
void GuiFx::updateReverbEnabled() {
    bool bypassed = rBypassBtn.getToggleState();

    rSeparator.setEnabled(!bypassed);
    rSizeSlider.setEnabledWithLabel(!bypassed);
    rDampSlider.setEnabledWithLabel(!bypassed);
    rMixSlider.setEnabledWithLabel(!bypassed);
    rDryBtn.setEnabled(!bypassed);
    rHalfBtn.setEnabled(!bypassed);
    rWetBtn.setEnabled(!bypassed);
}
void GuiFx::updateEq3bEnabled() {
    bool bypassed = eq3bBypassBtn.getToggleState();

    eq3bSeparator.setEnabled(!bypassed);
    eq3bLowGainDbSlider.setEnabledWithLabel(!bypassed);
    eq3bMidFreqSlider.setEnabledWithLabel(!bypassed);
    eq3bMidGainDbSlider.setEnabledWithLabel(!bypassed);
    eq3bHighGainDbSlider.setEnabledWithLabel(!bypassed);
    eq3bMixSlider.setEnabledWithLabel(!bypassed);
    eq3bDryBtn.setEnabled(!bypassed);
    eq3bHalfBtn.setEnabled(!bypassed);
    eq3bWetBtn.setEnabled(!bypassed);
}
void GuiFx::updateSfcEchoEnabled() {
    bool bypassed = sfceBypassBtn.getToggleState();

    sfceSeparator.setEnabled(!bypassed);
    sfceTimeSlider.setEnabledWithLabel(!bypassed);
    sfceFbSlider.setEnabledWithLabel(!bypassed);
    sfceFirCoef0Slider.setEnabledWithLabel(!bypassed);
    sfceFirCoef1Slider.setEnabledWithLabel(!bypassed);
    sfceFirCoef2Slider.setEnabledWithLabel(!bypassed);
    sfceFirCoef3Slider.setEnabledWithLabel(!bypassed);
    sfceFirCoef4Slider.setEnabledWithLabel(!bypassed);
    sfceFirCoef5Slider.setEnabledWithLabel(!bypassed);
    sfceFirCoef6Slider.setEnabledWithLabel(!bypassed);
    sfceFirCoef7Slider.setEnabledWithLabel(!bypassed);
    sfceMixSlider.setEnabledWithLabel(!bypassed);
    sfceDryBtn.setEnabled(!bypassed);
    sfceHalfBtn.setEnabled(!bypassed);
    sfceWetBtn.setEnabled(!bypassed);
}

// ==============================================================================
// Import / Export Logic
// ==============================================================================
void GuiFx::importFxOrder()
{
    juce::File defaultDir(pluginOf(ctx).defaultFxOrderDir);
    if (!defaultDir.isDirectory()) {
        defaultDir = pluginOf(ctx).getPluginDirectory();
    }

    fileChooser = std::make_unique<juce::FileChooser>(Io::Dialog::Title::importFxOrderFile, defaultDir, Io::ExtensionGlob::fxOrderImport);
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) { applyFxOrderFile(fc.getResult()); });
}

// ダイアログからも、画面へ落としたファイルからも使うので、
// 選ぶところと読んで反映するところを分けてある。
void GuiFx::applyFxOrderFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    // .2fx も選べるので、エフェクトの設定のファイルなら知らせてやめる (4.5.0)
    if (!FxOrderFile::check(file)) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultFxOrderDir = file.getParentDirectory().getFullPathName();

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

            setImportingFxOrder(lines, index);
        }

        Io::ParamWriter writer(fxOrderFormat);

        writeFxOrder(writer);

        Io::writeConverted(file, writer);

        FileLabel::afterLoad(ctx, fxOrderLabel, *fxOrderLabel.slot(), file, std::nullopt);

        return;
    }

    auto reader = Io::ParamReader::open(file, fxOrderFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    // 名前で読む。3.0.0 のはじめの形は番号だったので、
    // 名前として読めなければ番号として読み直す。
    auto storedNames = reader->getStringArray("order");

    std::vector<int> newOrders;

    for (const auto& name : storedNames) {
        int id = fxTypeFromName(name);

        // 数で書かれていたときはここへ来る
        if (id < 0 && name.containsOnly("0123456789")) id = name.getIntValue();

        newOrders.push_back(id);
    }

    // 範囲外・重複・取りこぼしのならしは 1 箇所にまとめてある。
    pluginOf(ctx).updateFxOrder(normalizeFxOrder(newOrders, NumEffects));

    updateFxOrder();

    FileLabel::afterLoad(ctx, fxOrderLabel, *fxOrderLabel.slot(), file, *reader);
}

void GuiFx::exportFxOrder()
{
    juce::File defaultDir(pluginOf(ctx).defaultFxOrderDir);
    if (!defaultDir.isDirectory()) {
        defaultDir = pluginOf(ctx).getPluginDirectory();
    }

    fileChooser = std::make_unique<juce::FileChooser>(Io::Dialog::Title::exportFxOrderFile, defaultDir.getChildFile(Io::defaultFileName(Io::Extension::fxOrder)), Io::saveGlob(Io::Extension::fxOrder));
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& fc) {
            auto file = fc.getResult();
            if (file != juce::File{}) {

                // 次回のダイアログ用にディレクトリを保存
                pluginOf(ctx).defaultFxOrderDir = file.getParentDirectory().getFullPathName();

                // 1行目にサンプル数
                Io::ParamWriter writer(fxOrderFormat);
                writeFxOrder(writer);

                FileLabel::setFile(ctx, *fxOrderLabel.slot(), file);
                FileLabel::write(ctx, writer, *fxOrderLabel.slot());

                writer.writeTo(file);
            }
        });
}

void GuiFx::importFxParam()
{
    juce::File defaultDir(pluginOf(ctx).defaultFxParamDir);
    if (!defaultDir.isDirectory()) {
        defaultDir = pluginOf(ctx).getPluginDirectory();
    }

    fileChooser = std::make_unique<juce::FileChooser>(Io::Dialog::Title::importFxParamFile, defaultDir, Io::ExtensionGlob::fxParam);
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& fc) { applyFxParamFile(fc.getResult()); });
}

// ダイアログからも、画面へ落としたファイルからも使うので、
// 選ぶところと読んで反映するところを分けてある。
void GuiFx::applyFxParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultFxParamDir = file.getParentDirectory().getFullPathName();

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

            setImportingFxParams(lines, index);
        }

        Io::ParamWriter writer(fxParamFormat);

        writeFxParams(writer);

        Io::writeConverted(file, writer);

        FileLabel::afterLoad(ctx, effectLabel, *effectLabel.slot(), file, std::nullopt);

        return;
    }

    auto reader = Io::ParamReader::open(file, fxParamFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    readFxParams(*reader);

    FileLabel::afterLoad(ctx, effectLabel, *effectLabel.slot(), file, *reader);
}

void GuiFx::exportFxParam()
{
    juce::File defaultDir(pluginOf(ctx).defaultFxParamDir);
    if (!defaultDir.isDirectory()) {
        defaultDir = pluginOf(ctx).getPluginDirectory();
    }

    fileChooser = std::make_unique<juce::FileChooser>(Io::Dialog::Title::exportFxParamFile, defaultDir.getChildFile(Io::defaultFileName(Io::Extension::fxParam)), Io::saveGlob(Io::Extension::fxParam));
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
        [this](const juce::FileChooser& fc) {
            auto file = fc.getResult();
            if (file != juce::File{}) {

                // 次回のダイアログ用にディレクトリを保存
                pluginOf(ctx).defaultFxParamDir = file.getParentDirectory().getFullPathName();

                Io::ParamWriter writer(fxParamFormat);
                writeFxParams(writer);

                FileLabel::setFile(ctx, *effectLabel.slot(), file);
                FileLabel::write(ctx, writer, *effectLabel.slot());

                if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
            }
        });
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiFx::setImportingFxOrder(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていた
    int size = lines.size();

    juce::ignoreUnused(index, size);

    if (lines.size() == 0) return;

    // 1行目のサンプル数を取得
    int fxCount = lines[0].trim().getIntValue();
    int readFxCount = std::min(fxCount, NumEffects);

    std::vector<int> newOrders;

    for (int i = 0; i < readFxCount; i++) {
        newOrders.push_back(lines[i + 1].trim().getIntValue());
    }

    // 保存していたエフェクト数より少ない場合は新しい値で埋める
    if (readFxCount < NumEffects) {
        for (int j = readFxCount; j < NumEffects; j++) {
            newOrders.push_back(j);
        }
    }

    pluginOf(ctx).updateFxOrder(newOrders);

    updateFxOrder();

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiFx::writeFxOrder(Io::ParamWriter& writer) {
    // 名前で書く。番号だと、効果を足したプラグインとの間で位置がずれて
    // 別の効果として読まれてしまう。
    std::vector<juce::String> names;

    for (int id : order) names.push_back(fxTypeName(id));

    writer.setArray("order", names);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiFx::setImportingFxParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていた
    int size = lines.size();

    juce::ignoreUnused(index, size);

    if (size < 1) return;

    int num = lines[0].getIntValue();

    if (size < 2) return;

    bypassToggle.setToggleState(lines[1].getIntValue() == 1, juce::sendNotification);

    if (num == 0 || size < 6) return;

    // Tremollo
    tBypassBtn.setToggleState(lines[2].getIntValue() == 1, juce::sendNotification);
    tRateSlider.setValue(lines[3].getFloatValue(), juce::sendNotification);
    tDepthSlider.setValue(lines[4].getFloatValue(), juce::sendNotification);
    tMixSlider.setValue(lines[5].getFloatValue(), juce::sendNotification);

    if (num == 1 || size < 10) return;

    // Vibrato
    vBypassBtn.setToggleState(lines[6].getIntValue() == 1, juce::sendNotification);
    vRateSlider.setValue(lines[7].getFloatValue(), juce::sendNotification);
    vDepthSlider.setValue(lines[8].getFloatValue(), juce::sendNotification);
    vMixSlider.setValue(lines[9].getFloatValue(), juce::sendNotification);

    if (num == 2 || size < 14) return;

    // Modern Bit Crusher
    mbcBypassBtn.setToggleState(lines[10].getIntValue() == 1, juce::sendNotification);
    mbcRateSlider.setValue(lines[11].getFloatValue(), juce::sendNotification);
    mbcBitsSlider.setValue(lines[12].getFloatValue(), juce::sendNotification);
    mbcMixSlider.setValue(lines[13].getFloatValue(), juce::sendNotification);

    if (num == 3 || size < 18) return;

    // Delay
    dBypassBtn.setToggleState(lines[14].getIntValue() == 1, juce::sendNotification);
    dTimeSlider.setValue(lines[15].getFloatValue(), juce::sendNotification);
    dFbSlider.setValue(lines[16].getFloatValue(), juce::sendNotification);
    dMixSlider.setValue(lines[17].getFloatValue(), juce::sendNotification);

    if (num == 4 || size < 22) return;

    // Reverb
    rBypassBtn.setToggleState(lines[18].getIntValue() == 1, juce::sendNotification);
    rSizeSlider.setValue(lines[19].getFloatValue(), juce::sendNotification);
    rDampSlider.setValue(lines[20].getFloatValue(), juce::sendNotification);
    rMixSlider.setValue(lines[21].getFloatValue(), juce::sendNotification);

    if (num == 5 || size < 27) return;

    // Filter
    flBypassBtn.setToggleState(lines[22].getIntValue() == 1, juce::sendNotification);
    flTypeSelector.setSelectedItemIndex(lines[23].getIntValue(), juce::sendNotification);
    flFreqSlider.setValue(lines[24].getFloatValue(), juce::sendNotification);
    flQSlider.setValue(lines[25].getFloatValue(), juce::sendNotification);
    flMixSlider.setValue(lines[26].getFloatValue(), juce::sendNotification);

    if (num == 6 || size < 33) return;

    // 3Band EQ
    eq3bBypassBtn.setToggleState(lines[27].getIntValue() == 1, juce::sendNotification);
    eq3bLowGainDbSlider.setValue(lines[28].getFloatValue(), juce::sendNotification);
    eq3bMidFreqSlider.setValue(lines[29].getFloatValue(), juce::sendNotification);
    eq3bMidGainDbSlider.setValue(lines[30].getFloatValue(), juce::sendNotification);
    eq3bHighGainDbSlider.setValue(lines[31].getFloatValue(), juce::sendNotification);
    eq3bMixSlider.setValue(lines[32].getFloatValue(), juce::sendNotification);

    if (num == 7 || size < 45) return;

    // SFC Echo
    sfceBypassBtn.setToggleState(lines[33].getIntValue() == 1, juce::sendNotification);
    sfceTimeSlider.setValue(lines[34].getFloatValue(), juce::sendNotification);
    sfceFbSlider.setValue(lines[35].getFloatValue(), juce::sendNotification);
    sfceFirCoef0Slider.setValue(lines[36].getFloatValue(), juce::sendNotification);
    sfceFirCoef1Slider.setValue(lines[37].getFloatValue(), juce::sendNotification);
    sfceFirCoef2Slider.setValue(lines[38].getFloatValue(), juce::sendNotification);
    sfceFirCoef3Slider.setValue(lines[39].getFloatValue(), juce::sendNotification);
    sfceFirCoef4Slider.setValue(lines[40].getFloatValue(), juce::sendNotification);
    sfceFirCoef5Slider.setValue(lines[41].getFloatValue(), juce::sendNotification);
    sfceFirCoef6Slider.setValue(lines[42].getFloatValue(), juce::sendNotification);
    sfceFirCoef7Slider.setValue(lines[43].getFloatValue(), juce::sendNotification);
    sfceMixSlider.setValue(lines[44].getFloatValue(), juce::sendNotification);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiFx::writeFxParams(Io::ParamWriter& writer) {
    CategoryLabel::writeAll(ctx, writer, ModPrKey::prefix + "_");

    writer.set("bypass", bypassToggle.getToggleState());

    // 出力の音量。3.6.2 から。
    levelComponent.writeParams(writer, "output");

    {
        auto tremolo = writer.child("tremolo");

        tremolo.set("bypass", tBypassBtn.getToggleState());
        tremolo.set("rate", (float)tRateSlider.getValue());
        tremolo.set("depth", (float)tDepthSlider.getValue());
        tremolo.set("mix", (float)tMixSlider.getValue());
    }

    {
        auto vibrato = writer.child("vibrato");

        vibrato.set("bypass", vBypassBtn.getToggleState());
        vibrato.set("rate", (float)vRateSlider.getValue());
        vibrato.set("depth", (float)vDepthSlider.getValue());
        vibrato.set("mix", (float)vMixSlider.getValue());
    }

    {
        auto bitCrusher = writer.child("bitCrusher");

        bitCrusher.set("bypass", mbcBypassBtn.getToggleState());
        bitCrusher.set("rate", (float)mbcRateSlider.getValue());
        bitCrusher.set("bits", (float)mbcBitsSlider.getValue());
        bitCrusher.set("mix", (float)mbcMixSlider.getValue());
    }

    {
        // このプラグインにしかない効果。音源で読んだときは、この
        // まとまりが無いものとして飛ばされる。
        auto pcmBitCrusher = writer.child("pcmBitCrusher");

        pcmBitCrusher.set("bypass", pcmBypassBtn.getToggleState());
        pcmBitCrusher.set("bits", pcmBitSelector.getSelectedItemIndex());
        pcmBitCrusher.set("rate", pcmRateSelector.getSelectedItemIndex());
        pcmBitCrusher.set("interp", pcmInterpSelector.getSelectedItemIndex());
        pcmBitCrusher.set("mix", (float)pcmMixSlider.getValue());
        pcmBitCrusher.set("nrResample", pcmNrResampleToggle.getToggleState());
    }

    {
        // このプラグインにしかない効果 (3.6.3 から)
        auto noiseReduction = writer.child("noiseReduction");

        noiseReduction.set("bypass", nrBypassBtn.getToggleState());
        noiseReduction.set("rate", nrRateSelector.getSelectedItemIndex());
        noiseReduction.set("rateBypass", nrRateBypassToggle.getToggleState());
        noiseReduction.set("gate", nrGateToggle.getToggleState());
        noiseReduction.set("gateLevel", (float)nrGateLevelSlider.getValue());
        noiseReduction.set("lpf", nrLpfSelector.getSelectedItemIndex());
        noiseReduction.set("mix", (float)nrMixSlider.getValue());
    }

    {
        auto delay = writer.child("delay");

        delay.set("bypass", dBypassBtn.getToggleState());
        delay.set("time", (float)dTimeSlider.getValue());
        delay.set("fb", (float)dFbSlider.getValue());
        delay.set("mix", (float)dMixSlider.getValue());
    }

    {
        auto reverb = writer.child("reverb");

        reverb.set("bypass", rBypassBtn.getToggleState());
        reverb.set("size", (float)rSizeSlider.getValue());
        reverb.set("damp", (float)rDampSlider.getValue());
        reverb.set("mix", (float)rMixSlider.getValue());
    }

    {
        auto filter = writer.child("filter");

        filter.set("bypass", flBypassBtn.getToggleState());
        filter.set("type", flTypeSelector.getSelectedItemIndex());
        filter.set("freq", (float)flFreqSlider.getValue());
        filter.set("q", (float)flQSlider.getValue());
        filter.set("mix", (float)flMixSlider.getValue());
    }

    {
        auto eq3band = writer.child("eq3band");

        eq3band.set("bypass", eq3bBypassBtn.getToggleState());
        eq3band.set("lowGainDb", (float)eq3bLowGainDbSlider.getValue());
        eq3band.set("midFreq", (float)eq3bMidFreqSlider.getValue());
        eq3band.set("midGainDb", (float)eq3bMidGainDbSlider.getValue());
        eq3band.set("highGainDb", (float)eq3bHighGainDbSlider.getValue());
        eq3band.set("mix", (float)eq3bMixSlider.getValue());
    }

    {
        auto sfcEcho = writer.child("sfcEcho");

        sfcEcho.set("bypass", sfceBypassBtn.getToggleState());
        sfcEcho.set("time", (float)sfceTimeSlider.getValue());
        sfcEcho.set("fb", (float)sfceFbSlider.getValue());
        sfcEcho.set("firCoef0", (float)sfceFirCoef0Slider.getValue());
        sfcEcho.set("firCoef1", (float)sfceFirCoef1Slider.getValue());
        sfcEcho.set("firCoef2", (float)sfceFirCoef2Slider.getValue());
        sfcEcho.set("firCoef3", (float)sfceFirCoef3Slider.getValue());
        sfcEcho.set("firCoef4", (float)sfceFirCoef4Slider.getValue());
        sfcEcho.set("firCoef5", (float)sfceFirCoef5Slider.getValue());
        sfcEcho.set("firCoef6", (float)sfceFirCoef6Slider.getValue());
        sfcEcho.set("firCoef7", (float)sfceFirCoef7Slider.getValue());
        sfcEcho.set("mix", (float)sfceMixSlider.getValue());
    }

    // 変調を動かす鍵盤の割り当て。このプラグインにしかない。
    GuiFxKeyAssign::writeParams(ctx.apvts, writer);
}

void GuiFx::readFxParams(const Io::ParamReader& reader)
{
    CategoryLabel::readAll(ctx, reader, ModPrKey::prefix + "_");

    bypassToggle.setToggleState(reader.getBool("bypass", bypassToggle.getToggleState()), juce::sendNotification);

    // 持たない古いファイルでは、いまの値のまま
    levelComponent.readParams(reader, "output");

    {
        auto tremolo = reader.child("tremolo");

        tBypassBtn.setToggleState(tremolo.getBool("bypass", tBypassBtn.getToggleState()), juce::sendNotification);
        tRateSlider.setValue(tremolo.getFloat("rate", (float)tRateSlider.getValue()), juce::sendNotification);
        tDepthSlider.setValue(tremolo.getFloat("depth", (float)tDepthSlider.getValue()), juce::sendNotification);
        tMixSlider.setValue(tremolo.getFloat("mix", (float)tMixSlider.getValue()), juce::sendNotification);
    }

    {
        auto vibrato = reader.child("vibrato");

        vBypassBtn.setToggleState(vibrato.getBool("bypass", vBypassBtn.getToggleState()), juce::sendNotification);
        vRateSlider.setValue(vibrato.getFloat("rate", (float)vRateSlider.getValue()), juce::sendNotification);
        vDepthSlider.setValue(vibrato.getFloat("depth", (float)vDepthSlider.getValue()), juce::sendNotification);
        vMixSlider.setValue(vibrato.getFloat("mix", (float)vMixSlider.getValue()), juce::sendNotification);
    }

    {
        auto bitCrusher = reader.child("bitCrusher");

        mbcBypassBtn.setToggleState(bitCrusher.getBool("bypass", mbcBypassBtn.getToggleState()), juce::sendNotification);
        mbcRateSlider.setValue(bitCrusher.getFloat("rate", (float)mbcRateSlider.getValue()), juce::sendNotification);
        mbcBitsSlider.setValue(bitCrusher.getFloat("bits", (float)mbcBitsSlider.getValue()), juce::sendNotification);
        mbcMixSlider.setValue(bitCrusher.getFloat("mix", (float)mbcMixSlider.getValue()), juce::sendNotification);
    }

    {
        // 3.0.0 のファイルにはこのまとまりが無い。
        // 無ければ既定として今の値をそのまま使う。
        auto pcmBitCrusher = reader.child("pcmBitCrusher");

        pcmBypassBtn.setToggleState(pcmBitCrusher.getBool("bypass", pcmBypassBtn.getToggleState()), juce::sendNotification);
        pcmBitSelector.setSelectedItemIndex(pcmBitCrusher.getInt("bits", pcmBitSelector.getSelectedItemIndex()), juce::sendNotification);
        pcmRateSelector.setSelectedItemIndex(pcmBitCrusher.getInt("rate", pcmRateSelector.getSelectedItemIndex()), juce::sendNotification);
        pcmInterpSelector.setSelectedItemIndex(pcmBitCrusher.getInt("interp", pcmInterpSelector.getSelectedItemIndex()), juce::sendNotification);
        pcmMixSlider.setValue(pcmBitCrusher.getFloat("mix", (float)pcmMixSlider.getValue()), juce::sendNotification);

        // きれいな間引きは 3.6.3 から。無いファイルでは切る
        // (それより前には無かったので、切れば同じ音になる)。
        pcmNrResampleToggle.setToggleState(pcmBitCrusher.getBool("nrResample", FxPrValue::Pcm::Nr::resample), juce::sendNotification);
    }

    {
        // 3.6.3 より前のファイルにはこのまとまりが無い。無ければ既定
        // (バイパス) にする。それより前には無かった効果なので、同じ音になる。
        auto noiseReduction = reader.child("noiseReduction");

        nrBypassBtn.setToggleState(noiseReduction.getBool("bypass", FxPrValue::Bypass::initial), juce::sendNotification);
        nrRateSelector.setSelectedItemIndex(noiseReduction.getInt("rate", FxPrValue::Nr::Rate::initial - FxPrValue::Nr::Rate::min), juce::sendNotification);
        nrRateBypassToggle.setToggleState(noiseReduction.getBool("rateBypass", FxPrValue::Nr::rateBypass), juce::sendNotification);
        nrGateToggle.setToggleState(noiseReduction.getBool("gate", FxPrValue::Nr::gate), juce::sendNotification);
        nrGateLevelSlider.setValue(noiseReduction.getFloat("gateLevel", FxPrValue::Nr::GateLevel::initial), juce::sendNotification);
        nrLpfSelector.setSelectedItemIndex(noiseReduction.getInt("lpf", FxPrValue::Nr::Lpf::initial - FxPrValue::Nr::Lpf::min), juce::sendNotification);
        nrMixSlider.setValue(noiseReduction.getFloat("mix", FxPrValue::Mix::initial), juce::sendNotification);
    }

    {
        auto delay = reader.child("delay");

        dBypassBtn.setToggleState(delay.getBool("bypass", dBypassBtn.getToggleState()), juce::sendNotification);
        dTimeSlider.setValue(delay.getFloat("time", (float)dTimeSlider.getValue()), juce::sendNotification);
        dFbSlider.setValue(delay.getFloat("fb", (float)dFbSlider.getValue()), juce::sendNotification);
        dMixSlider.setValue(delay.getFloat("mix", (float)dMixSlider.getValue()), juce::sendNotification);
    }

    {
        auto reverb = reader.child("reverb");

        rBypassBtn.setToggleState(reverb.getBool("bypass", rBypassBtn.getToggleState()), juce::sendNotification);
        rSizeSlider.setValue(reverb.getFloat("size", (float)rSizeSlider.getValue()), juce::sendNotification);
        rDampSlider.setValue(reverb.getFloat("damp", (float)rDampSlider.getValue()), juce::sendNotification);
        rMixSlider.setValue(reverb.getFloat("mix", (float)rMixSlider.getValue()), juce::sendNotification);
    }

    {
        auto filter = reader.child("filter");

        flBypassBtn.setToggleState(filter.getBool("bypass", flBypassBtn.getToggleState()), juce::sendNotification);
        flTypeSelector.setSelectedItemIndex(filter.getInt("type", flTypeSelector.getSelectedItemIndex()), juce::sendNotification);
        flFreqSlider.setValue(filter.getFloat("freq", (float)flFreqSlider.getValue()), juce::sendNotification);
        flQSlider.setValue(filter.getFloat("q", (float)flQSlider.getValue()), juce::sendNotification);
        flMixSlider.setValue(filter.getFloat("mix", (float)flMixSlider.getValue()), juce::sendNotification);
    }

    {
        auto eq3band = reader.child("eq3band");

        eq3bBypassBtn.setToggleState(eq3band.getBool("bypass", eq3bBypassBtn.getToggleState()), juce::sendNotification);
        eq3bLowGainDbSlider.setValue(eq3band.getFloat("lowGainDb", (float)eq3bLowGainDbSlider.getValue()), juce::sendNotification);
        eq3bMidFreqSlider.setValue(eq3band.getFloat("midFreq", (float)eq3bMidFreqSlider.getValue()), juce::sendNotification);
        eq3bMidGainDbSlider.setValue(eq3band.getFloat("midGainDb", (float)eq3bMidGainDbSlider.getValue()), juce::sendNotification);
        eq3bHighGainDbSlider.setValue(eq3band.getFloat("highGainDb", (float)eq3bHighGainDbSlider.getValue()), juce::sendNotification);
        eq3bMixSlider.setValue(eq3band.getFloat("mix", (float)eq3bMixSlider.getValue()), juce::sendNotification);
    }

    {
        auto sfcEcho = reader.child("sfcEcho");

        sfceBypassBtn.setToggleState(sfcEcho.getBool("bypass", sfceBypassBtn.getToggleState()), juce::sendNotification);
        sfceTimeSlider.setValue(sfcEcho.getFloat("time", (float)sfceTimeSlider.getValue()), juce::sendNotification);
        sfceFbSlider.setValue(sfcEcho.getFloat("fb", (float)sfceFbSlider.getValue()), juce::sendNotification);
        sfceFirCoef0Slider.setValue(sfcEcho.getFloat("firCoef0", (float)sfceFirCoef0Slider.getValue()), juce::sendNotification);
        sfceFirCoef1Slider.setValue(sfcEcho.getFloat("firCoef1", (float)sfceFirCoef1Slider.getValue()), juce::sendNotification);
        sfceFirCoef2Slider.setValue(sfcEcho.getFloat("firCoef2", (float)sfceFirCoef2Slider.getValue()), juce::sendNotification);
        sfceFirCoef3Slider.setValue(sfcEcho.getFloat("firCoef3", (float)sfceFirCoef3Slider.getValue()), juce::sendNotification);
        sfceFirCoef4Slider.setValue(sfcEcho.getFloat("firCoef4", (float)sfceFirCoef4Slider.getValue()), juce::sendNotification);
        sfceFirCoef5Slider.setValue(sfcEcho.getFloat("firCoef5", (float)sfceFirCoef5Slider.getValue()), juce::sendNotification);
        sfceFirCoef6Slider.setValue(sfcEcho.getFloat("firCoef6", (float)sfceFirCoef6Slider.getValue()), juce::sendNotification);
        sfceFirCoef7Slider.setValue(sfcEcho.getFloat("firCoef7", (float)sfceFirCoef7Slider.getValue()), juce::sendNotification);
        sfceMixSlider.setValue(sfcEcho.getFloat("mix", (float)sfceMixSlider.getValue()), juce::sendNotification);
    }

    // 変調を動かす鍵盤の割り当て。音源のプラグインで読んだときは、
    // このまとまりが無いものとして飛ばされる。
    GuiFxKeyAssign::readParams(ctx.apvts, reader);
}

// FX のパラメータを初期値へ戻す。
//
// 接頭辞で選ぶので、FX_ で始まるものだけが対象になる。順番は
// パラメータではないので、ここでは戻らない。
void GuiFx::initParams()
{
    pluginOf(ctx).initParams(FxPrKey::prefix + "_");
}

void GuiFx::bypassHiddenCategories()
{
    // いま隠れている枠だけを切る。出したままの枠は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) wtAmpModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod)) wtModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Lfo)) lfoComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::MulDet)) mulDetuneComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Unison)) unisonComponent.setCategoryBypassed(true);

    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapSeq)) {
        tapAmpSeq.setCategoryBypassed(true);
        tapPitchSeq.setCategoryBypassed(true);
    }
}

void GuiFx::openEnabledCategories()
{
    // 効いている枠を開く。札を持たない枠は触らない。
    if (ampEnvComponent.hasBypassSwitch() && !ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(true);
    if (ssgHwEnvComponent.hasBypassSwitch() && !ssgHwEnvComponent.isCategoryBypassed()) ssgHwEnvComponent.setCategoryOpen(true);
    if (wtAmpModComponent.hasBypassSwitch() && !wtAmpModComponent.isCategoryBypassed()) wtAmpModComponent.setCategoryOpen(true);
    if (ssgSwEnv256Component.hasBypassSwitch() && !ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(true);
    if (pitchEnvComponent.hasBypassSwitch() && !pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(true);
    if (ssgHwPEnvComponent.hasBypassSwitch() && !ssgHwPEnvComponent.isCategoryBypassed()) ssgHwPEnvComponent.setCategoryOpen(true);
    if (ssgSwPEnv256Component.hasBypassSwitch() && !ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(true);
    if (wtModComponent.hasBypassSwitch() && !wtModComponent.isCategoryBypassed()) wtModComponent.setCategoryOpen(true);
    if (lfoComponent.hasBypassSwitch() && !lfoComponent.isCategoryBypassed()) lfoComponent.setCategoryOpen(true);
    if (mulDetuneComponent.hasBypassSwitch() && !mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(true);
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);
}

void GuiFx::closeBypassedCategories()
{
    // 切ってある枠を閉じる。札を持たない枠は触らない。
    if (ampEnvComponent.hasBypassSwitch() && ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(false);
    if (ssgHwEnvComponent.hasBypassSwitch() && ssgHwEnvComponent.isCategoryBypassed()) ssgHwEnvComponent.setCategoryOpen(false);
    if (wtAmpModComponent.hasBypassSwitch() && wtAmpModComponent.isCategoryBypassed()) wtAmpModComponent.setCategoryOpen(false);
    if (ssgSwEnv256Component.hasBypassSwitch() && ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(false);
    if (pitchEnvComponent.hasBypassSwitch() && pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(false);
    if (ssgHwPEnvComponent.hasBypassSwitch() && ssgHwPEnvComponent.isCategoryBypassed()) ssgHwPEnvComponent.setCategoryOpen(false);
    if (ssgSwPEnv256Component.hasBypassSwitch() && ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(false);
    if (wtModComponent.hasBypassSwitch() && wtModComponent.isCategoryBypassed()) wtModComponent.setCategoryOpen(false);
    if (lfoComponent.hasBypassSwitch() && lfoComponent.isCategoryBypassed()) lfoComponent.setCategoryOpen(false);
    if (mulDetuneComponent.hasBypassSwitch() && mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(false);
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);
}

void GuiFx::timerCallback()
{
    updateKeyAssignTitles();
}

void GuiFx::updateKeyAssignTitles()
{
    namespace KA = ModPrKey::KeyAssign;

    const bool custom = keyAssign.isCustom();
    const uint32_t held = custom ? pluginOf(ctx).getModHeldTargets() : 0u;

    auto isHeld = [held](std::initializer_list<KA::Target> targets) {
        for (auto t : targets)
        {
            if ((held & (1u << (unsigned)t)) != 0) return true;
        }

        return false;
        };

    // 1 つの枠に対象が 2 つある (LFO の AM / PM、UNISON とアルペジオ) ときは、
    // どちらかの鍵盤が押されていれば明るくする。
    const std::array<std::pair<GuiScrollGroup*, bool>, 13> groups = { {
        { &modAmpEnvGroup, isHeld({ KA::AmpEnv }) },
        { &modSsgHwEnvGroup, isHeld({ KA::SsgHwEnv }) },
        { &modWtAmpModGroup, isHeld({ KA::WtAmpMod }) },
        { &modSsgSwEnv256Group, isHeld({ KA::SsgSwEnv256 }) },
        { &modTapAmpGroup, isHeld({ KA::TapAmp }) },
        { &modLfoGroup, isHeld({ KA::LfoAm, KA::LfoPm }) },
        { &modPitchEnvGroup, isHeld({ KA::PitchEnv }) },
        { &modSsgHwPEnvGroup, isHeld({ KA::SsgHwPEnv }) },
        { &modSsgSwPEnv256Group, isHeld({ KA::SsgSwPEnv256 }) },
        { &modTapPitchGroup, isHeld({ KA::TapPitch }) },
        { &modWtModGroup, isHeld({ KA::WtMod }) },
        { &modMulDetuneGroup, isHeld({ KA::MulDet }) },
        { &modUnisonGroup, isHeld({ KA::Unison, KA::Arpeggio }) },
    } };

    for (auto& [group, lit] : groups)
    {
        group->setTitleIdle(custom && !lit);
    }
}
