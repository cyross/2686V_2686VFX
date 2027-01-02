#include "Shared/Core/Editor/EditorGuiValues.h"
#include "Shared/Core/Editor/EditorGuiText.h"
#include "./GuiWtPlus.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat wtPlusFormat{ "wtPlus", 1 };
	const Io::ParamFormat qualityFormat{ "quality", 1 };
}

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/WtPlus/ProcessorWtPlusKeys.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiWtPlusValues.h"
#include "Shared/Gui/Const/GuiWtPlusText.h"
#include "../../Core/Gui/GuiPluginContext.h"

// MODULATION の変調波形。実機 FDS は 32 段の階段状。
static std::vector<SelectItem> wtPlusModShapeItems = {
    {.name = "0: Sine",            .value = 1 },
    {.name = "1: FDS Triangle",    .value = 2 },
    {.name = "2: FDS Saw",         .value = 3 },
    {.name = "3: FDS Reset",       .value = 4 },
    {.name = "4: FDS Pulse",       .value = 5 },
    {.name = "5: WS Sweep Up",     .value = 6 },
    {.name = "6: WS Sweep Down",   .value = 7 },
    {.name = "7: PCE Wave",    .value = 8 },
};

// 言語で名前が変わるので、静的な置き場には持たない。プログラムが
// 始まる前に作ると、言語が決まる前の文字列で固まってしまう。
static std::vector<SelectItem> wtPlusStepsItems()
{
    return {
        {.name = I18n::pick(u8"段階なし", u8"No steps"),           .value =  1 },
        {.name = I18n::pick(u8" 16段階(  7 /   8)", u8" 16 steps (  7 /   8)"), .value =  2 },
        {.name = I18n::pick(u8" 32段階( 15 /  16)", u8" 32 steps ( 15 /  16)"), .value =  3 },
        {.name = I18n::pick(u8" 64段階( 31 /  32)", u8" 64 steps ( 31 /  32)"), .value =  4 },
        {.name = I18n::pick(u8"128段階( 63 /  64)", u8"128 steps ( 63 /  64)"), .value =  5 },
        {.name = I18n::pick(u8"256段階(127 / 128)", u8"256 steps (127 / 128)"), .value =  6 },
        {.name = I18n::pick(u8" 16段階(  8 /   7)", u8" 16 steps (  8 /   7)"), .value =  7 },
        {.name = I18n::pick(u8" 32段階( 16 /  15)", u8" 32 steps ( 16 /  15)"), .value =  8 },
        {.name = I18n::pick(u8" 64段階( 32 /  31)", u8" 64 steps ( 32 /  31)"), .value =  9 },
        {.name = I18n::pick(u8"128段階( 64 /  63)", u8"128 steps ( 64 /  63)"), .value = 10 },
        {.name = I18n::pick(u8"256段階(128 / 127)", u8"256 steps (128 / 127)"), .value = 11 },
    };
}


// TARGET を鍵で動かす。中身は GuiBase の共通の手続きへ預けてある。
bool GuiWtPlus::keyPressed(const juce::KeyPress& key)
{
    return moveTargetByKey(slotTarget, key, false);
}
void GuiWtPlus::setup() {
    juce::String code = WtPlusPrKey::prefix;
    int tabOrder = 1;

    p_curveCore = pluginOf(ctx).getCurveCore();

    mainGroup.setup(*this, WtPlusGuiText::Group::mainGroup);
    waveGroup.setup(*this, WtPlusGuiText::Group::waveGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    fixComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, "-> 2K", 2000);

    // ==========================================================
    // WAVE
    // ==========================================================
    waveCat.setupHwCategory({ .parent = waveGroup.contentCanvas, .title = WtPlusGuiText::Category::wave, .detailVisible = true, .enableChangeDetailVisible = true });

    slotSlider.setup({ .parent = waveGroup.contentCanvas, .id = code + CPK::Wt::slot, .title = WtPlusGuiText::Wt::slot, .isReset = true });
    slotSlider.setWantsKeyboardFocus(true);
    slotSlider.setExplicitFocusOrder(++tabOrder);

    // どのスロットが鳴っているのかは、並べた波形のほうにも印を付ける。
    slotSlider.onValueChange = [this] {
        this->slotPreviews.setActive((int)this->slotSlider.getValue());
        this->slotName.setIndex((int)this->slotSlider.getValue());
    };

    slotName.setup(waveGroup.contentCanvas, NameLabel::wtPlusSlots(), false, tabOrder);
    slotName.setIndex((int)slotSlider.getValue());

    interpolateButton.setup({ .parent = waveGroup.contentCanvas, .id = code + CPK::Wt::interpolate, .title = WtPlusGuiText::Wt::interpolate, .isReset = true, .isResized = true });
    interpolateButton.setWantsKeyboardFocus(true);
    interpolateButton.setExplicitFocusOrder(++tabOrder);

    stepsSelector.setup({ .parent = waveGroup.contentCanvas, .id = code + CPK::Wt::steps, .title = WtPlusGuiText::Wt::steps, .items = wtPlusStepsItems(), .isReset = true, .isResized = true });
    stepsSelector.setWantsKeyboardFocus(true);
    stepsSelector.setExplicitFocusOrder(++tabOrder);

    // ==========================================================
    // WAVE MEMORY (32 スロット)
    // ==========================================================
    optionalCat.setupHwCategory({ .parent = waveGroup.contentCanvas, .title = WtPlusGuiText::Category::optional, .detailVisible = true, .enableChangeDetailVisible = true });

    speedSlider.setup(GuiSlider::Config{ .parent = waveGroup.contentCanvas, .id = code + CPK::Wt::slot + juce::String(0) + CPK::speed, .title = "SPEED", .isReset = true });
    speedSlider.setWantsKeyboardFocus(true);
    speedSlider.setExplicitFocusOrder(++tabOrder);

    // ホールドと部分再生。止まったときの値は音量の倍率。
    waveHold.setupComponent(waveGroup.contentCanvas, code + CPK::Wt::slot + juce::String(0), tabOrder, WaveHoldUnit::Level);

    optSpeedSeparator.setupComponent(waveGroup.contentCanvas);

    slotsCat.setupHwCategory({ .parent = waveGroup.contentCanvas, .title = WtPlusGuiText::Category::slots, .detailVisible = true, .enableChangeDetailVisible = true });

    // 並びは 対象 → 読み込み / 名前 / 消去 → 各スロットの波形。
    slotTarget.setup({ .parent = waveGroup.contentCanvas, .title = "TARGET", .isReset = false });
    slotTarget.setRange(0.0, (double)(Global::WtPlus::slots - 1), 1.0);
    slotTarget.setNumDecimalPlacesToDisplay(0);
    slotTarget.setWantsKeyboardFocus(true);
    slotTarget.setExplicitFocusOrder(++tabOrder);
    slotTarget.onValueChange = [this] { applySlotTarget(); };

    slotTargetName.setup(waveGroup.contentCanvas, NameLabel::wtPlusSlots(), false, tabOrder);

    slotWtBtn.setup({ .parent = waveGroup.contentCanvas, .title = WtPlusGuiText::Wt::Slots::wt, .bgColor = GuiColor::WaveFile::LoadWtBg, .isReset = false, .isResized = true});
    slotWtBtn.setWantsKeyboardFocus(true);
    slotWtBtn.setExplicitFocusOrder(++tabOrder);
    slotWtBtn.onClick = [this] { importSlotWave(targetSlot(), false); };

    slotWt2Btn.setup({ .parent = waveGroup.contentCanvas, .title = WtPlusGuiText::Wt::Slots::wt2, .bgColor = GuiColor::WaveFile::LoadWt2Bg, .isReset = false, .isResized = true });
    slotWt2Btn.setWantsKeyboardFocus(true);
    slotWt2Btn.setExplicitFocusOrder(++tabOrder);
    slotWt2Btn.onClick = [this] { importSlotWave(targetSlot(), true); };

    slotClearBtn.setup({ .parent = waveGroup.contentCanvas, .title = WtPlusGuiText::Wt::Slots::clear, .textColor = GuiColor::Button::ClearText, .bgColor = GuiColor::Button::ClearBg, .isReset = false, .isResized = true });
    slotClearBtn.setWantsKeyboardFocus(true);
    slotClearBtn.setExplicitFocusOrder(++tabOrder);
    slotClearBtn.onClick = [this] { clearSlotWave(targetSlot()); };

    slotFileNameLabel.setup({ .parent = waveGroup.contentCanvas, .title = Io::empty });

    // 区分を右クリックで写すとき、この素材も一緒に写す (持ち主は区分のパラメータから決まる)
    slotFileNameLabel.getProperties().set(ParamEdit::Property::assetPrefix, ParamEdit::Property::sameOwner);

    // 32 個あるので 1 行 3 個では縦に伸びすぎる。8 個ずつ 4 行に収める。
    slotPreviews.setup(waveGroup.contentCanvas, GuiColor::WavePreview::WaveMemory, Global::WtPlus::slots, 8);
    slotPreviews.useNameLabels(NameLabel::wtPlusSlots());

    // プレビューのスロットを押すと、そのスロットを TARGET にする (4.5.0)
    slotPreviews.setOnSlotClicked([this](int slot) {
        if (slotTarget.isEnabled()) slotTarget.setValue(slot, juce::sendNotificationSync);
    });

    for (int i = 0; i < Global::WtPlus::slots; ++i) updateSlotPreview(i);

    applySlotTarget();

    slotPreviews.setActive((int)slotSlider.getValue());

    // ==========================================================
    // MODULATION
    // ==========================================================
    // 波形メモリのチャンネル自身の機能なのでハード扱いにする
    modComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, GuiColor::Category::HwBg);
    ampModComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    // ==========================================================
    // 共通コンポーネント
    // ==========================================================
    qualityComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    ampEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    pitchEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::pitchAdsr + CPK::bypass, WtPlusGuiText::PitchAdsr::bypass);


    ssgSwEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwEnv256 + CPK::bypass, WtPlusGuiText::SsgSwEnv256::bypass);

    ssgSwPEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwPEnv256 + CPK::bypass, WtPlusGuiText::SsgSwPEnv256::bypass);

    mulDetuneComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    lfoComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    ssgHwEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgHwPEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    unisonComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    midiComponent.setupComponent(mainGroup.contentCanvas, tabOrder);

    // EDIT。Level -> All Ch などは UTILITY からここへ移した
    editComponent.setupComponent({
        .parent = mainGroup.contentCanvas,
        .code = code,
        .onDuplicateTargets = [this] { openTargetsDialog(GuiTargetsDialog::Mode::Duplicate); },
        .onClearTargets = [this] { openTargetsDialog(GuiTargetsDialog::Mode::Clear); },
        .setMovedVisible = [this](bool visible) {
            broadcastLevelButton.setVisible(visible);
            },
        .layoutMoved = [this](juce::Rectangle<int>& r) {
            layoutMain({ .mainRect = r, .component = &broadcastLevelButton });
            },
        }, tabOrder);

    // ==========================================================
    // UTILITY
    // ==========================================================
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

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = WtPlusGuiText::Category::util, .enableChangeDetailVisible = true });
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    // 音声・波形ファイルの場所をどこからの相対で書くか (環境設定)
    pathRoot.setupComponent(mainGroup.contentCanvas, tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = WtPlusGuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    ieLfo.setupComponentFor(mainGroup.contentCanvas, tabOrder, "LFO", lfoComponent);
    ieDetune.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Detune", mulDetuneComponent);
    ieAmpEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Env", ampEnvComponent);
    iePitchEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Pitch Env", pitchEnvComponent);
    ieSsgHwEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW Env", ssgHwEnv);
    ieSsgHwPEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv", ssgHwPEnv);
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

    setupGraph();
    updateGraph();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiWtPlus::layout(juce::Rectangle<int> content) {
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(WtPlusGuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);

    auto mmRect = mainArea.reduced(WtPlusGuiValue::Group::Padding::width, WtPlusGuiValue::Group::Padding::height);
    mmRect.removeFromTop(WtPlusGuiValue::Group::TitlePaddingTop);

    presetName.layoutComponent(mmRect);

    // グラフ用の区画を確保
    layoutGraph(mmRect);
    updateGraph();

    mainGroup.setViewportCustomBounds(mmRect.translated(-mainArea.getX(), -mainArea.getY()));

    // キャンバスの中身のレイアウトは常に Y=0 からスタートさせる。
    // 32 スロットぶんの行を積むので、高さは多めに取っておく。
    juce::Rectangle<int> mRect(0, 0, mainGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    levelComponent.layoutComponent(mRect);

    // [[AMP ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool ampOpen = layoutMajorCategory(ampMajorCat, mRect,
        pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256));

    ampEnvComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv));
    ampEnvComponent.layoutComponent(mRect);
    ampModComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod));
    ampModComponent.layoutComponent(mRect);
    ssgHwEnv.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv));
    ssgHwEnv.layoutComponent(mRect);
    ssgSwEnv256Component.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256));
    ssgSwEnv256Component.layoutComponent(mRect);

    ampMajorCat.endMajor(mRect);

    // [[PITCH ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool pitchOpen = layoutMajorCategory(pitchMajorCat, mRect, true);

    modComponent.setCategoryVisible(pitchOpen);
    modComponent.layoutComponent(mRect);
    pitchEnvComponent.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv));
    pitchEnvComponent.layoutComponent(mRect);
    ssgHwPEnv.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv));
    ssgHwPEnv.layoutComponent(mRect);
    ssgSwPEnv256Component.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256));
    ssgSwPEnv256Component.layoutComponent(mRect);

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

    lfoComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Lfo));
    lfoComponent.layoutComponent(mRect);

    mulDetuneComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::MulDet));
    mulDetuneComponent.layoutComponent(mRect);

    fixComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Fix));
    fixComponent.layoutComponent(mRect);

    unisonComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Unison));
    unisonComponent.layoutComponent(mRect);

    qualityComponent.layoutComponent(mRect);

    midiComponent.layoutComponent(mRect);

    editComponent.layoutComponent(mRect);

    layoutUtilityCat(mRect);

    int usedHeight = CoreGuiValue::Canvas::layoutHeight - mRect.getHeight();

    mainGroup.setContentHeight(usedHeight + 20);

    // ==========================================================
    // 波形メモリ設定グループ
    // ==========================================================
    auto waveArea = pageArea.removeFromLeft(WtPlusGuiValue::WaveGroupWidth);
    waveArea.removeFromBottom(40);
    waveGroup.setBounds(waveArea);

    // TARGET の複写・消去のダイアログは、この枠の右の空きへ出す。
    // WAVE MEMORY や FORM を見ながら選べるように。空きが狭ければメインの枠の上
    {
        auto rest = pageArea.withTrimmedLeft(10).withTrimmedRight(10);

        targetsDialogArea = rest.getWidth() >= 300 ? rest.withTop(waveArea.getY()).withBottom(waveArea.getBottom())
                                                   : mainGroup.getBounds();
    }

    auto wgRect = waveArea.reduced(WtPlusGuiValue::Group::Padding::width, WtPlusGuiValue::Group::Padding::height);
    wgRect.removeFromTop(WtPlusGuiValue::Group::TitlePaddingTop);

    waveGroup.setViewportCustomBounds(wgRect.translated(-waveArea.getX(), -waveArea.getY()));

    // 32 行ぶん積むので、キャンバスは高めに取ってから実使用ぶんへ縮める
    juce::Rectangle<int> wRect(0, 0, waveGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    layoutWaveCat(wRect);

    layoutSlotsCat(wRect);

    layoutOptionalCat(wRect);

    int waveUsedHeight = CoreGuiValue::Canvas::layoutHeight - wRect.getHeight();

    waveGroup.setContentHeight(waveUsedHeight + 20);
}

void GuiWtPlus::layoutWaveCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &waveCat });

    bool visible = waveCat.isDetailVisible();

    slotSlider.setVisibleWithLabel(visible);
    slotName.setVisible(visible);
    interpolateButton.setVisible(visible);
    stepsSelector.setVisibleWithLabel(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &slotSlider.label, .component = &slotSlider });
        layoutMain({ .mainRect = rect, .component = &slotName });
        layoutMain({ .mainRect = rect, .component = &interpolateButton });
        layoutMain({ .mainRect = rect, .label = &stepsSelector.label, .component = &stepsSelector, });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// OPTIONAL。区分そのものを v3.3.0 で足した。
//
// いまは再生速度だけだが、この先もここへ足していく。
void GuiWtPlus::layoutOptionalCat(juce::Rectangle<int>& rect) {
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

void GuiWtPlus::layoutSlotsCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &slotsCat });

    bool visible = slotsCat.isDetailVisible();

    slotTarget.setVisibleWithLabel(visible);
    slotTargetName.setVisible(visible);
    slotWtBtn.setVisible(visible);
    slotWt2Btn.setVisible(visible);
    slotClearBtn.setVisible(visible);
    slotFileNameLabel.setVisible(visible);
    slotPreviews.setVisible(visible);

    if (visible)
    {
        // 対象を選ぶつまみ、1 組のボタン、そして波形をまとめた区画の順に置く。
        layoutMain({ .mainRect = rect, .label = &slotTarget.label, .component = &slotTarget });
        layoutMain({ .mainRect = rect, .component = &slotTargetName });

        auto rowArea = rect.removeFromTop(CoreGuiValue::MainGroup::Row::height);

        layoutMainWtFiles({ .rect = rowArea,
                            .loadWtBtn = &slotWtBtn,
                            .loadWt2Btn = &slotWt2Btn,
                            .fileNameLabel = &slotFileNameLabel,
                            .clearBtn = &slotClearBtn });

        rect.removeFromTop(WtPlusGuiValue::Slots::gap);

        slotPreviews.setBounds(rect.removeFromTop(slotPreviews.getNaturalHeight()));

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiWtPlus::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool chIeShown = visible && chIeToggle.isShown();
    chIeToggle.setVisible(visible);

    pathRoot.setVisible(visible);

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
        pathRoot.layoutComponent(rect);


        // 出し入れのボタンは中身の上
        chIeToggle.layoutComponent(rect);

        if (chIeShown) {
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

void GuiWtPlus::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

void GuiWtPlus::initParams()
{
    pluginOf(ctx).initParams("WTPLUS_");
}

void GuiWtPlus::setupGraph()
{
    addAndMakeVisible(&graph);

    // 4.0.0: 横方向の拡大 (x1〜x32、ホイール、右ボタンで送る)
    graph.setZoomable(true);

    graphBtnAmp.setup({ .parent = *this, .title = "AMP", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnAmp.setToggleState(true, juce::dontSendNotification);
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
        if (this->isUpdatingGraph) return;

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

void GuiWtPlus::setGraphMode(GraphMode mode)
{
    currentGraphMode = mode;

    graphBtnAmp.setToggleState(mode == GraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GraphMode::ParamEnv256, juce::dontSendNotification);

    updateGraph();
}

void GuiWtPlus::layoutGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(WtPlusGuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    graphSeparator.layoutComponentBottom(mainArea);

    auto btnArea = mainArea.removeFromBottom(WtPlusGuiValue::MainGroup::Graph::ButtonHeight);
    int btnWidth = btnArea.getWidth() / 5;

    graphBtnAmp.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnPitch.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnSsg256.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnSsgP256.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnParam.setBounds(btnArea);

    graph.setBounds(mainArea);
}

void GuiWtPlus::updateGraph()
{
    GraphMode mode = currentGraphMode;

    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    bool isCurveMode = pluginOf(ctx).prCurve.getEnable();

    if (mode == GraphMode::Pitch) {
        pitchEnvComponent.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    else if (mode == GraphMode::SsgSw256) {
        ssgSwEnv256Component.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    else if (mode == GraphMode::SsgSwP256) {
        ssgSwPEnv256Component.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // PARAM ENV[256] (4.3.0)
    // =============================================================
    else if (mode == GraphMode::ParamEnv256) {
        paramEnv.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    else {
        ampEnvComponent.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
}

void GuiWtPlus::setLevel(float level) {
    levelComponent.setLevel(level);
}

// ==============================================================================
// 波形メモリスロットのロード / クリア
// ==============================================================================
// 波形データそのものはプロセッサが所有し、state には相対パスが保存される。
// ここでは読み込み指示とファイル名表示だけを扱う。
void GuiWtPlus::importSlotWave(int slot, bool isWt2)
{
    juce::File defaultDir(pluginOf(ctx).defaultWavetableDir);
    if (!defaultDir.isDirectory()) {
        defaultDir = pluginOf(ctx).getPluginDirectory();
    }

    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    editorOf(ctx).openWaveBrowser(
        { isWt2 ? EditorGuiText::ParamBrowser::waveWt2
                : EditorGuiText::ParamBrowser::waveWt },
        [this, slot, isWt2](const juce::File& file) {
            if (!file.existsAsFile()) return;

            // 出すのは対象のスロットのときだけ。
            if (slot == targetSlot()) slotFileNameLabel.setText("Loading...", juce::dontSendNotification);

            // 発火するころには画面が消えているかもしれないので、弱い参照で見張る。
            juce::Component::SafePointer<std::remove_pointer_t<decltype(this)>> safe(this);

            juce::Timer::callAfterDelay(50, [this, safe, slot, file]()
                {
                    // 画面が閉じられていたら何もしない。callAfterDelay は取り消せず、
                    // メッセージが詰まっていれば 50ms よりずっと遅れて発火する。
                    if (safe == nullptr) return;

                    const auto labels = NameLabel::wtPlusSlots();
                    const auto oldLabel = NameLabel::get(ctx, labels, slot);

                    pluginOf(ctx).loadWtPlusWaveFile(slot, file);

                    updateSlotFileName(slot);

                    NameLabel::afterLoad(ctx, *this, labels, slot, oldLabel);
                });
        }
    );
}

void GuiWtPlus::clearSlotWave(int slot)
{
    pluginOf(ctx).unloadWtPlusWaveFile(slot);

    updateSlotFileName(slot);
}

// 読み込んだ波形を折れ線にする。
// プロセッサ側が持っているデータは読み込み時に 256 点の階段へ
// 展開済みなので、そのまま渡せる。
void GuiWtPlus::updateSlotPreview(int slot)
{
    if (slot < 0 || slot >= Global::WtPlus::slots) return;

    const auto& wave = pluginOf(ctx).wtPlusWaves[slot];

    if (wave.data.empty()) {
        slotPreviews.setPoints(slot, {});

        return;
    }

    // 波形は -1.0〜1.0 の両振り
    slotPreviews.setPoints(slot, wave.data);
}

void GuiWtPlus::rebindOptional()
{
    const juce::String slotPrefix = WtPlusPrKey::prefix + CPK::Wt::slot + juce::String(targetSlot());

    speedSlider.rebind(slotPrefix + CPK::speed);
    waveHold.rebind(slotPrefix);
}

void GuiWtPlus::applySlotTarget()
{
    const int slot = targetSlot();

    slotPreviews.setSelected(slot);
    slotTargetName.setIndex(slot);

    updateSlotFileName(slot);

    // OPTIONAL の値もこのスロットのものへ切り替える
    rebindOptional();
}

void GuiWtPlus::updateSlotFileName(int slot)
{
    if (slot < 0 || slot >= Global::WtPlus::slots) return;

    juce::String path = pluginOf(ctx).wtPlusWavePaths[slot];
    juce::String name = path.isEmpty() ? Io::empty : juce::File(path).getFileName();

    // 名前を出すのは対象のスロットだけ。他は並べた波形のほうで分かる。
    if (slot == targetSlot()) {
        slotFileNameLabel.setText(juce::String(slot).paddedLeft('0', 2) + ": " + name,
            juce::dontSendNotification);
    }

    // 名前とプレビューは常に同じ波形を指していてほしいので、ここで揃える
    updateSlotPreview(slot);
}

void GuiWtPlus::refreshSlots()
{
    for (int i = 0; i < Global::WtPlus::slots; ++i) updateSlotPreview(i);

    updateSlotFileName(targetSlot());
}

// ==============================================================================
// チャンネルパラメータの入出力
// ==============================================================================
void GuiWtPlus::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiWtPlus::applyQualityParamFile(const juce::File& file)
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
}

void GuiWtPlus::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality }, Io::Extension::QualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiWtPlus::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(qualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiWtPlus::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "WT+" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiWtPlus::applyChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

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

        Io::ParamWriter writer(wtPlusFormat);

        presetName.clearCategoryLabels();
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, wtPlusFormat);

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
    // OPTIONAL はスロットごとに持つ。画面へ出ているのは TARGET で
    // 選んだ 1 組だけなので、32 組ぶんをパラメータへ直に入れる。
    for (int i = 0; i < Global::WtPlus::slots; ++i) {
        const juce::String slotPrefix = WtPlusPrKey::prefix + CPK::Wt::slot + juce::String(i);

        auto r = reader->child("slot" + juce::String(i));

        setParamValue(slotPrefix + CPK::speed,
            r.getFloat("speed", getParamValue(slotPrefix + CPK::speed)));

        waveHold.readParamsFor(slotPrefix, r);

        // 読み込んだ波形の場所 (3.6.3 から)。無いファイルでは今の波形のまま。
        // 空なら外す。見つからないものは、今の波形のまま残す。
        if (r.keys().contains("waveFile")) {
            const auto text = r.getString("waveFile");

            if (!Io::isFileName(text)) {
                pluginOf(ctx).unloadWtPlusWaveFile(i);
            }
            else {
                const auto file = pluginOf(ctx).fromStoredPath(text, pluginOf(ctx).defaultWavetableDir);

                if (file.existsAsFile()) pluginOf(ctx).loadWtPlusWaveFile(i, file);
            }

            updateSlotFileName(i);
        }

        // 名前 (4.5.0)。無いファイルでは、読み込んだ波形のファイル名のまま
        NameLabel::read(ctx, r, NameLabel::wtPlusSlots(), i);
    }

    // Wave
    slotSlider.setValue(reader->getFloat("slot", (float)slotSlider.getValue()), juce::sendNotification);
    interpolateButton.setToggleState(reader->getBool("interpolate", interpolateButton.getToggleState()), juce::sendNotification);
    stepsSelector.setSelectedItemIndex(reader->getInt("steps", stepsSelector.getSelectedItemIndex()), juce::sendNotification);

    // Modulation
    modComponent.readParams(*reader, "wtMod");
    ampModComponent.readParams(*reader, "wtAmpMod");

    // Components
    fixComponent.readParams(*reader, "fix");
    ampEnvComponent.readParams(*reader, "ampEnv");
    pitchEnvComponent.readParams(*reader, "pitchEnv");
    ssgHwEnv.readParams(*reader, "ssgHwEnv");
    ssgHwPEnv.readParams(*reader, "ssgHwPEnv");
    ssgSwEnv256Component.readParams(*reader, "ssgSwEnv256");
    ssgSwPEnv256Component.readParams(*reader, "ssgSwPEnv256");
    mulDetuneComponent.readParams(*reader, "mulDetune");
    lfoComponent.readParams(*reader, "lfo");
    qualityComponent.readParams(*reader, "quality");
    unisonComponent.readParams(*reader, "unison");

    presetName.loadChannelLabel(file, &*reader);
}

void GuiWtPlus::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "WT+" }, Io::Extension::wtPlusParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiWtPlus::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(wtPlusFormat);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiWtPlus::setImportingChParams(juce::StringArray& lines, int& index) {
	if (lines.size() == 0) return;


	// Level
	levelComponent.setImportingParams(lines, index);

	// Wave
	slotSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
	interpolateButton.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
	stepsSelector.setSelectedItemIndex(lines[index++].getIntValue(), juce::sendNotification);

	// Modulation
	modComponent.setImportingBaseParams(lines, index);
	modComponent.setImportingShapeParam(lines, index);

	// Components
	fixComponent.setImportingParams(lines, index);
	ampEnvComponent.setImportingParams(lines, index);
	pitchEnvComponent.setImportingParams(lines, index);
	ssgHwEnv.setImportingParams(lines, index);
	ssgSwEnv256Component.setImportingParamsWithSixStep(lines, index);
	ssgSwPEnv256Component.setImportingParams(lines, index);
	mulDetuneComponent.setImportingParams(lines, index);
	lfoComponent.setImportingParams(lines, index);
	qualityComponent.setImportingParams(lines, index);
	unisonComponent.setImportingParams(lines, index);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiWtPlus::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);

	// Level
	levelComponent.writeParams(writer, "level");
	tapAmpSeq.writeParams(writer, "tapAmp");
	tapPitchSeq.writeParams(writer, "tapPitch");
	tapParamSeq.writeParams(writer, "tapParam");
	paramEnv.writeParams(writer, "paramEnv");
	// OPTIONAL はスロットごと
	for (int i = 0; i < Global::WtPlus::slots; ++i) {
		const juce::String slotPrefix = WtPlusPrKey::prefix + CPK::Wt::slot + juce::String(i);

		auto w = writer.child("slot" + juce::String(i));

		w.set("speed", getParamValue(slotPrefix + CPK::speed));

		waveHold.writeParamsFor(slotPrefix, w);

		// 読み込んだ波形の場所。基準は Io::PathRoot で選ぶ。
		w.set("waveFile", pluginOf(ctx).toStoredPath(pluginOf(ctx).wtPlusWavePaths[i],
			pluginOf(ctx).defaultWavetableDir, false));

		NameLabel::write(ctx, w, NameLabel::wtPlusSlots(), i);
	}

	// Wave
	writer.set("slot", (float)slotSlider.getValue());
	writer.set("interpolate", interpolateButton.getToggleState());
	writer.set("steps", stepsSelector.getSelectedItemIndex());

	// Modulation
	modComponent.writeParams(writer, "wtMod");
	ampModComponent.writeParams(writer, "wtAmpMod");

	// Components
	fixComponent.writeParams(writer, "fix");
	ampEnvComponent.writeParams(writer, "ampEnv");
	pitchEnvComponent.writeParams(writer, "pitchEnv");
	ssgHwEnv.writeParams(writer, "ssgHwEnv");
	ssgHwPEnv.writeParams(writer, "ssgHwPEnv");
	ssgSwEnv256Component.writeParams(writer, "ssgSwEnv256");
	ssgSwPEnv256Component.writeParams(writer, "ssgSwPEnv256");
	mulDetuneComponent.writeParams(writer, "mulDetune");
	lfoComponent.writeParams(writer, "lfo");
	qualityComponent.writeParams(writer, "quality");
	unisonComponent.writeParams(writer, "unison");


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiWtPlus::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 2) return;

	qualityComponent.setBit(lines[0].getIntValue());
	qualityComponent.setRate(lines[1].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiWtPlus::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("bit", qualityComponent.getBit());
	writer.set("rate", qualityComponent.getRate());


}

void GuiWtPlus::bypassHiddenCategories()
{
    // いま隠れている区分だけを切る。出したままの区分は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) ampModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Lfo)) lfoComponent.setCategoryBypassed(true);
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

void GuiWtPlus::openEnabledCategories()
{
    // 効いている区分を開く。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && !ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(true);
    if (ssgHwEnv.hasBypassSwitch() && !ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(true);
    if (ssgSwEnv256Component.hasBypassSwitch() && !ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(true);
    if (ampModComponent.hasBypassSwitch() && !ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(true);
    if (pitchEnvComponent.hasBypassSwitch() && !pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(true);
    if (ssgHwPEnv.hasBypassSwitch() && !ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(true);
    if (ssgSwPEnv256Component.hasBypassSwitch() && !ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(true);
    if (lfoComponent.hasBypassSwitch() && !lfoComponent.isCategoryBypassed()) lfoComponent.setCategoryOpen(true);
    if (mulDetuneComponent.hasBypassSwitch() && !mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(true);
    if (fixComponent.hasBypassSwitch() && !fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(true);
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);

    // 大区分は中の区分に合わせる。効いている区分があれば開く。
    if (anyCategoryEnabled(ampEnvComponent, ampModComponent, ssgHwEnv, ssgSwEnv256Component)) ampMajorCat.setDetailVisible(true);
    if (anyCategoryEnabled(modComponent, pitchEnvComponent, ssgHwPEnv, ssgSwPEnv256Component)) pitchMajorCat.setDetailVisible(true);
}

void GuiWtPlus::closeBypassedCategories()
{
    // 切ってある区分を閉じる。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(false);
    if (ssgHwEnv.hasBypassSwitch() && ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(false);
    if (ssgSwEnv256Component.hasBypassSwitch() && ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(false);
    if (ampModComponent.hasBypassSwitch() && ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(false);
    if (pitchEnvComponent.hasBypassSwitch() && pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(false);
    if (ssgHwPEnv.hasBypassSwitch() && ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(false);
    if (ssgSwPEnv256Component.hasBypassSwitch() && ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(false);
    if (lfoComponent.hasBypassSwitch() && lfoComponent.isCategoryBypassed()) lfoComponent.setCategoryOpen(false);
    if (mulDetuneComponent.hasBypassSwitch() && mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(false);
    if (fixComponent.hasBypassSwitch() && fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(false);
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);

    // 大区分は中の区分に合わせる。どれも切ってあれば閉じる。
    if (allCategoriesBypassed(ampEnvComponent, ampModComponent, ssgHwEnv, ssgSwEnv256Component)) ampMajorCat.setDetailVisible(false);
    if (allCategoriesBypassed(modComponent, pitchEnvComponent, ssgHwPEnv, ssgSwPEnv256Component)) pitchMajorCat.setDetailVisible(false);
}

// ==============================================================================
// 素材 (ParamEdit)
// ==============================================================================
// WT+ の素材は枠 (SLOT) ごとの波形ファイル。チャンネル全体のときは全部の枠
std::vector<ParamEdit::AssetSlot> GuiWtPlus::clipAssetSlots(const juce::String& prefix, bool wholeChannel)
{
    std::vector<ParamEdit::AssetSlot> slots;

    auto add = [&](int slot, const juce::String& key) {
        slots.push_back({ key,
            [this, slot] { return pluginOf(ctx).wtPlusWavePaths[(size_t)slot]; },
            [this, slot](const juce::File& file) {
                pluginOf(ctx).unloadWtPlusWaveFile(slot);

                if (file.existsAsFile()) pluginOf(ctx).loadWtPlusWaveFile(slot, file);

                updateSlotFileName(slot);
            } });
    };

    if (prefix == WtPlusPrKey::prefix && wholeChannel)
    {
        for (int i = 0; i < Global::WtPlus::slots; ++i) add(i, "SLOT" + juce::String(i) + ":wave");
    }

    const int slot = ParamEdit::unitIndexOf(prefix, WtPlusPrKey::prefix, "SLOT");

    if (slot >= 0 && slot < Global::WtPlus::slots) add(slot, "wave");

    return slots;
}

void GuiWtPlus::collectClipAssets(const juce::String& prefix, bool wholeChannel,
    std::map<juce::String, juce::String>& out)
{
    ParamEdit::collectAssets(clipAssetSlots(prefix, wholeChannel), out);
}

void GuiWtPlus::applyClipAssets(const juce::String& prefix, bool wholeChannel,
    const std::map<juce::String, juce::String>& assets, bool clearOthers)
{
    ParamEdit::applyAssets(clipAssetSlots(prefix, wholeChannel), assets, clearOthers);
}

// ==============================================================================
// Duplicate Targets / Clear Targets
// ==============================================================================
void GuiWtPlus::openTargetsDialog(GuiTargetsDialog::Mode mode)
{
    GuiTargetsDialog::Config config;

    config.mode = mode;
    config.count = Global::WtPlus::slots;
    config.current = targetSlot();
    config.firstNumber = 0;

    config.onDuplicate = [this](int from, const std::vector<int>& to, bool withParams) {
        ParamEdit::duplicateUnitTo(ctx, WtPlusPrKey::prefix, "SLOT", from, to, withParams);
    };

    config.onClear = [this](const std::vector<int>& targets) {
        ParamEdit::clearUnits(ctx, WtPlusPrKey::prefix, "SLOT", targets);
    };

    targetsDialog.open(*this, targetsDialogArea, config);
}
