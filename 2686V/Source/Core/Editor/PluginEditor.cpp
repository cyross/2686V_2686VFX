#include "Shared/Core/Gui/GuiRefresh.h"
#include "Shared/Core/Gui/GuiParamEdit.h"
#include "../../Gui/Preset/PresetValues.h"
#include "../Const/ConstPlugin.h"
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

// チャンネルごとのパラメータ名の頭。開いていないタブへ値を入れるときに使う。
#include "Shared/Processor/Opna/ProcessorOpnaKeys.h"
#include "Shared/Processor/Opn/ProcessorOpnKeys.h"
#include "Shared/Processor/Opl/ProcessorOplKeys.h"
#include "Shared/Processor/Opl3/ProcessorOpl3Keys.h"
#include "Shared/Processor/Opm/ProcessorOpmKeys.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7Keys.h"
#include "Shared/Processor/Ssg/ProcessorSsgKeys.h"
#include "Shared/Processor/Wavetable/ProcessorWtKeys.h"
#include "Shared/Processor/Wt2/ProcessorWt2Keys.h"
#include "Shared/Processor/Rhythm/ProcessorRhythmKeys.h"
#include "Shared/Processor/Adpcm/ProcessorAdpcmKeys.h"
#include "Shared/Processor/AdpcmPlus/ProcessorAdpcmPlusKeys.h"
#include "Shared/Processor/Beep/ProcessorBeepKeys.h"
#include "Shared/Processor/WtPlus/ProcessorWtPlusKeys.h"

#include "AppIconForAbout.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat presetFormat{ "preset", 1 };
}

namespace
{
    // タブの並びと音源の番号は、もう一対一ではない。ADPCM+ を ADPCM の
    // 右へ入れた一方、番号は保存したファイルやオートメーションが指すので
    // 動かせなかった。突き合わせはここでする。
    //
    // 並びは setupTabs の登録順、つまり TabIndex と同じ。
    constexpr OscMode tabModes[] = {
        OscMode::OPNA, OscMode::OPN, OscMode::OPL, OscMode::OPL3,
        OscMode::OPM, OscMode::OPZX7, OscMode::SSG,
        OscMode::WAVETABLE, OscMode::WT2, OscMode::WTPLUS,
        OscMode::RHYTHM, OscMode::ADPCM, OscMode::ADPCMPLUS, OscMode::BEEP,
    };

    constexpr int tabModeCount = (int)(sizeof(tabModes) / sizeof(tabModes[0]));

    // 音源のタブでなければ -1
    int modeForTab(int tabIndex)
    {
        if (tabIndex < 0 || tabIndex >= tabModeCount) return -1;

        return (int)tabModes[tabIndex];
    }

    // 知らない番号なら 0 (先頭のタブ)
    int tabForMode(int mode)
    {
        for (int i = 0; i < tabModeCount; ++i) {
            if ((int)tabModes[i] == mode) return i;
        }

        return 0;
    }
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

    // タブの中身は開かれるまで作らない。作り方だけ先に入れておく。
    setupLazyTabs();
    presetGui = std::make_unique<GuiPreset>(context);
    genWaveGui = std::make_unique<GuiGenWave>(context);
    paramBrowser = std::make_unique<GuiParamBrowser>(context);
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

    presetGui->setup();
    genWaveGui->setup(*this);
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

    // 裏で溜めておいた配置を、そのタブが前へ出たときに 1 回だけ流す。
    tabs.onTabChanged = [this](int newIndex) {
        if (newIndex >= 0 && newIndex < tabCount && tabNeedsLayout[(size_t)newIndex]) {
            layoutTab(newIndex);
        }
    };

    int currentMode = (int)*audioProcessor.apvts.getRawParameterValue(CPK::mode);
    const int currentTab = tabForMode(currentMode);

    tabs.setCurrentTabIndex(currentTab);

    // 開いているタブだけは、ここで作っておく。
    // タブの切り替えの知らせは後回しで届くので、待つと一瞬空になる。
    materializeTab(currentTab);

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

    // お気に入りと履歴を読む。一覧を作る前に済ませておく。
    presetLibrary.openIn(audioProcessor.getPluginDirectory(), PresetValue::File::Name::library);

    if (presetGui->currentFolder.isDirectory()) {
        scanPresets();
    }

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
        genWaveGui->setVisible(isPreviewVisible);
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
        stepHistory(false);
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
        stepHistory(true);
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

        // 並べ直すと、TARGET が指していないオペレーター・パッドの絵も描き直す
        resized();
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

    addAndMakeVisible(*fxGui);
    fxGui->setVisible(true);

    // Processor から uiScale を取得
    uiScale = settingsGui->getUiScale(audioProcessor.uiScaleIndex);
    updateUiScale(uiScale);

    // Io::empty 以外の文字列を渡すことで、プロセッサ内に保持されたパスから再読み込みさせます
    updateRhythmFileNames("Reload");
    updateAdpcmFileNames("Reload");
    updateAdpcmPlusFileNames("Reload");
    updateOpzx7PcmFileNames("Reload");
    updateOpzx7WtFileNames("Reload");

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
    // ファイルブラウザーがプレビューを作っている途中なら、画面が揃っているうちに元の音へ戻す
    if (paramBrowser != nullptr) paramBrowser->close();

    tabs.setLookAndFeel(nullptr);
    tabs.getTabbedButtonBar().removeChangeListener(this);
    GuiColor::changeBroadcaster().removeChangeListener(this);
    I18n::changeBroadcaster().removeChangeListener(this);

    // 作っていないタブは触らない。
    if (auto* gui = wtGui.peek()) gui->removeComponentListener(this);
    if (auto* gui = wt2Gui.peek()) gui->removeComponentListener(this);
    if (auto* gui = wtPlusGui.peek()) gui->removeComponentListener(this);

    if (auto* gui = adpcmGui.peek()) gui->removeLoadButtonListener(this);
    if (auto* gui = adpcmPlusGui.peek()) gui->removeLoadButtonListener(this);

    if (auto* gui = rhythmGui.peek()) gui->removeLoadButtonListener(this);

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
        const int targetTab = tabs.getCurrentTabIndex();

        // 中身をまだ作っていないタブなら、ここで作る。
        materializeTab(targetTab);

        const int targetMode = modeForTab(targetTab);

        if (targetMode >= 0)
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

            if (genWaveGui != nullptr) genWaveGui->setShortcutsVisible(true);
        }
        else {
            playingState.setVisible(false);
            if (genWaveGui != nullptr) genWaveGui->setShortcutsVisible(false);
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
    if (paramBrowser != nullptr && paramBrowser->isVisible()) paramBrowser->setBounds(getLocalBounds());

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
    fxGui->setVisible(isFull);
    undoButton.setVisible(isFull);
    redoButton.setVisible(isFull);
    initParamsButton.setVisible(isFull);
    copyHistoryBtn.setVisible(isFull);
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

    // 生成波形は Full のときだけ。Mini では置き場が無い。
    genWaveGui->setVisible(isFull && isPreviewVisible);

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
    if (genWaveGui != nullptr) genWaveGui->setShortcutsVisible(isChannel);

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

        // 3D 波形表示・生成過程プレビューを開くボタンの写し (4.5.0)。ランプの右に並べる
        genWaveGui->layoutShortcuts(EditorGuiValue::StateBtns::paddingLeft + EditorGuiValue::StateBtns::width,
            height - EditorGuiValue::StateBtns::paddingBottom - EditorGuiValue::StateBtns::height, EditorGuiValue::StateBtns::height);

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

        y += EditorGuiValue::Preview::drawHeight + EditorGuiValue::Preview::paddingInnerY;
        genWaveGui->layout(x, y, EditorGuiValue::Preview::drawWidth);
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

    // 開いているコピー履歴は、画面全体に重ね直す
    if (copyHistory != nullptr && copyHistory->isVisible()) copyHistory->setBounds(getLocalBounds());

    auto reducedArea = area.reduced(EditorGuiValue::Group::Padding::width, EditorGuiValue::Group::Padding::height);
    int mainIconWidth = EditorGuiValue::Preview::logoWidth;
    int mainIconHeight = EditorGuiValue::Preview::logoHeight;
    int mainIconX = reducedArea.getRight() - mainIconWidth;
    int mainIconY = reducedArea.getBottom() - mainIconHeight;
    mainIconImage.setBounds(mainIconX, mainIconY, mainIconWidth, mainIconHeight);

    tabs.setBounds(area);

    // レベルメーター (4.4.0)。タブの中身の範囲の、下から 3/4 の高さ。FX の列には描かない
    if (levelMeter != nullptr) {
        levelMeter->setCompact(false);
        levelMeter->setBounds(levelMeterArea(tabs.getBounds().withTrimmedTop(tabs.getTabBarDepth()).withTrimmedRight(EditorGuiValue::Fx::width)));
    }

    auto content = tabs.getLocalBounds();
    auto tabContent = content.removeFromLeft(content.getWidth() - EditorGuiValue::Fx::width);
    tabContent.removeFromTop(tabs.getTabBarDepth()).reduce(EditorGuiValue::Group::Padding::width, EditorGuiValue::Group::Padding::height);

    // 後から作るタブが、resized() を待たずに位置を決められるようにする。
    lastTabContent = tabContent;

    // 配置は中でエンベロープのグラフまで作り直す。区分を 1 つ開け閉めしただけで
    // 裏に隠れているタブぶんまで走ると、そのぶん待たされる。表に出ているものだけ
    // 今やって、残りは印を立てておき、そのタブが前へ出たときに 1 回だけ流す。
    const int currentTab = tabs.getCurrentTabIndex();

    for (int i = 0; i < tabCount; ++i) tabNeedsLayout[(size_t)i] = true;

    layoutTab(currentTab);

    content.removeFromTop(tabs.getTabBarDepth());
    fxGui->setBounds(content);
    fxGui->layout(content);

    playingState.setVisible(isChannel);

    if (genWaveGui != nullptr) genWaveGui->setShortcutsVisible(isChannel);

    if (isChannel) {
        playingState.setBounds(
            EditorGuiValue::StateBtns::paddingLeft,
            EditorGuiValue::Window::height - EditorGuiValue::StateBtns::paddingBottom - EditorGuiValue::StateBtns::height,
            EditorGuiValue::StateBtns::width,
            EditorGuiValue::StateBtns::height
        );
    }

    // 3D 波形表示・生成過程プレビューを開くボタンの写し (4.5.0)。ランプの右に並べる
    genWaveGui->layoutShortcuts(EditorGuiValue::StateBtns::paddingLeft + EditorGuiValue::StateBtns::width,
        EditorGuiValue::Window::height - EditorGuiValue::StateBtns::paddingBottom - EditorGuiValue::StateBtns::height, EditorGuiValue::StateBtns::height);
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

void AudioPlugin2686VEditor::setupTabs(juce::TabbedComponent& tabs)
{
    // 中身を後から作るタブは、空の器だけ先に登録する。
    addAndMakeVisible(tabs);
    tabs.addTab(EditorGuiText::Tab::opna, juce::Colours::transparentBlack, &tabHosts[tabOpna], false);
    tabs.addTab(EditorGuiText::Tab::opn, juce::Colours::transparentBlack, &tabHosts[tabOpn], false);
    tabs.addTab(EditorGuiText::Tab::opl, juce::Colours::transparentBlack, &tabHosts[tabOpl], false);
    tabs.addTab(EditorGuiText::Tab::opl3, juce::Colours::transparentBlack, &tabHosts[tabOpl3], false);
    tabs.addTab(EditorGuiText::Tab::opm, juce::Colours::transparentBlack, &tabHosts[tabOpm], false);
    tabs.addTab(EditorGuiText::Tab::opzx7, juce::Colours::transparentBlack, &tabHosts[tabOpzx7], false);
    tabs.addTab(EditorGuiText::Tab::ssg, juce::Colours::transparentBlack, &tabHosts[tabSsg], false);
    tabs.addTab(EditorGuiText::Tab::wt, juce::Colours::transparentBlack, &tabHosts[tabWt], false);
    tabs.addTab(EditorGuiText::Tab::wt2, juce::Colours::transparentBlack, &tabHosts[tabWt2], false);
    tabs.addTab(EditorGuiText::Tab::wtPlus, juce::Colours::transparentBlack, &tabHosts[tabWtPlus], false);
    tabs.addTab(EditorGuiText::Tab::rhythm, juce::Colours::transparentBlack, &tabHosts[tabRhythm], false);
    tabs.addTab(EditorGuiText::Tab::adpcm, juce::Colours::transparentBlack, &tabHosts[tabAdpcm], false);
    tabs.addTab(EditorGuiText::Tab::adpcmPlus, juce::Colours::transparentBlack, &tabHosts[tabAdpcmPlus], false);
    tabs.addTab(EditorGuiText::Tab::beep, juce::Colours::transparentBlack, &tabHosts[tabBeep], false);
    tabs.addTab(EditorGuiText::Tab::advanced, juce::Colours::transparentBlack, &tabHosts[tabCurve], false);
    // 画面は unique_ptr が持っているので、タブ側へは所有権を渡さない。
    // true にすると閉じるときに二重で消してしまう。
    tabs.addTab(EditorGuiText::Tab::preset, juce::Colours::transparentBlack, presetGui.get(), false);
    tabs.addTab(EditorGuiText::Tab::settings, juce::Colours::transparentBlack, settingsGui.get(), false);
    tabs.addTab(EditorGuiText::Tab::colors, juce::Colours::transparentBlack, colorsGui.get(), false);
    tabs.addTab(EditorGuiText::Tab::about, juce::Colours::transparentBlack, aboutGui.get(), false);
}

void AudioPlugin2686VEditor::loadPresetFile(const juce::File& file)
{
    audioProcessor.loadPreset(file);
    audioProcessor.presetFilePath = file.getFullPathName();

    presetGui->setMetaData(audioProcessor.presetName, audioProcessor.presetAuthor, audioProcessor.presetVersion, audioProcessor.presetComment, audioProcessor.presetGenre, audioProcessor.presetFilePath);

    // Io::empty 以外の文字列を渡すことで、プロセッサ内に保持されたパスから再読み込みさせます
    updateRhythmFileNames("Reload");
    updateAdpcmFileNames("Reload");
    updateAdpcmPlusFileNames("Reload");
    updateOpzx7PcmFileNames("Reload");
    updateOpzx7WtFileNames("Reload");
    updateWtPlusSlots();

    // ロードされたプリセットのModeを読み取り、対応するタブへ強制移動させる
    int loadedMode = (int)*audioProcessor.apvts.getRawParameterValue(CPK::mode);
    if (loadedMode >= 0 && loadedMode < (int)OscMode::Count) {
        audioProcessor.lastActiveSynthMode = (OscMode)loadedMode;
        tabs.setCurrentTabIndex(tabForMode(loadedMode));
    }

    // 4. 各タブのプリセット名を更新
    updatePresetNameToTabs(audioProcessor.presetName);

    // 履歴へ積む。見出しも一緒に覚えるので、今見ているフォルダの外に
    // あるプリセットでも、開き直さずに一覧へ出せる。
    PresetItem item;

    readPresetMeta(file, item);

    presetLibrary.addHistory(item);

    presetGui->updateTableContent();
    presetGui->repaintTable();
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

// プリセット 1 件ぶんの見出しを読む。
//
// 一覧に出すのは見出しだけなので、中身は最後まで読まない。プリセット 1 つが
// 数百 KB あるため、全部読むと件数だけ時間がかかる。
//
// 3.0.0 より前の XML も読む。読み込みだけは残してあるため。
AudioPlugin2686VEditor::PresetMetaDefaults AudioPlugin2686VEditor::presetMetaDefaults() const
{
    return {
        audioProcessor.presetName,
        audioProcessor.presetAuthor,
        audioProcessor.presetVersion,
        audioProcessor.presetComment,
        PresetValue::MetaData::Initial::mode,
        PresetValue::MetaData::Initial::genre,
    };
}

bool AudioPlugin2686VEditor::readPresetMeta(const juce::File& file, PresetItem& item)
{
    return readPresetMetaInto(file, item, presetMetaDefaults());
}

bool AudioPlugin2686VEditor::readPresetMetaInto(const juce::File& file, PresetItem& item,
    const PresetMetaDefaults& defaults)
{
    item.file = file;
    item.fileName = file.getFileName();
    item.fullPath = file.getFullPathName();
    item.lastModificationTime = file.getLastModificationTime();
    item.fileSize = file.getSize();
    item.format = file.getFileExtension().substring(1).toUpperCase();

    if (auto reader = Io::ParamReader::open(file, presetFormat, false))
    {
        auto meta = reader->child(Io::StateKey::meta);

        item.name = meta.getString(PresetKey::name, defaults.name);
        item.author = meta.getString(PresetKey::author, defaults.author);
        item.version = meta.getString(PresetKey::version, defaults.version);
        item.comment = meta.getString(PresetKey::comment, defaults.comment);
        item.modeName = meta.getString(PresetKey::mode, defaults.mode);
        item.genre = meta.getString(PresetKey::genre, defaults.genre);

        return true;
    }

    if (auto xml = juce::XmlDocument(file).getDocumentElement(true))
    {
        item.name = xml->getStringAttribute(PresetKey::name, defaults.name);
        item.author = xml->getStringAttribute(PresetKey::author, defaults.author);
        item.version = xml->getStringAttribute(PresetKey::version, defaults.version);
        item.comment = xml->getStringAttribute(PresetKey::comment, defaults.comment);
        item.modeName = xml->getStringAttribute(PresetKey::mode, defaults.mode);
        item.genre = xml->getStringAttribute(PresetKey::genre, defaults.genre);

        return true;
    }

    item.name = PresetValue::File::Message::invalidXmlNotice;

    return false;
}

void AudioPlugin2686VEditor::scanPresets()
{
    cancelPresetMetaScan();

    presetGui->clearTable();

    auto files = presetGui->currentFolder.findChildFiles(juce::File::findFiles, true, PresetValue::File::glob);

    // 前回読んだぶんを引き継ぐ。作り直しは保存や削除のたびに走るので、
    // 変わっていないファイルまで開き直すと、数が増えたときに待たされる。
    auto previous = std::move(presetCache);

    presetCache.clear();

    // 画面を開いた直後は覚え書きが空なので、控えのファイルから起こす。
    // これがあると、2 回目からは 1 件も開かずに一覧が出せる。
    if (previous.empty()) previous = readPresetIndex();

    std::vector<juce::File> pending;

    for (const auto& file : files)
    {
        PresetItem item;
        item.file = file;
        item.fileName = file.getFileName();
        item.fullPath = file.getFullPathName();
        item.lastModificationTime = file.getLastModificationTime();
        item.fileSize = file.getSize();
        item.format = file.getFileExtension().substring(1).toUpperCase();

        auto found = previous.find(item.fullPath);

        if (found != previous.end()
            && found->second.lastModificationTime == item.lastModificationTime
            && found->second.fileSize == item.fileSize)
        {
            presetCache.emplace(item.fullPath, found->second);
            presetGui->items.push_back(found->second);

            continue;
        }

        // まだ中身を見ていないものは、ファイル名だけで先に並べておく。
        // 読めたところから差し替わる。
        item.name = file.getFileNameWithoutExtension();

        presetCache.emplace(item.fullPath, item);
        presetGui->items.push_back(item);
        pending.push_back(file);
    }

    // リスト更新
    presetGui->updateTableContent();
    presetGui->repaintTable();

    if (pending.empty())
    {
        savePresetIndex();

        return;
    }

    startPresetMetaScan(std::move(pending));
}

// ============================================================================
// 一覧の見出しの控え
// ============================================================================
namespace
{
    const juce::String presetIndexFormat = "presetIndex";
    constexpr int presetIndexVersion = 1;

    const juce::Identifier piItems{ "items" };
    const juce::Identifier piPath{ "path" };
    const juce::Identifier piModified{ "modified" };
    const juce::Identifier piSize{ "size" };
    const juce::Identifier piName{ "name" };
    const juce::Identifier piAuthor{ "author" };
    const juce::Identifier piVersion{ "version" };
    const juce::Identifier piComment{ "comment" };
    const juce::Identifier piMode{ "mode" };
    const juce::Identifier piGenre{ "genre" };
    const juce::Identifier piFormat{ "format" };
}

juce::File AudioPlugin2686VEditor::presetIndexFile() const
{
    return audioProcessor.getPluginDirectory()
        .getChildFile(Global::Plugin::name + ".presetindex.json");
}

std::map<juce::String, PresetItem> AudioPlugin2686VEditor::readPresetIndex() const
{
    std::map<juce::String, PresetItem> out;

    const auto file = presetIndexFile();

    if (!file.existsAsFile()) return out;

    const juce::var root = juce::JSON::parse(file.loadFileAsString());
    auto* object = root.getDynamicObject();

    if (object == nullptr) return out;
    if (object->getProperty("format").toString() != presetIndexFormat) return out;
    if ((int)object->getProperty("version") != presetIndexVersion) return out;

    const juce::var items = object->getProperty(piItems);

    if (!items.isArray()) return out;

    for (const auto& entry : *items.getArray())
    {
        auto* row = entry.getDynamicObject();

        if (row == nullptr) continue;

        PresetItem item;

        item.fullPath = row->getProperty(piPath).toString();

        if (item.fullPath.isEmpty()) continue;

        item.file = juce::File(item.fullPath);
        item.fileName = item.file.getFileName();
        item.lastModificationTime = juce::Time((juce::int64)row->getProperty(piModified));
        item.fileSize = (juce::int64)row->getProperty(piSize);
        item.name = row->getProperty(piName).toString();
        item.author = row->getProperty(piAuthor).toString();
        item.version = row->getProperty(piVersion).toString();
        item.comment = row->getProperty(piComment).toString();
        item.modeName = row->getProperty(piMode).toString();
        item.genre = row->getProperty(piGenre).toString();
        item.format = row->getProperty(piFormat).toString();

        out.emplace(item.fullPath, item);
    }

    return out;
}

void AudioPlugin2686VEditor::savePresetIndex() const
{
    juce::Array<juce::var> items;

    for (const auto& kv : presetCache)
    {
        auto* row = new juce::DynamicObject();

        row->setProperty(piPath, kv.second.fullPath);
        row->setProperty(piModified, kv.second.lastModificationTime.toMilliseconds());
        row->setProperty(piSize, kv.second.fileSize);
        row->setProperty(piName, kv.second.name);
        row->setProperty(piAuthor, kv.second.author);
        row->setProperty(piVersion, kv.second.version);
        row->setProperty(piComment, kv.second.comment);
        row->setProperty(piMode, kv.second.modeName);
        row->setProperty(piGenre, kv.second.genre);
        row->setProperty(piFormat, kv.second.format);

        items.add(juce::var(row));
    }

    auto* root = new juce::DynamicObject();

    root->setProperty("format", presetIndexFormat);
    root->setProperty("version", presetIndexVersion);
    root->setProperty(piItems, items);

    presetIndexFile().replaceWithText(juce::JSON::toString(juce::var(root)));
}

void AudioPlugin2686VEditor::startPresetMetaScan(std::vector<juce::File> files)
{
    if (presetScanPool == nullptr) presetScanPool = std::make_unique<juce::ThreadPool>(1);

    auto cancelled = std::make_shared<std::atomic<bool>>(false);

    presetScanCancel = cancelled;

    showLoading(EditorGuiText::PresetScan::working, [cancelled] { cancelled->store(true); });

    // 既定値はここで写す。裏のスレッドからプロセッサを触らないため。
    const PresetMetaDefaults defaults = presetMetaDefaults();

    juce::Component::SafePointer<AudioPlugin2686VEditor> safe(this);
    const int total = (int)files.size();

    presetScanPool->addJob([safe, cancelled, defaults, total, files = std::move(files)] {
        std::vector<PresetItem> done;

        done.reserve(files.size());

        for (int i = 0; i < (int)files.size(); ++i)
        {
            if (cancelled->load()) break;

            PresetItem item;

            readPresetMetaInto(files[(size_t)i], item, defaults);

            done.push_back(item);

            // 進み具合は 20 件ごとに。毎回知らせると、知らせるほうが重い。
            if ((i % 20) != 0) continue;

            const juce::String text = EditorGuiText::PresetScan::working
                + " (" + juce::String(i + 1) + " / " + juce::String(total) + ")";

            juce::MessageManager::callAsync([safe, text] {
                if (safe != nullptr) safe->updateLoading(text);
            });
        }

        juce::MessageManager::callAsync([safe, done = std::move(done)] {
            if (safe != nullptr) safe->finishPresetMetaScan(done);
        });
    });
}

void AudioPlugin2686VEditor::finishPresetMetaScan(const std::vector<PresetItem>& done)
{
    for (const auto& item : done)
    {
        auto found = presetCache.find(item.fullPath);

        if (found != presetCache.end()) found->second = item;
    }

    // 並びは変えず、中身だけ差し替える
    for (auto& shown : presetGui->items)
    {
        auto found = presetCache.find(shown.fullPath);

        if (found != presetCache.end()) shown = found->second;
    }

    presetGui->updateTableContent();
    presetGui->repaintTable();

    savePresetIndex();

    presetScanCancel.reset();

    hideLoading();
}

void AudioPlugin2686VEditor::cancelPresetMetaScan()
{
    if (presetScanCancel != nullptr) presetScanCancel->store(true);

    if (presetScanPool != nullptr) presetScanPool->removeAllJobs(true, 4000);

    presetScanCancel.reset();
}

void AudioPlugin2686VEditor::saveCurrentPreset()
{
    // パスが設定されているなら上書き
    if (audioProcessor.presetFilePath.isNotEmpty()) {
        juce::File saveFile(audioProcessor.presetFilePath);

        juce::AlertWindow::showAsync(juce::MessageBoxOptions()
            .withIconType(juce::MessageBoxIconType::WarningIcon)
            .withTitle(I18n::pick(u8"プリセットの上書き", u8"Overwrite the preset"))
            .withMessage(I18n::pick(u8"プリセットファイルの内容を指定したファイルに上書きしてもいいですか？\n\n", u8"Overwrite this file with the preset?\n\n") + saveFile.getFileName())
            .withButton(I18n::pick(u8"上書き", u8"Overwrite"), 1)
            .withButton(I18n::pick(u8"キャンセル", u8"Cancel"), 0),
            [this, saveFile](int result) {
                if (result == 1) {
                    audioProcessor.savePreset(saveFile);
                    scanPresets();
                }
            });
    }
    // パスが未設定（Init後や新規作成時）ならSave Asの挙動へ流す
    else {
        saveCurrentPresetAs();
    }
}

void AudioPlugin2686VEditor::saveCurrentPresetAs()
{
    juce::String filename = audioProcessor.presetName.trim();
    if (filename.isEmpty()) filename = PresetValue::File::def;

    // ファイル名として使えない文字を安全に置換
    filename = filename.replaceCharacter(':', '_').replaceCharacter('/', '_').replaceCharacter('\\', '_');
    filename = filename + PresetValue::File::extension();

    juce::File defaultFile = presetGui->currentFolder.getChildFile(filename);

    openWriteFileChooser(I18n::pick(u8"ファイルを指定してプリセットを保存", u8"Save the preset to a chosen file"), defaultFile, PresetValue::File::glob, [this](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file != juce::File{}) {
            // 保存したファイルパスを記録
            audioProcessor.presetFilePath = file.getFullPathName();
            presetGui->setMetaData(
                audioProcessor.presetName,
                audioProcessor.presetAuthor,
                audioProcessor.presetVersion,
                audioProcessor.presetComment,
                audioProcessor.presetGenre,
                audioProcessor.presetFilePath
            );

            audioProcessor.savePreset(file);
            scanPresets();
        }
        });
}

void AudioPlugin2686VEditor::updatePresetNameToTabs(const juce::String& pName) {
    // 4. 各タブのプリセット名を更新
    //
    // まだ作っていないタブは、作るときに今の名前を読むので触らない。
    if (auto* gui = opnaGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = opnGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = oplGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = opl3Gui.peek()) gui->updatePresetName(pName);
    if (auto* gui = opmGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = opzx7Gui.peek()) gui->updatePresetName(pName);
    if (auto* gui = ssgGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = wtGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = wt2Gui.peek()) gui->updatePresetName(pName);
    if (auto* gui = rhythmGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = adpcmGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = adpcmPlusGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = beepGui.peek()) gui->updatePresetName(pName);
    if (auto* gui = wtPlusGui.peek()) gui->updatePresetName(pName);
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

void AudioPlugin2686VEditor::componentMovedOrResized(juce::Component& component, bool wasMoved, bool wasResized)
{
    // wtPage のサイズが変わったときだけレイアウトを実行
    if (&component == wtGui.peek() && wasResized)
    {
        auto content = tabs.getLocalBounds();
        content.removeFromTop(tabs.getTabBarDepth());
        content.reduce(EditorGuiValue::Group::Padding::width, EditorGuiValue::Group::Padding::height); // 全体の余白

        wtGui->layout(content);
    }
    // もし gui.page も登録したなら
    // if (&component == &gui.page && wasResized) layoutgui.page(); // (関数化していれば)
}

void AudioPlugin2686VEditor::buttonClicked(juce::Button* button)
{
    // 押されたボタンはどちらかのタブの中にある。どちらもまだ作って
    // いなければ、この呼び出しは来ないはずだが、念のため何もしない。
    if (adpcmGui.peek() == nullptr && adpcmPlusGui.peek() == nullptr && rhythmGui.peek() == nullptr) return;

    // ADPCM Load Buttons
    if (adpcmGui.peek() != nullptr && adpcmGui->isThis(button))
    {
        // ... (Existing ADPCM load logic) ...
        // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
        openAudioBrowser(
            [this](const juce::File& file)
            {
                if (file.existsAsFile())
                {
                    adpcmGui->updateFileName("Loading...");

                    // 発火するころには画面が消えているかもしれないので、弱い参照で見張る。
                    juce::Component::SafePointer<std::remove_pointer_t<decltype(this)>> safe(this);

                    juce::Timer::callAfterDelay(50, [this, safe, file]()
                        {
                            // 画面が閉じられていたら何もしない。callAfterDelay は取り消せず、
                            // メッセージが詰まっていれば 50ms よりずっと遅れて発火する。
                            if (safe == nullptr) return;

                            audioProcessor.loadAdpcmFile(file);
                            adpcmGui->updateFileName(file.getFileName());
                            audioProcessor.lastSampleDirectory = file.getParentDirectory();
                        });
                }
            }
        );
    }
    // ADPCM Pan Buttons
    else if (adpcmGui.peek() != nullptr && adpcmGui->isBtnPanL(button)) { adpcmGui->setPan(0.0); }
    else if (adpcmGui.peek() != nullptr && adpcmGui->isBtnPanC(button)) { adpcmGui->setPan(0.5); }
    else if (adpcmGui.peek() != nullptr && adpcmGui->isBtnPanR(button)) { adpcmGui->setPan(1.0); }
    // ADPCM+ Load Button (読み込むのは TARGET で選んでいるスロット)
    else if (adpcmPlusGui.peek() != nullptr && adpcmPlusGui->isThis(button))
    {
        openAudioBrowser(
            [this](const juce::File& file)
            {
                if (!file.existsAsFile()) return;

                const int slot = adpcmPlusGui->targetSlot();

                adpcmPlusGui->updateFileName("Loading...");

                // 発火するころには画面が消えているかもしれないので、弱い参照で見張る。
                juce::Component::SafePointer<std::remove_pointer_t<decltype(this)>> safe(this);

                juce::Timer::callAfterDelay(50, [this, safe, file, slot]()
                    {
                        if (safe == nullptr) return;

                        adpcmPlusGui->loadSlotFile(slot, file);
                        audioProcessor.lastSampleDirectory = file.getParentDirectory();
                    });
            }
        );
    }
    // ADPCM+ Pan Buttons
    else if (adpcmPlusGui.peek() != nullptr && adpcmPlusGui->isBtnPanL(button)) { adpcmPlusGui->setPan(0.0); }
    else if (adpcmPlusGui.peek() != nullptr && adpcmPlusGui->isBtnPanC(button)) { adpcmPlusGui->setPan(0.5); }
    else if (adpcmPlusGui.peek() != nullptr && adpcmPlusGui->isBtnPanR(button)) { adpcmPlusGui->setPan(1.0); }
    // Rhythm Pads Buttons
    else if (rhythmGui.peek() != nullptr)
    {
        rhythmGui->buttonClicked(button);
    }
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

// ON/OFF 切り替え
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

void AudioPlugin2686VEditor::updateRhythmFileNames(const juce::String filename)
{
    // まだ作っていないタブには映せない。作るときに読み直す。
    if (rhythmGui.peek() == nullptr) return;

    if (filename == Io::empty) {
        for (int i = 0; i < 8; ++i)
        {
            rhythmGui->updatePadFileName(i, filename);
        }

    }
    else {
        for (int i = 0; i < 8; ++i)
        {
            juce::String path = audioProcessor.rhythmFilePaths[i];
            juce::String text = Io::empty;

            if (path.isNotEmpty())
            {
                // パスが存在すればファイル名を取得
                // (resolvePathを使って絶対パス化してから名前を取得するのが確実です)
                juce::File f = audioProcessor.resolvePath(path);
                text = f.getFileName();
            }

            rhythmGui->updatePadFileName(i, text);
        }
    }
}

void AudioPlugin2686VEditor::updateOpzx7PcmFileNames(const juce::String filename)
{
    // まだ作っていないタブには映せない。作るときに読み直す。
    if (opzx7Gui.peek() == nullptr) return;

    if (filename == Io::empty) {
        for (int i = 0; i < 4; ++i)
        {
            opzx7Gui->updatePcmFileName(i, filename);
        }

    }
    else {
        for (int i = 0; i < 4; ++i)
        {
            juce::String path = audioProcessor.opzx7PcmFilePaths[i];
            juce::String text = Io::empty;

            if (path.isNotEmpty())
            {
                // パスが存在すればファイル名を取得
                // (resolvePathを使って絶対パス化してから名前を取得するのが確実です)
                juce::File f = audioProcessor.resolvePath(path);
                text = f.getFileName();
            }

            opzx7Gui->updatePcmFileName(i, text);
        }
    }
}

void AudioPlugin2686VEditor::updateOpzx7WtFileNames(const juce::String filename)
{
    // まだ作っていないタブには映せない。作るときに読み直す。
    if (opzx7Gui.peek() == nullptr) return;

    if (filename == Io::empty) {
        for (int i = 0; i < 4; ++i)
        {
            opzx7Gui->updateWtFileName(i, filename);
        }

    }
    else {
        for (int i = 0; i < 4; ++i)
        {
            juce::String path = audioProcessor.opzx7WtFilePaths[i];
            juce::String text = Io::empty;

            if (path.isNotEmpty())
            {
                // パスが存在すればファイル名を取得
                // (resolvePathを使って絶対パス化してから名前を取得するのが確実です)
                juce::File f = audioProcessor.resolvePath(path);
                text = f.getFileName();
            }

            opzx7Gui->updateWtFileName(i, text);
        }
    }
}

void AudioPlugin2686VEditor::updateAdpcmFileNames(const juce::String filename)
{
    // まだ作っていないタブには映せない。作るときに読み直す。
    if (adpcmGui.peek() == nullptr) return;

    if (filename == Io::empty) {
        adpcmGui->updateFileName(filename);
    }
    else {
        juce::String path = audioProcessor.adpcmFilePath;
        juce::String text = Io::empty;

        if (path.isNotEmpty())
        {
            // パスが存在すればファイル名を取得
            // (resolvePathを使って絶対パス化してから名前を取得するのが確実です)
            juce::File f = audioProcessor.resolvePath(path);
            text = f.getFileName();
        }

        adpcmGui->updateFileName(text);
    }
}


void AudioPlugin2686VEditor::updateAdpcmPlusFileNames(const juce::String filename)
{
    // まだ作っていないタブには映せない。作るときに読み直す。
    if (adpcmPlusGui.peek() == nullptr) return;

    if (filename == Io::empty) {
        adpcmPlusGui->updateFileName(filename);

        return;
    }

    // 並べた波形は 32 個ぶんまとめて作り直す。プリセットを読んだ直後は
    // どのスロットも中身が入れ替わっているため。
    adpcmPlusGui->updateAllSlotPreviews();

    // 名前を出すのは画面へ出ているスロットだけ。
    // 残りはスロットを選び直したときに出る。
    adpcmPlusGui->updateSlotFileName(adpcmPlusGui->targetSlot());
}

// WT+ の波形メモリは、プリセットを読むと全スロットが入れ替わる。
// 開いているタブへ映し直す。
void AudioPlugin2686VEditor::updateWtPlusSlots()
{
    // まだ作っていないタブには映せない。作るときに読み直す。
    if (auto* gui = wtPlusGui.peek()) gui->refreshSlots();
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

            readPos++;
            if (readPos >= ringSize) readPos = 0;
        }

        // 描画コンポーネントへ渡す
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

        if (idx >= 0 && idx < (int)OscMode::Count) {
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

    // プレビューを作るために音源を替えて戻しただけ。見ているタブは動かさない
    if (audioProcessor.stagePreviewHold > 0) return;

    audioProcessor.lastActiveSynthMode = (OscMode)idx;

    const int tab = tabForMode(idx);

    // 現在のタブと違えば切り替える（ループ防止）
    if (tabs.getCurrentTabIndex() != tab) {
        tabs.setCurrentTabIndex(tab);
    }
}

bool AudioPlugin2686VEditor::keyPressed(const juce::KeyPress& key)
{
    // ブラウザが出ている間は、まずそちらへ回す。画面を覆っているので、
    // 下のタブへ効くキーが先に走ると驚く。
    if (paramBrowser != nullptr && paramBrowser->handleShortcut(key)) return true;

    // commandModifier は、WindowsではCtrl、MacではCmdキーを自動で判定します
    auto modifiers = key.getModifiers();

    if (modifiers.isCommandDown())
    {
        // Ctrl + Z (Undo)
        if (key.getKeyCode() == 'Z' || key.getKeyCode() == 'z')
        {
            // Macでは Cmd+Shift+Z が Redo の標準なので分岐
            if (modifiers.isShiftDown()) {
                stepHistory(true);
            }
            else {
                stepHistory(false);
            }
            return true; // イベントを消費
        }

        // Ctrl + Y (Redo / Windowsの標準)
        if (key.getKeyCode() == 'Y' || key.getKeyCode() == 'y')
        {
            stepHistory(true);
            return true; // イベントを消費
        }

        // Ctrl + C (FM Parameter Copy)
        if (key.getKeyCode() == 'C' || key.getKeyCode() == 'c')
        {
            copyFmParamsToString();

            return true; // イベントを消費
        }

        // Ctrl + I (Initialize
        if (key.getKeyCode() == 'I' || key.getKeyCode() == 'i')
        {
            initParams();

            return true; // イベントを消費
        }

        // Ctrl + M (いま出ているチャンネルの生成波形を作る)
        if (key.getKeyCode() == 'M' || key.getKeyCode() == 'm')
        {
            if (genWaveGui != nullptr && genWaveGui->isVisible())
            {
                genWaveGui->requestGenerate();
            }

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

void AudioPlugin2686VEditor::stepHistory(bool isRedo)
{
    auto& undo = audioProcessor.undoManager;

    if (!(isRedo ? undo.redo() : undo.undo())) return;

    // 並べ直すと、TARGET が指していないオペレーター・パッドの絵も描き直す (4.5.0)
    resized();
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

void AudioPlugin2686VEditor::updateParameterInitializeButtons()
{
    // 表示しているタブが音源のタブか。末尾の 1 つ (ADVANCED) までを含める。
    const int targetTab = tabs.getCurrentTabIndex();
    const bool isNotSystemTab = targetTab >= 0 && targetTab <= tabModeCount;

    initParamsButton.setEnabled(isNotSystemTab);
}

void AudioPlugin2686VEditor::copyFmParamsToString()
{
    OscMode targetMode = (OscMode)modeForTab(tabs.getCurrentTabIndex());

    switch (targetMode)
    {
    case OscMode::OPNA:
        opnaGui->copyFmParamsToString();
        break;
    case OscMode::OPN:
        opnGui->copyFmParamsToString();
        break;
    case OscMode::OPL:
        oplGui->copyFmParamsToString();
        break;
    case OscMode::OPL3:
        opl3Gui->copyFmParamsToString();
        break;
    case OscMode::OPM:
        opmGui->copyFmParamsToString();
        break;
    case OscMode::OPZX7:
        opzx7Gui->copyFmParamsToString();
        break;
    };
}

void AudioPlugin2686VEditor::initParams()
{
    const int targetTab = tabs.getCurrentTabIndex();

    if (targetTab == tabCurve) {
        curveGui->initParams();

        return;
    }

    switch ((OscMode)modeForTab(targetTab))
    {
    case OscMode::OPNA:
        opnaGui->initParams();
        break;
    case OscMode::OPN:
        opnGui->initParams();
        break;
    case OscMode::OPL:
        oplGui->initParams();
        break;
    case OscMode::OPL3:
        opl3Gui->initParams();
        break;
    case OscMode::OPM:
        opmGui->initParams();
        break;
    case OscMode::OPZX7:
        opzx7Gui->initParams();
        break;
    case OscMode::SSG:
        ssgGui->initParams();
        break;
    case OscMode::WAVETABLE:
        wtGui->initParams();
        break;
    case OscMode::WT2:
        wt2Gui->initParams();
        break;
    case OscMode::RHYTHM:
        rhythmGui->initParams();
        break;
    case OscMode::ADPCM:
        adpcmGui->initParams();
        break;
    case OscMode::ADPCMPLUS:
        adpcmPlusGui->initParams();
        break;
    case OscMode::WTPLUS:
        wtPlusGui->initParams();
        break;
    case OscMode::BEEP:
        beepGui->initParams();
        break;
    };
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

// 現在のチャンネルのレベルを全チャンネルに伝播
void AudioPlugin2686VEditor::breadcastLevel(float level) {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    // 開いていないタブは中身を作らず、値だけ入れる。
    // 配るためだけに全部のタブを作ると、そこで待たされてしまう。
    auto apply = [this, level](auto& slot, const juce::String& code) {
        if (auto* gui = slot.peek()) gui->setLevel(level);
        else setLevelParam(code, level);
        };

    apply(opnaGui, OpnaPrKey::prefix);
    apply(opnGui, OpnPrKey::prefix);
    apply(oplGui, OplPrKey::prefix);
    apply(opl3Gui, Opl3PrKey::prefix);
    apply(opmGui, OpmPrKey::prefix);
    apply(opzx7Gui, Opzx7PrKey::prefix);
    apply(ssgGui, SsgPrKey::prefix);
    apply(wtGui, WtPrKey::prefix);
    apply(wt2Gui, Wt2PrKey::prefix);
    apply(rhythmGui, RhythmPrKey::prefix);
    apply(adpcmGui, AdpcmPrKey::prefix);
    apply(adpcmPlusGui, AdpcmPlusPrKey::prefix);
    apply(beepGui, BeepPrKey::prefix);
    apply(wtPlusGui, WtPlusPrKey::prefix);

}

void AudioPlugin2686VEditor::copyOplOpParams(int from, int to) {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOplOp opParams;

    oplGui->copyOpParams(from, opParams);

    oplGui->pasteOpParams(to, opParams);
}


void AudioPlugin2686VEditor::copyOpl3OpParams(int from, int to) {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpl3Op opParams;

    opl3Gui->copyOpParams(from, opParams);

    opl3Gui->pasteOpParams(to, opParams);
}


void AudioPlugin2686VEditor::copyOpmOpParams(int from, int to) {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpmOp opParams;

    opmGui->copyOpParams(from, opParams);

    opmGui->pasteOpParams(to, opParams);
}


void AudioPlugin2686VEditor::copyOpnOpParams(int from, int to) {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpnOp opParams;

    opnGui->copyOpParams(from, opParams);

    opnGui->pasteOpParams(to, opParams);
}


void AudioPlugin2686VEditor::copyOpnaOpParams(int from, int to) {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpnaOp opParams;

    opnaGui->copyOpParams(from, opParams);

    opnaGui->pasteOpParams(to, opParams);
}


void AudioPlugin2686VEditor::copyOpzx7OpParams(int from, int to) {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpzx7Op opParams;

    opzx7Gui->copyOpParams(from, opParams);

    opzx7Gui->pasteOpParams(to, opParams);
}

void AudioPlugin2686VEditor::copyOplParamsToOpl3() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpl oplParams;
    CopyOpl3 opl3Params;

    oplGui->copyParams(oplParams);

    // アルゴリズムは母数が違うのでコピーしない
    opl3Params.fmBase.level = oplParams.fmBase.level;
    opl3Params.fmBase.feedback = oplParams.fmBase.feedback;
    opl3Params.quality = oplParams.quality;
    opl3Params.unison = oplParams.unison;

    opl3Gui->pasteParams(opl3Params);

    for (int i = 0; i < 2; i++) {
        CopyOplOp oplOpParams;
        CopyOpl3Op opl3OpParams;

        oplGui->copyOpParams(i, oplOpParams);

        opl3OpParams.detune = oplOpParams.detune;
        opl3OpParams.aAdsr = oplOpParams.aAdsr;
        // waveSelectは、母数が違うためコピーしない
        opl3OpParams.lfo = oplOpParams.lfo;
        opl3OpParams.pAdsr = oplOpParams.pAdsr;
        opl3OpParams.mask = oplOpParams.mask;

        opl3Gui->pasteOpParams(i, opl3OpParams); // OP1 -> OP1 / OP2 -> OP2
        opl3Gui->pasteOpParams(i + 2, opl3OpParams); // OP1 -> OP3 / OP2 -> OP4
    }
}

void AudioPlugin2686VEditor::copyOplParamsToOpl312() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    for (int i = 0; i < 2; i++) {
        CopyOplOp oplOpParams;
        CopyOpl3Op opl3OpParams;

        oplGui->copyOpParams(i, oplOpParams);

        opl3OpParams.detune = oplOpParams.detune;
        opl3OpParams.aAdsr = oplOpParams.aAdsr;
        // waveSelectは、母数が違うためコピーしない
        opl3OpParams.lfo = oplOpParams.lfo;
        opl3OpParams.pAdsr = oplOpParams.pAdsr;
        opl3OpParams.mask = oplOpParams.mask;

        opl3Gui->pasteOpParams(i, opl3OpParams); // OP1 -> OP1 / OP2 -> OP2
    }
}

void AudioPlugin2686VEditor::copyOplParamsToOpl334() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    for (int i = 0; i < 2; i++) {
        CopyOplOp oplOpParams;
        CopyOpl3Op opl3OpParams;

        oplGui->copyOpParams(i, oplOpParams);

        opl3OpParams.detune = oplOpParams.detune;
        opl3OpParams.aAdsr = oplOpParams.aAdsr;
        // waveSelectは、母数が違うためコピーしない
        opl3OpParams.lfo = oplOpParams.lfo;
        opl3OpParams.pAdsr = oplOpParams.pAdsr;
        opl3OpParams.mask = oplOpParams.mask;

        opl3Gui->pasteOpParams(i + 2, opl3OpParams); // OP1 -> OP3 / OP2 -> OP4
    }
}

void AudioPlugin2686VEditor::copyOpl3ParamsToOpl() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpl3 opl3Params;
    CopyOpl oplParams;

    opl3Gui->copyParams(opl3Params);

    // アルゴリズムは母数が違うのでコピーしない
    oplParams.fmBase.level = opl3Params.fmBase.level;
    oplParams.fmBase.feedback = opl3Params.fmBase.feedback;
    oplParams.quality = opl3Params.quality;
    oplParams.unison = opl3Params.unison;

    oplGui->pasteParams(oplParams);

    // OPL3 の OP1, OP2 のパラメータを OPL にコピー
    for (int i = 0; i < 2; i++) {
        CopyOpl3Op opl3OpParams;
        CopyOplOp oplOpParams;

        opl3Gui->copyOpParams(i, opl3OpParams);

        oplOpParams.detune = opl3OpParams.detune;
        oplOpParams.aAdsr = opl3OpParams.aAdsr;
        oplOpParams.aAdsr.sus = false;
        // waveSelectは、母数が違うためコピーしない
        oplOpParams.lfo = opl3OpParams.lfo;
        oplOpParams.pAdsr = opl3OpParams.pAdsr;
        oplOpParams.mask = opl3OpParams.mask;

        oplGui->pasteOpParams(i, oplOpParams); // OP1 -> OP1 / OP2 -> OP2
    }
}

void AudioPlugin2686VEditor::copyOpl312ParamsToOpl() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    // OPL3 の OP1, OP2 のパラメータを OPL にコピー
    for (int i = 0; i < 2; i++) {
        CopyOpl3Op opl3OpParams;
        CopyOplOp oplOpParams;

        opl3Gui->copyOpParams(i, opl3OpParams);

        oplOpParams.detune = opl3OpParams.detune;
        oplOpParams.aAdsr = opl3OpParams.aAdsr;
        oplOpParams.aAdsr.sus = false;
        // waveSelectは、母数が違うためコピーしない
        oplOpParams.lfo = opl3OpParams.lfo;
        oplOpParams.pAdsr = opl3OpParams.pAdsr;
        oplOpParams.mask = opl3OpParams.mask;

        oplGui->pasteOpParams(i, oplOpParams); // OP1 -> OP1 / OP2 -> OP2
    }
}

void AudioPlugin2686VEditor::copyOpl334ParamsToOpl() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    // OPL3 の OP3, OP4 のパラメータを OPL にコピー
    for (int i = 0; i < 2; i++) {
        CopyOpl3Op opl3OpParams;
        CopyOplOp oplOpParams;

        opl3Gui->copyOpParams(i + 2, opl3OpParams);

        oplOpParams.detune = opl3OpParams.detune;
        oplOpParams.aAdsr = opl3OpParams.aAdsr;
        oplOpParams.aAdsr.sus = false;
        // waveSelectは、母数が違うためコピーしない
        oplOpParams.lfo = opl3OpParams.lfo;
        oplOpParams.pAdsr = opl3OpParams.pAdsr;
        oplOpParams.mask = opl3OpParams.mask;

        oplGui->pasteOpParams(i, oplOpParams); // OP3 -> OP1 / OP4 -> OP2
    }
}

void AudioPlugin2686VEditor::copyOpnParamsToOpna() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpn opnParams;
    CopyOpna opnaParams;

    opnGui->copyParams(opnParams);

    opnaParams.fmBase = opnParams.fmBase;
    // OPNAへの pan は必ずC
    opnaParams.pan.pan = 0;
    opnaParams.n88Lfo = opnParams.n88Lfo;
    opnaParams.quality = opnParams.quality;
    opnaParams.unison = opnParams.unison;

    opnaGui->pasteParams(opnaParams);

    for (int i = 0; i < 4; i++) {
        CopyOpnOp opnOpParams;
        CopyOpnaOp opnaOpParams;

        opnGui->copyOpParams(i, opnOpParams);

        opnaOpParams.detune = opnOpParams.detune;
        opnaOpParams.aAdsr = opnOpParams.aAdsr;
        opnaOpParams.fix = opnOpParams.fix;
        opnaOpParams.n88Lfo = opnOpParams.n88Lfo;
        opnaOpParams.pAdsr = opnOpParams.pAdsr;
        opnaOpParams.mask = opnOpParams.mask;
        opnaOpParams.waveSelect = 0;
        opnaOpParams.ssgEg.ssgEg = 0;
        opnaOpParams.ssgEg.fmSsgEgFreq = 0.0f;
        opnaOpParams.opnaLfo.freqsIndex = 0;
        opnaOpParams.opnaLfo.syncDelay = 0;
        opnaOpParams.opnaLfo.am = false;
        opnaOpParams.opnaLfo.amSmoothRate = 0.0f;
        opnaOpParams.opnaLfo.ams = 0.0f;
        opnaOpParams.opnaLfo.pm = false;
        opnaOpParams.opnaLfo.pms = 0.0f;

        opnaGui->pasteOpParams(i, opnaOpParams); // OP1 -> OP1 / OP2 -> OP2
    }
}

void AudioPlugin2686VEditor::copyOpnaParamsToOpn() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpna opnaParams;
    CopyOpn opnParams;

    opnaGui->copyParams(opnaParams);

    opnParams.fmBase = opnaParams.fmBase;
    opnParams.n88Lfo = opnaParams.n88Lfo;
    opnParams.quality = opnaParams.quality;
    opnParams.unison = opnaParams.unison;

    opnGui->pasteParams(opnParams);

    for (int i = 0; i < 4; i++) {
        CopyOpnaOp opnaOpParams;
        CopyOpnOp opnOpParams;

        opnaGui->copyOpParams(i, opnaOpParams);

        opnOpParams.detune = opnaOpParams.detune;
        opnOpParams.aAdsr = opnaOpParams.aAdsr;
        opnOpParams.fix = opnaOpParams.fix;
        opnOpParams.n88Lfo = opnaOpParams.n88Lfo;
        opnOpParams.pAdsr = opnaOpParams.pAdsr;
        opnOpParams.mask = opnaOpParams.mask;

        opnGui->pasteOpParams(i, opnOpParams); // OP1 -> OP1 / OP2 -> OP2
    }
}

void AudioPlugin2686VEditor::copyOpnaParamsToOpm() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpnaOpnOpm params;

    opnaGui->copyParamsOpnOpm(params);

    opmGui->pasteParamsOpnaOpn(params);

    for (int i = 0; i < 4; i++) {
        CopyOpnaOpnOpmOp opParams;

        opnaGui->copyOpParamsOpnOpm(i, opParams);

        opmGui->pasteOpParamsOpnaOpn(i, opParams);
    }
}

void AudioPlugin2686VEditor::copyOpmParamsToOpna() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpnaOpnOpm params;

    opmGui->copyParamsOpnaOpn(params);

    opnaGui->pasteParamsOpnOpm(params);

    for (int i = 0; i < 4; i++) {
        CopyOpnaOpnOpmOp opParams;

        opmGui->copyOpParamsOpnaOpn(i, opParams);

        opnaGui->pasteOpParamsOpnOpm(i, opParams);
    }
}

void AudioPlugin2686VEditor::copyOpnParamsToOpm() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpnaOpnOpm params;

    opnGui->copyParamsOpnaOpm(params);

    opmGui->pasteParamsOpnaOpn(params);

    for (int i = 0; i < 4; i++) {
        CopyOpnaOpnOpmOp opParams;

        opnGui->copyOpParamsOpnaOpm(i, opParams);

        opmGui->pasteOpParamsOpnaOpn(i, opParams);
    }
}

void AudioPlugin2686VEditor::copyOpmParamsToOpn() {
    // 値を 1 つ入れるたびに波形を作り直すと、項目の数だけ待たされる。
    // 入れ終えてからまとめて 1 度だけ描き直す。
    GuiRefresh::Batch batch;

    CopyOpnaOpnOpm params;

    opmGui->copyParamsOpnaOpn(params);

    opnGui->pasteParamsOpnaOpm(params);

    for (int i = 0; i < 4; i++) {
        CopyOpnaOpnOpmOp opParams;

        opmGui->copyOpParamsOpnaOpn(i, opParams);

        opnGui->pasteOpParamsOpnaOpm(i, opParams);
    }
}

void AudioPlugin2686VEditor::updateFxOrder(){
    fxGui->updateFxOrder();
}

// タブは持っているものが プラグインごとに違うので、あるものだけ回す。
// 中身を持たないタブは、土台の空実装がそのまま呼ばれる。
// ============================================================================
// タブの後作り
// ============================================================================
// 作り方だけを入れておく。実際に作られるのは、そのタブが開かれたときか、
// 中身を触る操作 (チャンネル間のコピーなど) が来たとき。
GuiContext AudioPlugin2686VEditor::makeGuiContext()
{
    return GuiContext(audioProcessor, *this, audioProcessor.apvts);
}

juce::String AudioPlugin2686VEditor::currentPresetName() const
{
    return audioProcessor.presetName;
}

void AudioPlugin2686VEditor::setupLazyTabs()
{
    prepareLazyTab<GuiOpna>(opnaGui, tabOpna);
    prepareLazyTab<GuiOpn>(opnGui, tabOpn);
    prepareLazyTab<GuiOpl>(oplGui, tabOpl);
    prepareLazyTab<GuiOpl3>(opl3Gui, tabOpl3);
    prepareLazyTab<GuiOpm>(opmGui, tabOpm);
    prepareLazyTab<GuiOpzx7>(opzx7Gui, tabOpzx7);
    prepareLazyTab<GuiSsg>(ssgGui, tabSsg);
    prepareLazyTab<GuiRhythm>(rhythmGui, tabRhythm);
    prepareLazyTab<GuiAdpcm>(adpcmGui, tabAdpcm);
    prepareLazyTab<GuiAdpcmPlus>(adpcmPlusGui, tabAdpcmPlus);
    prepareLazyTab<GuiBeep>(beepGui, tabBeep);
    prepareLazyTab<GuiCurve>(curveGui, tabCurve);

    // 波形を読む 3 つは、中身の高さが変わるとレイアウトを取り直す。
    // その知らせを受けるので、作った直後に聞き手として名乗っておく。
    prepareLazyTab<GuiWt>(wtGui, tabWt, [this](GuiWt& gui) { gui.addComponentListener(this); });
    prepareLazyTab<GuiWt2>(wt2Gui, tabWt2, [this](GuiWt2& gui) { gui.addComponentListener(this); });
    prepareLazyTab<GuiWtPlus>(wtPlusGui, tabWtPlus, [this](GuiWtPlus& gui) { gui.addComponentListener(this); });
}

void AudioPlugin2686VEditor::materializeAllTabs()
{
    for (int i = 0; i < tabCount; ++i) materializeTab(i);
}

// 指定のタブ 1 枚だけ配置する。まだ作られていないタブは何もしない。
void AudioPlugin2686VEditor::layoutTab(int tabIndex)
{
    if (lastTabContent.isEmpty()) return;

    switch (tabIndex)
    {
    case tabOpna: if (auto* gui = opnaGui.peek()) gui->layout(lastTabContent); break;
    case tabOpn: if (auto* gui = opnGui.peek()) gui->layout(lastTabContent); break;
    case tabOpl: if (auto* gui = oplGui.peek()) gui->layout(lastTabContent); break;
    case tabOpl3: if (auto* gui = opl3Gui.peek()) gui->layout(lastTabContent); break;
    case tabOpm: if (auto* gui = opmGui.peek()) gui->layout(lastTabContent); break;
    case tabOpzx7: if (auto* gui = opzx7Gui.peek()) gui->layout(lastTabContent); break;
    case tabSsg: if (auto* gui = ssgGui.peek()) gui->layout(lastTabContent); break;
    case tabWt: if (auto* gui = wtGui.peek()) gui->layout(lastTabContent); break;
    case tabWt2: if (auto* gui = wt2Gui.peek()) gui->layout(lastTabContent); break;
    case tabWtPlus: if (auto* gui = wtPlusGui.peek()) gui->layout(lastTabContent); break;
    case tabRhythm: if (auto* gui = rhythmGui.peek()) gui->layout(lastTabContent); break;
    case tabAdpcm: if (auto* gui = adpcmGui.peek()) gui->layout(lastTabContent); break;
    case tabAdpcmPlus: if (auto* gui = adpcmPlusGui.peek()) gui->layout(lastTabContent); break;
    case tabBeep: if (auto* gui = beepGui.peek()) gui->layout(lastTabContent); break;
    case tabCurve: if (auto* gui = curveGui.peek()) gui->layout(lastTabContent); break;
    case tabPreset: presetGui->layout(lastTabContent); break;
    case tabSettings: settingsGui->layout(lastTabContent); break;
    case tabColors: colorsGui->layout(lastTabContent); break;
    case tabAbout: aboutGui->layout(lastTabContent); break;
    default: break;
    }

    if (tabIndex >= 0 && tabIndex < tabCount) tabNeedsLayout[(size_t)tabIndex] = false;
}

void AudioPlugin2686VEditor::resetLazyTabs()
{
    opnaGui.reset();
    opnGui.reset();
    oplGui.reset();
    opl3Gui.reset();
    opmGui.reset();
    opzx7Gui.reset();
    ssgGui.reset();
    wtGui.reset();
    wt2Gui.reset();
    wtPlusGui.reset();
    rhythmGui.reset();
    adpcmGui.reset();
    adpcmPlusGui.reset();
    beepGui.reset();
    curveGui.reset();
}

void AudioPlugin2686VEditor::rebuildForLanguage()
{
    // 一覧が画面を覆っている間は組み直さない。覆っているもの自体を
    // 消してしまう。覆われている間は SETTINGS を触れないので、ここへ
    // 来ることはまず無いが、念のため。
    if (paramBrowser != nullptr && paramBrowser->isVisible()) return;

    const int lastTab = tabs.getCurrentTabIndex();

    // 一覧の居場所は覚えておく。作り直すと最初のフォルダへ戻ってしまう。
    const juce::File presetFolder = presetGui != nullptr ? presetGui->currentFolder : juce::File();

    // タブの登録を外してから中身を捨てる。順を逆にすると、もう無いものを
    // 指したままの器が残る。
    tabs.clearTabs();

    for (auto& host : tabHosts) host.clearContent();

    resetLazyTabs();

    // 作り方を入れ直す。捨てたのは中身だけで、手順は仕込み直しが要る。
    setupLazyTabs();

    auto context = makeGuiContext();

    presetGui = std::make_unique<GuiPreset>(context);
    genWaveGui = std::make_unique<GuiGenWave>(context);
    fxGui = std::make_unique<GuiFx>(context);
    settingsGui = std::make_unique<GuiSettings>(context);
    aboutGui = std::make_unique<GuiAbout>(context);
    colorsGui = std::make_unique<GuiColors>(context);

    presetGui->setup();
    genWaveGui->setup(*this);
    fxGui->setup();
    settingsGui->setup();
    colorsGui->setup();
    aboutGui->setup();

    // FX の枠はタブではないので、自分で子として持ち直す。
    // genWaveGui は setup(*this) の中で名乗るので、ここは要らない。
    addAndMakeVisible(*fxGui);

    fxGui->setVisible(viewMode == ViewMode::Full);

    genWaveGui->setVisible(viewMode == ViewMode::Full && isPreviewVisible);

    // ダイアログの配色は共有の LookAndFeel に入るので、作り直しでは
    // 変わらない。それでも画面と揃っているか分からなくなるので写し直す。
    GuiDialog::applyTheme();

    setupTabs(tabs);

    const int targetTab = (lastTab >= 0 && lastTab < tabs.getNumTabs()) ? lastTab : 0;

    tabs.setCurrentTabIndex(targetTab);

    // タブの切り替えの知らせは後回しで届くので、待つと一瞬空になる。
    materializeTab(targetTab);

    if (presetFolder.isDirectory())
    {
        presetGui->currentFolder = presetFolder;

        scanPresets();
    }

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

    resized();

    repaint();
}

void AudioPlugin2686VEditor::materializeTab(int tabIndex)
{
    switch (tabIndex)
    {
    case tabOpna: opnaGui.ref(); break;
    case tabOpn: opnGui.ref(); break;
    case tabOpl: oplGui.ref(); break;
    case tabOpl3: opl3Gui.ref(); break;
    case tabOpm: opmGui.ref(); break;
    case tabOpzx7: opzx7Gui.ref(); break;
    case tabSsg: ssgGui.ref(); break;
    case tabWt: wtGui.ref(); break;
    case tabWt2: wt2Gui.ref(); break;
    case tabWtPlus: wtPlusGui.ref(); break;
    case tabRhythm: rhythmGui.ref(); break;
    case tabAdpcm: adpcmGui.ref(); break;
    case tabAdpcmPlus: adpcmPlusGui.ref(); break;
    case tabBeep: beepGui.ref(); break;
    case tabCurve: curveGui.ref(); break;
    default: break; // 先に作ってあるタブ
    }
}

// 開いていないタブのレベルを、GUI を通さずに入れる。
//
// 画面のつまみは値を持たない (パラメータの写し) ので、ここへ入れておけば
// 後でそのタブを開いたときにそのまま出る。
void AudioPlugin2686VEditor::setLevelParam(const juce::String& prefix, float level)
{
    auto* param = audioProcessor.apvts.getParameter(prefix + CPK::level);

    if (param == nullptr) return;

    param->beginChangeGesture();
    param->setValueNotifyingHost(param->getNormalisableRange().convertTo0to1(level));
    param->endChangeGesture();
}

void AudioPlugin2686VEditor::forEachTabGui(const std::function<void(GuiBase&)>& fn)
{
    if (auto* gui = opnaGui.peek()) fn(*gui);
    if (auto* gui = opnGui.peek()) fn(*gui);
    if (auto* gui = oplGui.peek()) fn(*gui);
    if (auto* gui = opl3Gui.peek()) fn(*gui);
    if (auto* gui = opmGui.peek()) fn(*gui);
    if (auto* gui = opzx7Gui.peek()) fn(*gui);
    if (auto* gui = ssgGui.peek()) fn(*gui);
    if (auto* gui = wtGui.peek()) fn(*gui);
    if (auto* gui = wt2Gui.peek()) fn(*gui);
    if (auto* gui = rhythmGui.peek()) fn(*gui);
    if (auto* gui = adpcmGui.peek()) fn(*gui);
    if (auto* gui = adpcmPlusGui.peek()) fn(*gui);
    if (auto* gui = beepGui.peek()) fn(*gui);
    if (auto* gui = wtPlusGui.peek()) fn(*gui);
    if (presetGui != nullptr) fn(*presetGui);
    if (auto* gui = curveGui.peek()) fn(*gui);
    if (fxGui != nullptr) fn(*fxGui);
    if (settingsGui != nullptr) fn(*settingsGui);
    if (aboutGui != nullptr) fn(*aboutGui);
    if (colorsGui != nullptr) fn(*colorsGui);
}

// 簡易表示モードで隠れている区分を、まとめて切る。
void AudioPlugin2686VEditor::bypassHiddenCategories()
{
    // これはパラメータを切る操作なので、開いていないタブにも効かせる。
    // 音を出しているのはタブではなくパラメータのほうなので、
    // 見ていないタブを飛ばすと、そこだけ鳴り続けてしまう。
    materializeAllTabs();

    forEachTabGui([](GuiBase& gui) { gui.bypassHiddenCategories(); });

    resized();
}

// 効いている区分をまとめて開く
void AudioPlugin2686VEditor::openEnabledCategories()
{
    lastCategoryBulk = CategoryBulk::open;

    forEachTabGui([](GuiBase& gui) { gui.openEnabledCategories(); });

    resized();
}

// 切ってある区分をまとめて閉じる
void AudioPlugin2686VEditor::closeBypassedCategories()
{
    lastCategoryBulk = CategoryBulk::close;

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

// ============================================================================
// パラメータファイルのブラウザ
// ============================================================================
namespace
{
    // 波形の置き場の名前。Io::Folder::wavetable と同じものだが、WT を
    // 持たないプラグインにはあちらの名前が無いので直に書いてある。
    const juce::String waveFolderName = "Wavetables";

    // 音の素材の置き場。Io::Folder::sample と同じもの。
    const juce::String sampleFolderName = "Samples";

    // 根がまだ決まっていなければ、設定の置き場から起こす。以後は
    // ブラウザの中で移った先を覚えておき、読み込みでは動かさない。
    // 設定で決めてある置き場。ブラウザの「初期フォルダ」で戻る先でもある。
    juce::File browserHome(const juce::String& fromSettings,
        const juce::File& pluginDir, const juce::String& folderName)
    {
        juce::File home(fromSettings);

        if (!home.isDirectory() && folderName.isNotEmpty()) home = pluginDir.getChildFile(folderName);
        if (!home.isDirectory()) home = pluginDir;

        return home;
    }

    juce::File resolveBrowserRoot(juce::File& kept, const juce::String& fromSettings,
        const juce::File& pluginDir, const juce::String& folderName)
    {
        if (kept.isDirectory()) return kept;

        kept = browserHome(fromSettings, pluginDir, folderName);

        return kept;
    }
}

void AudioPlugin2686VEditor::openParamBrowser(const juce::StringArray& allowed,
    std::function<void(const juce::File&)> onChoose)
{
    GuiParamBrowser::Request request;

    request.root = resolveBrowserRoot(paramBrowserRoot,
        audioProcessor.defaultChannelParamDir,
        audioProcessor.getPluginDirectory(), Io::Folder::channelParam);
    request.home = browserHome(audioProcessor.defaultChannelParamDir,
        audioProcessor.getPluginDirectory(), Io::Folder::channelParam);
    // このプラグインの置き場より上へは出さない
    request.limit = audioProcessor.getPluginDirectory();
    request.allowed = allowed;
    request.onChoose = std::move(onChoose);

    paramBrowser->onRootChanged = [this](const juce::File& dir) { paramBrowserRoot = dir; };

    paramBrowser->open(*this, request);
}

void AudioPlugin2686VEditor::openParamBrowser(const juce::String& settingsDir,
    const juce::StringArray& allowed, std::function<void(const juce::File&)> onChoose,
    const juce::String& nameMustContain)
{
    auto& kept = browserRoots[settingsDir];

    GuiParamBrowser::Request request;

    request.root = resolveBrowserRoot(kept, settingsDir,
        audioProcessor.getPluginDirectory(), juce::String());
    request.home = browserHome(settingsDir,
        audioProcessor.getPluginDirectory(), juce::String());
    // このプラグインの置き場より上へは出さない
    request.limit = audioProcessor.getPluginDirectory();
    request.allowed = allowed;
    request.nameMustContain = nameMustContain;
    request.onChoose = std::move(onChoose);

    paramBrowser->onRootChanged = [this, settingsDir](const juce::File& dir) {
        browserRoots[settingsDir] = dir;
    };

    paramBrowser->open(*this, request);
}

void AudioPlugin2686VEditor::openParamBrowserToSave(const juce::String& settingsDir,
    const juce::StringArray& allowed, const juce::String& base,
    std::function<void(const juce::File&)> onChoose, const juce::String& nameMustContain,
    const juce::String& defaultName)
{
    auto& kept = browserRoots[settingsDir];

    GuiParamBrowser::Request request;

    request.root = resolveBrowserRoot(kept, settingsDir,
        audioProcessor.getPluginDirectory(), juce::String());
    request.home = browserHome(settingsDir,
        audioProcessor.getPluginDirectory(), juce::String());
    // このプラグインの置き場より上へは出さない
    request.limit = audioProcessor.getPluginDirectory();
    request.allowed = allowed;
    request.mode = GuiParamBrowser::Mode::save;
    request.defaultName = defaultName.isNotEmpty()
        ? defaultName + "." + base + "." + Io::fileFormatExtension()
        : Io::defaultFileName(base);
    request.extension = "." + base + "." + Io::fileFormatExtension();
    request.nameMustContain = nameMustContain;
    request.onChoose = std::move(onChoose);

    paramBrowser->onRootChanged = [this, settingsDir](const juce::File& dir) {
        browserRoots[settingsDir] = dir;
    };

    paramBrowser->open(*this, request);
}

void AudioPlugin2686VEditor::openWaveBrowser(const juce::StringArray& allowed,
    std::function<void(const juce::File&)> onChoose)
{
    GuiParamBrowser::Request request;

    request.root = resolveBrowserRoot(waveBrowserRoot,
        audioProcessor.defaultWavetableDir,
        audioProcessor.getPluginDirectory(), waveFolderName);
    request.home = browserHome(audioProcessor.defaultWavetableDir,
        audioProcessor.getPluginDirectory(), waveFolderName);
    // このプラグインの置き場より上へは出さない
    request.limit = audioProcessor.getPluginDirectory();
    request.allowed = allowed;
    request.onChoose = std::move(onChoose);

    paramBrowser->onRootChanged = [this](const juce::File& dir) { waveBrowserRoot = dir; };

    paramBrowser->open(*this, request);
}

void AudioPlugin2686VEditor::openAudioBrowser(std::function<void(const juce::File&)> onChoose)
{
    auto& kept = browserRoots[audioProcessor.defaultSampleDir];

    GuiParamBrowser::Request request;

    request.root = resolveBrowserRoot(kept, audioProcessor.defaultSampleDir,
        audioProcessor.getPluginDirectory(), sampleFolderName);
    request.home = browserHome(audioProcessor.defaultSampleDir,
        audioProcessor.getPluginDirectory(), sampleFolderName);
    request.allowed = { EditorGuiText::ParamBrowser::audioFile };
    request.onChoose = std::move(onChoose);

    paramBrowser->onRootChanged = [this](const juce::File& dir) {
        browserRoots[audioProcessor.defaultSampleDir] = dir;
    };

    paramBrowser->open(*this, request);
}

void AudioPlugin2686VEditor::openWaveBrowserToSave(const juce::StringArray& allowed,
    const juce::String& defaultName, const juce::String& extension,
    std::function<void(const juce::File&)> onChoose)
{
    GuiParamBrowser::Request request;

    request.root = resolveBrowserRoot(waveBrowserRoot,
        audioProcessor.defaultWavetableDir,
        audioProcessor.getPluginDirectory(), waveFolderName);
    request.home = browserHome(audioProcessor.defaultWavetableDir,
        audioProcessor.getPluginDirectory(), waveFolderName);
    // このプラグインの置き場より上へは出さない
    request.limit = audioProcessor.getPluginDirectory();
    request.allowed = allowed;
    request.mode = GuiParamBrowser::Mode::save;
    request.defaultName = defaultName;
    request.extension = extension;
    request.onChoose = std::move(onChoose);

    paramBrowser->onRootChanged = [this](const juce::File& dir) { waveBrowserRoot = dir; };

    paramBrowser->open(*this, request);
}

bool AudioPlugin2686VEditor::applyChannelParamFile(const juce::File& file)
{
    const int tabIndex = tabForCategory(GuiParamBrowser::categoryOf(file));

    if (tabIndex < 0) return false;

    // そのチャンネルのためのファイルなので、音源も合わせて切り替える。
    // 切り替えないと、読んだのに鳴らないという形になる。
    //
    // プレビューを作っているあいだは、見ているタブは動かさずに音源だけを切り替える。
    // タブの切り替えの知らせは後回しで届くので、待つと 1 件目が前の音源で鳴る。
    if (audioProcessor.stagePreviewHold > 0)
    {
        if (auto* param = audioProcessor.apvts.getParameter(CPK::mode))
            param->setValueNotifyingHost(param->convertTo0to1((float)modeForTab(tabIndex)));
    }
    else
    {
        tabs.setCurrentTabIndex(tabIndex);
    }

    auto* gui = tabGuiFor(tabIndex);

    if (gui == nullptr) return false;

    gui->applyChParamFile(file);

    // すぐあとで音源を組むので、後回しで届く値もここで届けておく
    if (audioProcessor.stagePreviewHold > 0) flushPendingValues(*gui);

    return true;
}

GuiBase* AudioPlugin2686VEditor::tabGuiFor(int tabIndex)
{
    switch (tabIndex)
    {
    case tabOpna: return &opnaGui.ref();
    case tabOpn: return &opnGui.ref();
    case tabOpl: return &oplGui.ref();
    case tabOpl3: return &opl3Gui.ref();
    case tabOpm: return &opmGui.ref();
    case tabOpzx7: return &opzx7Gui.ref();
    case tabSsg: return &ssgGui.ref();
    case tabWt: return &wtGui.ref();
    case tabWt2: return &wt2Gui.ref();
    case tabWtPlus: return &wtPlusGui.ref();
    case tabRhythm: return &rhythmGui.ref();
    case tabAdpcm: return &adpcmGui.ref();
    case tabAdpcmPlus: return &adpcmPlusGui.ref();
    case tabBeep: return &beepGui.ref();
    default: return nullptr;
    }
}

// 区分の名前は GuiParamBrowser が付けたもの。あちらの表と揃えてある。
int AudioPlugin2686VEditor::tabForCategory(const juce::String& category)
{
    if (category == "OPNA") return tabOpna;
    if (category == "OPN") return tabOpn;
    if (category == "OPL") return tabOpl;
    if (category == "OPL3") return tabOpl3;
    if (category == "OPM") return tabOpm;
    if (category == "OPZX7") return tabOpzx7;
    if (category == "SSG") return tabSsg;
    if (category == "WT") return tabWt;
    if (category == "WT2") return tabWt2;
    if (category == "WT+") return tabWtPlus;
    if (category == "RHYTHM") return tabRhythm;
    if (category == "PCM") return tabAdpcm;
    if (category == "PCM+") return tabAdpcmPlus;
    if (category == "BEEP") return tabBeep;

    return -1;
}

// ============================================================================
// ファイルを画面へ落として読み込む
// ============================================================================
// 受けるのはプリセット、チャンネルのパラメータ、FX の順番とパラメータ。
// 読み込んだあとは、それぞれを一覧から読んだときと同じに振る舞う。
// プリセットとチャンネルのパラメータは、そのチャンネルのタブを開く。
AudioPlugin2686VEditor::DropKind AudioPlugin2686VEditor::dropKindOf(const juce::File& file)
{
    if (!file.existsAsFile()) return DropKind::none;

    const auto category = GuiParamBrowser::categoryOf(file);

    if (category == EditorGuiText::ParamBrowser::kindFxOrder) return DropKind::fxOrder;
    if (category == EditorGuiText::ParamBrowser::kindFxParam) return DropKind::fxParam;
    if (tabForCategory(category) >= 0) return DropKind::channel;

    // プリセットは名前の印で見分ける。一覧のダイアログと同じ決まりを使う。
    juce::StringArray globs;

    globs.addTokens(PresetValue::File::glob, ";", "");

    for (const auto& glob : globs)
    {
        if (file.getFileName().matchesWildcard(glob.trim(), true)) return DropKind::preset;
    }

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
        case DropKind::preset: loadPresetFile(file); break;
        case DropKind::channel: applyChannelParamFile(file); break;
        case DropKind::fxOrder: fxGui->applyFxOrderFile(file); break;
        case DropKind::fxParam: fxGui->applyFxParamFile(file); break;
        case DropKind::none: break;
        }
    }
}

// ==============================================================================
// パラメータの切り取り・コピー・貼り付け (ParamEdit) の素材
// ==============================================================================
GuiBase* AudioPlugin2686VEditor::clipAssetTabFor(const juce::String& prefix)
{
    const auto channel = ParamEdit::channelOf(prefix);

    if (channel == AdpcmPrKey::prefix) return &adpcmGui.ref();
    if (channel == AdpcmPlusPrKey::prefix) return &adpcmPlusGui.ref();
    if (channel == RhythmPrKey::prefix) return &rhythmGui.ref();
    if (channel == WtPlusPrKey::prefix) return &wtPlusGui.ref();
    if (channel == Opzx7PrKey::prefix) return &opzx7Gui.ref();

    juce::ignoreUnused(channel);

    return nullptr;
}

void AudioPlugin2686VEditor::collectClipAssets(const juce::String& prefix, bool wholeChannel,
    std::map<juce::String, juce::String>& out)
{
    if (auto* gui = clipAssetTabFor(prefix)) gui->collectClipAssets(prefix, wholeChannel, out);
}

void AudioPlugin2686VEditor::applyClipAssets(const juce::String& prefix, bool wholeChannel,
    const std::map<juce::String, juce::String>& assets, bool clearOthers)
{
    if (auto* gui = clipAssetTabFor(prefix)) gui->applyClipAssets(prefix, wholeChannel, assets, clearOthers);
}

// ==============================================================================
// コピー履歴 (CPHIST)
// ==============================================================================
void AudioPlugin2686VEditor::openCopyHistory()
{
    if (copyHistory == nullptr) copyHistory = std::make_unique<GuiCopyHistory>(GuiContext(audioProcessor, *this, audioProcessor.apvts));

    copyHistory->open(*this);
}
