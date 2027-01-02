#include "Shared/Core/Editor/EditorGuiValues.h"
#include "./GuiAdpcmPlus.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat adpcmPlusFormat{ "adpcmPlus", 1 };
	const Io::ParamFormat pcmPlayFormat{ "pcmPlay", 1 };
	const Io::ParamFormat pcmQualityFormat{ "pcmQuality", 1 };
	const Io::ParamFormat toneNoiseFormat{ "toneNoise", 1 };
}

#include "Shared/Gui/Components/WavePreview/WavePreviewSource.h"

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/AdpcmPlus/ProcessorAdpcmPlusKeys.h"
#include "Shared/Processor/AdpcmPlus/ProcessorAdpcmPlusValues.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiAdpcmPlusValues.h"
#include "Shared/Gui/Const/GuiAdpcmPlusText.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "../Adpcm/GuiAdpcmHelpers.h"
#include "../../Core/Gui/GuiPluginContext.h"


// TARGET を鍵で動かす。中身は GuiBase の共通の手続きへ預けてある。
bool GuiAdpcmPlus::keyPressed(const juce::KeyPress& key)
{
    return moveTargetByKey(slotTarget, key, false);
}
void GuiAdpcmPlus::setup()
{
    auto setupPanBtn = [this](juce::Component& parent, GuiTextButton& btn, const juce::String& text, int& tabOrder)
        {
            parent.addAndMakeVisible(btn);
            btn.setButtonText(text);
            btn.addListener(&editorOf(ctx));
            btn.setWantsKeyboardFocus(true);
            btn.setExplicitFocusOrder(++tabOrder);
        };

    const juce::String code = AdpcmPlusPrKey::prefix;

    // FORM・OPTIONAL・PAN は PCM ごとに持つ。組み立てのときは
    // 0 番で束ねておき、TARGET が動いたら張り直す。
    const juce::String slot0 = code + CPK::AdpcmPlus::slot + juce::String(0);
    int tabOrder = 1;

    p_curveCore = pluginOf(ctx).getCurveCore();

    mainGroup.setup(*this, AdpcmPlusGuiText::Group::mainGroup);
    pcmGroup.setup(*this, AdpcmPlusGuiText::Group::pcmGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    formCat.setupHwCategory({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::Category::form, .detailVisible = true, .enableChangeDetailVisible = true });

	qualityPcmComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    // 鳴らす PCM。オートメーションで振れる。
    slotSlider.setup({ .parent = pcmGroup.contentCanvas, .id = code + CPK::AdpcmPlus::slot, .title = AdpcmPlusGuiText::Adpcm::slot, .isReset = true });
    slotSlider.setWantsKeyboardFocus(true);
    slotSlider.setExplicitFocusOrder(++tabOrder);
    slotSlider.onValueChange = [this] {
        slotPreviews.setActive((int)slotSlider.getValue());
        slotName.setIndex((int)slotSlider.getValue());
    };

    slotName.setup(pcmGroup.contentCanvas, NameLabel::adpcmPlusSlots(), false, tabOrder);
    slotName.setIndex((int)slotSlider.getValue());

    // いま画面へ出す PCM。値の置き場所を切り替えるだけで、音には効かない。
    slotTarget.setup({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::Adpcm::target, .isReset = false });
    slotTarget.setRange(0.0, (double)(Global::AdpcmPlus::slots - 1), 1.0);
    slotTarget.setNumDecimalPlacesToDisplay(0);
    slotTarget.setWantsKeyboardFocus(true);
    slotTarget.setExplicitFocusOrder(++tabOrder);
    slotTarget.onValueChange = [this] { applySlotTarget(); };

    slotTargetName.setup(pcmGroup.contentCanvas, NameLabel::adpcmPlusSlots(), false, tabOrder);

    // 出力レベル
    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    toneSlider.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::Tn::tone, .title = AdpcmPlusGuiText::Adpcm::tone, .isReset = true });
    toneSlider.setWantsKeyboardFocus(true);
    toneSlider.setExplicitFocusOrder(++tabOrder);

    noiseSlider.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::Tn::noise, .title = AdpcmPlusGuiText::Adpcm::noise, .isReset = true });
    noiseSlider.setWantsKeyboardFocus(true);
    noiseSlider.setExplicitFocusOrder(++tabOrder);

    noiseFreqSlider.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::Tn::freq, .title = AdpcmPlusGuiText::Adpcm::noiseFreq, .isReset = true });
    noiseFreqSlider.setWantsKeyboardFocus(true);
    noiseFreqSlider.setExplicitFocusOrder(++tabOrder);

    // TONE / NOISE を実機の設定値で決める。NOISE の VALUE を入れると N.FREQ は止まる
    toneNoiseValue.setupComponent(pcmGroup.contentCanvas, slot0, tabOrder, &noiseFreqSlider);

    // 初期状態反映
    mixSlider.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::Tn::mix , .title = AdpcmPlusGuiText::Adpcm::mix, .isReset = true });
    mixSlider.setWantsKeyboardFocus(true);
    mixSlider.setExplicitFocusOrder(++tabOrder);

    mixSetTone.setup({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::Adpcm::toTone, .isReset = false, .isResized = false });
    mixSetTone.setWantsKeyboardFocus(true);
    mixSetTone.setExplicitFocusOrder(++tabOrder);
    mixSetTone.onClick = [this] { mixSlider.setValue(0.0, juce::sendNotification); };

    mixSetMix.setup({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::Adpcm::mix, .isReset = false, .isResized = false });
    mixSetMix.setWantsKeyboardFocus(true);
    mixSetMix.setExplicitFocusOrder(++tabOrder);
    mixSetMix.onClick = [this] { mixSlider.setValue(0.5, juce::sendNotification); };

    mixSetNoise.setup({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::Adpcm::toNoise, .isReset = false, .isResized = false });
    mixSetNoise.setWantsKeyboardFocus(true);
    mixSetNoise.setExplicitFocusOrder(++tabOrder);
    mixSetNoise.onClick = [this] { mixSlider.setValue(1.0, juce::sendNotification); };

    optionalCat.setupSwCategory({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::Category::optional, .detailVisible = true, .enableChangeDetailVisible = true });

    // ループトグルボタン
    loopButton.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::loop, .title = AdpcmPlusGuiText::Adpcm::loop, .isReset = true });
    loopButton.setWantsKeyboardFocus(true);
    loopButton.setExplicitFocusOrder(++tabOrder);

    loopPointEnableButton.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::lpEnable, .title = AdpcmPlusGuiText::Adpcm::loopPointEnable, .isReset = true });
    loopPointEnableButton.setWantsKeyboardFocus(true);
    loopPointEnableButton.setExplicitFocusOrder(++tabOrder);

    loopPointStartSlider.setup(GuiSlider::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::lpStart, .title = AdpcmPlusGuiText::Adpcm::loopPointStart, .isReset = true });
    loopPointStartSlider.setWantsKeyboardFocus(true);
    loopPointStartSlider.setExplicitFocusOrder(++tabOrder);

    loopPointEndSlider.setup(GuiSlider::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::lpEnd, .title = AdpcmPlusGuiText::Adpcm::loopPointEnd, .isReset = true });
    loopPointEndSlider.setWantsKeyboardFocus(true);
    loopPointEndSlider.setExplicitFocusOrder(++tabOrder);

    speedSlider.setup(GuiSlider::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::speed, .title = "SPEED", .isReset = true });
    speedSlider.setWantsKeyboardFocus(true);
    speedSlider.setExplicitFocusOrder(++tabOrder);

    optSpeedSeparator.setupComponent(pcmGroup.contentCanvas);

    loopCountSlider.setupComponent(pcmGroup.contentCanvas, slot0 + CPK::lpCount, "CNT", tabOrder, std::nullopt);

    loopCountButtons.setupComponent(pcmGroup.contentCanvas, loopCountSlider.getSlider(), tabOrder);

    optCountSeparator.setupComponent(pcmGroup.contentCanvas);

    pcmOffsetSlider.setup(GuiSlider::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pcmOffset, .title = AdpcmPlusGuiText::Adpcm::pcmOffset, .isReset = true });
    pcmOffsetSlider.setWantsKeyboardFocus(true);
    pcmOffsetSlider.setExplicitFocusOrder(++tabOrder);

    pcmRatioSlider.setup(GuiSlider::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pcmRatio, .title = AdpcmPlusGuiText::Adpcm::pcmRatio, .isReset = true });
    pcmRatioSlider.setWantsKeyboardFocus(true);
    pcmRatioSlider.setExplicitFocusOrder(++tabOrder);

    pcmToneButton.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pcmTone, .title = AdpcmPlusGuiText::Adpcm::pcmTone, .isReset = true });
    pcmToneButton.setWantsKeyboardFocus(true);
    pcmToneButton.setExplicitFocusOrder(++tabOrder);
    pcmToneButton.onStateChange = [this] { updatePcmToneEnabled(); };

    {
        // 値は CPV::Pcm::ToneFit の並び
        std::vector<SelectItem> fitItems = {
            {.name = I18n::pick(u8"間引き", u8"Decimate"), .value = 1 },
            {.name = I18n::pick(u8"スライス", u8"Slice"), .value = 2 },
            {.name = I18n::pick(u8"圧縮(平均値)", u8"Compress (mean)"), .value = 3 },
            {.name = I18n::pick(u8"圧縮(中央値)", u8"Compress (median)"), .value = 4 },
            {.name = I18n::pick(u8"ピーク", u8"Peak"), .value = 5 },
            {.name = I18n::pick(u8"周期平均", u8"Cycle average"), .value = 6 },
            {.name = I18n::pick(u8"倍音抽出", u8"Harmonics"), .value = 7 }
        };

        pcmToneFitSelector.setup(GuiComboBox::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pcmToneFit, .title = AdpcmPlusGuiText::Adpcm::pcmToneFit, .items = fitItems, .isReset = true });
    }
    pcmToneFitSelector.setWantsKeyboardFocus(true);
    pcmToneFitSelector.setExplicitFocusOrder(++tabOrder);

    // 1 秒モードと、長いとき・短いときのまとめ方 (4.5.0)
    pcmOneSecButton.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pcmOneSec, .title = AdpcmPlusGuiText::Adpcm::pcmOneSec, .isReset = true });
    pcmOneSecButton.setWantsKeyboardFocus(true);
    pcmOneSecButton.setExplicitFocusOrder(++tabOrder);
    pcmOneSecButton.onStateChange = [this] { updatePcmToneEnabled(); };

    {
        // 値は CPV::Pcm::OneSecLong / OneSecShort の並び
        std::vector<SelectItem> longItems = {
            {.name = I18n::pick(u8"間引き", u8"Decimate"), .value = 1 },
            {.name = I18n::pick(u8"スライス", u8"Slice"), .value = 2 }
        };
        std::vector<SelectItem> shortItems = {
            {.name = I18n::pick(u8"拡張", u8"Stretch"), .value = 1 },
            {.name = I18n::pick(u8"繰り返し", u8"Repeat"), .value = 2 },
            {.name = I18n::pick(u8"無音", u8"Silence"), .value = 3 }
        };

        pcmOneSecLongSelector.setup(GuiComboBox::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pcmOneSecLong, .title = AdpcmPlusGuiText::Adpcm::pcmOneSecLong, .items = longItems, .isReset = true });
        pcmOneSecShortSelector.setup(GuiComboBox::Config{ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pcmOneSecShort, .title = AdpcmPlusGuiText::Adpcm::pcmOneSecShort, .items = shortItems, .isReset = true });
    }
    pcmOneSecLongSelector.setWantsKeyboardFocus(true);
    pcmOneSecLongSelector.setExplicitFocusOrder(++tabOrder);
    pcmOneSecShortSelector.setWantsKeyboardFocus(true);
    pcmOneSecShortSelector.setExplicitFocusOrder(++tabOrder);

    // 切り出しとループの設定が変わったら、プレビューも合わせる。
    // 各コンポーネントの setup() より後に付けること。setup() は APVTS との
    // 束縛を張り直すので、先に付けると束縛が壊れて操作できなくなる。
    auto refreshSamplePreview = [this]() { this->updateSamplePreview(); };

    pcmOffsetSlider.onValueChange = refreshSamplePreview;
    pcmRatioSlider.onValueChange = refreshSamplePreview;
    loopPointStartSlider.onValueChange = refreshSamplePreview;
    loopPointEndSlider.onValueChange = refreshSamplePreview;
    loopPointEnableButton.onStateChange = refreshSamplePreview;

    updateSamplePreview();
    updatePcmToneEnabled();

    // パンポット設定
    panCat.setupHwCategory({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::Category::pan, .detailVisible = true, .enableChangeDetailVisible = true });

    panSlider.setup({ .parent = pcmGroup.contentCanvas, .id = slot0 + CPK::pan, .title = AdpcmPlusGuiText::Adpcm::pan, .isReset = true });
    panSlider.setRange(0.0f, 1.0f);
    panSlider.setWantsKeyboardFocus(true);
    panSlider.setExplicitFocusOrder(++tabOrder);

    panToLBtn.setup(GuiTextButton::Config{ .parent = pcmGroup.contentCanvas, .id = "", .title = AdpcmPlusGuiText::Adpcm::Pan::l, .isReset = false });
    panToLBtn.setWantsKeyboardFocus(true);
    panToLBtn.setExplicitFocusOrder(++tabOrder);
    panToLBtn.onClick = [this]() {
        panSlider.setValue(0.0f, juce::sendNotification);
        };

    panToCBtn.setup(GuiTextButton::Config{ .parent = pcmGroup.contentCanvas, .id = "", .title = AdpcmPlusGuiText::Adpcm::Pan::c, .isReset = false});
    panToCBtn.setWantsKeyboardFocus(true);
    panToCBtn.setExplicitFocusOrder(++tabOrder);
    panToCBtn.onClick = [this]() {
        panSlider.setValue(0.5f, juce::sendNotification);
        };

    panToRBtn.setup(GuiTextButton::Config{ .parent = pcmGroup.contentCanvas, .id = "", .title = AdpcmPlusGuiText::Adpcm::Pan::r, .isReset = false });
    panToRBtn.setWantsKeyboardFocus(true);
    panToRBtn.setExplicitFocusOrder(++tabOrder);
    panToRBtn.onClick = [this]() {
        panSlider.setValue(1.0f, juce::sendNotification);
        };

    ampEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    pitchEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::pitchAdsr + CPK::bypass, AdpcmPlusGuiText::PitchAdsr::bypass);


	ssgSwEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwEnv256 + CPK::bypass, AdpcmPlusGuiText::SsgSwEnv256::bypass);

    ssgSwPEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwPEnv256 + CPK::bypass, AdpcmPlusGuiText::SsgSwPEnv256::bypass);

    mulDetuneComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    lfoComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    fixComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, "-> 440", 440);

    ssgHwEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgHwPEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    modComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ampModComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    unisonComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    // 音声ファイル読み込みボタン
    loadButton.setup({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::File::load , .isReset = false });
    loadButton.addListener(&editorOf(ctx));
    loopButton.setWantsKeyboardFocus(true);
    loopButton.setExplicitFocusOrder(++tabOrder);

    // ロードしているファイル名
    fileNameLabel.setup({ .parent = pcmGroup.contentCanvas, .title = Io::empty });

    // 区分を右クリックで写すとき、この素材も一緒に写す (持ち主は区分のパラメータから決まる)
    fileNameLabel.getProperties().set(ParamEdit::Property::assetPrefix, ParamEdit::Property::sameOwner);

    samplePreview.setup(pcmGroup.contentCanvas, GuiColor::WavePreview::AudioFile);

    // 32 個あるので 1 行 3 個では縦に伸びすぎる。8 個ずつ 4 行に収める。
    slotPreviews.setup(pcmGroup.contentCanvas, GuiColor::WavePreview::AudioFile,
        Global::AdpcmPlus::slots, 8);
    slotPreviews.useNameLabels(NameLabel::adpcmPlusSlots());

    // プレビューのスロットを押すと、そのスロットを TARGET にする (4.5.0)
    slotPreviews.setOnSlotClicked([this](int slot) {
        if (slotTarget.isEnabled()) slotTarget.setValue(slot, juce::sendNotificationSync);
    });
    fileNameLabel.setJustificationType(juce::Justification::centredLeft);
    GuiColor::bind(fileNameLabel, juce::Label::outlineColourId, GuiColor::FileLabel::Outline);

    // 音声ファイルのアンロード
    clearButton.setup({ .parent = pcmGroup.contentCanvas, .title = AdpcmPlusGuiText::File::clear, .textColor = GuiColor::Button::ClearText, .bgColor = GuiColor::Button::ClearBg, .isReset = false });
    clearButton.setWantsKeyboardFocus(true);
    clearButton.setExplicitFocusOrder(++tabOrder);
    clearButton.onClick = [this]
        {
            // 外すのは、いま画面へ出しているスロットの 1 本だけ
            pluginOf(ctx).unloadAdpcmPlusFile(targetSlot());

            // 素材が外れたので、名前も並べた波形もそこから作り直す
            updateSlotFileName(targetSlot());
        };

    formSeparator.setupComponent(pcmGroup.contentCanvas);
    optLoopSepTop.setupComponent(pcmGroup.contentCanvas);
    optToneSeparator.setupComponent(pcmGroup.contentCanvas);
    optOneSecSeparator.setupComponent(pcmGroup.contentCanvas);
    optLoopSepBottom.setupComponent(pcmGroup.contentCanvas);

    updateAllSlotPreviews();

    // ここまでで作ったつまみを、選んでいるスロットへ向け直す
    applySlotTarget();

    slotPreviews.setActive((int)slotSlider.getValue());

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

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = AdpcmPlusGuiText::Category::util, .enableChangeDetailVisible = true });
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    // 音声・波形ファイルの場所をどこからの相対で書くか (環境設定)
    pathRoot.setupComponent(mainGroup.contentCanvas, tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = AdpcmPlusGuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    ieToneNoise.setupComponent(mainGroup.contentCanvas, tabOrder, "Tone/Noise");
    ieToneNoise.onClickImport = [this] { importToneNoiseParam(); };
    ieToneNoise.onClickExport = [this] { exportToneNoiseParam(); };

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

    iePcmPlay.setupComponent(mainGroup.contentCanvas, tabOrder, "PCM Play");
    iePcmPlay.onClickImport = [this] { importPcmPlayParam(); };
    iePcmPlay.onClickExport = [this] { exportPcmPlayParam(); };

    ieChParam.setupComponent(mainGroup.contentCanvas, tabOrder, "CH Params");
    ieChParam.onClickImport = [this] { importChParam(); };
    ieChParam.onClickExport = [this] { exportChParam(); };

    // 区分の見出しの右クリックの IMPORT / EXPORT を、UTILITY の [IM] / [EX] とつなぐ。
    // 部品ごと渡したもの (setupComponentFor) は、そこでつないである。
    ieQuality.bindCategory(qualityPcmComponent.category());
    ieToneNoise.bindCategory(formCat);

    setupGraph();
    updateGraph();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiAdpcmPlus::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(AdpcmPlusGuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(AdpcmPlusGuiValue::Group::Padding::width, AdpcmPlusGuiValue::Group::Padding::height);
    mmRect.removeFromTop(AdpcmPlusGuiValue::Group::TitlePaddingTop);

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
    ssgHwPEnv.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv));
    ssgHwPEnv.layoutComponent(mRect);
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

    lfoComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Lfo));
    lfoComponent.layoutComponent(mRect);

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

    // ==========================================================
    // PCM 設定グループ
    // ==========================================================
    auto pcmArea = pageArea.removeFromLeft(AdpcmPlusGuiValue::PcmGroup::width);

    pcmArea.removeFromBottom(40);
    pcmGroup.setBounds(pcmArea);

    // TARGET の複写・消去のダイアログは、この枠の右の空きへ出す。
    // WAVE MEMORY や FORM を見ながら選べるように。空きが狭ければメインの枠の上
    {
        auto rest = pageArea.withTrimmedLeft(10).withTrimmedRight(10);

        targetsDialogArea = rest.getWidth() >= 300 ? rest.withTop(pcmArea.getY()).withBottom(pcmArea.getBottom())
                                                   : mainGroup.getBounds();
    }

    auto pgRect = pcmArea.reduced(AdpcmPlusGuiValue::Group::Padding::width, AdpcmPlusGuiValue::Group::Padding::height);

    pgRect.removeFromTop(AdpcmPlusGuiValue::Group::TitlePaddingTop);

    pcmGroup.setViewportCustomBounds(pgRect.translated(-pcmArea.getX(), -pcmArea.getY()));

    juce::Rectangle<int> pRect(0, 0, pcmGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    // SLOT と TARGET は畳めない場所へ置く。下の区分をすべて束ねるつまみなので、
    // 隠れてしまうと選び直せなくなる。
    layoutMain({ .mainRect = pRect, .label = &slotSlider.label, .component = &slotSlider });
    layoutMain({ .mainRect = pRect, .component = &slotName });
    layoutMain({ .mainRect = pRect, .label = &slotTarget.label, .component = &slotTarget });
    layoutMain({ .mainRect = pRect, .component = &slotTargetName });

    pRect.removeFromTop(CoreGuiValue::Category::gapBelow);

    layoutFormCat(pRect);

    layoutOptionalCat(pRect);

    layoutPanCat(pRect);

    int pcmUsedHeight = CoreGuiValue::Canvas::layoutHeight - pRect.getHeight();

    pcmGroup.setContentHeight(pcmUsedHeight + 20);
}


// TARGET で選んだスロットへ、FORM・OPTIONAL・PAN のつまみを向け直す。
// 画面へ出ているのは 1 組だけで、残りはパラメータとして眠っている。
void GuiAdpcmPlus::rebindSlot()
{
    const juce::String prefix = AdpcmPlusPrKey::prefix + CPK::AdpcmPlus::slot + juce::String(targetSlot());

    toneSlider.rebind(prefix + CPK::Tn::tone);
    noiseSlider.rebind(prefix + CPK::Tn::noise);
    noiseFreqSlider.rebind(prefix + CPK::Tn::freq);
    toneNoiseValue.rebind(prefix);
    mixSlider.rebind(prefix + CPK::Tn::mix);

    speedSlider.rebind(prefix + CPK::speed);
    loopCountSlider.getSlider().rebind(prefix + CPK::lpCount);
    pcmOffsetSlider.rebind(prefix + CPK::pcmOffset);
    pcmRatioSlider.rebind(prefix + CPK::pcmRatio);
    pcmToneButton.rebind(prefix + CPK::pcmTone);
    pcmToneFitSelector.rebind(prefix + CPK::pcmToneFit);
    pcmOneSecButton.rebind(prefix + CPK::pcmOneSec);
    pcmOneSecLongSelector.rebind(prefix + CPK::pcmOneSecLong);
    pcmOneSecShortSelector.rebind(prefix + CPK::pcmOneSecShort);
    loopButton.rebind(prefix + CPK::loop);
    loopPointEnableButton.rebind(prefix + CPK::lpEnable);
    loopPointStartSlider.rebind(prefix + CPK::lpStart);
    loopPointEndSlider.rebind(prefix + CPK::lpEnd);

    panSlider.rebind(prefix + CPK::pan);

    updatePcmToneEnabled();
}


// 並べた波形の 1 つぶん。切り出す前の素材をそのまま映す。
// 切り出した範囲とループ位置は、上の大きなプレビューが受け持つ。
void GuiAdpcmPlus::updateSlotPreview(int slot)
{
    if (slot < 0 || slot >= Global::AdpcmPlus::slots) return;

    const auto& data = pluginOf(ctx).adpcmPlusPreviewBuffers[(size_t)slot];

    if (data.empty()) {
        slotPreviews.setEnvelope(slot, {}, {});

        return;
    }

    auto env = WavePreviewSource::audioFile(
        data,
        pluginOf(ctx).adpcmPlusPreviewRates[(size_t)slot],
        0.0f,
        1.0f);

    slotPreviews.setEnvelope(slot, env.mins, env.maxs);
}

void GuiAdpcmPlus::updateAllSlotPreviews()
{
    for (int i = 0; i < Global::AdpcmPlus::slots; ++i) updateSlotPreview(i);
}
void GuiAdpcmPlus::applySlotTarget()
{
    rebindSlot();
    updateSlotFileName(targetSlot());

    slotPreviews.setSelected(targetSlot());
    slotTargetName.setIndex(targetSlot());
}

void GuiAdpcmPlus::loadSlotFile(int slot, const juce::File& file)
{
    const auto labels = NameLabel::adpcmPlusSlots();
    const auto oldLabel = NameLabel::get(ctx, labels, slot);

    pluginOf(ctx).loadAdpcmPlusFile(slot, file);

    updateSlotFileName(slot);

    NameLabel::afterLoad(ctx, *this, labels, slot, oldLabel);
}

// 読み込んだ PCM の名前を出す。出すのは画面に出ているスロットだけ。
void GuiAdpcmPlus::updateSlotFileName(int slot)
{
    // 並べた波形は、選んでいないスロットのぶんも映す
    updateSlotPreview(slot);

    if (slot != targetSlot()) return;

    const juce::String path = pluginOf(ctx).adpcmPlusFilePaths[(size_t)slot];

    updateFileName(path.isEmpty() ? Io::empty : juce::File(path).getFileName());
}
void GuiAdpcmPlus::updateFileName(const juce::String& fileName)
{
    // どのスロットの話かが分かるよう、番号を頭に付ける
    fileNameLabel.setText(juce::String(targetSlot()).paddedLeft('0', 2) + ": " + fileName,
        juce::dontSendNotification);

    // 名前とプレビューは常に同じサンプルを指していてほしいので、ここで揃える
    updateSamplePreview();
}

// 読み込んだサンプルの、実際に鳴る範囲を描く。
// 波形は 1 点ずつ拾っても形が分からないので、区間ごとの上下幅で出す。
void GuiAdpcmPlus::updateSamplePreview()
{
    // 読み込み中は溜めておき、読み終えてから 1 度だけ作り直す
    if (GuiRefresh::defer(this, [this] { updateSamplePreview(); })) return;

    const auto& data = pluginOf(ctx).adpcmPlusPreviewBuffers[(size_t)targetSlot()];

    if (data.empty()) {
        samplePreview.clear();

        return;
    }

    auto env = WavePreviewSource::audioFile(
        data,
        pluginOf(ctx).adpcmPlusPreviewRates[(size_t)targetSlot()],
        (float)pcmOffsetSlider.getValue(),
        (float)pcmRatioSlider.getValue());

    samplePreview.setEnvelope(env.mins, env.maxs);

    // ループ位置は切り出した範囲に対する 0.0〜1.0。使うときだけ出す。
    std::vector<float> markers;

    if (loopPointEnableButton.getToggleState()) {
        markers.push_back((float)loopPointStartSlider.getValue());
        markers.push_back((float)loopPointEndSlider.getValue());
    }

    samplePreview.setMarkers(markers);
}

bool GuiAdpcmPlus::isThis(juce::Button* button)
{
    return button == &loadButton;
}

bool GuiAdpcmPlus::isBtnPanL(juce::Button* button)
{
    return button == &panToLBtn;
}

bool GuiAdpcmPlus::isBtnPanC(juce::Button* button)
{
    return button == &panToCBtn;
}

bool GuiAdpcmPlus::isBtnPanR(juce::Button* button)
{
    return button == &panToRBtn;
}

void GuiAdpcmPlus::setPan(float pan)
{
    panSlider.setValue(pan);
}

void GuiAdpcmPlus::removeLoadButtonListener(AudioPlugin2686VEditor* editor)
{
    loadButton.removeListener(editor);
}

void GuiAdpcmPlus::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

void GuiAdpcmPlus::initParams()
{
    // 中で 32 スロットぶんの PCM も外れる
    pluginOf(ctx).initParams("ADPCMP_");

    updateAllSlotPreviews();
    applySlotTarget();
}

void GuiAdpcmPlus::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool chIeShown = visible && chIeToggle.isShown();
    chIeToggle.setVisible(visible);

    pathRoot.setVisible(visible);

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
    iePcmPlay.setVisible(chIeShown);
	ieChParam.setVisible(chIeShown);

    if (visible)
    {
        pathRoot.layoutComponent(rect);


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
            iePcmPlay.layoutComponent(rect);
            rect.removeFromTop(4);
            ieChParam.layoutComponent(rect);
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiAdpcmPlus::layoutFormCat(Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .component = &formCat });

    bool visible = formCat.isDetailVisible();

    loadButton.setVisible(visible);
    fileNameLabel.setVisible(visible);
    samplePreview.setVisible(visible);
    slotPreviews.setVisible(visible);
    clearButton.setVisible(visible);
    formSeparator.setVisible(visible);
    toneSlider.setVisibleWithLabel(visible);
    noiseSlider.setVisibleWithLabel(visible);
    noiseFreqSlider.setVisibleWithLabel(visible);
    toneNoiseValue.setVisibles(visible);
    mixSlider.setVisibleWithLabel(visible);
    mixSetTone.setVisible(visible);
    mixSetMix.setVisible(visible);
    mixSetNoise.setVisible(visible);

    if (visible)
    {

        // 名前の枠は、読み込みと取り外しのボタンを引いた残り全部を使う。
        // グループが本体より広いので、決め打ちの幅だと右が空いてしまう。
        layoutMainPcm({
            .rect = rect,
            .loadPcmBtn = &loadButton,
            .pcmFileNameLabel = &fileNameLabel,
            .clearPcmBtn = &clearButton,
            .pcmFileNameLabelWidth = rect.getWidth()
                - CoreGuiValue::MainGroup::Row::Pcm::LoadBtn::width
                - CoreGuiValue::MainGroup::Row::Pcm::ClearBtn::width,
        });

        samplePreview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
        rect.removeFromTop(3);

        slotPreviews.setBounds(rect.removeFromTop(slotPreviews.getNaturalHeight()));
        rect.removeFromTop(3);

        formSeparator.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .label = &toneSlider.label, .component = &toneSlider, });
        layoutMain({ .mainRect = rect, .label = &noiseSlider.label, .component = &noiseSlider });
        layoutMain({ .mainRect = rect, .label = &noiseFreqSlider.label, .component = &noiseFreqSlider });
        toneNoiseValue.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .label = &mixSlider.label, .component = &mixSlider });
        layoutMainThreeComps({ .rect = rect, .comp1 = &mixSetTone, .comp2 = &mixSetMix, .comp3 = &mixSetNoise, .paddingBottom = 0 });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiAdpcmPlus::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityPcmComponent.layoutComponent(rect);
}

void GuiAdpcmPlus::layoutPanCat(juce::Rectangle<int>& rect)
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
        layoutMainThreeComps({ .rect = rect, .comp1 = &panToLBtn, .comp2 = &panToCBtn, .comp3 = &panToRBtn, });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiAdpcmPlus::layoutOptionalCat(juce::Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .label = &optionalCat });

    bool visible = optionalCat.isDetailVisible();

    speedSlider.setVisibleWithLabel(visible);
    optSpeedSeparator.setVisible(visible);
    loopCountSlider.setVisibleWithLabel(visible);
    loopCountButtons.setVisibles(visible && loopCountSlider.isVisibleNudge());
    optCountSeparator.setVisible(visible);
    pcmOffsetSlider.setVisibleWithLabel(visible);
    pcmRatioSlider.setVisibleWithLabel(visible);
    optToneSeparator.setVisible(visible);
    pcmToneButton.setVisible(visible);
    pcmToneFitSelector.setVisibleWithLabel(visible);
    optOneSecSeparator.setVisible(visible);
    pcmOneSecButton.setVisible(visible);
    pcmOneSecLongSelector.setVisibleWithLabel(visible);
    pcmOneSecShortSelector.setVisibleWithLabel(visible);
    loopButton.setVisible(visible);
    optLoopSepTop.setVisible(visible);
    optLoopSepBottom.setVisible(visible);
    loopPointEnableButton.setVisible(visible);
    loopPointStartSlider.setVisibleWithLabel(visible);
    loopPointEndSlider.setVisibleWithLabel(visible);

    if (visible) {
        layoutMain({ .mainRect = rect, .label = &speedSlider.label, .component = &speedSlider });
        optSpeedSeparator.layoutComponent(rect);
        loopCountSlider.layoutComponent(rect);
        if (loopCountSlider.isVisibleNudge()) loopCountButtons.layoutComponent(rect);
        optCountSeparator.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .label = &pcmOffsetSlider.label, .component = &pcmOffsetSlider });
        layoutMain({ .mainRect = rect, .label = &pcmRatioSlider.label, .component = &pcmRatioSlider, });
        optToneSeparator.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .component = &pcmToneButton });
        layoutMain({ .mainRect = rect, .label = &pcmToneFitSelector.label, .component = &pcmToneFitSelector });
        optOneSecSeparator.layoutComponent(rect);
        layoutMain({ .mainRect = rect, .component = &pcmOneSecButton });
        layoutMain({ .mainRect = rect, .label = &pcmOneSecLongSelector.label, .component = &pcmOneSecLongSelector });
        layoutMain({ .mainRect = rect, .label = &pcmOneSecShortSelector.label, .component = &pcmOneSecShortSelector });
        optLoopSepTop.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &loopButton });

        optLoopSepBottom.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &loopPointEnableButton });
        layoutMain({ .mainRect = rect, .label = &loopPointStartSlider.label, .component = &loopPointStartSlider, });
        layoutMain({ .mainRect = rect, .label = &loopPointEndSlider.label, .component = &loopPointEndSlider, });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiAdpcmPlus::setupGraph()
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

void GuiAdpcmPlus::setGraphMode(GraphMode mode)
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

void GuiAdpcmPlus::layoutGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(AdpcmPlusGuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    graphSeparator.layoutComponentBottom(mainArea);

    // そのうち下部20pxをボタンエリアにする
    auto btnArea = mainArea.removeFromBottom(AdpcmPlusGuiValue::MainGroup::Graph::ButtonHeight);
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
void GuiAdpcmPlus::updateGraph()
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

void GuiAdpcmPlus::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiAdpcmPlus::importToneNoiseParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultToneNoiseParamDir,
        { EditorGuiText::ParamBrowser::kindToneNoise },
        [this](const juce::File& file) { applyToneNoiseParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiAdpcmPlus::applyToneNoiseParamFile(const juce::File& file)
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
    mixSlider.setValue(reader->getFloat("mix", (float)mixSlider.getValue()), juce::sendNotification);
}

void GuiAdpcmPlus::exportToneNoiseParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultToneNoiseParamDir,
        { EditorGuiText::ParamBrowser::kindToneNoise }, Io::Extension::ToneNoiseParam,
        [this](const juce::File& file) { writeToneNoiseParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiAdpcmPlus::writeToneNoiseParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultToneNoiseParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(toneNoiseFormat);
    writeToneNoiseParams(writer);

    CategoryLabel::write(formCat, writer, file);
    writer.writeTo(file);
}

void GuiAdpcmPlus::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindPcmQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiAdpcmPlus::applyQualityParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(qualityPcmComponent.category(), file, pcmQualityFormat.name);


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

        Io::ParamWriter writer(pcmQualityFormat);

        writeQualityParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, pcmQualityFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

				qualityPcmComponent.setMode(reader->getInt("mode", qualityPcmComponent.getMode()));
    qualityPcmComponent.setRate(reader->getInt("rate", qualityPcmComponent.getRate()));
    qualityPcmComponent.setInterp(reader->getInt("interp", qualityPcmComponent.getInterp()));
    qualityPcmComponent.readNrParams(*reader);
}

void GuiAdpcmPlus::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindPcmQuality }, Io::Extension::PcmQualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiAdpcmPlus::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(pcmQualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityPcmComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiAdpcmPlus::importPcmPlayParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultPcmPlayParamDir,
        { EditorGuiText::ParamBrowser::kindPcmPlay },
        [this](const juce::File& file) { applyPcmPlayParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiAdpcmPlus::applyPcmPlayParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultPcmPlayParamDir = file.getParentDirectory().getFullPathName();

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

            setImportingPcmPlayParams(lines, index);
        }

        Io::ParamWriter writer(pcmPlayFormat);

        writePcmPlayParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, pcmPlayFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    pcmOffsetSlider.setValue(reader->getFloat("pcmOffset", (float)pcmOffsetSlider.getValue()), juce::sendNotification);
    speedSlider.setValue(reader->getFloat("speed", (float)speedSlider.getValue()), juce::sendNotification);
    pcmRatioSlider.setValue(reader->getFloat("pcmRatio", (float)pcmRatioSlider.getValue()), juce::sendNotification);
    pcmToneButton.setToggleState(reader->getBool("pcmTone", pcmToneButton.getToggleState()), juce::sendNotification);
    pcmToneFitSelector.setSelectedId(reader->getInt("pcmToneFit", pcmToneFitSelector.getSelectedId() - 1) + 1, juce::sendNotification);
    pcmOneSecButton.setToggleState(reader->getBool("pcmOneSec", pcmOneSecButton.getToggleState()), juce::sendNotification);
    pcmOneSecLongSelector.setSelectedId(reader->getInt("pcmOneSecLong", pcmOneSecLongSelector.getSelectedId() - 1) + 1, juce::sendNotification);
    pcmOneSecShortSelector.setSelectedId(reader->getInt("pcmOneSecShort", pcmOneSecShortSelector.getSelectedId() - 1) + 1, juce::sendNotification);
    loopPointEnableButton.setToggleState(reader->getBool("loopPointEnable", loopPointEnableButton.getToggleState()), juce::sendNotification);
    loopPointStartSlider.setValue(reader->getFloat("loopPointStart", (float)loopPointStartSlider.getValue()), juce::sendNotification);
    loopPointEndSlider.setValue(reader->getFloat("loopPointEnd", (float)loopPointEndSlider.getValue()), juce::sendNotification);
    loopCountSlider.setValue(reader->getFloat("loopCount", (float)loopCountSlider.getValue()), juce::sendNotification);
}

void GuiAdpcmPlus::exportPcmPlayParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultPcmPlayParamDir,
        { EditorGuiText::ParamBrowser::kindPcmPlay }, Io::Extension::PcmPlayParam,
        [this](const juce::File& file) { writePcmPlayParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiAdpcmPlus::writePcmPlayParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultPcmPlayParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(pcmPlayFormat);
    writePcmPlayParams(writer);

    writer.writeTo(file);
}

void GuiAdpcmPlus::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "PCM+" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiAdpcmPlus::applyChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    auto reader = Io::ParamReader::open(file, adpcmPlusFormat);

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

    // 鳴らす PCM
    slotSlider.setValue(reader->getFloat("slot", (float)slotSlider.getValue()), juce::sendNotification);

    // FORM・OPTIONAL・PAN は PCM ごとの値は 32 本ぶんある。画面へ出ている
    // のは 1 組だけなので、つまみを通さずパラメータへ直に入れる。
    for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
        const juce::String slotPrefix = AdpcmPlusPrKey::prefix + CPK::AdpcmPlus::slot + juce::String(i);

        auto r = reader->child("slot" + juce::String(i));

        // 素材の場所はプロセッサが持っている
        auto path = pluginOf(ctx).resolveStoredPath(r.getString("filePath", pluginOf(ctx).adpcmPlusFilePaths[(size_t)i]),
            pluginOf(ctx).defaultSampleDir);

        // 別のファイルへ変わるなら、いま持っているものを先に外す
        if (pluginOf(ctx).adpcmPlusFilePaths[(size_t)i] != path) {
            pluginOf(ctx).unloadAdpcmPlusFile(i);
        }

        if (Io::isFilePath(path)) {
            pluginOf(ctx).loadAdpcmPlusFile(i, juce::File(path));
        }

        // 名前 (4.5.0)。無いファイルでは、読み込んだ音声のファイル名のまま
        NameLabel::read(ctx, r, NameLabel::adpcmPlusSlots(), i);

        setParamValue(slotPrefix + CPK::Tn::tone,
            r.getFloat("tone", getParamValue(slotPrefix + CPK::Tn::tone)));
        setParamValue(slotPrefix + CPK::Tn::noise,
            r.getFloat("noise", getParamValue(slotPrefix + CPK::Tn::noise)));
        setParamValue(slotPrefix + CPK::Tn::freq,
            r.getFloat("noiseFreq", getParamValue(slotPrefix + CPK::Tn::freq)));
        setParamValue(slotPrefix + CPK::Tn::toneValueOn,
            r.getBool(GuiComponentToneNoiseValue::Key::toneValueOn, getParamValue(slotPrefix + CPK::Tn::toneValueOn) > 0.5f) ? 1.0f : 0.0f);
        setParamValue(slotPrefix + CPK::Tn::toneValue,
            (float)r.getInt(GuiComponentToneNoiseValue::Key::toneValue, (int)getParamValue(slotPrefix + CPK::Tn::toneValue)));
        setParamValue(slotPrefix + CPK::Tn::noiseValueOn,
            r.getBool(GuiComponentToneNoiseValue::Key::noiseValueOn, getParamValue(slotPrefix + CPK::Tn::noiseValueOn) > 0.5f) ? 1.0f : 0.0f);
        setParamValue(slotPrefix + CPK::Tn::noiseValue,
            (float)r.getInt(GuiComponentToneNoiseValue::Key::noiseValue, (int)getParamValue(slotPrefix + CPK::Tn::noiseValue)));
        setParamValue(slotPrefix + CPK::Tn::mix,
            r.getFloat("mix", getParamValue(slotPrefix + CPK::Tn::mix)));

        setParamValue(slotPrefix + CPK::pan,
            r.getFloat("pan", getParamValue(slotPrefix + CPK::pan)));

        setParamValue(slotPrefix + CPK::speed,
            r.getFloat("speed", getParamValue(slotPrefix + CPK::speed)));
        setParamValue(slotPrefix + CPK::pcmOffset,
            r.getFloat("pcmOffset", getParamValue(slotPrefix + CPK::pcmOffset)));
        setParamValue(slotPrefix + CPK::pcmRatio,
            r.getFloat("pcmRatio", getParamValue(slotPrefix + CPK::pcmRatio)));
        setParamValue(slotPrefix + CPK::pcmTone,
            r.getBool("pcmTone", getParamValue(slotPrefix + CPK::pcmTone) > CPV::boolThread) ? 1.0f : 0.0f);
        setParamValue(slotPrefix + CPK::pcmToneFit,
            (float)r.getInt("pcmToneFit", (int)getParamValue(slotPrefix + CPK::pcmToneFit)));
        setParamValue(slotPrefix + CPK::pcmOneSec,
            r.getBool("pcmOneSec", getParamValue(slotPrefix + CPK::pcmOneSec) > CPV::boolThread) ? 1.0f : 0.0f);
        setParamValue(slotPrefix + CPK::pcmOneSecLong,
            (float)r.getInt("pcmOneSecLong", (int)getParamValue(slotPrefix + CPK::pcmOneSecLong)));
        setParamValue(slotPrefix + CPK::pcmOneSecShort,
            (float)r.getInt("pcmOneSecShort", (int)getParamValue(slotPrefix + CPK::pcmOneSecShort)));
        setParamValue(slotPrefix + CPK::loop,
            r.getBool("loop", getParamValue(slotPrefix + CPK::loop) > CPV::boolThread) ? 1.0f : 0.0f);
        setParamValue(slotPrefix + CPK::lpEnable,
            r.getBool("loopPointEnable", getParamValue(slotPrefix + CPK::lpEnable) > CPV::boolThread) ? 1.0f : 0.0f);
        setParamValue(slotPrefix + CPK::lpStart,
            r.getFloat("loopPointStart", getParamValue(slotPrefix + CPK::lpStart)));
        setParamValue(slotPrefix + CPK::lpEnd,
            r.getFloat("loopPointEnd", getParamValue(slotPrefix + CPK::lpEnd)));
        setParamValue(slotPrefix + CPK::lpCount,
            (float)r.getInt("loopCount", (int)getParamValue(slotPrefix + CPK::lpCount)));
    }

    // 名前と波形プレビューを、読み込んだものへそろえ直す
    updateAllSlotPreviews();
    applySlotTarget();

    slotPreviews.setActive((int)slotSlider.getValue());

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
				qualityPcmComponent.readParams(*reader, "qualityPcm");
    unisonComponent.readParams(*reader, "unison");

    modComponent.readParams(*reader, "wtMod");
    ampModComponent.readParams(*reader, "wtAmpMod");

    presetName.loadChannelLabel(file, &*reader);
}

void GuiAdpcmPlus::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "PCM+" }, Io::Extension::adpcmPlusParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiAdpcmPlus::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(adpcmPlusFormat);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

void GuiAdpcmPlus::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);

	            // Level
	            levelComponent.writeParams(writer, "level");
	            tapAmpSeq.writeParams(writer, "tapAmp");
	            tapPitchSeq.writeParams(writer, "tapPitch");
	            tapParamSeq.writeParams(writer, "tapParam");
	            paramEnv.writeParams(writer, "paramEnv");

    // 鳴らす PCM
    writer.set("slot", (float)slotSlider.getValue());

    // FORM・OPTIONAL・PAN は PCM ごとの値は 32 本ぶん
    for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
        const juce::String slotPrefix = AdpcmPlusPrKey::prefix + CPK::AdpcmPlus::slot + juce::String(i);

        auto w = writer.child("slot" + juce::String(i));

        // 名前ではなく場所を残す。読み戻すときに File を作れるようにするため。
        w.set("filePath", pluginOf(ctx).toStoredPath(pluginOf(ctx).adpcmPlusFilePaths[(size_t)i], pluginOf(ctx).defaultSampleDir, false));

        NameLabel::write(ctx, w, NameLabel::adpcmPlusSlots(), i);

        w.set("tone", getParamValue(slotPrefix + CPK::Tn::tone));
        w.set("noise", getParamValue(slotPrefix + CPK::Tn::noise));
        w.set("noiseFreq", getParamValue(slotPrefix + CPK::Tn::freq));
        w.set(GuiComponentToneNoiseValue::Key::toneValueOn, getParamValue(slotPrefix + CPK::Tn::toneValueOn) > 0.5f);
        w.set(GuiComponentToneNoiseValue::Key::toneValue, (int)getParamValue(slotPrefix + CPK::Tn::toneValue));
        w.set(GuiComponentToneNoiseValue::Key::noiseValueOn, getParamValue(slotPrefix + CPK::Tn::noiseValueOn) > 0.5f);
        w.set(GuiComponentToneNoiseValue::Key::noiseValue, (int)getParamValue(slotPrefix + CPK::Tn::noiseValue));
        w.set("mix", getParamValue(slotPrefix + CPK::Tn::mix));

        w.set("pan", getParamValue(slotPrefix + CPK::pan));

        w.set("speed", getParamValue(slotPrefix + CPK::speed));
        w.set("pcmOffset", getParamValue(slotPrefix + CPK::pcmOffset));
        w.set("pcmRatio", getParamValue(slotPrefix + CPK::pcmRatio));
        w.set("pcmTone", getParamValue(slotPrefix + CPK::pcmTone) > CPV::boolThread);
        w.set("pcmToneFit", (int)getParamValue(slotPrefix + CPK::pcmToneFit));
        w.set("pcmOneSec", getParamValue(slotPrefix + CPK::pcmOneSec) > CPV::boolThread);
        w.set("pcmOneSecLong", (int)getParamValue(slotPrefix + CPK::pcmOneSecLong));
        w.set("pcmOneSecShort", (int)getParamValue(slotPrefix + CPK::pcmOneSecShort));
        w.set("loop", getParamValue(slotPrefix + CPK::loop) > CPV::boolThread);
        w.set("loopPointEnable", getParamValue(slotPrefix + CPK::lpEnable) > CPV::boolThread);
        w.set("loopPointStart", getParamValue(slotPrefix + CPK::lpStart));
        w.set("loopPointEnd", getParamValue(slotPrefix + CPK::lpEnd));
        w.set("loopCount", (int)getParamValue(slotPrefix + CPK::lpCount));
    }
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
	            qualityPcmComponent.writeParams(writer, "qualityPcm");
	            unisonComponent.writeParams(writer, "unison");

	            // MODULATION (旧フォーマットと互換を保つため末尾に置く)
	            modComponent.writeParams(writer, "wtMod");
	            ampModComponent.writeParams(writer, "wtAmpMod");


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiAdpcmPlus::setImportingToneNoiseParams(juce::StringArray& lines, int& index) {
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
void GuiAdpcmPlus::writeToneNoiseParams(Io::ParamWriter& writer) {
	writer.set("tone", (float)toneSlider.getValue());
	writer.set("noise", (float)noiseSlider.getValue());
	writer.set("noiseFreq", (float)noiseFreqSlider.getValue());
	toneNoiseValue.writeParams(writer);
	writer.set("mix", (float)mixSlider.getValue());


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiAdpcmPlus::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	            if (size < 3) return;

	qualityPcmComponent.setMode(lines[0].getIntValue());
	            qualityPcmComponent.setRate(lines[1].getIntValue());
	            qualityPcmComponent.setInterp(lines[2].getIntValue());
	        
}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiAdpcmPlus::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("mode", qualityPcmComponent.getMode());
	writer.set("rate", qualityPcmComponent.getRate());
	writer.set("interp", qualityPcmComponent.getInterp());
	qualityPcmComponent.writeNrParams(writer);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiAdpcmPlus::setImportingPcmPlayParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 5) return;

	pcmOffsetSlider.setValue(lines[0].getFloatValue(), juce::sendNotification);
	pcmRatioSlider.setValue(lines[1].getFloatValue(), juce::sendNotification);
	loopPointEnableButton.setToggleState(lines[2].getIntValue() == 1, juce::sendNotification);
	loopPointStartSlider.setValue(lines[3].getFloatValue(), juce::sendNotification);
	loopPointEndSlider.setValue(lines[4].getFloatValue(), juce::sendNotification);

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiAdpcmPlus::writePcmPlayParams(Io::ParamWriter& writer) {
	writer.set("pcmOffset", (float)pcmOffsetSlider.getValue());
	writer.set("speed", (float)speedSlider.getValue());
	writer.set("pcmRatio", (float)pcmRatioSlider.getValue());
	writer.set("pcmTone", pcmToneButton.getToggleState());
	writer.set("pcmToneFit", pcmToneFitSelector.getSelectedId() - 1);
	writer.set("pcmOneSec", pcmOneSecButton.getToggleState());
	writer.set("pcmOneSecLong", pcmOneSecLongSelector.getSelectedId() - 1);
	writer.set("pcmOneSecShort", pcmOneSecShortSelector.getSelectedId() - 1);
	writer.set("loopPointEnable", loopPointEnableButton.getToggleState());
	writer.set("loopPointStart", (float)loopPointStartSlider.getValue());
	writer.set("loopPointEnd", (float)loopPointEndSlider.getValue());
	writer.set("loopCount", (float)loopCountSlider.getValue());


}

void GuiAdpcmPlus::bypassHiddenCategories()
{
    // いま隠れている区分だけを切る。出したままの区分は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) ampModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtPitchMod)) modComponent.setCategoryBypassed(true);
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

void GuiAdpcmPlus::openEnabledCategories()
{
    // 効いている区分を開く。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && !ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(true);
    if (ssgHwEnv.hasBypassSwitch() && !ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(true);
    if (ssgSwEnv256Component.hasBypassSwitch() && !ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(true);
    if (ampModComponent.hasBypassSwitch() && !ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(true);
    if (pitchEnvComponent.hasBypassSwitch() && !pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(true);
    if (ssgHwPEnv.hasBypassSwitch() && !ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(true);
    if (ssgSwPEnv256Component.hasBypassSwitch() && !ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(true);
    if (modComponent.hasBypassSwitch() && !modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(true);
    if (lfoComponent.hasBypassSwitch() && !lfoComponent.isCategoryBypassed()) lfoComponent.setCategoryOpen(true);
    if (mulDetuneComponent.hasBypassSwitch() && !mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(true);
    if (fixComponent.hasBypassSwitch() && !fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(true);
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);

    // 大区分は中の区分に合わせる。効いている区分があれば開く。
    if (anyCategoryEnabled(ampEnvComponent, ssgHwEnv, ssgSwEnv256Component, ampModComponent)) ampMajorCat.setDetailVisible(true);
    if (anyCategoryEnabled(pitchEnvComponent, ssgHwPEnv, ssgSwPEnv256Component, modComponent)) pitchMajorCat.setDetailVisible(true);
}

void GuiAdpcmPlus::closeBypassedCategories()
{
    // 切ってある区分を閉じる。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(false);
    if (ssgHwEnv.hasBypassSwitch() && ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(false);
    if (ssgSwEnv256Component.hasBypassSwitch() && ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(false);
    if (ampModComponent.hasBypassSwitch() && ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(false);
    if (pitchEnvComponent.hasBypassSwitch() && pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(false);
    if (ssgHwPEnv.hasBypassSwitch() && ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(false);
    if (ssgSwPEnv256Component.hasBypassSwitch() && ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(false);
    if (modComponent.hasBypassSwitch() && modComponent.isCategoryBypassed()) modComponent.setCategoryOpen(false);
    if (lfoComponent.hasBypassSwitch() && lfoComponent.isCategoryBypassed()) lfoComponent.setCategoryOpen(false);
    if (mulDetuneComponent.hasBypassSwitch() && mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(false);
    if (fixComponent.hasBypassSwitch() && fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(false);
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);

    // 大区分は中の区分に合わせる。どれも切ってあれば閉じる。
    if (allCategoriesBypassed(ampEnvComponent, ssgHwEnv, ssgSwEnv256Component, ampModComponent)) ampMajorCat.setDetailVisible(false);
    if (allCategoriesBypassed(pitchEnvComponent, ssgHwPEnv, ssgSwPEnv256Component, modComponent)) pitchMajorCat.setDetailVisible(false);
}

// ==============================================================================
// 素材 (ParamEdit)
// ==============================================================================
// ADPCM+ の素材は枠 (SLOT) ごとの音声ファイル。チャンネル全体のときは全部の枠
std::vector<ParamEdit::AssetSlot> GuiAdpcmPlus::clipAssetSlots(const juce::String& prefix, bool wholeChannel)
{
    std::vector<ParamEdit::AssetSlot> slots;

    auto add = [&](int slot, const juce::String& key) {
        slots.push_back({ key,
            [this, slot] { return pluginOf(ctx).adpcmPlusFilePaths[(size_t)slot]; },
            [this, slot](const juce::File& file) {
                pluginOf(ctx).unloadAdpcmPlusFile(slot);

                if (file.existsAsFile()) pluginOf(ctx).loadAdpcmPlusFile(slot, file);

                updateSlotFileName(slot);
            } });
    };

    if (prefix == AdpcmPlusPrKey::prefix && wholeChannel)
    {
        for (int i = 0; i < Global::AdpcmPlus::slots; ++i) add(i, "SLOT" + juce::String(i) + ":sample");
    }

    const int slot = ParamEdit::unitIndexOf(prefix, AdpcmPlusPrKey::prefix, "SLOT");

    if (slot >= 0 && slot < Global::AdpcmPlus::slots) add(slot, "sample");

    return slots;
}

void GuiAdpcmPlus::collectClipAssets(const juce::String& prefix, bool wholeChannel,
    std::map<juce::String, juce::String>& out)
{
    ParamEdit::collectAssets(clipAssetSlots(prefix, wholeChannel), out);
}

void GuiAdpcmPlus::applyClipAssets(const juce::String& prefix, bool wholeChannel,
    const std::map<juce::String, juce::String>& assets, bool clearOthers)
{
    ParamEdit::applyAssets(clipAssetSlots(prefix, wholeChannel), assets, clearOthers);
}

// ==============================================================================
// Duplicate Targets / Clear Targets
// ==============================================================================
void GuiAdpcmPlus::openTargetsDialog(GuiTargetsDialog::Mode mode)
{
    GuiTargetsDialog::Config config;

    config.mode = mode;
    config.count = Global::AdpcmPlus::slots;
    config.current = targetSlot();
    config.firstNumber = 0;

    config.onDuplicate = [this](int from, const std::vector<int>& to, bool withParams) {
        ParamEdit::duplicateUnitTo(ctx, AdpcmPlusPrKey::prefix, "SLOT", from, to, withParams);
    };

    config.onClear = [this](const std::vector<int>& targets) {
        ParamEdit::clearUnits(ctx, AdpcmPlusPrKey::prefix, "SLOT", targets);
    };

    targetsDialog.open(*this, targetsDialogArea, config);
}

// 音色モード (4.5.0) では、ループ・ループポイント・ループカウンターが効かない。
// 端折り方は音色モードのときだけ使える。
// 1 秒モード (4.5.0) では、ループポイントとループカウンターが効かない (ループは 1 秒ごと)。
// 音色モードが優先するので、音色モードのあいだは 1 秒モードも使えない
void GuiAdpcmPlus::updatePcmToneEnabled()
{
    const bool tone = pcmToneButton.getToggleState();
    const bool oneSec = !tone && pcmOneSecButton.getToggleState();
    const bool loopPoint = !tone && !oneSec;

    pcmToneFitSelector.setEnabledWithLabel(tone);
    pcmOneSecButton.setEnabled(!tone);
    pcmOneSecLongSelector.setEnabledWithLabel(oneSec);
    pcmOneSecShortSelector.setEnabledWithLabel(oneSec);
    loopButton.setEnabled(!tone);
    loopPointEnableButton.setEnabled(loopPoint);
    loopPointStartSlider.setEnabledWithLabel(loopPoint);
    loopPointEndSlider.setEnabledWithLabel(loopPoint);
    loopCountSlider.setEnabledWithLabel(loopPoint);
    loopCountButtons.setEnables(loopPoint);
}
