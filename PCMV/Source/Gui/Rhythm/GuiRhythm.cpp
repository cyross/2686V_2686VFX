#include <vector>
#include "../../Processor/Rhythm/ProcessorRhythmPads.h"

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "./GuiRhythm.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat pcmQualityFormat{ "pcmQuality", 1 };
	const Io::ParamFormat pcmPlayFormat{ "pcmPlay", 1 };
	const Io::ParamFormat rhythmFormat{ "rhythm", 1 };
	const Io::ParamFormat rhythmPadFormat{ "rhythmPad", 1 };
	const Io::ParamFormat toneNoiseFormat{ "toneNoise", 1 };
}

#include "Shared/Gui/Components/WavePreview/WavePreviewSource.h"

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/Rhythm/ProcessorRhythmKeys.h"
#include "Shared/Processor/Rhythm/ProcessorRhythmValues.h"
#include "Shared/Core/Const/ConstFileValues.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiRhythmValues.h"
#include "Shared/Gui/Const/GuiRhythmText.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "./GuiRhythmHelpers.h"
#include "Shared/Core/Gui/GuiGraphValues.h"

#include "../../Core/Processor/PluginProcessorStateKey.h"
#include "../../Core/Gui/GuiPluginContext.h"

void RhythmPadGui::updatePadFileName(const juce::String& fileName)
{
    fileNameLabel.setText(fileName, juce::dontSendNotification);

    // 名前とプレビューは常に同じサンプルを指していてほしいので、ここで揃える
    updateSamplePreview();
}

// 読み込んだサンプルの、実際に鳴る範囲を描く。
// 波形は 1 点ずつ拾っても形が分からないので、区間ごとの上下幅で出す。
void RhythmPadGui::updateSamplePreview()
{
    // 読み込み中は溜めておき、読み終えてから 1 度だけ作り直す
    if (GuiRefresh::defer(this, [this] { updateSamplePreview(); })) return;

    const auto& data = pluginOf(ctx).rhythmPreviewBuffers[m_padIndex];

    if (data.empty()) {
        samplePreview.clear();

        return;
    }

    auto env = WavePreviewSource::audioFile(
        data,
        pluginOf(ctx).rhythmPreviewRates[m_padIndex],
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

void RhythmPadGui::setup(juce::Component &parent, int& tabOrder)
{
    // 組み立ての間だけ 1 番のパッドへ繋いでおく。
    // 実際の指し先は、組み上がったあと rebind で入れ替える。
    const int index = 0;

    auto setupPanBtn = [this](juce::Component& parent, GuiTextButton& btn, const juce::String& text, int& tabOrder)
        {
            parent.addAndMakeVisible(btn);
            btn.setButtonText(text);
            btn.addListener(&editorOf(ctx));
            btn.setWantsKeyboardFocus(true);
            btn.setExplicitFocusOrder(++tabOrder);
        };

    parent.addAndMakeVisible(this);

    juce::String padPrefix = RhythmPrKey::prefix + RhythmPrKey::pad + juce::String(index);

    // ---- 区分ごとの枠 ----
    //
    // 縦に積まず、横へ並べる。1 列 1 区分が基本。
    stripViewport.setViewedComponent(&stripCanvas, false);
    // 帯の枠の無いところを右クリックすると、枠のチェックリストを出す (4.5.0)
    groupFolds.attachStrip(stripViewport);
    stripViewport.setScrollBarsShown(false, true);
    stripViewport.setScrollBarThickness(CoreGuiValue::ScrollBar::horizontal);
    stripViewport.setOpaque(false);

    addAndMakeVisible(stripViewport);

    colForm.setup(stripCanvas, juce::String("") + "FORM / PAN / QUALITY");
    colOptional.setup(stripCanvas, juce::String("") + "OPTIONAL / MUL/DET / FIX");
    colAmpEnv.setup(stripCanvas, juce::String("") + "AMP ENV");
    colSsgHwEnv.setup(stripCanvas, juce::String("") + "SSG HW AMP ENV");
    colSsgSwEnv256.setup(stripCanvas, juce::String("") + "SSG SW AMP ENV[256]");
    colAmpMod.setup(stripCanvas, juce::String("") + "WT AMP MOD");
    colPitchEnv.setup(stripCanvas, juce::String("") + "PITCH ENV");
    colSsgHwPEnv.setup(stripCanvas, juce::String("") + "SSG HW PITCH ENV");
    colSsgSwPEnv256.setup(stripCanvas, juce::String("") + "SSG SW PITCH ENV[256]");
    colMod.setup(stripCanvas, juce::String("") + "WT PITCH MOD");
    colLfo.setup(stripCanvas, juce::String("") + "LFO");
    colParamEnv.setup(stripCanvas, juce::String("") + "PARAM ENV");
    colTapParam.setup(stripCanvas, juce::String("") + "TAP PARAM SEQUENCER");
    colEdit.setup(stripCanvas, juce::String("") + "EDIT");

    // 今どのパッドを触っているか。名前は rebind で入れ替える。
    padNameLabel.setup(*this, NameLabel::rhythmPads(RhythmPrValue::pads), true, tabOrder);

    // TARGET。値が動いたら、入れ物の側が束縛と枠線を付け替える。
    padTarget.setup({ .parent = *this, .title = "TARGET", .isReset = false });
    padTarget.setRange(1.0, (double)RhythmPrValue::pads, 1.0);
    padTarget.setNumDecimalPlacesToDisplay(0);
    padTarget.setWantsKeyboardFocus(true);
    padTarget.setExplicitFocusOrder(++tabOrder);
    padTarget.onValueChange = [this] { if (onTargetChange) onTargetChange(); };

    padTargetSeparator.setupComponent(*this);
    padTargetBoard.setupComponent(*this);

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

    formCat.setupHwCategory({ .parent = colForm.contentCanvas, .title = RhythmGuiText::Category::form, .detailVisible = true, .enableChangeDetailVisible = true });

    qualityPcmComponent.setupComponent(colForm.contentCanvas, padPrefix, tabOrder);

    // TARGET で選んでいるパッドを単位にする。一番右の EDIT の列に置く
    padEditComponent.setupComponent(colEdit.contentCanvas, RhythmPrKey::prefix,
        [this] { return "PAD" + juce::String(m_padIndex); }, tabOrder);

    // 音声ファイルロードボタン
    loadButton.setup({ .parent = colForm.contentCanvas, .title = RhythmGuiText::File::load, .isReset = false });
    loadButton.addListener(&editorOf(ctx));
    loadButton.setWantsKeyboardFocus(true);
    loadButton.setExplicitFocusOrder(++tabOrder);

    // ロードしている音声ファイル名
    fileNameLabel.setup({ .parent = colForm.contentCanvas, .title = Io::empty });

    // 区分を右クリックで写すとき、この素材も一緒に写す (持ち主は区分のパラメータから決まる)
    fileNameLabel.getProperties().set(ParamEdit::Property::assetPrefix, ParamEdit::Property::sameOwner);

    m_padIndex = index;

    samplePreview.setup(colForm.contentCanvas, GuiColor::WavePreview::AudioFile);
    fileNameLabel.setJustificationType(juce::Justification::centred);
    GuiColor::bind(fileNameLabel, juce::Label::outlineColourId, GuiColor::FileLabel::Outline);

    // パッド音声アンロード
    clearButton.setup({ .parent = colForm.contentCanvas, .title = RhythmGuiText::File::clear, .textColor = GuiColor::Button::ClearText, .isReset = false });
    GuiColor::bind(clearButton, juce::TextButton::buttonColourId, GuiColor::Button::ClearBg);
    clearButton.setWantsKeyboardFocus(true);
    clearButton.setExplicitFocusOrder(++tabOrder);
    clearButton.onClick = [this]
        {
            // 1. 特定のパッドをアンロード
            pluginOf(ctx).unloadRhythmFile(m_padIndex);

            // 2. ファイル名表示を更新
            fileNameLabel.setText(Io::empty, juce::dontSendNotification);
        };

    formSeparator.setupComponent(colForm.contentCanvas);
    optOneShotSepTop.setupComponent(colOptional.contentCanvas);
    optOneShotSepBottom.setupComponent(colOptional.contentCanvas);

    optionalCat.setupSwCategory({ .parent = colOptional.contentCanvas, .title = RhythmGuiText::Category::optional, .enableChangeDetailVisible = true });

    padDelaySlider.setupComponent(colOptional.contentCanvas, padPrefix + CPK::delay, "DELAY", tabOrder, std::nullopt);

    padDelayNudge.setupComponent(colOptional.contentCanvas, padDelaySlider.getSlider(), tabOrder);

    optDelaySeparator.setupComponent(colOptional.contentCanvas);

    speedSlider.setup(GuiSlider::Config{ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::speed, .title = "SPEED", .isReset = true });
    speedSlider.setWantsKeyboardFocus(true);
    speedSlider.setExplicitFocusOrder(++tabOrder);

    optSpeedSeparator.setupComponent(colOptional.contentCanvas);

    loopCountSlider.setupComponent(colOptional.contentCanvas, padPrefix + CPK::lpCount, "CNT", tabOrder, std::nullopt);

    loopCountButtons.setupComponent(colOptional.contentCanvas, loopCountSlider.getSlider(), tabOrder);

    optCountSeparator.setupComponent(colOptional.contentCanvas);

    pcmOffsetSlider.setup(GuiSlider::Config{ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::pcmOffset, .title = RhythmGuiText::Rhythm::Pad::pcmOffset, .isReset = true });
    pcmOffsetSlider.setWantsKeyboardFocus(true);
    pcmOffsetSlider.setExplicitFocusOrder(++tabOrder);

    pcmRatioSlider.setup(GuiSlider::Config{ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::pcmRatio, .title = RhythmGuiText::Rhythm::Pad::pcmRatio, .isReset = true });
    pcmRatioSlider.setWantsKeyboardFocus(true);
    pcmRatioSlider.setExplicitFocusOrder(++tabOrder);

    loopPointEnableButton.setup({ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::lpEnable, .title = RhythmGuiText::Rhythm::Pad::loopPointEnable, .isReset = true });
    loopPointEnableButton.setWantsKeyboardFocus(true);
    loopPointEnableButton.setExplicitFocusOrder(++tabOrder);

    loopPointStartSlider.setup(GuiSlider::Config{ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::lpStart, .title = RhythmGuiText::Rhythm::Pad::loopPointStart, .isReset = true });
    loopPointStartSlider.setWantsKeyboardFocus(true);
    loopPointStartSlider.setExplicitFocusOrder(++tabOrder);

    loopPointEndSlider.setup(GuiSlider::Config{ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::lpEnd, .title = RhythmGuiText::Rhythm::Pad::loopPointEnd, .isReset = true });
    loopPointEndSlider.setWantsKeyboardFocus(true);
    loopPointEndSlider.setExplicitFocusOrder(++tabOrder);

    // 切り出しとループの設定が変わったら、プレビューも合わせる。
    // 各スライダーの setup() より後に付けること。setup() は APVTS との
    // 束縛を張り直すので、先に付けると取りこぼす恐れがある。
    auto refreshSamplePreview = [this]() { this->updateSamplePreview(); };

    pcmOffsetSlider.onValueChange = refreshSamplePreview;
    pcmRatioSlider.onValueChange = refreshSamplePreview;
    loopPointStartSlider.onValueChange = refreshSamplePreview;
    loopPointEndSlider.onValueChange = refreshSamplePreview;
    loopPointEnableButton.onStateChange = refreshSamplePreview;

    updateSamplePreview();

    // Vol
    volSlider.setupComponent(colForm.contentCanvas, padPrefix + CPK::vol, RhythmGuiText::Rhythm::Pad::vol, tabOrder, std::nullopt);

    // チャンネルの LEVEL と同じ値ボタン。N ボタンで出し入れする。
    volNudge.setupComponent(colForm.contentCanvas, volSlider.getSlider(), tabOrder);

    toneSlider.setup({ .parent = colForm.contentCanvas, .id = padPrefix + CPK::Tn::tone, .title = RhythmGuiText::Rhythm::Pad::tone, .isReset = true });
    toneSlider.setWantsKeyboardFocus(true);
    toneSlider.setExplicitFocusOrder(++tabOrder);

    noiseSlider.setup({ .parent = colForm.contentCanvas, .id = padPrefix + CPK::Tn::noise, .title = RhythmGuiText::Rhythm::Pad::noise, .isReset = true });
    noiseSlider.setWantsKeyboardFocus(true);
    noiseSlider.setExplicitFocusOrder(++tabOrder);

    noiseFreqSlider.setup({ .parent = colForm.contentCanvas, .id = padPrefix + CPK::Tn::freq, .title = RhythmGuiText::Rhythm::Pad::noiseFreq, .isReset = true });
    noiseFreqSlider.setWantsKeyboardFocus(true);
    noiseFreqSlider.setExplicitFocusOrder(++tabOrder);

    // TONE / NOISE を実機の設定値で決める。NOISE の VALUE を入れると N.FREQ は止まる
    toneNoiseValue.setupComponent(colForm.contentCanvas, padPrefix, tabOrder, &noiseFreqSlider);

    // 初期状態反映
    mixSlider.setup({ .parent = colForm.contentCanvas, .id = padPrefix + CPK::Tn::mix , .title = RhythmGuiText::Rhythm::Pad::mix, .isReset = true });
    mixSlider.setWantsKeyboardFocus(true);
    mixSlider.setExplicitFocusOrder(++tabOrder);

    mixSetTone.setup({ .parent = colForm.contentCanvas, .title = RhythmGuiText::Rhythm::Pad::tone, .isReset = false, .isResized = false });
    mixSetTone.setWantsKeyboardFocus(true);
    mixSetTone.setExplicitFocusOrder(++tabOrder);
    mixSetTone.onClick = [this] { mixSlider.setValue(0.0, juce::sendNotification); };

    mixSetMix.setup({ .parent = colForm.contentCanvas, .title = RhythmGuiText::Rhythm::Pad::mix, .isReset = false, .isResized = false });
    mixSetMix.setWantsKeyboardFocus(true);
    mixSetMix.setExplicitFocusOrder(++tabOrder);
    mixSetMix.onClick = [this] { mixSlider.setValue(0.5, juce::sendNotification); };

    mixSetNoise.setup({ .parent = colForm.contentCanvas, .title = RhythmGuiText::Rhythm::Pad::noise, .isReset = false, .isResized = false });
    mixSetNoise.setWantsKeyboardFocus(true);
    mixSetNoise.setExplicitFocusOrder(++tabOrder);
    mixSetNoise.onClick = [this] { mixSlider.setValue(1.0, juce::sendNotification); };

    // ワンショット機能トグル
    oneShotButton.setup({ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::oneShot, .title = RhythmGuiText::Rhythm::Pad::oneShot, .isReset = true });
    oneShotButton.setWantsKeyboardFocus(true);
    oneShotButton.setExplicitFocusOrder(++tabOrder);

    // 割り当てキーノート番号
    noteSlider.setup({ .parent = colOptional.contentCanvas, .id = padPrefix + CPK::note, .title = RhythmGuiText::Rhythm::Pad::note, .isReset = true });
    noteSlider.setRange(0, 127, 1);
    noteSlider.setWantsKeyboardFocus(true);
    noteSlider.setExplicitFocusOrder(++tabOrder);
    noteSlider.textFromValueFunction = [](double value) {
        return getNoteName((int)value);
        };
    noteSlider.updateText();

    panCat.setupHwCategory({ .parent = colForm.contentCanvas, .title = RhythmGuiText::Category::pan, .enableChangeDetailVisible = true });

    // パンポット
    panSlider.setup({ .parent = colForm.contentCanvas, .id = padPrefix + CPK::pan, .title = RhythmGuiText::Rhythm::Pad::pan, .isReset = true });
    panSlider.setWantsKeyboardFocus(true);
    panSlider.setExplicitFocusOrder(++tabOrder);
    panSlider.setRange(0.0f, 1.0f);

    panToLBtn.setup(GuiTextButton::Config{ .parent = colForm.contentCanvas, .id = "", .title = RhythmGuiText::Rhythm::Pad::Pan::l, .isReset = false });
    panToLBtn.setWantsKeyboardFocus(true);
    panToLBtn.setExplicitFocusOrder(++tabOrder);
    panToLBtn.onClick = [this]() {
        panSlider.setValue(0.0f, juce::sendNotification);
        };

    panToCBtn.setup(GuiTextButton::Config{ .parent = colForm.contentCanvas, .id = "", .title = RhythmGuiText::Rhythm::Pad::Pan::c, .isReset = false });
    panToCBtn.setWantsKeyboardFocus(true);
    panToCBtn.setExplicitFocusOrder(++tabOrder);
    panToCBtn.onClick = [this]() {
        panSlider.setValue(0.5f, juce::sendNotification);
        };

    panToRBtn.setup(GuiTextButton::Config{ .parent = colForm.contentCanvas, .id = "", .title = RhythmGuiText::Rhythm::Pad::Pan::r, .isReset = false });
    panToRBtn.setWantsKeyboardFocus(true);
    panToRBtn.setExplicitFocusOrder(++tabOrder);
    panToRBtn.onClick = [this]() {
        panSlider.setValue(1.0f, juce::sendNotification);
        };

    fixComponent.setupComponent(colOptional.contentCanvas, padPrefix, tabOrder, "-> 440", 440);

    ampEnvComponent.setupComponent(colAmpEnv.contentCanvas, padPrefix, tabOrder);

    pitchEnvComponent.setupComponent(colPitchEnv.contentCanvas, padPrefix, tabOrder, CPK::pitchAdsr + CPK::bypass, RhythmGuiText::Rhythm::Pad::PitchAdsr::bypass);


    ssgSwEnv256Component.setupComponent(colSsgSwEnv256.contentCanvas, padPrefix, tabOrder, CPK::ssgSwEnv256 + CPK::bypass, RhythmGuiText::Rhythm::Pad::SsgSwEnv256::bypass);

    ssgSwPEnv256Component.setupComponent(colSsgSwPEnv256.contentCanvas, padPrefix, tabOrder, CPK::ssgSwPEnv256 + CPK::bypass, RhythmGuiText::Rhythm::Pad::SsgSwPEnv256::bypass);

    paramEnvComponent.setupComponent(colParamEnv.contentCanvas, padPrefix, tabOrder, ParamEnv::keys().enable, "Enable", true);
    paramEnvComponent.category().onImport = [this] { paramEnvComponent.importParams(); };
    paramEnvComponent.category().onExport = [this] { paramEnvComponent.exportParams(); };

    tapParamComponent.setupComponent(colTapParam.contentCanvas, padPrefix, tabOrder);
    tapParamComponent.category().onImport = [this] { tapParamComponent.importParams(); };
    tapParamComponent.category().onExport = [this] { tapParamComponent.exportParams(); };

    mulDetuneComponent.setupComponent(colOptional.contentCanvas, padPrefix, tabOrder);

    lfoComponent.setupComponent(colLfo.contentCanvas, padPrefix, tabOrder);

    ssgHwEnv.setupComponent(colSsgHwEnv.contentCanvas, padPrefix, tabOrder);
    ssgHwPEnv.setupComponent(colSsgHwPEnv.contentCanvas, padPrefix, tabOrder);
    modComponent.setupComponent(colMod.contentCanvas, padPrefix, tabOrder);
    ampModComponent.setupComponent(colAmpMod.contentCanvas, padPrefix, tabOrder);

    setupGraph();

    // 区分の中身は最初から開いておく。1 列 1 区分にしたので、
    // 畳んだままだと見出しだけの列が並ぶことになる。
    for (auto [group, foldName] : std::initializer_list<std::pair<GuiScrollGroup*, const char*>>{
        { &colForm, "form" }, { &colOptional, "optional" }, { &colAmpEnv, "ampEnv" }, { &colSsgHwEnv, "ssgHwEnv" },
        { &colSsgSwEnv256, "ssgSwEnv256" }, { &colAmpMod, "ampMod" }, { &colPitchEnv, "pitchEnv" },
        { &colSsgHwPEnv, "ssgHwPEnv" }, { &colSsgSwPEnv256, "ssgSwPEnv256" }, { &colMod, "mod" }, { &colLfo, "lfo" },
        { &colParamEnv, "paramEnv" }, { &colTapParam, "tapParam" }, { &colEdit, "edit" },
        })
    {
        // 畳み具合は見出しの文字ではなく、決まった名前で覚える (見出しを直しても消えない)
        groupFolds.add(*group, foldName);

        for (auto* child : group->contentCanvas.getChildren())
        {
            if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child)) cat->setDetailVisible(true);
        }
    }
}

void RhythmPadGui::layout(juce::Rectangle<int> content)
{
    auto area = content;

    // 一番上の帯。TARGET、映すものの切り替え、今指しているパッドの名前。
    // その下へ区切り線を引いて、設定と切り離す。
    {
        auto row = area.removeFromTop(20);
        const auto rowAll = row;
        auto slot = row.removeFromLeft(RhythmGuiValue::Pad::Col::targetWidth);

        layoutMain({ .mainRect = slot, .label = &padTarget.label, .component = &padTarget });

        row.removeFromLeft(RhythmGuiValue::Pad::Col::targetGap);

        // TARGET のすぐ右が、いま指しているものの名前。
        padNameLabel.setBounds(row.removeFromLeft(RhythmGuiValue::Pad::Col::nameWidth).withHeight(18));

        // 名前と切り替えの間だけを空ける。
        row.removeFromLeft(RhythmGuiValue::Pad::Col::nameGap);

        // その右が、どのエンベロープを映すかの切り替え。
        {
            const int w = RhythmGuiValue::Pad::Graph::ModeButtonWidth;

            auto btnRow = row.removeFromLeft(w * 5).withHeight(RhythmGuiValue::Pad::Graph::ButtonHeight);

            graphBtnAmp.setBounds(btnRow.removeFromLeft(w));
            graphBtnPitch.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsg256.setBounds(btnRow.removeFromLeft(w));
            graphBtnSsgP256.setBounds(btnRow.removeFromLeft(w));
            graphBtnParam.setBounds(btnRow);
        }

        // 少し空けて、枠を全て開く・全て閉じる
        groupFolds.layoutButtons(row, RhythmGuiValue::Pad::Graph::ButtonHeight);

        // 帯の背後へ板を敷く。左端から切り替えの右端まで
        padTargetBoard.setBounds(rowAll.withRight(row.getX()).expanded(2, 1));
    }

    padTargetSeparator.layoutComponent(area);

    // ---- 区分は横へ並べる ----
    //
    // 縦に積むと、下のほうの区分が畳まれた見出しの列に埋もれて
    // 見つけられない。横に並べれば、どの区分も丈をいっぱいに使える。
    // あふれたぶんは横へ送る。
    stripViewport.setBounds(area);

    const int colW = RhythmGuiValue::Pad::Col::width;
    const int colGap = RhythmGuiValue::Pad::Col::gap;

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

            auto inner = colArea.reduced(RhythmGuiValue::Group::Padding::width, RhythmGuiValue::Group::Padding::height);

            inner.removeFromTop(RhythmGuiValue::Group::TitlePaddingTop);

            group.setViewportCustomBounds(inner.translated(-colArea.getX(), -colArea.getY()));

            juce::Rectangle<int> rect(0, 0, group.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

            body(rect);

            group.setContentHeight(rect.getY() + 20);
        };

    const auto shown = [this](SimpleView::Cat cat) { return pluginOf(ctx).isSimpleShown(cat); };

    // FORM・PAN・QUALITY は 1 区分ずつでは丈が余るので、1 列へまとめてある。
    layoutCol(colForm, true, [&](juce::Rectangle<int>& rect) {
        volSlider.layoutComponentRow(rect);

        // N ボタンが押されているときだけ値ボタンを出す。
        volNudge.setVisibles(volSlider.isVisibleNudge());

        if (volSlider.isVisibleNudge()) volNudge.layoutComponentRow(rect);

        layoutFormCat(rect);
        layoutPanCat(rect);
        layoutQualityCat(rect);
        });

    // OPTIONAL の下に MUL/DET と FIX を積む (FM 音源のオペレーターと同じ)。
    // どちらかだけを隠すことができるので、それぞれ見て決める。
    layoutCol(colOptional, true, [&](juce::Rectangle<int>& rect) {
        layoutOptionalCat(rect);

        mulDetuneComponent.setCategoryVisible(shown(SimpleView::MulDet));
        mulDetuneComponent.layoutComponent(rect);

        fixComponent.setCategoryVisible(shown(SimpleView::Fix));
        fixComponent.layoutComponent(rect);
        });

    // PARAM ENV[256] (パッド)。OPTIONAL / MUL/DET / FIX の右に、独立した列で置く
    layoutCol(colParamEnv, shown(SimpleView::ParamEnv), [&](juce::Rectangle<int>& rect) {
        paramEnvComponent.setCategoryVisible(true);
        paramEnvComponent.layoutComponent(rect);
        });

    // TAP PARAM SEQUENCER (パッド)。PARAM ENV の右
    layoutCol(colTapParam, shown(SimpleView::TapParam), [&](juce::Rectangle<int>& rect) {
        tapParamComponent.setCategoryVisible(true);
        tapParamComponent.layoutComponent(rect);
        });

    layoutCol(colAmpEnv, shown(SimpleView::AmpEnv), [&](juce::Rectangle<int>& rect) {
        ampEnvComponent.setCategoryVisible(true);
        ampEnvComponent.layoutComponent(rect);
        });

    layoutCol(colSsgHwEnv, shown(SimpleView::SsgHwAmpEnv), [&](juce::Rectangle<int>& rect) {
        ssgHwEnv.setCategoryVisible(true);
        ssgHwEnv.layoutComponent(rect);
        });

    layoutCol(colSsgSwEnv256, shown(SimpleView::SsgSwAmpEnv256), [&](juce::Rectangle<int>& rect) {
        ssgSwEnv256Component.setCategoryVisible(true);
        ssgSwEnv256Component.layoutComponent(rect);
        });

    layoutCol(colAmpMod, shown(SimpleView::WtAmpMod), [&](juce::Rectangle<int>& rect) {
        ampModComponent.setCategoryVisible(true);
        ampModComponent.layoutComponent(rect);
        });

    layoutCol(colPitchEnv, shown(SimpleView::PitchEnv), [&](juce::Rectangle<int>& rect) {
        pitchEnvComponent.setCategoryVisible(true);
        pitchEnvComponent.layoutComponent(rect);
        });

    layoutCol(colSsgHwPEnv, shown(SimpleView::SsgHwPitchEnv), [&](juce::Rectangle<int>& rect) {
        ssgHwPEnv.setCategoryVisible(true);
        ssgHwPEnv.layoutComponent(rect);
        });

    layoutCol(colSsgSwPEnv256, shown(SimpleView::SsgSwPitchEnv256), [&](juce::Rectangle<int>& rect) {
        ssgSwPEnv256Component.setCategoryVisible(true);
        ssgSwPEnv256Component.layoutComponent(rect);
        });

    layoutCol(colMod, true, [&](juce::Rectangle<int>& rect) { modComponent.layoutComponent(rect); });

    layoutCol(colLfo, shown(SimpleView::Lfo), [&](juce::Rectangle<int>& rect) {
        lfoComponent.setCategoryVisible(true);
        lfoComponent.layoutComponent(rect);
        });

    // EDIT (パッド)。区分の並びの一番右
    layoutCol(colEdit, true, [&](juce::Rectangle<int>& rect) {
        padEditComponent.layoutComponentRow(rect);
        });

    stripCanvas.setSize(juce::jmax(1, x - colGap), colH);
}

void RhythmPadGui::removeLoadButtonListener(AudioPlugin2686VEditor* editor)
{
    loadButton.removeListener(editor);
}

bool RhythmPadGui::isThis(juce::Button* button)
{
    return button == &loadButton;
}

void RhythmPadGui::layoutFormCat(Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .component = &formCat });

    bool visible = formCat.isDetailVisible();

    loadButton.setVisible(visible);
    fileNameLabel.setVisible(visible);
    samplePreview.setVisible(visible);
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
        layoutRowRhythmPadPcmFile({ .rect = rect, .loadBtn = &loadButton, .filenameLabel = &fileNameLabel, .clearBtn = &clearButton });

        samplePreview.setBounds(rect.removeFromTop(GuiWavePreview::defaultHeight));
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

void RhythmPadGui::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityPcmComponent.layoutComponent(rect);
}

void RhythmPadGui::layoutPanCat(juce::Rectangle<int>& rect)
{
    layoutRowCategory({ .rowRect = rect, .label = &panCat });

    bool visible = panCat.isDetailVisible();

    panSlider.setVisibleWithLabel(visible);
    panToLBtn.setVisible(visible);
    panToCBtn.setVisible(visible);
    panToRBtn.setVisible(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .label = &panSlider.label, .component = &panSlider });
        layoutRowThreeComps({
            .rect = rect,
            .comp1 = &panToLBtn, .comp2 = &panToCBtn, .comp3 = &panToRBtn
            });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void RhythmPadGui::layoutOptionalCat(juce::Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .label = &optionalCat });

    bool visible = optionalCat.isDetailVisible();

    oneShotButton.setVisible(visible);
    optOneShotSepTop.setVisible(visible);
    optOneShotSepBottom.setVisible(visible);
    padDelaySlider.setVisibles(visible);
    padDelayNudge.setVisibles(visible && padDelaySlider.isVisibleNudge());
    optDelaySeparator.setVisible(visible);
    speedSlider.setVisibleWithLabel(visible);
    optSpeedSeparator.setVisible(visible);
    loopCountSlider.setVisibleWithLabel(visible);
    loopCountButtons.setVisibles(visible && loopCountSlider.isVisibleNudge());
    optCountSeparator.setVisible(visible);
    pcmOffsetSlider.setVisibleWithLabel(visible);
    pcmRatioSlider.setVisibleWithLabel(visible);
    loopPointEnableButton.setVisible(visible);
    loopPointStartSlider.setVisibleWithLabel(visible);
    loopPointEndSlider.setVisibleWithLabel(visible);
    noteSlider.setVisibleWithLabel(visible);

    if (visible) {
        padDelaySlider.layoutComponentRow(rect);

        if (padDelaySlider.isVisibleNudge()) padDelayNudge.layoutComponentRow(rect);

        optDelaySeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .label = &speedSlider.label, .component = &speedSlider });
        optSpeedSeparator.layoutComponent(rect);
        loopCountSlider.layoutComponentRow(rect);
        if (loopCountSlider.isVisibleNudge()) loopCountButtons.layoutComponentRow(rect);
        optCountSeparator.layoutComponent(rect);
        layoutRow({ .rowRect = rect, .label = &pcmOffsetSlider.label, .component = &pcmOffsetSlider });
        layoutRow({ .rowRect = rect, .label = &pcmRatioSlider.label, .component = &pcmRatioSlider, });
        optOneShotSepTop.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &oneShotButton });

        optOneShotSepBottom.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &loopPointEnableButton });
        layoutRow({ .rowRect = rect, .label = &loopPointStartSlider.label, .component = &loopPointStartSlider, });
        layoutRow({ .rowRect = rect, .label = &loopPointEndSlider.label, .component = &loopPointEndSlider, });
        layoutRow({ .rowRect = rect, .label = &noteSlider.label, .component = &noteSlider, });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

// つまみが動いたら、上の絵を描き直してもらうためのつなぎ。
//
// グラフそのものはここには無い。パッドの数だけ同時に出るので、
// 設定の側で持つわけにいかない。
void RhythmPadGui::setupGraph()
{
    auto repaintGraph = [this]() {
        if (this->isUpdatingGraph) return; // 既に更新中なら無視

        // 旗は必ず下ろす。途中で抜けたときに立ちっぱなしになると、
        // 以後グラフの更新が全部素通りしてしまうため。
        const juce::ScopedValueSetter<bool> guard(this->isUpdatingGraph, true);

        if (this->onParamsChanged) this->onParamsChanged();
        };

    ampEnvComponent.setupGraph(repaintGraph);

    pitchEnvComponent.setupGraph(repaintGraph);


    ssgSwEnv256Component.setupGraph(repaintGraph);

    ssgSwPEnv256Component.setupGraph(repaintGraph);

    paramEnvComponent.setupGraph(repaintGraph);
}

// 枠に出す波形を作り直す。
//
// 枠はパッドの数だけ同時に出るので、つまみから値を読むわけにいかない。
// 接頭辞を頼りにパラメータから直に採る。
void GuiRhythm::updatePadPreview(int p)
{
    // 読み込み中は溜めておき、読み終えてから 1 度だけ作り直す
    if (GuiRefresh::defer(this, [this, p] { updatePadPreview(p); })) return;

    auto& cell = cells[(size_t)p];
    const auto& data = pluginOf(ctx).rhythmPreviewBuffers[p];

    if (data.empty()) {
        cell.preview().clear();

        return;
    }

    auto& apvts = pluginOf(ctx).apvts;
    const juce::String code = RhythmPrKey::prefix + RhythmPrKey::pad + juce::String(p);

    auto env = WavePreviewSource::audioFile(
        data,
        pluginOf(ctx).rhythmPreviewRates[p],
        GuiGraphValues::value(apvts, code + CPK::pcmOffset),
        GuiGraphValues::value(apvts, code + CPK::pcmRatio));

    cell.preview().setEnvelope(env.mins, env.maxs);

    // ループ位置は切り出した範囲に対する 0.0〜1.0。使うときだけ出す。
    std::vector<float> markers;

    if (GuiGraphValues::flag(apvts, code + CPK::lpEnable)) {
        markers.push_back(GuiGraphValues::value(apvts, code + CPK::lpStart));
        markers.push_back(GuiGraphValues::value(apvts, code + CPK::lpEnd));
    }

    cell.preview().setMarkers(markers);
}

// 枠に出すエンベロープを描き直す。
void GuiRhythm::updatePadGraph(int p)
{
    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    const bool isCurveMode = pluginOf(ctx).prCurve.getEnable();
    auto& apvts = pluginOf(ctx).apvts;
    auto& graph = cells[(size_t)p].graph();

    const juce::String code = RhythmPrKey::prefix + RhythmPrKey::pad + juce::String(p);
    const GuiEnvGraphMode mode = padPanel.graphMode();

    if (mode == GuiEnvGraphMode::Pitch) {
        // KEEP のときはカーブを効かせない。音の側も補間そのものを止めてある。
        const bool keepOn = GuiGraphValues::pitchEnvKeep(apvts, code);

        graph.updateBypass(GuiGraphValues::flag(apvts, code + CPK::pitchAdsr + CPK::bypass));
        graph.setKeepLevels(keepOn);
        graph.updatePitchEnv(GuiGraphValues::pitchEnv(apvts, code), keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, 0);
        graph.setLiveSource(GuiGraphValues::liveOf(ctx.audioProcessor.stepTables, code + LiveKey::pitchEnv), ctx.audioProcessor.envLiveRate());
    }
    else if (mode == GuiEnvGraphMode::SsgSw256) {
        const auto v = GuiGraphValues::ssgSwEnv256(apvts, ctx.audioProcessor.stepTables, code);
        const bool keepOn = GuiGraphValues::ssgSwEnv256Keep(apvts, code);

        graph.updateBypass(GuiGraphValues::flag(apvts, code + CPK::ssgSwEnv256 + CPK::bypass));
        graph.setKeepLevels(keepOn);
        graph.updateSsgSwEnv256(v, keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, 0);
        graph.setLiveSource(GuiGraphValues::liveOfTable(ctx.audioProcessor.stepTables, ctx.audioProcessor.patterns.tableKeyFor(code + CPK::ssgSwEnv256)), ctx.audioProcessor.envLiveRate());
    }
    else if (mode == GuiEnvGraphMode::SsgSwP256) {
        const auto v = GuiGraphValues::ssgSwPEnv256(apvts, ctx.audioProcessor.stepTables, code);
        const bool keepOn = GuiGraphValues::ssgSwPEnv256Keep(apvts, code);

        graph.updateBypass(GuiGraphValues::flag(apvts, code + CPK::ssgSwPEnv256 + CPK::bypass));
        graph.setKeepLevels(keepOn);
        graph.updateSsgSwPEnv256(v, keepOn ? nullptr : p_curveCore, keepOn ? false : isCurveMode, 0);
        graph.setLiveSource(GuiGraphValues::liveOfTable(ctx.audioProcessor.stepTables, ctx.audioProcessor.patterns.tableKeyFor(code + CPK::ssgSwPEnv256)), ctx.audioProcessor.envLiveRate());
    }
    // PARAM ENV[256] (4.3.0)。値は TARGET の組から。鳴っている位置も出す
    else if (mode == GuiEnvGraphMode::ParamEnv256) {
        GuiComponentStepEnv::drawParamGraph(graph, ctx, padPanel.paramEnvSpec(), code);
    }
    else {
        graph.updateBypass(GuiGraphValues::ampEnvBypassed(apvts, code));
        graph.updateAmpEnv(GuiGraphValues::ampEnv(apvts, code), p_curveCore, isCurveMode, 0);
        graph.setLiveSource(GuiGraphValues::liveOf(ctx.audioProcessor.stepTables, code + LiveKey::ampEnv), ctx.audioProcessor.envLiveRate());
    }

    graph.repaint();
}

// 絵をまとめて切り替える。
//
// 絵そのものは入れ物のほうが持っているので、決めたことだけを伝える。
void RhythmPadGui::setGraphMode(GuiEnvGraphMode mode)
{
    currentGraphMode = mode;

    // 札は排他。押したものだけを入れる。
    graphBtnAmp.setToggleState(mode == GuiEnvGraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GuiEnvGraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GuiEnvGraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GuiEnvGraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GuiEnvGraphMode::ParamEnv256, juce::dontSendNotification);

    if (onGraphModeChange) onGraphModeChange(mode);
}

// TARGET が指すパッドへ、設定の束縛を丸ごと移す。
//
// パッドごとに区分をひとそろい並べるのをやめたので、指し先はここで
// 差し替える。見た目は組み直さない。
void RhythmPadGui::rebind(int index)
{
    m_padIndex = index;

    const juce::String padPrefix = RhythmPrKey::prefix + RhythmPrKey::pad + juce::String(index);

    padNameLabel.setIndex(index);

    qualityPcmComponent.rebind(padPrefix);

    padDelaySlider.getSlider().rebind(padPrefix + CPK::delay);
    speedSlider.rebind(padPrefix + CPK::speed);
    loopCountSlider.getSlider().rebind(padPrefix + CPK::lpCount);
    pcmOffsetSlider.rebind(padPrefix + CPK::pcmOffset);
    pcmRatioSlider.rebind(padPrefix + CPK::pcmRatio);
    loopPointEnableButton.rebind(padPrefix + CPK::lpEnable);
    loopPointStartSlider.rebind(padPrefix + CPK::lpStart);
    loopPointEndSlider.rebind(padPrefix + CPK::lpEnd);

    volSlider.getSlider().rebind(padPrefix + CPK::vol);
    toneSlider.rebind(padPrefix + CPK::Tn::tone);
    noiseSlider.rebind(padPrefix + CPK::Tn::noise);
    noiseFreqSlider.rebind(padPrefix + CPK::Tn::freq);
    toneNoiseValue.rebind(padPrefix);
    mixSlider.rebind(padPrefix + CPK::Tn::mix);
    oneShotButton.rebind(padPrefix + CPK::oneShot);
    noteSlider.rebind(padPrefix + CPK::note);
    panSlider.rebind(padPrefix + CPK::pan);

    fixComponent.rebind(padPrefix);
    ampEnvComponent.rebind(padPrefix);
    pitchEnvComponent.rebind(padPrefix);
    ssgSwEnv256Component.rebind(padPrefix);
    ssgSwPEnv256Component.rebind(padPrefix);
    paramEnvComponent.rebind(padPrefix);
    tapParamComponent.rebind(padPrefix);
    mulDetuneComponent.rebind(padPrefix);
    lfoComponent.rebind(padPrefix);
    ssgHwEnv.rebind(padPrefix);
    ssgHwPEnv.rebind(padPrefix);
    modComponent.rebind(padPrefix);
    ampModComponent.rebind(padPrefix);

    // 読み込んでいるファイルの名前と波形も、指し先のものへ。
    updateFileNameFromProcessor();
}

// 今指しているパッドが読んでいるファイルの名前を、処理側から取り直す。
//
// 名前は画面が覚えているのではなく、処理側の持ち物。指し先を変えた
// ときは、そちらから読み直さないと前のパッドの名前が残る。
void RhythmPadGui::updateFileNameFromProcessor()
{
    const juce::String path = pluginOf(ctx).rhythmFilePaths[(size_t)m_padIndex];

    updatePadFileName(path.isNotEmpty()
        ? pluginOf(ctx).resolvePath(path).getFileName()
        : Io::empty);
}

void RhythmPadGui::importToneNoiseParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultToneNoiseParamDir,
        { EditorGuiText::ParamBrowser::kindToneNoise },
        [this](const juce::File& file) { applyToneNoiseParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void RhythmPadGui::applyToneNoiseParamFile(const juce::File& file)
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

void RhythmPadGui::exportToneNoiseParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultToneNoiseParamDir,
        { EditorGuiText::ParamBrowser::kindToneNoise }, Io::Extension::ToneNoiseParam,
        [this](const juce::File& file) { writeToneNoiseParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void RhythmPadGui::writeToneNoiseParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultToneNoiseParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(toneNoiseFormat);
    writeToneNoiseParams(writer);

    CategoryLabel::write(formCat, writer, file);
    writer.writeTo(file);
}

void RhythmPadGui::importLfoParam() {
    lfoComponent.importParams();
}

void RhythmPadGui::exportLfoParam() {
    lfoComponent.exportParams();
}

void RhythmPadGui::importAmpEnvParam() {
    ampEnvComponent.importParams();
}

void RhythmPadGui::exportAmpEnvParam() {
    ampEnvComponent.exportParams();
}

void RhythmPadGui::importPitchEnvParam() {
    pitchEnvComponent.importParams();
}

void RhythmPadGui::exportPitchEnvParam() {
    pitchEnvComponent.exportParams();
}

void RhythmPadGui::importWtModParam() { modComponent.importParams(); }

void RhythmPadGui::exportWtModParam() { modComponent.exportParams(); }

void RhythmPadGui::importWtAmpModParam() { ampModComponent.importParams(); }

void RhythmPadGui::exportWtAmpModParam() { ampModComponent.exportParams(); }

void RhythmPadGui::importSsgHwEnvParam() {
    ssgHwEnv.importParams();
}

void RhythmPadGui::exportSsgHwEnvParam() {
    ssgHwEnv.exportParams();
}

void RhythmPadGui::importSsgHwPEnvParam() {
    ssgHwPEnv.importParams();
}

void RhythmPadGui::exportSsgHwPEnvParam() {
    ssgHwPEnv.exportParams();
}

void RhythmPadGui::importSsgSwEnv256Param() {
    ssgSwEnv256Component.importParams();
}

void RhythmPadGui::exportSsgSwEnv256Param() {
    ssgSwEnv256Component.exportParams();
}

void RhythmPadGui::importSsgSwPEnv256Param() {
    ssgSwPEnv256Component.importParams();
}

void RhythmPadGui::exportSsgSwPEnv256Param() {
    ssgSwPEnv256Component.exportParams();
}

void RhythmPadGui::importDetuneParam() {
    mulDetuneComponent.importParams();
}

void RhythmPadGui::exportDetuneParam() {
    mulDetuneComponent.exportParams();
}

void RhythmPadGui::importPcmPlayParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindPcmPlay },
        [this](const juce::File& file) { applyPcmPlayParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void RhythmPadGui::applyPcmPlayParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;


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

            setImportingPcmPlayParams(lines, index);
        }

        Io::ParamWriter writer(pcmPlayFormat);

        writePcmPlayParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, pcmPlayFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    pcmOffsetSlider.setValue(reader->getFloat("pcmOffset", (float)pcmOffsetSlider.getValue()), juce::sendNotification);
    padDelaySlider.setValue(reader->getFloat("delay", (float)padDelaySlider.getValue()), juce::sendNotification);
    speedSlider.setValue(reader->getFloat("speed", (float)speedSlider.getValue()), juce::sendNotification);
    pcmRatioSlider.setValue(reader->getFloat("pcmRatio", (float)pcmRatioSlider.getValue()), juce::sendNotification);
    loopPointEnableButton.setToggleState(reader->getBool("loopPointEnable", loopPointEnableButton.getToggleState()), juce::sendNotification);
    loopPointStartSlider.setValue(reader->getFloat("loopPointStart", (float)loopPointStartSlider.getValue()), juce::sendNotification);
    loopPointEndSlider.setValue(reader->getFloat("loopPointEnd", (float)loopPointEndSlider.getValue()), juce::sendNotification);
    loopCountSlider.setValue(reader->getFloat("loopCount", (float)loopCountSlider.getValue()), juce::sendNotification);
}

void RhythmPadGui::exportPcmPlayParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindPcmPlay }, Io::Extension::PcmPlayParam,
        [this](const juce::File& file) { writePcmPlayParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void RhythmPadGui::writePcmPlayParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(pcmPlayFormat);
    writePcmPlayParams(writer);

    writer.writeTo(file);
}

void RhythmPadGui::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindPcmQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void RhythmPadGui::applyQualityParamFile(const juce::File& file)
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

void RhythmPadGui::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindPcmQuality }, Io::Extension::PcmQualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void RhythmPadGui::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(pcmQualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityPcmComponent.category(), writer, file);
    writer.writeTo(file);
}

// パッド 1 つぶん。並びの中のひとつを渡してもらう。
void RhythmPadGui::readParams(int p, const Io::ParamReader& r) {
    // 場所はプロセッサが持っているものを使う。ラベルはファイル名だけを
    // 出しているので、そこから File を作ることはできない。
    auto path = pluginOf(ctx).resolveStoredPath(r.getString("filePath", pluginOf(ctx).rhythmFilePaths[p]), pluginOf(ctx).defaultSampleDir);

    // 別のファイルへ変わるなら、いま持っているものを先に外す
    if (pluginOf(ctx).rhythmFilePaths[p] != path) {
        pluginOf(ctx).unloadRhythmFile(p);
    }

    // 名前は updatePadFileName を通す。ラベルだけを書き換えると、
    // 波形プレビューが前のサンプルを指したまま残るため。
    if (Io::isFilePath(path)) {
        juce::File target(path);

        pluginOf(ctx).loadRhythmFile(target, p);
        updatePadFileName(target.getFileName());
    }
    else {
        updatePadFileName(Io::empty);
    }

    // 名前 (4.5.0)。無いファイルでは、読み込んだ音声のファイル名のまま
    NameLabel::read(ctx, r, NameLabel::rhythmPads(RhythmPrValue::pads), p);
    CategoryLabel::readAll(ctx, r, NameLabel::rhythmPads(RhythmPrValue::pads).key(p) + "_");

    volSlider.setValue(r.getFloat("vol", (float)volSlider.getValue()), juce::sendNotification);
    panSlider.setValue(r.getFloat("pan", (float)panSlider.getValue()), juce::sendNotification);
    oneShotButton.setToggleState(r.getBool("oneShot", oneShotButton.getToggleState()), juce::sendNotification);
    noteSlider.setValue(r.getInt("note", (int)noteSlider.getValue()), juce::sendNotification);
    toneSlider.setValue(r.getFloat("tone", (float)toneSlider.getValue()), juce::sendNotification);
    noiseSlider.setValue(r.getFloat("noise", (float)noiseSlider.getValue()), juce::sendNotification);
    noiseFreqSlider.setValue(r.getFloat("noiseFreq", (float)noiseFreqSlider.getValue()), juce::sendNotification);
    toneNoiseValue.readParams(r);
    mixSlider.setValue(r.getFloat("mix", (float)mixSlider.getValue()), juce::sendNotification);
    pcmOffsetSlider.setValue(r.getFloat("pcmOffset", (float)pcmOffsetSlider.getValue()), juce::sendNotification);
    padDelaySlider.setValue(r.getFloat("delay", (float)padDelaySlider.getValue()), juce::sendNotification);
    speedSlider.setValue(r.getFloat("speed", (float)speedSlider.getValue()), juce::sendNotification);
    pcmRatioSlider.setValue(r.getFloat("pcmRatio", (float)pcmRatioSlider.getValue()), juce::sendNotification);
    loopPointEnableButton.setToggleState(r.getBool("loopPointEnable", loopPointEnableButton.getToggleState()), juce::sendNotification);
    loopPointStartSlider.setValue(r.getFloat("loopPointStart", (float)loopPointStartSlider.getValue()), juce::sendNotification);
    loopPointEndSlider.setValue(r.getFloat("loopPointEnd", (float)loopPointEndSlider.getValue()), juce::sendNotification);
    loopCountSlider.setValue(r.getFloat("loopCount", (float)loopCountSlider.getValue()), juce::sendNotification);

    // Components
    fixComponent.readParams(r, "fix");
    ampEnvComponent.readParams(r, "ampEnv");
    pitchEnvComponent.readParams(r, "pitchEnv");
    ssgHwEnv.readParams(r, "ssgHwEnv");
    ssgHwPEnv.readParams(r, "ssgHwPEnv");
    modComponent.readParams(r, "wtMod");
    ampModComponent.readParams(r, "wtAmpMod");
    ssgSwEnv256Component.readParams(r, "ssgSwEnv256");
    ssgSwPEnv256Component.readParams(r, "ssgSwPEnv256");
    paramEnvComponent.readParams(r, "paramEnv");
    tapParamComponent.readParams(r, "tapParam");
    mulDetuneComponent.readParams(r, "mulDetune");
    lfoComponent.readParams(r, "lfo");
    qualityPcmComponent.readParams(r, "qualityPcm");
}

void RhythmPadGui::writeParams(int p, Io::ParamWriter& w) {
    NameLabel::write(ctx, w, NameLabel::rhythmPads(RhythmPrValue::pads), p);
    CategoryLabel::writeAll(ctx, w, NameLabel::rhythmPads(RhythmPrValue::pads).key(p) + "_");

    // 名前ではなく場所を残す。読み戻すときに File を作れるようにするため。
    w.set("filePath", pluginOf(ctx).toStoredPath(pluginOf(ctx).rhythmFilePaths[p], pluginOf(ctx).defaultSampleDir, false));

    w.set("vol", (float)volSlider.getValue());
    w.set("pan", (float)panSlider.getValue());
    w.set("oneShot", oneShotButton.getToggleState());
    w.set("note", (int)noteSlider.getValue());
    w.set("tone", (float)toneSlider.getValue());
    w.set("noise", (float)noiseSlider.getValue());
    w.set("noiseFreq", (float)noiseFreqSlider.getValue());
    toneNoiseValue.writeParams(w);
    w.set("mix", (float)mixSlider.getValue());
    w.set("pcmOffset", (float)pcmOffsetSlider.getValue());
    w.set("delay", (float)padDelaySlider.getValue());
    w.set("speed", (float)speedSlider.getValue());
    w.set("pcmRatio", (float)pcmRatioSlider.getValue());
    w.set("loopPointEnable", loopPointEnableButton.getToggleState());
    w.set("loopPointStart", (float)loopPointStartSlider.getValue());
    w.set("loopPointEnd", (float)loopPointEndSlider.getValue());
    w.set("loopCount", (float)loopCountSlider.getValue());

    // Components
    fixComponent.writeParams(w, "fix");
    ampEnvComponent.writeParams(w, "ampEnv");
    pitchEnvComponent.writeParams(w, "pitchEnv");
    ssgHwEnv.writeParams(w, "ssgHwEnv");
    ssgHwPEnv.writeParams(w, "ssgHwPEnv");
    modComponent.writeParams(w, "wtMod");
    ampModComponent.writeParams(w, "wtAmpMod");
    ssgSwEnv256Component.writeParams(w, "ssgSwEnv256");
    ssgSwPEnv256Component.writeParams(w, "ssgSwPEnv256");
    paramEnvComponent.writeParams(w, "paramEnv");
    tapParamComponent.writeParams(w, "tapParam");
    mulDetuneComponent.writeParams(w, "mulDetune");
    lfoComponent.writeParams(w, "lfo");
    qualityPcmComponent.writeParams(w, "qualityPcm");
}

GuiRhythm::GuiRhythm(const GuiContext& context) :
    GuiBase(context),
    mainGroup(context),
    presetName(context),
    levelComponent(context),
    unisonComponent(context),
    tapMajorCat(context),
    tapAmpSeq(context, GuiComponentTapSeq::Kind::Amp),
    tapPitchSeq(context, GuiComponentTapSeq::Kind::Pitch),
    tapParamSeq(context, ParamModCatalog::rhythm()),
    paramEnvMajorCat(context),
    paramEnv(context, GuiComponentParamEnv::channelSpec(ParamModCatalog::rhythm(), RhythmPrValue::pads)),
    midiComponent(context),
    editComponent(context),
    utilityCat(context),
    padIeToggle(context),
    chIeToggle(context),
    pathRoot(context),
    broadcastLevelButton(context),
    ieToneNoise(context),
    ieLfo(context),
    ieAmpEnv(context),
    iePitchEnv(context),
    ieSsgHwEnv(context),
    ieSsgHwPEnv(context),
    ieWtMod(context),
    ieWtAmpMod(context),
    ieSsgSwEnv256(context),
    ieSsgSwPEnv256(context),
    ieDetune(context),
    ieQuality(context),
    iePcmPlay(context),
	ieChPadParam(context),
    uSep003(context),
    ieUnison(context),
    ieChParam(context),
    padPanel(context),
    cells{ { {context}, {context}, {context}, {context}, {context}, {context}, {context}, {context} } },
    bigCell(context)
{
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
}


// TARGET を鍵で動かす。中身は GuiBase の共通の手続きへ預けてある。
bool GuiRhythm::keyPressed(const juce::KeyPress& key)
{
    return moveTargetByKey(padPanel.targetSlider(), key);
}
void GuiRhythm::setup()
{
    p_curveCore = pluginOf(ctx).getCurveCore();

    const juce::String code = RhythmPrKey::prefix;
    int tabOrder = 1;


    mainGroup.setup(*this, RhythmGuiText::Group::mainGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    unisonComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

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

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = RhythmGuiText::Category::util, .enableChangeDetailVisible = true });
    padIeToggle.setupComponent(mainGroup.contentCanvas, "PAD IM/EX", tabOrder);
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    // 音声・波形ファイルの場所をどこからの相対で書くか (環境設定)
    pathRoot.setupComponent(mainGroup.contentCanvas, tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = RhythmGuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };

    ieToneNoise.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Tone/Noise");
    ieToneNoise.onClickImport = [this] { const int padIndex = currentPad(); importToneNoiseParam(padIndex); };
    ieToneNoise.onClickExport = [this] { const int padIndex = currentPad(); exportToneNoiseParam(padIndex); };

    ieLfo.setupComponentOp(mainGroup.contentCanvas, tabOrder, "LFO");
    ieLfo.onClickImport = [this] { const int padIndex = currentPad(); importLfoParam(padIndex); };
    ieLfo.onClickExport = [this] { const int padIndex = currentPad(); exportLfoParam(padIndex); };

    ieDetune.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Detune");
    ieDetune.onClickImport = [this] { const int padIndex = currentPad(); importDetuneParam(padIndex); };
    ieDetune.onClickExport = [this] { const int padIndex = currentPad(); exportDetuneParam(padIndex); };

    ieAmpEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Amp Env");
    ieAmpEnv.onClickImport = [this] { const int padIndex = currentPad(); importAmpEnvParam(padIndex); };
    ieAmpEnv.onClickExport = [this] { const int padIndex = currentPad(); exportAmpEnvParam(padIndex); };

    iePitchEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Pitch Env");
    iePitchEnv.onClickImport = [this] { const int padIndex = currentPad(); importPitchEnvParam(padIndex); };
    iePitchEnv.onClickExport = [this] { const int padIndex = currentPad(); exportPitchEnvParam(padIndex); };

    ieSsgHwEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG HW Env");
    ieSsgHwEnv.onClickImport = [this] { padPanel.importSsgHwEnvParam(); };
    ieSsgHwEnv.onClickExport = [this] { padPanel.exportSsgHwEnvParam(); };
    ieSsgHwPEnv.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv");
    ieSsgHwPEnv.onClickImport = [this] { padPanel.importSsgHwPEnvParam(); };
    ieSsgHwPEnv.onClickExport = [this] { padPanel.exportSsgHwPEnvParam(); };

    ieWtMod.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Modulation");
    ieWtMod.onClickImport = [this] { padPanel.importWtModParam(); };
    ieWtMod.onClickExport = [this] { padPanel.exportWtModParam(); };
    ieWtAmpMod.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Amp Mod");
    ieWtAmpMod.onClickImport = [this] { padPanel.importWtAmpModParam(); };
    ieWtAmpMod.onClickExport = [this] { padPanel.exportWtAmpModParam(); };


    ieSsgSwEnv256.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG SW E256");
    ieSsgSwEnv256.onClickImport = [this] { const int padIndex = currentPad(); importSsgSwEnv256Param(padIndex); };
    ieSsgSwEnv256.onClickExport = [this] { const int padIndex = currentPad(); exportSsgSwEnv256Param(padIndex); };

    ieSsgSwPEnv256.setupComponentOp(mainGroup.contentCanvas, tabOrder, "SSG SW P256");
    ieSsgSwPEnv256.onClickImport = [this] { const int padIndex = currentPad(); importSsgSwPEnv256Param(padIndex); };
    ieSsgSwPEnv256.onClickExport = [this] { const int padIndex = currentPad(); exportSsgSwPEnv256Param(padIndex); };

    ieQuality.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Quality");
    ieQuality.onClickImport = [this] { const int padIndex = currentPad(); importQualityParam(padIndex); };
    ieQuality.onClickExport = [this] { const int padIndex = currentPad(); exportQualityParam(padIndex); };

    iePcmPlay.setupComponentOp(mainGroup.contentCanvas, tabOrder, "PCM Play");
    iePcmPlay.onClickImport = [this] { const int padIndex = currentPad(); importPcmPlayParam(padIndex); };
    iePcmPlay.onClickExport = [this] { const int padIndex = currentPad(); exportPcmPlayParam(padIndex); };

    ieChPadParam.setupComponentOp(mainGroup.contentCanvas, tabOrder, "Pad Params");
    ieChPadParam.onClickImport = [this] { const int padIndex = currentPad(); importPadChParam(padIndex); };
    ieChPadParam.onClickExport = [this] { const int padIndex = currentPad(); exportPadChParam(padIndex); };

    uSep003.setupComponent(mainGroup.contentCanvas);

    ieUnison.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Unison", unisonComponent);

    ieChParam.setupComponent(mainGroup.contentCanvas, tabOrder, "CH Params");
    ieChParam.onClickImport = [this] { importChParam(); };
    ieChParam.onClickExport = [this] { exportChParam(); };

    // 区分の見出しの右クリックの IMPORT / EXPORT を、UTILITY の [IM] / [EX] とつなぐ。
    // 部品ごと渡したもの (setupComponentFor) は、そこでつないである。
    ieQuality.bindCategory(padPanel.qualityPcmComponent.category());
    ieToneNoise.bindCategory(padPanel.formCat);
    ieLfo.bindCategory(padPanel.lfoComponent.category());
    ieDetune.bindCategory(padPanel.mulDetuneComponent.category());
    ieAmpEnv.bindCategory(padPanel.ampEnvComponent.category());
    iePitchEnv.bindCategory(padPanel.pitchEnvComponent.category());
    ieSsgHwEnv.bindCategory(padPanel.ssgHwEnv.category());
    ieSsgHwPEnv.bindCategory(padPanel.ssgHwPEnv.category());
    ieWtMod.bindCategory(padPanel.modComponent.category());
    ieWtAmpMod.bindCategory(padPanel.ampModComponent.category());
    ieSsgSwEnv256.bindCategory(padPanel.ssgSwEnv256Component.category());
    ieSsgSwPEnv256.bindCategory(padPanel.ssgSwPEnv256Component.category());

    // ---- 上の絵と、下の設定 ----
    //
    // 絵はパッドの数だけ。設定はひとそろいだけ置き、TARGET で
    // 指し先を切り替える。
    // TARGET の大きな枠。押しても何もしない (見るだけ)
    bigCell.setup(*this, -1, "", true);
    bigCell.setActive(true);

    for (int i = 0; i < RhythmPrValue::pads; ++i)
    {
        cells[(size_t)i].setup(*this, i, "", true);
        cells[(size_t)i].useNameLabels(NameLabel::rhythmPads(RhythmPrValue::pads));

        updatePadPreview(i);
        updatePadGraph(i);
        cells[(size_t)i].onSelect = [this](int index) {
            padPanel.targetSlider().setValue(index + 1, juce::sendNotification);
            };
    }


    padPanel.setup(*this, tabOrder);

    padPanel.onTargetChange = [this] { applyPadTarget(); };

    // 設定のつまみが動いたら、指しているパッドの絵を描き直す。
    // 指していないパッドは値が変わらないので、触らなくてよい。
    padPanel.onParamsChanged = [this] { updatePadGraph(currentPad()); };

    // 映すものは絵ごとではなく全部そろえる。並べた絵を見比べる
    // ためのものなので、一枚ずつ違うものを映しても比べようがない。
    padPanel.onGraphModeChange = [this](GuiEnvGraphMode mode) {
        for (int i = 0; i < RhythmPrValue::pads; ++i) updatePadGraph(i);
        };

    // 前に開いていたときの指し先から始める。
    const int saved = (int)pluginOf(ctx).apvts.state.getProperty(ProcessorStateKey::rhythmTarget, 0);

    padPanel.targetSlider().setValue(juce::jlimit(0, RhythmPrValue::pads - 1, saved) + 1, juce::dontSendNotification);

    applyPadTarget();

    midiComponent.setupComponent(mainGroup.contentCanvas, tabOrder);

    // EDIT。Level -> All Ch などは UTILITY からここへ移した
    // 1 つのパッドを、いくつかのパッドへ写す (Duplicate Pad Params)
    editComponent.setupComponent({
        .parent = mainGroup.contentCanvas,
        .code = code,
        .unitDuplicate = GuiComponentEdit::UnitDuplicate{ .title = "Duplicate Pad Params", .head = "PAD", .count = RhythmPrValue::pads },
        // NOTE まで貼ったり消したりすると鍵盤の振り分けが変わるので、初めは触らない
        .withNoteToggle = true,
        .setMovedVisible = [this](bool visible) {
            broadcastLevelButton.setVisible(visible);
            },
        .layoutMoved = [this](juce::Rectangle<int>& r) {
            layoutMain({ .mainRect = r, .component = &broadcastLevelButton });
            },
        }, tabOrder);

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiRhythm::layout(juce::Rectangle<int> content)
{
    // Top section for Master Volume
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(RhythmGuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(RhythmGuiValue::Group::Padding::width, RhythmGuiValue::Group::Padding::height);
    mmRect.removeFromTop(RhythmGuiValue::Group::TitlePaddingTop);

    presetName.layoutComponent(mmRect);

    // 固定ヘッダーを配置して残った「mmRect」を、Viewportの領域としてセットする
    // (mainArea の左上座標を引いて、グループ内での相対座標に変換しています)
    mainGroup.setViewportCustomBounds(mmRect.translated(-mainArea.getX(), -mainArea.getY()));

    // キャンバスの中身のレイアウトは常に Y=0 からスタートさせる
    juce::Rectangle<int> mRect(0, 0, mainGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    levelComponent.layoutComponent(mRect);

    unisonComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Unison));
    unisonComponent.layoutComponent(mRect);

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

    midiComponent.layoutComponent(mRect);

    editComponent.layoutComponent(mRect);

    layoutUtilityCat(mRect);

    int usedHeight = CoreGuiValue::Canvas::layoutHeight - mRect.getHeight();

    // 下部の余白を足して、キャンバスの最終的な高さをセット
    mainGroup.setContentHeight(usedHeight + 20);

    // ---- 上は絵、下は設定 ----
    //
    // 絵は横 4 枚ずつ並べる。パッドが 4 の倍数でないときは、
    // 足りないところを空けたままにする (詰めると番号と場所がずれる)。
    // 4.0.0: 左に TARGET の大きな枠、右に全部の小さな枠 (横 4 枚ずつ) を並べる。
    GuiTargetCell::layoutBigAndSmall(pageArea, bigCell, cells, RhythmPrValue::pads, true, 4);

    for (int i = 0; i < RhythmPrValue::pads; ++i) {
        updatePadGraph(i);
    }

    bigCell.follow(&cells[(size_t)juce::jlimit(0, RhythmPrValue::pads - 1, currentPad())]);

    // 残りはすべて設定。
    padPanel.setBounds(pageArea);
    padPanel.layout(padPanel.getLocalBounds());
}

void GuiRhythm::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool padIeShown = visible && padIeToggle.isShown();
    const bool chIeShown = visible && chIeToggle.isShown();
    padIeToggle.setVisible(visible);
    chIeToggle.setVisible(visible);

    pathRoot.setVisible(visible);

    ieToneNoise.setVisible(padIeShown);
    ieLfo.setVisible(padIeShown);
    ieDetune.setVisible(padIeShown);
    ieAmpEnv.setVisible(padIeShown);
    iePitchEnv.setVisible(padIeShown);
    ieSsgHwEnv.setVisible(padIeShown);
    ieSsgHwPEnv.setVisible(padIeShown);
    ieWtMod.setVisible(padIeShown);
    ieWtAmpMod.setVisible(padIeShown);
    ieSsgSwEnv256.setVisible(padIeShown);
    ieSsgSwPEnv256.setVisible(padIeShown);
    ieChPadParam.setVisible(padIeShown);
    ieUnison.setVisible(chIeShown);
    ieQuality.setVisible(padIeShown);
    iePcmPlay.setVisible(padIeShown);
    ieChParam.setVisible(chIeShown);
    uSep003.setVisible(visible);

    if (visible)
    {
        pathRoot.layoutComponent(rect);

        // 出し入れのボタンは中身の上
        padIeToggle.layoutComponent(rect);

        if (padIeShown) {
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
            ieQuality.layoutComponent(rect);
            rect.removeFromTop(4);
            iePcmPlay.layoutComponent(rect);
            rect.removeFromTop(4);
    		ieChPadParam.layoutComponent(rect);
        }

        // 出し入れのボタンは区切り線の下・中身の上
        uSep003.layoutComponent(rect);

        chIeToggle.layoutComponent(rect);

        if (chIeShown) {
            ieUnison.layoutComponent(rect);
            rect.removeFromTop(4);
            ieChParam.layoutComponent(rect);
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiRhythm::removeLoadButtonListener(AudioPlugin2686VEditor* editor)
{
    padPanel.removeLoadButtonListener(editor);
}

void GuiRhythm::buttonClicked(juce::Button* button)
{
    // 読み込みの札はひとつしかない。読み込む先は TARGET が指しているパッド。
    if (!padPanel.isThis(button)) return;

    const int i = currentPad();

    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 番号は値で写して渡す。
    editorOf(ctx).openAudioBrowser([this, i](const juce::File& file)
        {
            if (!file.existsAsFile()) return;

            if (i == currentPad()) padPanel.updatePadFileName("Loading...");

            // 発火するころには画面が消えているかもしれないので、弱い参照で見張る。
            juce::Component::SafePointer<std::remove_pointer_t<decltype(this)>> safe(this);

            juce::Timer::callAfterDelay(50, [this, safe, i, file]()
                {
                    // 画面が閉じられていたら何もしない。callAfterDelay は取り消せず、
                    // メッセージが詰まっていれば 50ms よりずっと遅れて発火する。
                    if (safe == nullptr) return;

                    // Load to specific pad index
                    const auto labels = NameLabel::rhythmPads(RhythmPrValue::pads);
                    const auto oldLabel = NameLabel::get(ctx, labels, i);

                    pluginOf(ctx).loadRhythmFile(file, i);

                    // Update label
                    updatePadFileName(i, file.getFileName());

                    pluginOf(ctx).lastSampleDirectory = file.getParentDirectory();

                    NameLabel::afterLoad(ctx, *this, labels, i, oldLabel);
                });
        });
}

void GuiRhythm::updatePadFileName(int padIndex, const juce::String& fileName)
{
    // 名前を出せるのは、今指しているパッドのぶんだけ。
    // ほかのパッドは上の絵だけが変わる。
    if (padIndex == currentPad()) padPanel.updatePadFileName(fileName);

    updatePadPreview(padIndex);
}

bool GuiRhythm::isThis(int index, juce::Button* button)
{
    // 読み込みの札はひとつしかない。指しているパッドのものとして扱う。
    return index == currentPad() && padPanel.isThis(button);
}

void GuiRhythm::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

void GuiRhythm::initParams()
{
    pluginOf(ctx).initParams("RHYTHM_");
    for (int i = 0; i < RhythmPrValue::pads; i++)
    {
        pluginOf(ctx).unloadRhythmFile(i);
        updatePadFileName(i, Io::empty);
    }
}

// TARGET が今どのパッドを指しているか (0 から数える)。
int GuiRhythm::currentPad() const
{
    return juce::jlimit(0, RhythmPrValue::pads - 1, (int)padPanel.getTargetValue() - 1);
}

// 指し先を切り替える。
//
// 設定の束縛を移し、枠線を付け替える。開き直したときに続きから
// 触れるよう、指し先は覚えておく。
void GuiRhythm::applyPadTarget()
{
    const int pad = currentPad();

    pluginOf(ctx).apvts.state.setProperty(ProcessorStateKey::rhythmTarget, pad, nullptr);

    padPanel.rebind(pad);

    for (int i = 0; i < RhythmPrValue::pads; ++i) cells[(size_t)i].setActive(i == pad);

    // 大きな枠は指した枠を写す
    bigCell.follow(&cells[(size_t)pad]);
}

// 指し先を一時的に動かして何かをする。
//
// 設定はひとそろいしか無いので、TARGET が指していないパッドを
// 読み書きするには、いったんそこへ繋ぎ替えるしかない。
// 終わったら必ず元へ戻す。
void GuiRhythm::withPad(int index, const std::function<void(RhythmPadGui&)>& fn)
{
    const int keep = currentPad();

    if (index != keep) padPanel.rebind(index);

    fn(padPanel);

    if (index != keep) padPanel.rebind(keep);
}


void GuiRhythm::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiRhythm::importToneNoiseParam(int p) {
    padPanel.importToneNoiseParam();
}

void GuiRhythm::exportToneNoiseParam(int p) {
    padPanel.exportToneNoiseParam();
}

void GuiRhythm::importLfoParam(int p) {
    padPanel.importLfoParam();
}

void GuiRhythm::exportLfoParam(int p) {
    padPanel.exportLfoParam();
}

void GuiRhythm::importAmpEnvParam(int p) {
    padPanel.importAmpEnvParam();
}

void GuiRhythm::exportAmpEnvParam(int p) {
    padPanel.exportAmpEnvParam();
}

void GuiRhythm::importPitchEnvParam(int p) {
    padPanel.importPitchEnvParam();
}

void GuiRhythm::exportPitchEnvParam(int p) {
    padPanel.exportPitchEnvParam();
}

void GuiRhythm::importDetuneParam(int p) {
    padPanel.importDetuneParam();
}

void GuiRhythm::exportDetuneParam(int p) {
    padPanel.exportDetuneParam();
}

void GuiRhythm::importQualityParam(int p) {
    padPanel.importQualityParam();
}

void GuiRhythm::exportQualityParam(int p) {
    padPanel.exportQualityParam();
}

void GuiRhythm::importPcmPlayParam(int p) {
    padPanel.importPcmPlayParam();
}

void GuiRhythm::exportPcmPlayParam(int p) {
    padPanel.exportPcmPlayParam();
}

void GuiRhythm::importSsgSwEnv256Param(int p) {
    padPanel.importSsgSwEnv256Param();
}

void GuiRhythm::exportSsgSwEnv256Param(int p) {
    padPanel.exportSsgSwEnv256Param();
}

void GuiRhythm::importSsgSwPEnv256Param(int p) {
    padPanel.importSsgSwPEnv256Param();
}

void GuiRhythm::exportSsgSwPEnv256Param(int p) {
    padPanel.exportSsgSwPEnv256Param();
}

void GuiRhythm::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "RHYTHM" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiRhythm::applyChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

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

        Io::ParamWriter writer(rhythmFormat);

        presetName.clearCategoryLabels();
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, rhythmFormat);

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

    // Components
    unisonComponent.readParams(*reader, "unison");

    // ファイルに無いパッドは触らない。パッド数の違う版で書いた
    // ファイルを読んでも、こちらの音が消えないようにするため。
    const int stored = reader->arraySize(Io::ParamKey::pads);

    for (int i = 0; i < RhythmPrValue::pads && i < stored; i++) {
        withPad(i, [&reader, i](RhythmPadGui& pad) { pad.readParams(i, reader->arrayItem(Io::ParamKey::pads, i)); });
    }

    presetName.loadChannelLabel(file, &*reader);
}

void GuiRhythm::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "RHYTHM" }, Io::Extension::rhythmParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiRhythm::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(rhythmFormat);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

void GuiRhythm::importPadChParam(int p)
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindRhythmPad },
        [this, p](const juce::File& file) { applyPadChParamFile(p, file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiRhythm::applyPadChParamFile(int p, const juce::File& file)
{
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);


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

            setImportingPadChParams(p, lines, index);
        }

        Io::ParamWriter writer(rhythmPadFormat);

        CategoryLabel::clearAll(ctx, NameLabel::rhythmPads(RhythmPrValue::pads).key(p) + "_");
        writePadChParams(p, writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, rhythmPadFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    const auto labels = NameLabel::rhythmPads(RhythmPrValue::pads);
    const auto oldLabel = NameLabel::get(ctx, labels, p);

    withPad(p, [&reader, p](RhythmPadGui& pad) { pad.readParams(p, *reader); });

    NameLabel::afterLoad(ctx, *this, labels, p, oldLabel);
}

void GuiRhythm::exportPadChParam(int p)
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { EditorGuiText::ParamBrowser::kindRhythmPad }, Io::Extension::rhythmPadParam,
        [this, p](const juce::File& file) { writePadChParamFile(p, file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiRhythm::writePadChParamFile(int p, const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(rhythmPadFormat);
    writePadChParams(p, writer);

    writer.writeTo(file);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiRhythm::setImportingChParams(juce::StringArray& lines, int& index) {
	// Level
	levelComponent.setImportingParams(lines, index);

	// Components
	unisonComponent.setImportingParams(lines, index);

	for (int i = 0; i < RhythmPrValue::pads; i++) {
	    getImportingPadParams(i, lines, index);
	}

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiRhythm::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);

	// Level
	levelComponent.writeParams(writer, "level");
	tapAmpSeq.writeParams(writer, "tapAmp");
	tapPitchSeq.writeParams(writer, "tapPitch");
	tapParamSeq.writeParams(writer, "tapParam");
	paramEnv.writeParams(writer, "paramEnv");

	// Components
	unisonComponent.writeParams(writer, "unison");

	for (int i = 0; i < RhythmPrValue::pads; i++) {
	    auto pad = writer.arrayItem(Io::ParamKey::pads, i);

        withPad(i, [&pad, i](RhythmPadGui& panel) { panel.writeParams(i, pad); });
	}


}

// 3.0.0 より前の形式を読むための補助。履歴から戻したもの。
void GuiRhythm::getImportingPadParams(int p, juce::StringArray& lines, int& index) {
    withPad(p, [&lines, &index, p](RhythmPadGui& pad) { pad.setImportingParams(p, lines, index); });
}

// 3.0.0 より前の形式を読むための補助。履歴から戻したもの。
void RhythmPadGui::setImportingParams(int p, juce::StringArray& lines, int& index) {
    // linesの終端を超えていたら（Originなどの6パッドなど、パッド数が8未満の場合）、初期値でリセットして処理を抜ける
    if (index >= lines.size()) {
        pluginOf(ctx).unloadRhythmFile(p);
        fileNameLabel.setText(Io::empty, juce::dontSendNotification);

        // 基本パラメータ初期値
        volSlider.setValue(0.0, juce::sendNotification);
        panSlider.setValue(0.5, juce::sendNotification);
        oneShotButton.setToggleState(false, juce::sendNotification);
        noteSlider.setValue(60, juce::sendNotification);

        // PCM Play
        pcmOffsetSlider.setValue(0.0, juce::sendNotification);
        pcmRatioSlider.setValue(1.0, juce::sendNotification);
        loopPointEnableButton.setToggleState(false, juce::sendNotification);
        loopPointStartSlider.setValue(0.0, juce::sendNotification);
        loopPointEndSlider.setValue(1.0, juce::sendNotification);

        // Tone/Noise
        toneSlider.setValue(1.0, juce::sendNotification);
        noiseSlider.setValue(0.0, juce::sendNotification);
        noiseFreqSlider.setValue(0.0, juce::sendNotification);
        mixSlider.setValue(0.0, juce::sendNotification);

        juce::StringArray emptyLines;
        int dummyIndex = 0;
        fixComponent.setImportingParams(emptyLines, dummyIndex);
        ampEnvComponent.setImportingParams(emptyLines, dummyIndex);
        pitchEnvComponent.setImportingParams(emptyLines, dummyIndex);
        ssgHwEnv.setImportingParams(emptyLines, dummyIndex);
        ssgSwEnv256Component.setImportingParams(emptyLines, dummyIndex);
        ssgSwPEnv256Component.setImportingParams(emptyLines, dummyIndex);
        mulDetuneComponent.setImportingParams(emptyLines, dummyIndex);
        lfoComponent.setImportingParams(emptyLines, dummyIndex);
        qualityPcmComponent.setImportingParams(emptyLines, dummyIndex);

        return;
    }

    // Form
    if (fileNameLabel.getText() != lines[index]) {
        pluginOf(ctx).unloadRhythmFile(p);
    }

    fileNameLabel.setText(lines[index++], juce::dontSendNotification);

    if (fileNameLabel.getText().isNotEmpty()) {
        pluginOf(ctx).loadRhythmFile(fileNameLabel.getText(), p);
    }

    volSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    panSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    oneShotButton.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    noteSlider.setValue(lines[index++].getIntValue(), juce::sendNotification);

    // Tone/Noise
    toneSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    noiseSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    noiseFreqSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    mixSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // PCM Play
    pcmOffsetSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    pcmRatioSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    loopPointEnableButton.setToggleState(lines[index++].getIntValue() == 1, juce::sendNotification);
    loopPointStartSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);
    loopPointEndSlider.setValue(lines[index++].getFloatValue(), juce::sendNotification);

    // Components
    fixComponent.setImportingParams(lines, index);
    ampEnvComponent.setImportingParams(lines, index);
    pitchEnvComponent.setImportingParams(lines, index);
    ssgHwEnv.setImportingParams(lines, index);
    ssgSwEnv256Component.setImportingParamsWithSixStep(lines, index);
    ssgSwPEnv256Component.setImportingParams(lines, index);
    mulDetuneComponent.setImportingParams(lines, index);
    lfoComponent.setImportingParams(lines, index);
    qualityPcmComponent.setImportingParams(lines, index);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void RhythmPadGui::setImportingToneNoiseParams(juce::StringArray& lines, int& index) {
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
void RhythmPadGui::writeToneNoiseParams(Io::ParamWriter& writer) {
	writer.set("tone", (float)toneSlider.getValue());
	writer.set("noise", (float)noiseSlider.getValue());
	writer.set("noiseFreq", (float)noiseFreqSlider.getValue());
	toneNoiseValue.writeParams(writer);
	writer.set("mix", (float)mixSlider.getValue());


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void RhythmPadGui::setImportingPcmPlayParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 3) return;

	qualityPcmComponent.setMode(lines[0].getIntValue());
	qualityPcmComponent.setRate(lines[1].getIntValue());
	qualityPcmComponent.setInterp(lines[2].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void RhythmPadGui::writePcmPlayParams(Io::ParamWriter& writer) {
	writer.set("pcmOffset", (float)pcmOffsetSlider.getValue());
	writer.set("delay", (float)padDelaySlider.getValue());
	writer.set("speed", (float)speedSlider.getValue());
	writer.set("pcmRatio", (float)pcmRatioSlider.getValue());
	writer.set("loopPointEnable", loopPointEnableButton.getToggleState());
	writer.set("loopPointStart", (float)loopPointStartSlider.getValue());
	writer.set("loopPointEnd", (float)loopPointEndSlider.getValue());
	writer.set("loopCount", (float)loopCountSlider.getValue());


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void RhythmPadGui::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 3) return;

	qualityPcmComponent.setMode(lines[0].getIntValue());
	qualityPcmComponent.setRate(lines[1].getIntValue());
	qualityPcmComponent.setInterp(lines[2].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void RhythmPadGui::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("mode", qualityPcmComponent.getMode());
	writer.set("rate", qualityPcmComponent.getRate());
	writer.set("interp", qualityPcmComponent.getInterp());
	qualityPcmComponent.writeNrParams(writer);


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiRhythm::setImportingPadChParams(int p, juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	getImportingPadParams(p, lines, index);
	        
}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiRhythm::writePadChParams(int p, Io::ParamWriter& writer) {
    withPad(p, [&writer, p](RhythmPadGui& pad) { pad.writeParams(p, writer); });


}

void RhythmPadGui::bypassHiddenCategories()
{
    // いま隠れている区分だけを切る。出したままの区分は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) ampModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) paramEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) tapParamComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Lfo)) lfoComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::MulDet)) mulDetuneComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Fix)) fixComponent.setCategoryBypassed(true);
}

void RhythmPadGui::openEnabledCategories()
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
}

void RhythmPadGui::closeBypassedCategories()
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
}

void GuiRhythm::bypassHiddenCategories()
{
    // 入れ物にあるのは UNISON・HARMONY だけ。あとはパッドが持っている。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Unison)) unisonComponent.setCategoryBypassed(true);

    padPanel.bypassHiddenCategories();
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapSeq)) {
        tapAmpSeq.setCategoryBypassed(true);
        tapPitchSeq.setCategoryBypassed(true);
    }
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) tapParamSeq.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) paramEnv.setCategoryBypassed(true);
}

void GuiRhythm::openEnabledCategories()
{
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);

    padPanel.openEnabledCategories();
}

void GuiRhythm::closeBypassedCategories()
{
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);

    padPanel.closeBypassedCategories();
}

// ==============================================================================
// 素材 (ParamEdit)
// ==============================================================================
// RHYTHM の素材はパッドごとの音声ファイル。チャンネル全体 (グローバル部分) には
// パッドを含めないので、パッドを指したときだけ
std::vector<ParamEdit::AssetSlot> GuiRhythm::clipAssetSlots(const juce::String& prefix, bool wholeChannel)
{
    juce::ignoreUnused(wholeChannel);

    const int pad = ParamEdit::unitIndexOf(prefix, RhythmPrKey::prefix, "PAD");

    if (pad < 0 || pad >= RhythmPrValue::pads) return {};

    return { { "sample",
        [this, pad] { return pluginOf(ctx).rhythmFilePaths[(size_t)pad]; },
        [this, pad](const juce::File& file) {
            pluginOf(ctx).unloadRhythmFile(pad);

            if (file.existsAsFile()) pluginOf(ctx).loadRhythmFile(file, pad);

            updatePadFileName(pad, file.existsAsFile() ? file.getFileName() : Io::empty);
        } } };
}

void GuiRhythm::collectClipAssets(const juce::String& prefix, bool wholeChannel,
    std::map<juce::String, juce::String>& out)
{
    ParamEdit::collectAssets(clipAssetSlots(prefix, wholeChannel), out);
}

void GuiRhythm::applyClipAssets(const juce::String& prefix, bool wholeChannel,
    const std::map<juce::String, juce::String>& assets, bool clearOthers)
{
    ParamEdit::applyAssets(clipAssetSlots(prefix, wholeChannel), assets, clearOthers);
}
