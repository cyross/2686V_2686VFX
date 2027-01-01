#include "Shared/Core/Gui/GuiRefresh.h"
#include <cstdio>
#include <vector>
#include <initializer_list>
#include <utility>

#include "./PluginEditor.h"
#include "../../Gui/Settings/SettingsValues.h"

#include "../Processor/PluginProcessor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Const/ConstFileValues.h"
#include "../../Gui/Preset/PresetKeys.h"

#include "../Fm/FmRegisterConverter.h"

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiContext.h"


#include "AppIconForAbout.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat presetFormat{ "preset", 1 };
}

AudioPlugin2686VEditor::AudioPlugin2686VEditor(AudioPlugin2686V& p)
    : AudioProcessorEditor(&p), audioProcessor(p), stepTableUndo(std::make_unique<GuiStepTableUndo>(p, p.apvts))
{
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    int mode = audioProcessor.apvts.state.getProperty(ProcessorStateKey::windowMode, (int)ViewMode::Full);
    viewMode = (ViewMode)mode;

    GuiContext context(audioProcessor, *this, audioProcessor.apvts);

    fxGui = std::make_unique<GuiFx>(context);
	settingsGui = std::make_unique<GuiSettings>(context);
	aboutGui = std::make_unique<GuiAbout>(context);
	colorsGui = std::make_unique<GuiColors>(context);

    tabs.getTabbedButtonBar().addChangeListener(this);

    // 色の差し替えを受けて描き直す
    GuiColor::changeBroadcaster().addChangeListener(this);

    // 言語の切り替えを受けて画面を組み直す
    I18n::changeBroadcaster().addChangeListener(this);

    audioProcessor.apvts.addParameterListener(CPK::mode, this);

    setupLogo();
    setupMiniLogo();

    fxGui->setup();
    settingsGui->setup();
    colorsGui->setup();
    aboutGui->setup();

    // Initial Wallpaper Load
    loadWallpaperImage();

    isPreviewVisible = audioProcessor.apvts.state.getProperty(ProcessorStateKey::isVisiblePreview);

    // ダイアログの色は共有の LookAndFeel に入るので、1 度だけ設定する
    GuiDialog::applyTheme();

    tabs.setLookAndFeel(&customTabLF);

    setupTabs(tabs);

    int currentMode = (int)*audioProcessor.apvts.getRawParameterValue(CPK::mode);
    tabs.setCurrentTabIndex(currentMode);

    // 1. 全スライダーにツールチップ(範囲)を自動割り当て
    for (int i = 0; i < tabs.getNumTabs(); ++i)
    {
        // 各タブの中身（opnaGui.page, ssgGui.page など）を取得
        if (auto* contentComp = tabs.getTabContentComponent(i))
        {
            assignTooltipsRecursive(contentComp);
        }
    }

    // 2. 保存された設定に基づいてON/OFF初期化
    setTooltipState(audioProcessor.showTooltips);


    // プリセットの一覧はこのプラグインには無い

    addChildComponent(realtimePreviewL);
    addChildComponent(realtimePreviewMono);
    addChildComponent(realtimePreviewR);

    // 波形プレビューラベル
    addChildComponent(previewTitleLabel);
    previewTitleLabel.setText(EditorGuiText::Preview::label, juce::NotificationType::dontSendNotification);
    previewTitleLabel.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    GuiColor::bind(previewTitleLabel, juce::Label::textColourId, GuiColor::Header::PreviewText);

    addChildComponent(previewLabels[0]);
    previewLabels[0].setText(EditorGuiText::Preview::labelL, juce::NotificationType::dontSendNotification);
    previewLabels[0].setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    GuiColor::bind(previewLabels[0], juce::Label::textColourId, GuiColor::Header::PreviewText);

    addChildComponent(previewLabels[1]);
    previewLabels[1].setText(EditorGuiText::Preview::labelMono, juce::NotificationType::dontSendNotification);
    previewLabels[1].setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    GuiColor::bind(previewLabels[1], juce::Label::textColourId, GuiColor::Header::PreviewText);

    addChildComponent(previewLabels[2]);
    previewLabels[2].setText(EditorGuiText::Preview::labelR, juce::NotificationType::dontSendNotification);
    previewLabels[2].setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    GuiColor::bind(previewLabels[2], juce::Label::textColourId, GuiColor::Header::PreviewText);

    addAndMakeVisible(playingState);

    // 再生ランプは画面が開いている間ずっと見る。中身は状態が変わったときだけ描く。
    startTimer(playingLampTimer, 1000 / playingLampHz);

    // プレビュー表示切替ボタン
    addAndMakeVisible(togglePreviewBtn);
    togglePreviewBtn.setButtonText(getPreviewButtonText());
    togglePreviewBtn.setTooltip(getPreviewTooltipText());
    togglePreviewBtn.setLookAndFeel(&togglePreviewButtonLF);
    GuiColor::bind(togglePreviewBtn, juce::TextButton::textColourOnId, GuiColor::Header::PreviewToggleText);
    GuiColor::bind(togglePreviewBtn, juce::TextButton::textColourOffId, GuiColor::Header::PreviewToggleTextOff);
    GuiColor::bind(togglePreviewBtn, juce::TextButton::buttonColourId, GuiColor::Header::PreviewToggleBg);
    togglePreviewBtn.onClick = [this] {
        isPreviewVisible = !isPreviewVisible;

        // 再起動時にプレビュー表示を記録させる
        audioProcessor.apvts.state.setProperty(ProcessorStateKey::isVisiblePreview, isPreviewVisible, nullptr);

        updatePreviewVisibilityToProcessor();

        realtimePreviewL.setVisible(isPreviewVisible);
        previewLabels[0].setVisible(isPreviewVisible);
        realtimePreviewMono.setVisible(isPreviewVisible);
        previewLabels[1].setVisible(isPreviewVisible);
        realtimePreviewR.setVisible(isPreviewVisible);
        previewLabels[2].setVisible(isPreviewVisible);
        togglePreviewBtn.setButtonText(getPreviewButtonText());
        togglePreviewBtn.setTooltip(getPreviewTooltipText());

        updateUiScale(uiScale);

        // タイマーのON/OFFを切り替え
        updateTimerState();
    };

    // パニックボタン
    addAndMakeVisible(panicButton);
    panicButton.setVisible(true);
    panicButton.setButtonText(EditorGuiText::Panic::title);
    panicButton.setTooltip(EditorGuiText::Panic::tooltip);
    panicButton.setLookAndFeel(&panicButtonLF);
    GuiColor::bind(panicButton, juce::TextButton::textColourOnId, GuiColor::Header::PanicText);
    GuiColor::bind(panicButton, juce::TextButton::textColourOffId, GuiColor::Header::PanicTextOff);
    GuiColor::bind(panicButton, juce::TextButton::buttonColourId, GuiColor::Header::PanicBg);
    panicButton.onClick = [this] {
        audioProcessor.panic();
        };


    // アンドゥボタンボタン
    addAndMakeVisible(undoButton);
    undoButton.setVisible(true);
    undoButton.setButtonText(EditorGuiText::Undo::title);
    undoButton.setTooltip(getUndoTooltipText());
    undoButton.setLookAndFeel(&undoButtonLF);
    GuiColor::bind(undoButton, juce::TextButton::textColourOnId, GuiColor::Header::UndoText);
    GuiColor::bind(undoButton, juce::TextButton::textColourOffId, GuiColor::Header::UndoTextOff);
    GuiColor::bind(undoButton, juce::TextButton::buttonColourId, GuiColor::Header::UndoBg);
    undoButton.onClick = [this] {
        audioProcessor.undoManager.undo();
        };

    // リドゥボタン
    addAndMakeVisible(redoButton);
    redoButton.setVisible(true);
    redoButton.setButtonText(EditorGuiText::Redo::title);
    redoButton.setTooltip(getRedoTooltipText());
    redoButton.setLookAndFeel(&redoButtonLF);
    GuiColor::bind(redoButton, juce::TextButton::textColourOnId, GuiColor::Header::UndoText);
    GuiColor::bind(redoButton, juce::TextButton::textColourOffId, GuiColor::Header::UndoTextOff);
    GuiColor::bind(redoButton, juce::TextButton::buttonColourId, GuiColor::Header::UndoBg);
    redoButton.onClick = [this] {
        audioProcessor.undoManager.redo();
        };

    audioProcessor.undoManager.addChangeListener(this);
    audioProcessor.editMark.addChangeListener(this);

    updateUndoRedoButtons();

    // パラメーター初期化ボタン
    addAndMakeVisible(initParamsButton);
    initParamsButton.setVisible(true);
    initParamsButton.setButtonText(EditorGuiText::Reset::title);
    initParamsButton.setTooltip(EditorGuiText::Reset::tooltip);
    initParamsButton.setLookAndFeel(&initParamsButtonLF);
    GuiColor::bind(initParamsButton, juce::TextButton::textColourOnId, GuiColor::Header::InitText);
    GuiColor::bind(initParamsButton, juce::TextButton::textColourOffId, GuiColor::Header::InitTextOff);
    GuiColor::bind(initParamsButton, juce::TextButton::buttonColourId, GuiColor::Header::InitBg);
    initParamsButton.onClick = [this] {
        initParams();
        };

    updateParameterInitializeButtons();

    addAndMakeVisible(miniModeLabel);
    miniModeLabel.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::FontStyleFlags::bold)));
    GuiColor::bind(miniModeLabel, juce::Label::textColourId, GuiColor::Header::MiniModeText);
    miniModeLabel.setVisible(false);

    addAndMakeVisible(miniPresetLabel);
    miniPresetLabel.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::FontStyleFlags::bold)));
    GuiColor::bind(miniPresetLabel, juce::Label::textColourId, GuiColor::Header::MiniPresetText);
    miniPresetLabel.setVisible(false);

    // ミニプレイヤー表示切替ボタン
    // --- 区分の一括開閉 ---
    // 表示を整えるだけなので、他のシステムボタンとは色味を分けてある。
    for (auto* button : { &openCategoriesBtn, &closeCategoriesBtn })
    {
        addAndMakeVisible(button);
        button->setLookAndFeel(&categoryToggleBtnLF);
        GuiColor::bind(*button, juce::TextButton::textColourOnId, GuiColor::SystemBtn::CategoryToggleText);
        GuiColor::bind(*button, juce::TextButton::textColourOffId, GuiColor::SystemBtn::CategoryToggleText);
        GuiColor::bind(*button, juce::TextButton::buttonColourId, GuiColor::SystemBtn::CategoryToggleBg);
        GuiColor::bind(*button, juce::TextButton::buttonOnColourId, GuiColor::SystemBtn::CategoryToggleBg);
    }

    openCategoriesBtn.setButtonText(EditorGuiText::CategoryToggle::titleOpen);
    openCategoriesBtn.setTooltip(EditorGuiText::CategoryToggle::tooltipOpen);
    openCategoriesBtn.onClick = [this] { openEnabledCategories(); };

    closeCategoriesBtn.setButtonText(EditorGuiText::CategoryToggle::titleClose);
    closeCategoriesBtn.setTooltip(EditorGuiText::CategoryToggle::tooltipClose);
    closeCategoriesBtn.onClick = [this] { closeBypassedCategories(); };

    // 枠を全て開く・全て閉じる。開くほうは濃い緑、閉じるほうは濃い青
    for (auto [button, bg] : { std::pair{ &openGroupsBtn, GuiColor::Ref(GuiColor::GroupFoldBtn::OpenBg) },
                               std::pair{ &closeGroupsBtn, GuiColor::Ref(GuiColor::GroupFoldBtn::CloseBg) } })
    {
        addAndMakeVisible(button);
        button->setLookAndFeel(&categoryToggleBtnLF);
        GuiColor::bind(*button, juce::TextButton::textColourOnId, GuiColor::GroupFoldBtn::Text);
        GuiColor::bind(*button, juce::TextButton::textColourOffId, GuiColor::GroupFoldBtn::Text);
        GuiColor::bind(*button, juce::TextButton::buttonColourId, bg);
        GuiColor::bind(*button, juce::TextButton::buttonOnColourId, bg);
    }

    openGroupsBtn.setButtonText(EditorGuiText::GroupFold::titleOpen);
    openGroupsBtn.setTooltip(EditorGuiText::GroupFold::tooltipOpen);
    openGroupsBtn.onClick = [this] { fxGui->setAllGroupsFolded(false); };

    closeGroupsBtn.setButtonText(EditorGuiText::GroupFold::titleClose);
    closeGroupsBtn.setTooltip(EditorGuiText::GroupFold::tooltipClose);
    closeGroupsBtn.onClick = [this] { fxGui->setAllGroupsFolded(true); };

    // コピー履歴。区分の一括開閉と見分けられるよう青にする
    addAndMakeVisible(copyHistoryBtn);
    copyHistoryBtn.setLookAndFeel(&categoryToggleBtnLF);
    GuiColor::bind(copyHistoryBtn, juce::TextButton::textColourOnId, GuiColor::SystemBtn::CategoryToggleText);
    GuiColor::bind(copyHistoryBtn, juce::TextButton::textColourOffId, GuiColor::SystemBtn::CategoryToggleText);
    GuiColor::bind(copyHistoryBtn, juce::TextButton::buttonColourId, GuiColor::SystemBtn::CopyHistoryBg);
    GuiColor::bind(copyHistoryBtn, juce::TextButton::buttonOnColourId, GuiColor::SystemBtn::CopyHistoryBg);
    copyHistoryBtn.setButtonText(EditorGuiText::CopyHistory::title);
    copyHistoryBtn.setTooltip(EditorGuiText::CopyHistory::tooltip);
    copyHistoryBtn.onClick = [this] { openCopyHistory(); };

    addAndMakeVisible(toggleMiniBtn);
    toggleMiniBtn.setVisible(true);
    toggleMiniBtn.setButtonText(EditorGuiText::MiniPlayer::titleToMini);
    toggleMiniBtn.setTooltip(EditorGuiText::MiniPlayer::tooltipToMini);
    toggleMiniBtn.setLookAndFeel(&miniToggleBtnLF);
    GuiColor::bind(toggleMiniBtn, juce::TextButton::textColourOnId, GuiColor::Header::MiniToggleText);
    GuiColor::bind(toggleMiniBtn, juce::TextButton::textColourOffId, GuiColor::Header::MiniToggleTextOff);
    GuiColor::bind(toggleMiniBtn, juce::TextButton::buttonColourId, GuiColor::Header::MiniToggleBg);
    GuiColor::bind(toggleMiniBtn, juce::TextButton::buttonOnColourId, GuiColor::Header::MiniToggleBg);
    toggleMiniBtn.onClick = [this] {
        switch (viewMode) {
        case ViewMode::Full: // -> MiniPlayer
            viewMode = ViewMode::MiniPlayer;
            audioProcessor.apvts.state.setProperty(ProcessorStateKey::windowMode, (int)viewMode, nullptr);

            updatePreviewVisibilityToProcessor();

            showMiniPlayerView();

            break;
        case ViewMode::MiniPlayer: // -> Minimum
            viewMode = ViewMode::Minimum;
            audioProcessor.apvts.state.setProperty(ProcessorStateKey::windowMode, (int)viewMode, nullptr);

            showMinimumView();

            break;
        case ViewMode::Minimum: // -> Full
            viewMode = ViewMode::Full;
            audioProcessor.apvts.state.setProperty(ProcessorStateKey::windowMode, (int)viewMode, nullptr);

            updatePreviewVisibilityToProcessor();

            showFullView();

            break;
        default: // -> Full
            viewMode = ViewMode::Full;
            audioProcessor.apvts.state.setProperty(ProcessorStateKey::windowMode, (int)viewMode, nullptr);

            showFullView();
        }
        };

    midiKeyboard = std::make_unique<juce::MidiKeyboardComponent>(audioProcessor.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard);

    // 鍵盤を画面に追加し、PCキーボードのフォーカスを受け取れるようにする
    addAndMakeVisible(*midiKeyboard);
    midiKeyboard->setWantsKeyboardFocus(true);

    midiKeyboard->setVisible(audioProcessor.showVirtualKeyboard);


    // Processor から uiScale を取得
    uiScale = settingsGui->getUiScale(audioProcessor.uiScaleIndex);
    updateUiScale(uiScale);


    // レベルメーター (4.4.0)。壁紙と UI のあいだに描くので、子のいちばん奥へ入れる
    levelMeter = std::make_unique<GuiLevelMeter>(audioProcessor);
    addAndMakeVisible(*levelMeter);
    levelMeter->toBack();

    // リアルタイムのオシロの縦の倍率 (4.4.0)。L / M / R をそろえ、オシロの上のホイールでも変えられる
    scopeZoom = std::make_unique<GuiScopeZoom>(audioProcessor);
    addChildComponent(*scopeZoom);
    scopeZoom->attach({ &realtimePreviewL, &realtimePreviewMono, &realtimePreviewR });
    resized();

    updateTimerState();

    askInitialSettings();
}

AudioPlugin2686VEditor::~AudioPlugin2686VEditor()
{
    tabs.setLookAndFeel(nullptr);
    tabs.getTabbedButtonBar().removeChangeListener(this);
    GuiColor::changeBroadcaster().removeChangeListener(this);
    I18n::changeBroadcaster().removeChangeListener(this);



    audioProcessor.apvts.removeParameterListener(CPK::mode, this);

    audioProcessor.undoManager.removeChangeListener(this);
    audioProcessor.editMark.removeChangeListener(this);

    stopTimer(previewTimer);
    stopTimer(playingLampTimer);
}

juce::Point<int> AudioPlugin2686VEditor::getExpectedSize() const
{
    // MiniPlayer は波形を 3 つ横に並べる。幅はその並びで決まる
    const int miniWidth = EditorGuiValue::MiniPreview::paddingLeft
        + EditorGuiValue::MiniPreview::drawWidth * 3
        + EditorGuiValue::MiniPreview::paddingInnerX * 2
        + EditorGuiValue::MiniPreview::paddingRight;

    const int miniHeight = EditorGuiValue::MiniPreview::paddingTop
        + EditorGuiValue::MiniPreview::presetLabelHeight
        + EditorGuiValue::MiniPreview::paddingInnerY
        + EditorGuiValue::MiniPreview::labelHeight
        + EditorGuiValue::MiniPreview::paddingDrawSpaceY
        + EditorGuiValue::MiniPreview::drawHeight
        + EditorGuiValue::MiniPreview::paddingInnerY
        + EditorGuiValue::MinimumPreview::logoHeight
        + EditorGuiValue::MiniPreview::paddingBottom;

    if (viewMode == ViewMode::Minimum) {
        // 一番小さい表示はロゴと名前だけなので高さを固定にする
        return { miniWidth, 100 };
    }

    if (viewMode == ViewMode::Full) {
        const int width = isPreviewVisible
            ? EditorGuiValue::Window::width + EditorGuiValue::Preview::extraWidth
            : EditorGuiValue::Window::width;

        const int height = audioProcessor.showVirtualKeyboard
            ? EditorGuiValue::Window::height + EditorGuiValue::KeyboardHeight
            : EditorGuiValue::Window::height;

        return { width, height };
    }

    return { miniWidth, miniHeight };
}

void AudioPlugin2686VEditor::updateWindowSize()
{
    // スケールを適用
    setScaleFactor(uiScale);

    const auto expected = getExpectedSize();

    setSize(expected.x, expected.y);
}

void AudioPlugin2686VEditor::showFullView() {
    updateWindowSize();
    updateTimerState();
}

void AudioPlugin2686VEditor::showMiniPlayerView() {
    updatePreviewVisibilityToProcessor();
    updateWindowSize();
    updateTimerState();
}

void AudioPlugin2686VEditor::showMinimumView() {
    updateWindowSize();
    updateTimerState();
}

void AudioPlugin2686VEditor::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    if (source == &GuiColor::changeBroadcaster())
    {
        // 色が差し替わった。どの部品が使っているかは追えないので、
        // 画面全体を描き直す。頻度は設定を触ったときだけ。
        //
        // ダイアログの配色は既定の LookAndFeel へ写してあるので、
        // 描き直しでは変わらない。ここで写し直す。
        GuiDialog::applyTheme();

        repaint();

        return;
    }

    if (source == &I18n::changeBroadcaster())
    {
        rebuildForLanguage();

        return;
    }

    if (source == &tabs.getTabbedButtonBar())
    {
        // 0:OPNA, 1:OPN, 2:OPL, ...
        int targetMode = tabs.getCurrentTabIndex();

        if (targetMode >= 0 && targetMode < (int)OscMode::Count) // BEEP is 11
        {
            // イベント発火に依存せず、タブが切り替わった瞬間に同期させる
            audioProcessor.lastActiveSynthMode = (OscMode)targetMode;

            auto* param = audioProcessor.apvts.getParameter(CPK::mode);
            if (param != nullptr)
            {
                float normalizedValue = param->getNormalisableRange().convertTo0to1((float)targetMode);

                // パラメータ値が既に同じなら更新しない（無駄なイベント発火防止）
                if (param->getValue() != normalizedValue)
                {
                    // タブの切り替えだけで Undo の 1 手にする。前後に触った値と同じ手に
                    // まとまると、値を戻したときにタブまで戻ってしまう (4.5.0)
                    audioProcessor.apvts.copyState();
                    audioProcessor.undoManager.beginNewTransaction();

                    param->beginChangeGesture();
                    param->setValueNotifyingHost(normalizedValue);
                    param->endChangeGesture();

                    audioProcessor.apvts.copyState();
                    audioProcessor.undoManager.beginNewTransaction();
                }
            }

            playingState.setVisible(true);
        }
        else {
            playingState.setVisible(false);
        }

        updateTimerState();
        updateParameterInitializeButtons();
    }

    if (source == &audioProcessor.undoManager)
    {
        updateUndoRedoButtons();
    }

    if (source == &audioProcessor.editMark) updateMiniPresetLabel();
}

void AudioPlugin2686VEditor::paint(juce::Graphics& g)
{
	drawBg(g);

    switch (viewMode) {
    case ViewMode::Full:
        break;
    case ViewMode::MiniPlayer:
        g.setColour(GuiColor::Header::MiniBoard);
        g.fillRect(5, 5, 630, 290);

        g.setColour(GuiColor::Header::MiniBand);
        g.fillRect(10, 5, 400, 40);
        g.fillRect(420, 5, 150, 40);

        break;
    case ViewMode::Minimum:
        g.setColour(GuiColor::Header::MiniBoard);
        g.fillRect(5, 5, 630, 90);

        g.setColour(GuiColor::Header::MiniBand);
        g.fillRect(10, 5, 400, 40);
        g.fillRect(420, 5, 150, 40);

        break;
    }
}

void AudioPlugin2686VEditor::resized()
{
    // =========================================================================
    // 0. DAWによる不意なサイズ変更（キャッシュによる強制上書き）を防ぐガード
    // =========================================================================
    const auto expected = getExpectedSize();

    // DAWが勝手に期待サイズ以外のサイズに変更してきた場合、強制的に正しいサイズに戻す
    if (getWidth() != expected.x || getHeight() != expected.y) {
        setSize(expected.x, expected.y);

        return; // setSize を呼ぶと再び resized() が走るため、ここで処理を中断して無限ループを防ぐ
    }

    // 覆いは常に画面いっぱい。出していないときは触らない。
    if (loadingScreen.isVisible()) loadingScreen.setBounds(getLocalBounds());

    // =========================================================================
    // 1. 現在の ViewMode に基づいて、全コンポーネントの表示/非表示(setVisible)と
    //    ラベルのスタイルを設定する
    // =========================================================================
    bool isFull = (viewMode == ViewMode::Full);
    bool isMini = (viewMode == ViewMode::MiniPlayer);
    bool isMin = (viewMode == ViewMode::Minimum);

    // Full View 専用のコンポーネント
    tabs.setVisible(isFull);
    mainIconImage.setVisible(isFull);
    undoButton.setVisible(isFull);
    redoButton.setVisible(isFull);
    initParamsButton.setVisible(isFull);
    copyHistoryBtn.setVisible(isFull);
    openGroupsBtn.setVisible(isFull);
    closeGroupsBtn.setVisible(isFull);
    togglePreviewBtn.setVisible(isFull);

    if (midiKeyboard != nullptr) {
        midiKeyboard->setVisible(audioProcessor.showVirtualKeyboard && isFull);
    }

    // Mini / Minimum 共通のコンポーネント
    miniIconImage.setVisible(isMini || isMin);
    miniPresetLabel.setVisible(isMini || isMin);
    miniModeLabel.setVisible(isMini || isMin);

    // プレビューの表示判定 (FullでトグルがON、またはMiniPlayerの時)
    bool showPreview = (isFull && isPreviewVisible) || isMini;
    previewTitleLabel.setVisible(showPreview);

    // オシロの縦の倍率のつまみはフルビューだけ (ほかはオシロの上のホイールで変える)。
    // 設定を読み直したあとも、ここで値を映す
    if (scopeZoom != nullptr) {
        scopeZoom->setVisible(isFull && showPreview);
        scopeZoom->sync();
    }
    previewLabels[0].setVisible(showPreview);
    realtimePreviewL.setVisible(showPreview);
    previewLabels[1].setVisible(showPreview);
    realtimePreviewMono.setVisible(showPreview);
    previewLabels[2].setVisible(showPreview);
    realtimePreviewR.setVisible(showPreview);

    // モードに応じたラベルのテキストとスタイルの更新
    if (isFull) {
        toggleMiniBtn.setButtonText(EditorGuiText::MiniPlayer::titleToMini);
        toggleMiniBtn.setTooltip(EditorGuiText::MiniPlayer::tooltipToMini);
        GuiColor::bind(previewLabels[0], juce::Label::textColourId, GuiColor::Header::PreviewText);
        previewLabels[0].setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
        GuiColor::bind(previewLabels[1], juce::Label::textColourId, GuiColor::Header::PreviewText);
        previewLabels[1].setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
        GuiColor::bind(previewLabels[2], juce::Label::textColourId, GuiColor::Header::PreviewText);
        previewLabels[2].setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    }
    else if (isMini) {
        toggleMiniBtn.setButtonText(EditorGuiText::MiniPlayer::titleToMinimum);
        toggleMiniBtn.setTooltip(EditorGuiText::MiniPlayer::tooltipToMinimum);
        updateMiniPresetLabel();
        miniModeLabel.setText(juce::String("") + getModeName(audioProcessor.getCurrentMode()), juce::NotificationType::dontSendNotification);
        GuiColor::bind(previewLabels[0], juce::Label::textColourId, GuiColor::Header::PreviewText);
        previewLabels[0].setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
        GuiColor::bind(previewLabels[1], juce::Label::textColourId, GuiColor::Header::PreviewText);
        previewLabels[1].setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
        GuiColor::bind(previewLabels[2], juce::Label::textColourId, GuiColor::Header::PreviewText);
        previewLabels[2].setFont(juce::Font(juce::FontOptions(14.0f, juce::Font::bold)));
    }
    else {
        toggleMiniBtn.setButtonText(EditorGuiText::MiniPlayer::titleToFull);
        toggleMiniBtn.setTooltip(EditorGuiText::MiniPlayer::tooltipToFull);
        updateMiniPresetLabel();
        miniModeLabel.setText(juce::String("") + getModeName(audioProcessor.getCurrentMode()), juce::NotificationType::dontSendNotification);
    }

    // =========================================================================
    // 2. 実際のレイアウト計算 (setBounds)
    // =========================================================================
    int textWidth = 0;
    int textHeight = 0;
    int iconSize = 0;
    int iconX = 0;
    int iconY = 0;

    // どのモードでも共通して使う「チャンネル表示中か」の判定
    bool isChannel = (OscMode)tabs.getCurrentTabIndex() < OscMode::Count;
    playingState.setVisible(isChannel);

    if (isMini || isMin) {
        int width = getWidth();
        int height = getHeight();

        int sx = width - EditorGuiValue::MiniPreview::paddingRight - EditorGuiValue::SystemBtns::miniButtonWidth;
        panicButton.setBounds(sx, EditorGuiValue::MiniPreview::paddingTop + EditorGuiValue::SystemBtns::miniOffsetY, EditorGuiValue::SystemBtns::miniButtonWidth, EditorGuiValue::SystemBtns::buttonHeight);

        sx -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::miniButtonWidth;
        toggleMiniBtn.setBounds(sx, EditorGuiValue::MiniPreview::paddingTop + EditorGuiValue::SystemBtns::miniOffsetY, EditorGuiValue::SystemBtns::miniButtonWidth, EditorGuiValue::SystemBtns::buttonHeight);

        if (isMini) {
            int lbx = EditorGuiValue::MiniPreview::paddingLeft;
            miniPresetLabel.setBounds(lbx, EditorGuiValue::MiniPreview::paddingTop, EditorGuiValue::MiniPreview::presetLabelWidth, EditorGuiValue::MiniPreview::presetLabelHeight);

            lbx += EditorGuiValue::MiniPreview::presetLabelWidth + EditorGuiValue::MiniPreview::paddingInnerX;
            miniModeLabel.setBounds(lbx, EditorGuiValue::MiniPreview::paddingTop, EditorGuiValue::MiniPreview::modeLabelWidth, EditorGuiValue::MiniPreview::modeLabelHeight);

            int iconWidth = EditorGuiValue::MiniPreview::logoWidth;
            int iconHeight = EditorGuiValue::MiniPreview::logoHeight;
            int iconX = width - EditorGuiValue::MiniPreview::paddingRight - iconWidth;
            int iconY = height - EditorGuiValue::MiniPreview::paddingBottom - iconHeight;
            miniIconImage.setBounds(iconX, iconY, iconWidth, iconHeight);

            int x = EditorGuiValue::MiniPreview::paddingLeft;
            int y = EditorGuiValue::MiniPreview::paddingTop + EditorGuiValue::MiniPreview::presetLabelHeight + EditorGuiValue::MiniPreview::paddingInnerY;
            int dy = y + EditorGuiValue::MiniPreview::labelHeight + EditorGuiValue::MiniPreview::paddingDrawSpaceY;
            previewLabels[0].setBounds(x, y, EditorGuiValue::MiniPreview::drawWidth, EditorGuiValue::MiniPreview::labelHeight);
            realtimePreviewL.setBounds(x, dy, EditorGuiValue::MiniPreview::drawWidth, EditorGuiValue::MiniPreview::drawHeight);

            x += EditorGuiValue::MiniPreview::drawWidth + EditorGuiValue::MiniPreview::paddingInnerX;
            previewLabels[1].setBounds(x, y, EditorGuiValue::MiniPreview::drawWidth, EditorGuiValue::MiniPreview::labelHeight);
            realtimePreviewMono.setBounds(x, dy, EditorGuiValue::MiniPreview::drawWidth, EditorGuiValue::MiniPreview::drawHeight);

            x += EditorGuiValue::MiniPreview::drawWidth + EditorGuiValue::MiniPreview::paddingInnerX;
            previewLabels[2].setBounds(x, y, EditorGuiValue::MiniPreview::drawWidth, EditorGuiValue::MiniPreview::labelHeight);
            realtimePreviewR.setBounds(x, dy, EditorGuiValue::MiniPreview::drawWidth, EditorGuiValue::MiniPreview::drawHeight);
        }
        else { // Minimum
            int lbx = EditorGuiValue::MinimumPreview::paddingLeft;
            miniPresetLabel.setBounds(lbx, EditorGuiValue::MinimumPreview::paddingTop, EditorGuiValue::MinimumPreview::presetLabelWidth, EditorGuiValue::MinimumPreview::presetLabelHeight);

            lbx += EditorGuiValue::MinimumPreview::presetLabelWidth + EditorGuiValue::MinimumPreview::paddingInnerX;
            miniModeLabel.setBounds(lbx, EditorGuiValue::MinimumPreview::paddingTop, EditorGuiValue::MinimumPreview::modeLabelWidth, EditorGuiValue::MinimumPreview::modeLabelHeight);

            int iconWidth = EditorGuiValue::MinimumPreview::logoWidth;
            int iconHeight = EditorGuiValue::MinimumPreview::logoHeight;
            int iconX = width - EditorGuiValue::MinimumPreview::paddingRight - iconWidth;
            int iconY = height - EditorGuiValue::MinimumPreview::paddingBottom - iconHeight;
            miniIconImage.setBounds(iconX, iconY, iconWidth, iconHeight);
        }

        // Mini / Minimum モードでのランプの配置
        if (isChannel) {
            playingState.setBounds(
                EditorGuiValue::StateBtns::paddingLeft,
                height - EditorGuiValue::StateBtns::paddingBottom - EditorGuiValue::StateBtns::height,
                EditorGuiValue::StateBtns::width,
                EditorGuiValue::StateBtns::height
            );
        }

        // レベルメーター (4.4.0)。paint で敷いている枠の中に置く
        if (levelMeter != nullptr) {
            levelMeter->setCompact(true);
            levelMeter->setBounds(levelMeterArea(isMini ? juce::Rectangle<int>(5, 5, 630, 290) : juce::Rectangle<int>(5, 5, 630, 90)));
        }

        return; // Full Viewの計算は行わずに終了
    }

    // =========================================================================
    // 3. Full View のレイアウト計算
    // =========================================================================
    auto area = getLocalBounds();

    if (audioProcessor.showVirtualKeyboard && midiKeyboard != nullptr) {
        midiKeyboard->setBounds(area.removeFromBottom(EditorGuiValue::KeyboardHeight));
    }

    if (isPreviewVisible) {
        auto rightArea = area.removeFromRight(EditorGuiValue::Preview::extraWidth);

        int x = rightArea.getX() + EditorGuiValue::Preview::paddingLeft;
        int y = EditorGuiValue::Preview::paddingTop;
        previewTitleLabel.setBounds(x, y, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::labelHeight);

        // 縦の倍率は、見出しと [L] のあいだの空きに置く
        if (scopeZoom != nullptr) scopeZoom->setBounds(x, y + EditorGuiValue::Preview::labelHeight + 1, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::paddingInnerY - 2);

        y += EditorGuiValue::Preview::labelHeight + EditorGuiValue::Preview::paddingInnerY;
        previewLabels[0].setBounds(x, y, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::labelHeight);

        y += EditorGuiValue::Preview::labelHeight + EditorGuiValue::Preview::paddingDrawSpaceY;
        realtimePreviewL.setBounds(x, y, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::drawHeight);

        y += EditorGuiValue::Preview::drawHeight + EditorGuiValue::Preview::paddingInnerY;
        previewLabels[1].setBounds(x, y, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::labelHeight);

        y += EditorGuiValue::Preview::labelHeight + EditorGuiValue::Preview::paddingDrawSpaceY;
        realtimePreviewMono.setBounds(x, y, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::drawHeight);

        y += EditorGuiValue::Preview::drawHeight + EditorGuiValue::Preview::paddingInnerY;
        previewLabels[2].setBounds(x, y, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::labelHeight);

        y += EditorGuiValue::Preview::labelHeight + EditorGuiValue::Preview::paddingDrawSpaceY;
        realtimePreviewR.setBounds(x, y, EditorGuiValue::Preview::drawWidth, EditorGuiValue::Preview::drawHeight);
    }

    // 右から詰める。波形プレビューを開いているときの「閉じる」ボタンだけは、プレビュー欄の左端に置く
    int x = getWidth() - (isPreviewVisible
        ? EditorGuiValue::Preview::extraWidth - EditorGuiValue::SystemBtns::previewToggleLeft
        : EditorGuiValue::SystemBtns::paddingRight + EditorGuiValue::SystemBtns::buttonWidth);
    togglePreviewBtn.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::buttonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::miniButtonWidth;
    panicButton.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::miniButtonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::buttonWidth;
    redoButton.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::buttonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::buttonWidth;
    undoButton.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::buttonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::initButtonWidth;
    initParamsButton.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::initButtonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::miniButtonWidth;
    toggleMiniBtn.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::miniButtonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::buttonWidth;
    closeCategoriesBtn.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::buttonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::buttonWidth;
    openCategoriesBtn.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::buttonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::historyButtonWidth;
    copyHistoryBtn.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::historyButtonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    // CPHIST の左に、少し空けて枠を全て閉じる・全て開く
    x -= EditorGuiValue::SystemBtns::groupFoldGap + EditorGuiValue::SystemBtns::buttonWidth;
    closeGroupsBtn.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::buttonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    x -= EditorGuiValue::SystemBtns::paddingInnerX + EditorGuiValue::SystemBtns::buttonWidth;
    openGroupsBtn.setBounds(x, EditorGuiValue::SystemBtns::paddingTop, EditorGuiValue::SystemBtns::buttonWidth, EditorGuiValue::SystemBtns::buttonHeight);

    // 開いているコピー履歴は、画面全体に重ね直す
    if (copyHistory != nullptr && copyHistory->isVisible()) copyHistory->setBounds(getLocalBounds());

    auto reducedArea = area.reduced(EditorGuiValue::Group::Padding::width, EditorGuiValue::Group::Padding::height);
    int mainIconWidth = EditorGuiValue::Preview::logoWidth;
    int mainIconHeight = EditorGuiValue::Preview::logoHeight;
    int mainIconX = reducedArea.getRight() - mainIconWidth;
    int mainIconY = reducedArea.getBottom() - mainIconHeight;
    mainIconImage.setBounds(mainIconX, mainIconY, mainIconWidth, mainIconHeight);

    tabs.setBounds(area);

    // レベルメーター (4.4.0)。タブの中身の範囲の、下から 3/4 の高さ。FX のタブは横いっぱいを使うので、メーターも横いっぱい
    if (levelMeter != nullptr) {
        levelMeter->setCompact(false);
        levelMeter->setBounds(levelMeterArea(tabs.getBounds().withTrimmedTop(tabs.getTabBarDepth())));
    }

    // FX はタブになったので、他のタブと同じ広さを使う。
    // 以前は右側の帯を占めていたぶんだけ狭かった。
    auto tabContent = tabs.getLocalBounds();
    tabContent.removeFromTop(tabs.getTabBarDepth()).reduce(EditorGuiValue::Group::Padding::width, EditorGuiValue::Group::Padding::height);

    fxGui->layout(tabContent);
    settingsGui->layout(tabContent);
    colorsGui->layout(tabContent);
    aboutGui->layout(tabContent);

    playingState.setVisible(isChannel);

    if (isChannel) {
        playingState.setBounds(
            EditorGuiValue::StateBtns::paddingLeft,
            EditorGuiValue::Window::height - EditorGuiValue::StateBtns::paddingBottom - EditorGuiValue::StateBtns::height,
            EditorGuiValue::StateBtns::width,
            EditorGuiValue::StateBtns::height
        );
    }
}

// レベルメーターを置く場所 (4.4.0)。枠の下から 3/4 の高さで、枠の内側へ少し寄せる
juce::Rectangle<int> AudioPlugin2686VEditor::levelMeterArea(juce::Rectangle<int> box)
{
    box = box.reduced(EditorGuiValue::Group::Padding::width, EditorGuiValue::Group::Padding::height);

    return box.removeFromBottom(box.getHeight() * 3 / 4);
}

void AudioPlugin2686VEditor::drawBg(juce::Graphics& g)
{
    auto fullArea = getLocalBounds().toFloat();

    // 拡張パネルを含まない、本来のメイン画面の固定サイズ
    juce::Rectangle<float> baseArea(0.0f, 0.0f, (float)EditorGuiValue::Window::width, (float)EditorGuiValue::Window::height);

    if (backgroundImage.isValid())
    {
        int mode = audioProcessor.wallpaperMode;

        // Fit または Original の場合、余白にぼかし背景を敷き詰める
        if (mode == 2 || mode == 3)
        {
            if (blurredBackgroundImage.isValid())
            {
                g.drawImage(blurredBackgroundImage, fullArea, juce::RectanglePlacement::fillDestination);

                // ぼかし背景を少し暗く落とす (手前のメイン画像を目立たせるため)
                g.fillAll(GuiColor::Editor::blurWallpaperBg);
            }
        }

        int placement = juce::RectanglePlacement::stretchToFit; // デフォルト (0)

        switch (audioProcessor.wallpaperMode)
        {
        case 0:
            placement = juce::RectanglePlacement::stretchToFit;
            break;
        case 1:
            placement = juce::RectanglePlacement::fillDestination;
            break;
        case 2:
            placement = juce::RectanglePlacement::centred;
            break;
        case 3:
            placement = juce::RectanglePlacement::centred | juce::RectanglePlacement::doNotResize;
            break;
        }

        // Draw Image
        g.drawImage(backgroundImage, baseArea, placement);

        // Optional: Add a dark overlay to make controls readable
        g.fillAll(GuiColor::Editor::wallpaperBg);
    }
    else
    {
        // Default Solid Color
        g.fillAll(GuiColor::Editor::defaultBg);
    }

    // Reset color for other drawings
    g.setColour(juce::Colours::white);
}

void AudioPlugin2686VEditor::setupLogo()
{
    auto iconImg = juce::ImageCache::getFromMemory(
        AppIconAboutForAboutData::icon_png,
        AppIconAboutForAboutData::icon_pngSize
    );
    mainIconImage.setImage(iconImg);
    mainIconImage.setImagePlacement(juce::RectanglePlacement::centred);
    mainIconImage.setAlpha(EditorGuiValue::WaterMarkLogo::fontAlpha);
    addAndMakeVisible(mainIconImage);
    mainIconImage.toBack();
}

void AudioPlugin2686VEditor::setupMiniLogo()
{
    auto iconImg = juce::ImageCache::getFromMemory(
        AppIconAboutForAboutData::icon_png,
        AppIconAboutForAboutData::icon_pngSize
    );
    miniIconImage.setImage(iconImg);
    miniIconImage.setImagePlacement(juce::RectanglePlacement::centred);
    miniIconImage.setAlpha(EditorGuiValue::WaterMarkLogo::fontAlpha);
    addChildComponent(miniIconImage);
    miniIconImage.toBack();
}


// 初めて開いたときに、簡易表示モードで使うかを尋ねる。
//
// 標準設定のファイルが無いことを「初めて」とみなす。はい・いいえのどちらでも
// そのファイルを作るので、次からは尋ねない。ESC で閉じたときはいいえと同じ。
//
// ファイルは同じフォルダを使うプラグインすべてで 1 つ。どれか 1 本で答えれば、
// 残りのプラグインでも尋ねない。
void AudioPlugin2686VEditor::askInitialSettings()
{
    if (audioProcessor.getStartupSettingsFile().existsAsFile()) return;

    // ホストで画面を 2 つ開いたときに、同じ問いを重ねて出さない。
    static bool asking = false;

    if (asking) return;

    asking = true;

    // 画面が出そろってから尋ねる。組み立ての途中だと、ダイアログが画面の
    // 後ろへ回ることがある。
    juce::Component::SafePointer<AudioPlugin2686VEditor> safe(this);

    juce::MessageManager::callAsync([safe] {
        if (safe == nullptr) {
            asking = false;

            return;
        }

        juce::AlertWindow::showAsync(juce::MessageBoxOptions()
            .withIconType(juce::MessageBoxIconType::QuestionIcon)
            .withTitle(I18n::pick(u8"初期設定", u8"First run"))
            .withMessage(I18n::pick(u8"パラメータを簡易表示モード(必要最低限のパラメータのみ表示)で表示しますか？", u8"Show the parameters in simple view (only the ones you need)?"))
            .withButton(I18n::pick(u8"はい", u8"Yes"), 1)
            .withButton(I18n::pick(u8"いいえ", u8"No"), 0)
            .withAssociatedComponent(safe),
            [safe](int result) {
                asking = false;

                // 答える前に画面を閉じられたら、ファイルは作らない。次に開いたときにまた尋ねる。
                if (safe == nullptr) return;

                // 1 番目の「はい」だけが 1。「いいえ」と ESC は 0。
                safe->audioProcessor.simpleView = (result == 1);

                safe->settingsGui->setSettings();
                safe->resized();

                auto file = safe->audioProcessor.getStartupSettingsFileToWrite();

                if (!safe->audioProcessor.saveEnvironment(file)) {
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::MessageBoxIconType::WarningIcon,
                        I18n::pick(u8"失敗", u8"Failed"),
                        I18n::pick(u8"初期設定ファイルを作成できませんでした。", u8"The settings file could not be created.") + "\n\n"
                        + I18n::pick(u8"場所: ", u8"Folder: ") + file.getParentDirectory().getFullPathName() + "\n"
                        + I18n::pick(u8"ファイル名: ", u8"File name: ") + file.getFileName(),
                        juce::String(),
                        safe.getComponent()
                    );
                }
            });
    });
}


void AudioPlugin2686VEditor::componentMovedOrResized(juce::Component& component, bool wasMoved, bool wasResized)
{
}

// 音源のタブが持っていた読み込みボタンを受けるための口。
// このプラグインには音源が無いので、今は何もしない。
void AudioPlugin2686VEditor::buttonClicked(juce::Button* button)
{
    juce::ignoreUnused(button);
}

// 再帰的に全ての子コンポーネントを探索し、スライダーなら範囲をツールチップにセット
void AudioPlugin2686VEditor::assignTooltipsRecursive(juce::Component* parentComponent)
{
    for (auto* child : parentComponent->getChildren())
    {
        // もしスライダーなら
        if (auto* slider = dynamic_cast<juce::Slider*>(child))
        {
            // 既にツールチップが設定されていない場合のみ自動生成
            if (slider->getTooltip().isEmpty())
            {
                juce::String tooltipText;

                // 範囲を取得 (Min - Max)
                // int型かfloat型かで表示を分けるなど微調整可能
                double min = slider->getMinimum();
                double max = slider->getMaximum();
                double interval = slider->getInterval();

                // 整数のみのスライダーか判定
                bool isInteger = (std::abs(interval - 1.0) < 0.001) || (interval > 0.9);

                if (isInteger) {
                    tooltipText = I18n::pick(u8"現在の値: ", u8"Value now: ") + juce::String((int)min) + " - " + juce::String((int)max);
                }
                else {
                    tooltipText = I18n::pick(u8"現在の値: ", u8"Value now: ") + juce::String(min, 1) + " - " + juce::String(max, 1);
                }

                slider->setTooltip(tooltipText);
            }
        }

        // さらにその子供（グループコンポーネントの中身など）も探索
        assignTooltipsRecursive(child);
    }
}

void AudioPlugin2686VEditor::updateKeyboardVisibility()
{
    // 仮想キーボードが有効で、かつFull Viewの時のみ表示する
    if (midiKeyboard != nullptr) {
        midiKeyboard->setVisible(audioProcessor.showVirtualKeyboard && viewMode == ViewMode::Full);
    }
    updateWindowSize();
}

void AudioPlugin2686VEditor::timerCallback(int timerID)
{
    if (timerID == playingLampTimer)
    {
        // 再生ランプ。変わったときだけ描き直す。
        // 以前は毎回 repaint していて、しかも矩形を getHeight() から
        // 出していたのに配置は定数基準だったため、仮想キーボードを出すと
        // 実体と重ならず更新されなくなっていた。部品ごと描き直せばずれない。
        const bool playing = audioProcessor.isPlaying() || audioProcessor.isMidiProcessing();

        if (playing != playingState.state) {
            playingState.updateState(playing);
        }

        return;
    }

    if (isPreviewVisible || viewMode == ViewMode::MiniPlayer)
    {
        // ここで generatePreviewWaveform を呼んで staticData を埋めていたが、
        // 中身はどこからも読まれていなかった。下の描画はリングバッファから
        // 写すだけで完結している。
        //
        // 中では捨てるためだけに 40 ブロック (8000 サンプル) を空レンダリング
        // した上で 300 サンプルを組み立て、FX まで通していた。それを秒 30 回。
        // ユニゾン 8 ボイスの重い音色だと、波形を出しているだけで
        // メッセージスレッドが 1 コア近くを食っていた。

        // メモリ再確保を防ぐため static を付ける、もしくは std::array を使う
        static std::array<float, AudioPlugin2686V::previewBufferSize> localL;
        static std::array<float, AudioPlugin2686V::previewBufferSize> localMono;
        static std::array<float, AudioPlugin2686V::previewBufferSize> localR;

        // 加工前のぶん
        static std::array<float, AudioPlugin2686V::previewBufferSize> dryL;
        static std::array<float, AudioPlugin2686V::previewBufferSize> dryMono;
        static std::array<float, AudioPlugin2686V::previewBufferSize> dryR;

        // オーディオスレッドの最新の書き込み位置を取得
        int currentPos = audioProcessor.realTimeWritePos.load(std::memory_order_acquire);
        int ringSize = AudioPlugin2686V::ringBufferSize;
        int bufSize = AudioPlugin2686V::previewBufferSize;

        // 最新の位置から bufSize 分だけ過去に遡った位置を計算
        int readPos = currentPos - bufSize;
        if (readPos < 0) readPos += ringSize;

        // リングバッファから描画用ローカル配列にコピー
        for (int i = 0; i < bufSize; ++i) {
            localL[i] = audioProcessor.realTimeBufferL[readPos];
            localMono[i] = audioProcessor.realTimeBufferMono[readPos];
            localR[i] = audioProcessor.realTimeBufferR[readPos];

            dryL[i] = audioProcessor.dryBufferL[readPos];
            dryMono[i] = audioProcessor.dryBufferMono[readPos];
            dryR[i] = audioProcessor.dryBufferR[readPos];

            readPos++;
            if (readPos >= ringSize) readPos = 0;
        }

        // 描画コンポーネントへ渡す。
        //
        // 加工前を先に渡す。加工後を渡した側が描き直しを起こすので、
        // 順番を逆にすると 1 回ぶん古い加工前が描かれてしまう。
        realtimePreviewL.pushDryBuffer(dryL.data(), bufSize);
        realtimePreviewMono.pushDryBuffer(dryMono.data(), bufSize);
        realtimePreviewR.pushDryBuffer(dryR.data(), bufSize);

        realtimePreviewL.pushBuffer(localL.data(), bufSize);
        realtimePreviewMono.pushBuffer(localMono.data(), bufSize);
        realtimePreviewR.pushBuffer(localR.data(), bufSize);
    }

}

void AudioPlugin2686VEditor::updateTimerState()
{
    // 波形を出しているときだけ動かす。中の条件は timerCallback と同じなので、
    // 止まっている間にやることは元から無い。
    //
    // 以前は引数で入切を受けていたが、呼び出しが全て true だったため
    // 「設定・About 画面では負荷ゼロにする」というこの関数の目的は
    // 果たされていなかった。呼ぶ側に判断させず、ここで見て決める。
    if (isPreviewVisible || viewMode == ViewMode::MiniPlayer) {
        if (!isTimerRunning(previewTimer)) {
            startTimer(previewTimer, 1000 / previewHz);
        }

        timerCallback(previewTimer); // 開始時に即座に 1 回描く
    }
    else {
        stopTimer(previewTimer);
    }
}

void AudioPlugin2686VEditor::updatePreviewVisibilityToProcessor()
{
    audioProcessor.previewVisiblity = isPreviewVisible || viewMode == ViewMode::MiniPlayer;
}

void AudioPlugin2686VEditor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID == CPK::mode)
    {
        int idx = (int)newValue;

        if (idx >= 0 && idx <= (int)OscMode::ADPCM) {
            // ホストがオートメーションを流している間、ここはオーディオスレッドで走る。
            // 番号だけ預けて、触るのはメッセージスレッド側に任せる。
            //
            // 以前はここから生の this を握った callAsync を積んでいて、積んだ後に
            // 画面が閉じられると解放済みの領域を触っていた。lastActiveSynthMode への
            // 書き込みも、保存側と同時に走る可能性があった。
            m_pendingModeTab.store(idx, std::memory_order_relaxed);
            triggerAsyncUpdate();
        }
    }
}

void AudioPlugin2686VEditor::handleAsyncUpdate()
{
    const int idx = m_pendingModeTab.exchange(-1, std::memory_order_relaxed);
    if (idx < 0) return;

    audioProcessor.lastActiveSynthMode = (OscMode)idx;

    // 現在のタブと違えば切り替える（ループ防止）
    if (tabs.getCurrentTabIndex() != idx) {
        tabs.setCurrentTabIndex(idx);
    }
}

bool AudioPlugin2686VEditor::keyPressed(const juce::KeyPress& key)
{
    // commandModifier は、WindowsではCtrl、MacではCmdキーを自動で判定します
    auto modifiers = key.getModifiers();

    if (modifiers.isCommandDown())
    {
        // Ctrl + Z (Undo)
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            // Macでは Cmd+Shift+Z が Redo の標準なので分岐
            if (modifiers.isShiftDown()) {
                audioProcessor.undoManager.redo();
            }
            else {
                audioProcessor.undoManager.undo();
            }
            return true; // イベントを消費
        }

        // Ctrl + Y (Redo / Windowsの標準)
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            audioProcessor.undoManager.redo();
            return true; // イベントを消費
        }

        // Ctrl + C (FM Parameter Copy)
        // FM のレジスタ書き出しは音源のプラグインの機能
        if (false)
        {

            return true; // イベントを消費
        }

        // Ctrl + I (Initialize
        if (key.getKeyCode() == 'I' || key.getKeyCode() == 'i')
        {
            initParams();

            return true; // イベントを消費
        }
    }
    else {
        // Q (Reset Midi Settings
        if (key.getKeyCode() == 'Q' || key.getKeyCode() == 'q')
        {
            resetMidiSettings();

            return true; // イベントを消費
        }
    }

    return false; // 他のキー入力は通常の処理へ
}

void AudioPlugin2686VEditor::updateMiniPresetLabel()
{
    // 変更ありなら頭に「*」が付く
    const auto& name = audioProcessor.presetName;

    miniPresetLabel.setText(audioProcessor.editMark.titled(name.isEmpty() ? juce::String("(EMPTY)") : name), juce::dontSendNotification);
}

void AudioPlugin2686VEditor::updateUndoRedoButtons()
{
    // canUndo / canRedo は履歴の有無を bool で返してくれる
    undoButton.setEnabled(audioProcessor.undoManager.canUndo());
    redoButton.setEnabled(audioProcessor.undoManager.canRedo());
    undoButton.setTooltip(getUndoTooltipText());
    redoButton.setTooltip(getRedoTooltipText());
}

// INIT が効くのは、パラメータを持つタブを見ているときだけ。
// このプラグインでは FX だけなので、先頭のタブかどうかを見る。
void AudioPlugin2686VEditor::updateParameterInitializeButtons()
{
    initParamsButton.setEnabled(tabs.getCurrentTabIndex() == 0);
}


void AudioPlugin2686VEditor::initParams()
{
    // 触れるのは FX だけ
    fxGui->initParams();
}

inline juce::String AudioPlugin2686VEditor::getPreviewButtonText()
{
    return isPreviewVisible ? EditorGuiText::Preview::hide : EditorGuiText::Preview::show;
}

inline juce::String AudioPlugin2686VEditor::getPreviewTooltipText()
{
    return isPreviewVisible ? EditorGuiText::Preview::tooltipHide : EditorGuiText::Preview::tooltipShow;
}

inline juce::String AudioPlugin2686VEditor::getUndoTooltipText()
{
    return audioProcessor.undoManager.canUndo() ? EditorGuiText::Undo::tooltip : EditorGuiText::Undo::tooltipNone;
}

inline juce::String AudioPlugin2686VEditor::getRedoTooltipText()
{
    return audioProcessor.undoManager.canRedo() ? EditorGuiText::Redo::tooltip : EditorGuiText::Redo::tooltipNone;
}

void AudioPlugin2686VEditor::parentHierarchyChanged()
{
    juce::AudioProcessorEditor::parentHierarchyChanged();

    // DAW(VST3/AU)がウィンドウをアタッチした際、ホストのデフォルトDPIで
    // スケールが強制上書きされてしまうため、ここでカスタムスケールを再適用する
    updateUiScale(uiScale);
}

void AudioPlugin2686VEditor::updateUiScale(float newScale) {
    uiScale = newScale;
    updateWindowSize();
};

void AudioPlugin2686VEditor::resetMidiSettings() {
    audioProcessor.resetMidiSettings();
}


void AudioPlugin2686VEditor::updateFxOrder(){
    fxGui->updateFxOrder();
}


void AudioPlugin2686VEditor::rebuildForLanguage()
{
    // 部品はタイトルを setup のときに受け取り、その後は持たない。生きた
    // まま題を付け替える口を足すと、部品の種類 × 画面の数だけ書き漏らしが
    // 出る。タブごと捨てて組み直すほうが確実なので、そうしている。
    const int lastTab = tabs.getCurrentTabIndex();

    // タブの登録を外してから中身を捨てる。順を逆にすると、もう無いものを
    // 指したままの器が残る。
    tabs.clearTabs();

    GuiContext context(audioProcessor, *this, audioProcessor.apvts);

    fxGui = std::make_unique<GuiFx>(context);
    settingsGui = std::make_unique<GuiSettings>(context);
    aboutGui = std::make_unique<GuiAbout>(context);
    colorsGui = std::make_unique<GuiColors>(context);

    fxGui->setup();
    settingsGui->setup();
    colorsGui->setup();
    aboutGui->setup();

    // ダイアログの配色は共有の LookAndFeel に入るので、作り直しでは
    // 変わらない。それでも画面と揃っているか分からなくなるので写し直す。
    GuiDialog::applyTheme();

    setupTabs(tabs);

    tabs.setCurrentTabIndex((lastTab >= 0 && lastTab < tabs.getNumTabs()) ? lastTab : 0);

    for (int i = 0; i < tabs.getNumTabs(); ++i)
    {
        if (auto* contentComp = tabs.getTabContentComponent(i)) assignTooltipsRecursive(contentComp);
    }

    setTooltipState(audioProcessor.showTooltips);

    // タブの外に出る文字は作り直しの対象ではないので、ここで入れ直す。
    // 見方で変わる題 (ミニプレイヤーの切り替え) は resized() が入れ直す。
    previewTitleLabel.setText(EditorGuiText::Preview::label, juce::dontSendNotification);
    previewLabels[0].setText(EditorGuiText::Preview::labelL, juce::dontSendNotification);
    previewLabels[1].setText(EditorGuiText::Preview::labelMono, juce::dontSendNotification);
    previewLabels[2].setText(EditorGuiText::Preview::labelR, juce::dontSendNotification);

    togglePreviewBtn.setButtonText(getPreviewButtonText());
    togglePreviewBtn.setTooltip(getPreviewTooltipText());

    panicButton.setButtonText(EditorGuiText::Panic::title);
    panicButton.setTooltip(EditorGuiText::Panic::tooltip);

    undoButton.setButtonText(EditorGuiText::Undo::title);
    redoButton.setButtonText(EditorGuiText::Redo::title);

    updateUndoRedoButtons();

    initParamsButton.setButtonText(EditorGuiText::Reset::title);
    initParamsButton.setTooltip(EditorGuiText::Reset::tooltip);

    openCategoriesBtn.setButtonText(EditorGuiText::CategoryToggle::titleOpen);
    openCategoriesBtn.setTooltip(EditorGuiText::CategoryToggle::tooltipOpen);

    closeCategoriesBtn.setButtonText(EditorGuiText::CategoryToggle::titleClose);
    closeCategoriesBtn.setTooltip(EditorGuiText::CategoryToggle::tooltipClose);

    copyHistoryBtn.setTooltip(EditorGuiText::CopyHistory::tooltip);

    openGroupsBtn.setTooltip(EditorGuiText::GroupFold::tooltipOpen);
    closeGroupsBtn.setTooltip(EditorGuiText::GroupFold::tooltipClose);

    resized();

    repaint();
}

void AudioPlugin2686VEditor::setupTabs(juce::TabbedComponent& tabs)
{
    addAndMakeVisible(tabs);
    // FX はもともと画面の下へ敷いていたが、このプラグインでは主役なので
    // 独立したタブにする。
    // 画面は unique_ptr が持っているので、タブ側へは所有権を渡さない。
    // true にすると閉じるときに二重で消してしまう。
    tabs.addTab(EditorGuiText::Tab::fx, juce::Colours::transparentBlack, fxGui.get(), false);
    tabs.addTab(EditorGuiText::Tab::settings, juce::Colours::transparentBlack, settingsGui.get(), false);
    tabs.addTab(EditorGuiText::Tab::colors, juce::Colours::transparentBlack, colorsGui.get(), false);
    tabs.addTab(EditorGuiText::Tab::about, juce::Colours::transparentBlack, aboutGui.get(), false);
}


void AudioPlugin2686VEditor::loadWallpaperImage()
{
    if (audioProcessor.wallpaperPath.isNotEmpty())
    {
        juce::File imgFile(audioProcessor.wallpaperPath);
        if (imgFile.existsAsFile())
        {
            backgroundImage = juce::ImageFileFormat::loadFrom(imgFile);

            // ぼかし背景の生成
            if (backgroundImage.isValid())
            {
                // 1. 処理を軽くするため、画像を 1/16 サイズに縮小
                int smallW = juce::jmax(1, backgroundImage.getWidth() / 16);
                int smallH = juce::jmax(1, backgroundImage.getHeight() / 16);
                juce::Image smallImg = backgroundImage.rescaled(smallW, smallH, juce::Graphics::lowResamplingQuality);

                // 2. 5x5のガウシアンブラーをかける
                juce::ImageConvolutionKernel blurKernel(5);
                blurKernel.createGaussianBlur(2.0f); // ぼかしの強さ

                // ブラーを適用するための出力先画像を作成
                blurredBackgroundImage = juce::Image(smallImg.getFormat(), smallW, smallH, true);
                blurKernel.applyToImage(blurredBackgroundImage, smallImg, smallImg.getBounds());
            }

            repaint(); // Trigger redraw
        }
    }
    else
    {
        backgroundImage = juce::Image(); // Null image
        blurredBackgroundImage = juce::Image(); // Null image
        repaint();
    }
}

void AudioPlugin2686VEditor::setTooltipState(bool enabled)
{
    if (enabled)
    {
        // ウィンドウが存在しなければ作成
        // 第2引数は表示までの遅延(ms)。700msくらいが邪魔にならず丁度よいです。
        if (tooltipWindow == nullptr) {
            tooltipWindow = std::make_unique<GuiTooltipWindow>(this, 700);
        }
    }
    else
    {
        // ウィンドウを削除することで無効化
        tooltipWindow = nullptr;
    }
}

// タブは持っているものが プラグインごとに違うので、あるものだけ回す。
// 中身を持たないタブは、土台の空実装がそのまま呼ばれる。
void AudioPlugin2686VEditor::forEachTabGui(const std::function<void(GuiBase&)>& fn)
{
    if (fxGui != nullptr) fn(*fxGui);
    if (settingsGui != nullptr) fn(*settingsGui);
    if (aboutGui != nullptr) fn(*aboutGui);
    if (colorsGui != nullptr) fn(*colorsGui);
}

// 簡易表示モードで隠れている区分を、まとめて切る。
void AudioPlugin2686VEditor::bypassHiddenCategories()
{
    forEachTabGui([](GuiBase& gui) { gui.bypassHiddenCategories(); });

    resized();
}

// 効いている区分をまとめて開く
void AudioPlugin2686VEditor::openEnabledCategories()
{
    forEachTabGui([](GuiBase& gui) { gui.openEnabledCategories(); });

    resized();
}

// 切ってある区分をまとめて閉じる
void AudioPlugin2686VEditor::closeBypassedCategories()
{
    forEachTabGui([](GuiBase& gui) { gui.closeBypassedCategories(); });

    resized();
}

void AudioPlugin2686VEditor::showLoading(const juce::String& message,
    std::function<void()> onCancel)
{
    loadingScreen.show(*this, message, std::move(onCancel));
}

void AudioPlugin2686VEditor::updateLoading(const juce::String& message)
{
    loadingScreen.setMessage(message);
}

void AudioPlugin2686VEditor::hideLoading()
{
    loadingScreen.hide();
}

// ==========================================================
// 窓口 (GuiEditorHost): パラメータファイルと波形を選ぶ
// ==========================================================
// 2686VFX は画面の中の一覧 (ブラウザー) を持たないので、OS のダイアログを出す。
// 区分の部品は種類 (EditorGuiText::ParamBrowser::kind*) だけを渡してくるので、
// そこからダイアログの題と拡張子を引く。
namespace
{
    struct ParamKind
    {
        juce::String kind;
        juce::String importTitle;
        juce::String exportTitle;
        juce::String extension;
        juce::String glob;
    };

    const std::vector<ParamKind>& paramKinds()
    {
        namespace K = EditorGuiText::ParamBrowser;
        namespace T = Io::Dialog::Title;

        static const std::vector<ParamKind> kinds = {
            { K::kindAmpEnv, T::importAmpEnvParamFile, T::exportAmpEnvParamFile, Io::Extension::AmpEnvParam, Io::ExtensionGlob::AmpEnvParam },
            { K::kindPitchEnv, T::importPitchEnvParamFile, T::exportPitchEnvParamFile, Io::Extension::PitchEnvParam, Io::ExtensionGlob::PitchEnvParam },
            { K::kindSsgHwEnv, T::importSsgHwEnvParamFile, T::exportSsgHwEnvParamFile, Io::Extension::SsgHwEnvParam, Io::ExtensionGlob::SsgHwEnvParam },
            { K::kindSsgHwPEnv, T::importSsgHwPEnvParamFile, T::exportSsgHwPEnvParamFile, Io::Extension::SsgHwPEnvParam, Io::ExtensionGlob::SsgHwPEnvParam },
            { K::kindSsgSwEnv256, T::importSsgSwEnvParamFile, T::exportSsgSwEnvParamFile, Io::Extension::SsgSwEnvParam256, Io::ExtensionGlob::SsgSwEnvParam256 },
            { K::kindSsgSwPEnv256, T::importSsgSwEnvParamFile, T::exportSsgSwEnvParamFile, Io::Extension::SsgSwPEnvParam256, Io::ExtensionGlob::SsgSwPEnvParam256 },
            { K::kindWtMod, T::importWtModParamFile, T::exportWtModParamFile, Io::Extension::WtModParam, Io::ExtensionGlob::WtModParam },
            { K::kindWtAmpMod, T::importWtAmpModParamFile, T::exportWtAmpModParamFile, Io::Extension::WtAmpModParam, Io::ExtensionGlob::WtAmpModParam },
            { K::kindLfoOpzx7, T::importLfoParamFile, T::exportLfoParamFile, Io::Extension::Opzx7LfoParam, Io::ExtensionGlob::Opzx7LfoParam },
            { K::kindDetune, T::importDetuneParamFile, T::exportDetuneParamFile, Io::Extension::DetuneParam, Io::ExtensionGlob::DetuneParam },
            { K::kindUnison, T::importUnisonParamFile, T::exportUnisonParamFile, Io::Extension::UnisonParam, Io::ExtensionGlob::UnisonParam },
        };

        return kinds;
    }

    // 部品が渡す種類は 1 つだけ。2686VFX に無い種類は来ない。
    const ParamKind* findKind(const juce::StringArray& allowed)
    {
        for (const auto& k : paramKinds())
        {
            if (allowed.contains(k.kind)) return &k;
        }

        jassertfalse;
        return nullptr;
    }
}

// 置き場が無ければ、プラグインのフォルダから始める
static juce::File startDirectory(const juce::String& settingsDir, const juce::File& fallback)
{
    juce::File dir(settingsDir);

    return dir.isDirectory() ? dir : fallback;
}

void AudioPlugin2686VEditor::openParamBrowser(const juce::StringArray& allowed,
    std::function<void(const juce::File&)> onChoose)
{
    openParamBrowser({}, allowed, std::move(onChoose));
}

void AudioPlugin2686VEditor::openParamBrowser(const juce::String& settingsDir, const juce::StringArray& allowed,
    std::function<void(const juce::File&)> onChoose, const juce::String&)
{
    const auto* kind = findKind(allowed);

    if (kind == nullptr) return;

    fileChooser = std::make_unique<juce::FileChooser>(kind->importTitle,
        startDirectory(settingsDir, audioProcessor.getPluginDirectory()), kind->glob);

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [onChoose](const juce::FileChooser& fc) {
            auto file = fc.getResult();

            if (file.existsAsFile() && onChoose) onChoose(file);
        });
}

void AudioPlugin2686VEditor::openParamBrowserToSave(const juce::String& settingsDir, const juce::StringArray& allowed,
    const juce::String& base, std::function<void(const juce::File&)> onChoose,
    const juce::String&, const juce::String&)
{
    const auto* kind = findKind(allowed);

    if (kind == nullptr) return;

    const auto dir = startDirectory(settingsDir, audioProcessor.getPluginDirectory());

    fileChooser = std::make_unique<juce::FileChooser>(kind->exportTitle,
        dir.getChildFile(Io::defaultFileName(base)), Io::saveGlob(base));

    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
        [onChoose](const juce::FileChooser& fc) {
            auto file = fc.getResult();

            if (file != juce::File{} && onChoose) onChoose(file);
        });
}

void AudioPlugin2686VEditor::openWaveBrowser(const juce::StringArray& allowed,
    std::function<void(const juce::File&)> onChoose)
{
    // WT2 の波形か、WT の波形か。部品はどちらか一方を渡してくる。
    const bool isWt2 = allowed.contains(EditorGuiText::ParamBrowser::waveWt2.get());

    fileChooser = std::make_unique<juce::FileChooser>(
        isWt2 ? "Load Mod Wave (.wt2)" : "Load Mod Wave (.wt)",
        lastWaveDir.isDirectory() ? lastWaveDir
            : startDirectory(audioProcessor.defaultWavetableDir, audioProcessor.getPluginDirectory()),
        isWt2 ? "*.wt2" : "*.wt");

    fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, onChoose](const juce::FileChooser& fc) {
            auto file = fc.getResult();

            if (!file.existsAsFile()) return;

            lastWaveDir = file.getParentDirectory();

            if (onChoose) onChoose(file);
        });
}

// ============================================================================
// ファイルを画面へ落として読み込む
// ============================================================================
// 受けるのは FX の順番とパラメータ。画面は切り替えない (タブが無い)。
AudioPlugin2686VEditor::DropKind AudioPlugin2686VEditor::dropKindOf(const juce::File& file)
{
    if (!file.existsAsFile()) return DropKind::none;

    juce::String name = file.getFileName().toLowerCase();

    // JSON / YAML はどちらも同じ中身なので、後ろを落としてから見る
    if (name.endsWith(".json") || name.endsWith(".yaml")) name = name.dropLastCharacters(5);

    if (name.endsWith("." + Io::Extension::fxOrder)) return DropKind::fxOrder;
    if (name.endsWith("." + Io::Extension::fxParam)) return DropKind::fxParam;

    return DropKind::none;
}

bool AudioPlugin2686VEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& path : files)
    {
        if (dropKindOf(juce::File(path)) != DropKind::none) return true;
    }

    return false;
}

void AudioPlugin2686VEditor::filesDropped(const juce::StringArray& files, int x, int y)
{
    juce::ignoreUnused(x, y);

    // 複数を落としたときは並びのとおりに読む。読めないものは飛ばす。
    for (const auto& path : files)
    {
        const juce::File file(path);

        switch (dropKindOf(file))
        {
        case DropKind::fxOrder: fxGui->applyFxOrderFile(file); break;
        case DropKind::fxParam: fxGui->applyFxParamFile(file); break;
        case DropKind::none: break;
        }
    }
}

// ==============================================================================
// コピー履歴 (CPHIST)
// ==============================================================================
void AudioPlugin2686VEditor::openCopyHistory()
{
    if (copyHistory == nullptr) copyHistory = std::make_unique<GuiCopyHistory>(GuiContext(audioProcessor, *this, audioProcessor.apvts));

    copyHistory->open(*this);
}
