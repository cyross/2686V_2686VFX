#pragma once

#include <JuceHeader.h>
#include <array>

#include "Shared/Gui/Components/PathRoot/PathRoot.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"
#include "Shared/Core/Gui/GuiSimpleView.h"
#include "Shared/Gui/Components/Separator/ShortSeparator.h"
#include "../../Gui/Opzx7/GuiOpzx7Load.h"

class GuiSettings : public GuiBase
{
    juce::Font toggleFont = juce::Font(juce::FontOptions(16.0f));

    // 縦にスクロールする (4.5.0)。中身は contentCanvas に載せる
    GuiScrollGroup mainGroup;

    // 画面に出す文字列の言語
    GuiComboBox languageSelector;

    // 高解像度対応
    GuiComboBox uiScaleSelector;
    GuiComboBox fileFormatSelector;

    // 大区分をすべて開く「<>」・閉じる「><」(4.5.0)。出力ファイル形式の右に置く
    GuiTextButton openAllMajorsBtn;
    GuiTextButton closeAllMajorsBtn;
    void setAllMajorsOpen(bool open);

    NormalSeparator separator1;

    // 大区分 (4.5.0)。閉じた状態で始める
    GuiCategoryLabel wallpaperMajorCat;
    GuiCategoryLabel displayMajorCat;
    GuiCategoryLabel headroomMajorCat;
    GuiCategoryLabel fmMajorCat;
    GuiCategoryLabel fpsMajorCat;
    GuiCategoryLabel browserMajorCat;
    GuiCategoryLabel stageMajorCat;
    GuiCategoryLabel wave3dMajorCat;

    // 壁紙のファイルパス
    GuiLabel wallpaperLabel;
    GuiLabel wallpaperPathLabel;
    GuiTextButton wallpaperBrowseBtn;
    GuiTextButton wallpaperClearBtn;

    // 壁紙表示モード
    // 0: Stretch
    // 1: Fill
    // 2: Fit
    // 3: Original
    GuiComboBox wallpaperModeSelector;

    // Directories
    // 17 行あって画面を占めるので、まとめて畳めるようにしている。
    // 見出しはほかと同じ大区分 (4.5.0)
    GuiCategoryLabel dirCat;
    GuiLabel sampleDirLabel;
    GuiLabel sampleDirPathLabel;
    GuiTextButton sampleDirBrowseBtn;

    GuiLabel presetDirLabel;
    GuiLabel presetDirPathLabel;
    GuiTextButton presetDirBrowseBtn;

    GuiLabel wavetableDirLabel;
    GuiLabel wavetableDirPathLabel;
    GuiTextButton wavetableDirBrowseBtn;

    GuiLabel fxOrderDirLabel;
    GuiLabel fxOrderDirPathLabel;
    GuiTextButton fxOrderDirBrowseBtn;

    GuiLabel fxParamDirLabel;
    GuiLabel fxParamDirPathLabel;
    GuiTextButton fxParamDirBrowseBtn;

    GuiLabel channelParamDirLabel;
    GuiLabel channelParamDirPathLabel;
    GuiTextButton channelParamDirBrowseBtn;

    GuiLabel curveParamDirLabel;
    GuiLabel curveParamDirPathLabel;
    GuiTextButton curveParamDirBrowseBtn;

    GuiLabel lfoParamDirLabel;
    GuiLabel lfoParamDirPathLabel;
    GuiTextButton lfoParamDirBrowseBtn;

    GuiLabel ampEnvParamDirLabel;
    GuiLabel ampEnvParamDirPathLabel;
    GuiTextButton ampEnvParamDirBrowseBtn;

    GuiLabel pitchEnvParamDirLabel;
    GuiLabel pitchEnvParamDirPathLabel;
    GuiTextButton pitchEnvParamDirBrowseBtn;

    GuiLabel ssgSwEnvParamDirLabel;
    GuiLabel ssgSwEnvParamDirPathLabel;
    GuiTextButton ssgSwEnvParamDirBrowseBtn;

    GuiLabel ssgHwEnvParamDirLabel;
    GuiLabel ssgHwEnvParamDirPathLabel;
    GuiTextButton ssgHwEnvParamDirBrowseBtn;

    GuiLabel detuneParamDirLabel;
    GuiLabel detuneParamDirPathLabel;
    GuiTextButton detuneParamDirBrowseBtn;

    GuiLabel unisonParamDirLabel;
    GuiLabel unisonParamDirPathLabel;
    GuiTextButton unisonParamDirBrowseBtn;
    GuiLabel midiParamDirLabel{ ctx }; // MIDI 設定ファイル (4.5.0)
    GuiLabel midiParamDirPathLabel{ ctx };
    GuiTextButton midiParamDirBrowseBtn{ ctx };

    GuiLabel qualityParamDirLabel;
    GuiLabel qualityParamDirPathLabel;
    GuiTextButton qualityParamDirBrowseBtn;

    GuiLabel pcmPlayParamDirLabel;
    GuiLabel pcmPlayParamDirPathLabel;
    GuiTextButton pcmPlayParamDirBrowseBtn;

    GuiLabel toneNoiseParamDirLabel;
    GuiLabel toneNoiseParamDirPathLabel;
    GuiTextButton toneNoiseParamDirBrowseBtn;

    GuiLabel wtModParamDirLabel;
    GuiLabel wtModParamDirPathLabel;
    GuiTextButton wtModParamDirBrowseBtn;

    // ALG/FB (アルゴリズムマトリックス) のファイル (4.5.0)
    // 生成する 6 本 (OPZX7 が無い) で行ごと落とせるよう、初期化リストではなくここで ctx を渡す
    GuiLabel algMatrixParamDirLabel{ ctx };
    GuiLabel algMatrixParamDirPathLabel{ ctx };
    GuiTextButton algMatrixParamDirBrowseBtn{ ctx };

    GuiLabel colorSettingDirLabel;
    GuiLabel colorSettingDirPathLabel;
    GuiTextButton colorSettingDirBrowseBtn;

    // ---------------- 簡易表示モード ----------------
    // 区分の一部を隠して画面を短くする。カスタマイズは、隠す対象のうち
    // 「これは出したままにする」ものを選ぶためのもの。
    GuiToggleButton simpleViewToggle;
    GuiTextButton bypassHiddenBtn;
    GuiCategoryLabel simpleViewCat;
    std::array<GuiToggleButton, SimpleView::Size> simpleViewShowToggles;

    // トグルボタンの並べ方。中央寄せ (従来) か左寄せかを選ぶ。
    GuiComboBox toggleAlignSelector;

    // 相対パスの基準。チャンネルの UTILITY と同じ部品で、値もそろう
    GuiComponentPathRoot pathRoot;

    // Tooltip Visible Switch
    GuiToggleButton tooltipToggle;

    // For Headroom
    GuiToggleButton useHeadroomToggle;
    GuiSlider headroomGainSlider;

    // MUL/DET・FIX を鳴らしている最中にも反映するか
    GuiToggleButton liveDetuneToggle;

    // 声を CPU スレッドで分けて鳴らすか (4.5.0) と、そのスレッド数。MUL/DET・FIX と同じ行に置く
    GuiToggleButton voiceThreadsToggle;
    GuiComboBox voiceThreadsSelector;

    // FM の AR / DR / SR / RR / SL / TL を N88-BASIC(86) の向きで見せるか
    GuiToggleButton fmN88Toggle;

    // FM のレートと DT を実機の値にするか (4.5.0)
    GuiToggleButton fmHwToggle;
    // OPZX7 の処理の重さを抑える行 (4.5.0)。部品は Gui/Opzx7 に置いてある
    std::unique_ptr<GuiOpzx7Load> opzx7LoadRows;
    void initOpzx7Load(int& tabOrder) { opzx7LoadRows = std::make_unique<GuiOpzx7Load>(ctx); opzx7LoadRows->setup(mainGroup.contentCanvas, toggleFont, tabOrder); }
    void updateOpzx7LoadLayout(juce::Rectangle<int>& sRect) { if (opzx7LoadRows != nullptr) opzx7LoadRows->layout(sRect); }
    void refreshOpzx7Load() { if (opzx7LoadRows != nullptr) opzx7LoadRows->refresh(); }

    // グラフの、鳴っている位置を動かして見せるか (TAP SEQUENCER / PARAM ENV[256] / エンベロープ) と、その速さ
    GuiToggleButton tapLiveToggle;
    GuiComboBox tapLiveFpsSelector;
    GuiToggleButton paramEnvLiveToggle;
    GuiComboBox paramEnvLiveFpsSelector;
    GuiToggleButton envLiveToggle;
    GuiComboBox envLiveFpsSelector;

    // レベルメーター (4.4.0)。出すか・速さ・描き方・帯の数・ピークホールド
    GuiToggleButton levelMeterToggle;
    GuiComboBox levelMeterFpsSelector;
    GuiComboBox levelMeterStyleSelector;
    GuiComboBox levelMeterBandsSelector;
    GuiToggleButton levelMeterPeakHoldToggle;

    // 生成過程プレビューの自動生成 (4.4.1)。入り切りと、触り終えてから作るまでの待ち時間
    GuiToggleButton stageAutoToggle;
    GuiSlider stageAutoIntervalSlider;

    // ファイルブラウザーのプレビューの自動生成 (4.4.1)。既定は切
    GuiToggleButton browserAutoToggle;

    // 生成過程プレビューの窓を必ず最前面にする (4.4.1)。既定は切
    GuiToggleButton stageOnTopToggle;

    // 生成過程プレビューを作り終えたらすぐに再生するか (4.5.0)。既定は入
    GuiToggleButton stageAutoPlayToggle;

    // 生成過程プレビューの窓の壁紙と、その並べ方 (4.5.0)。プラグインの画面の壁紙と同じ造り
    GuiLabel stageWallpaperLabel;
    GuiLabel stageWallpaperPathLabel;
    GuiTextButton stageWallpaperBrowseBtn;
    GuiTextButton stageWallpaperClearBtn;
    GuiComboBox stageWallpaperModeSelector;

    // 3D 波形表示の窓の壁紙と、その並べ方 (4.5.0)。生成過程プレビューの壁紙と同じ造り
    GuiLabel wave3dWallpaperLabel;
    GuiLabel wave3dWallpaperPathLabel;
    GuiTextButton wave3dWallpaperBrowseBtn;
    GuiTextButton wave3dWallpaperClearBtn;
    GuiComboBox wave3dWallpaperModeSelector;

    // 仮想MIDIキーボード表示制御
    GuiToggleButton virtualMidiKeyboardToggle;

    NormalSeparator separator6;

    // Global Settings I/O
    GuiTextButton saveSettingsBtn;
    GuiTextButton loadSettingsBtn;
    GuiTextButton saveStartupSettingsBtn;

    NormalSeparator separator7;

    // アンドゥ・リドゥ履歴消去
    GuiTextButton clearUndoHistoryBtn;

    NormalSeparator separator8;

    // 作り置きした波形プレビューの全削除。
    //
    // プレビューは 1 件で 10 秒ぶんを抱えるので、貯め込むとフォルダが
    // 太る。作り直せるものなので、まとめて捨てられるようにしてある。
    GuiTextButton clearWavePreviewsBtn;
public:
    GuiSettings(const GuiContext& context) :
        GuiBase(context),
        mainGroup(context),
        languageSelector(context),
        uiScaleSelector(context),
        fileFormatSelector(context),
        openAllMajorsBtn(context),
        closeAllMajorsBtn(context),
        separator1(context),
        wallpaperMajorCat(context),
        displayMajorCat(context),
        headroomMajorCat(context),
        fmMajorCat(context),
        fpsMajorCat(context),
        browserMajorCat(context),
        stageMajorCat(context),
        wave3dMajorCat(context),
        wallpaperLabel(context),
        wallpaperPathLabel(context),
        wallpaperBrowseBtn(context),
        wallpaperClearBtn(context),
        wallpaperModeSelector(context),
        dirCat(context),
        sampleDirLabel(context),
        sampleDirPathLabel(context),
        sampleDirBrowseBtn(context),
        presetDirLabel(context),
        presetDirPathLabel(context),
        presetDirBrowseBtn(context),
        wavetableDirLabel(context),
        wavetableDirPathLabel(context),
        wavetableDirBrowseBtn(context),
        fxOrderDirLabel(context),
        fxOrderDirPathLabel(context),
        fxOrderDirBrowseBtn(context),
        fxParamDirLabel(context),
        fxParamDirPathLabel(context),
        fxParamDirBrowseBtn(context),
        channelParamDirLabel(context),
        channelParamDirPathLabel(context),
        channelParamDirBrowseBtn(context),
        curveParamDirLabel(context),
        curveParamDirPathLabel(context),
        curveParamDirBrowseBtn(context),
        lfoParamDirLabel(context),
        lfoParamDirPathLabel(context),
        lfoParamDirBrowseBtn(context),
        ampEnvParamDirLabel(context),
        ampEnvParamDirPathLabel(context),
        ampEnvParamDirBrowseBtn(context),
        pitchEnvParamDirLabel(context),
        pitchEnvParamDirPathLabel(context),
        pitchEnvParamDirBrowseBtn(context),
        ssgSwEnvParamDirLabel(context),
        ssgSwEnvParamDirPathLabel(context),
        ssgSwEnvParamDirBrowseBtn(context),
        ssgHwEnvParamDirLabel(context),
        ssgHwEnvParamDirPathLabel(context),
        ssgHwEnvParamDirBrowseBtn(context),
        detuneParamDirLabel(context),
        detuneParamDirPathLabel(context),
        detuneParamDirBrowseBtn(context),
        unisonParamDirLabel(context),
        unisonParamDirPathLabel(context),
        unisonParamDirBrowseBtn(context),
        qualityParamDirLabel(context),
        qualityParamDirPathLabel(context),
        qualityParamDirBrowseBtn(context),
        pcmPlayParamDirLabel(context),
        pcmPlayParamDirPathLabel(context),
        pcmPlayParamDirBrowseBtn(context),
        toneNoiseParamDirLabel(context),
        toneNoiseParamDirPathLabel(context),
        toneNoiseParamDirBrowseBtn(context),
        wtModParamDirLabel(context),
        wtModParamDirPathLabel(context),
        wtModParamDirBrowseBtn(context),
        colorSettingDirLabel(context),
        colorSettingDirPathLabel(context),
        colorSettingDirBrowseBtn(context),
        tooltipToggle(context),
        simpleViewToggle(context),
        bypassHiddenBtn(context),
        simpleViewCat(context),
        simpleViewShowToggles{ GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context), GuiToggleButton(context) },
        toggleAlignSelector(context),
        pathRoot(context),
        useHeadroomToggle(context),
        headroomGainSlider(context),
        liveDetuneToggle(context),
        voiceThreadsToggle(context),
        voiceThreadsSelector(context),
        fmN88Toggle(context),
        fmHwToggle(context),
        tapLiveToggle(context),
        tapLiveFpsSelector(context),
        paramEnvLiveToggle(context),
        paramEnvLiveFpsSelector(context),
        envLiveToggle(context),
        envLiveFpsSelector(context),
        levelMeterToggle(context),
        levelMeterFpsSelector(context),
        levelMeterStyleSelector(context),
        levelMeterBandsSelector(context),
        levelMeterPeakHoldToggle(context),
        stageAutoToggle(context),
        stageAutoIntervalSlider(context),
        browserAutoToggle(context),
        stageOnTopToggle(context),
        stageAutoPlayToggle(context),
        stageWallpaperLabel(context),
        stageWallpaperPathLabel(context),
        stageWallpaperBrowseBtn(context),
        stageWallpaperClearBtn(context),
        stageWallpaperModeSelector(context),
        wave3dWallpaperLabel(context),
        wave3dWallpaperPathLabel(context),
        wave3dWallpaperBrowseBtn(context),
        wave3dWallpaperClearBtn(context),
        wave3dWallpaperModeSelector(context),
        virtualMidiKeyboardToggle(context),
        separator6(context),
        saveSettingsBtn(context),
        loadSettingsBtn(context),
        saveStartupSettingsBtn(context),
        separator7(context),
        clearUndoHistoryBtn(context),
        separator8(context),
        clearWavePreviewsBtn(context)
    {
        setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    }

    void setup() override;
    void layout(juce::Rectangle<int> content) override;

    // 作り置きした波形プレビューをまとめて捨てる。
    void clearWavePreviews();
    // 設定を画面へ反映する。値はプロセッサから直に読む。
    void setSettings();
    // レベルメーターの行を、出すかどうかに合わせて選べるようにする
    void enableLevelMeterRow();
	void setWallpaperPath(const juce::String& wallpaperPath);
    float getUiScale(int index);
};
