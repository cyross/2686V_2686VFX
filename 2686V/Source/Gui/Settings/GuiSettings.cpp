#include <array>
#include <algorithm>
#include <vector>

#include "Shared/Core/Gui/GuiGroupFolds.h"
#include "Shared/Core/Editor/EditorGuiValues.h"
#include "Shared/Gui/Components/GenWave/GenWaveRender.h"
#include "./GuiSettings.h"

#include "../../Core/Editor/PluginEditor.h"
#include "Shared/Core/Gui/GuiColor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "./SettingsKeys.h"
#include "./SettingsValues.h"

#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiSettingsValues.h"
#include "Shared/Gui/Const/GuiSettingsText.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "./GuiSettingsHelpers.h"
#include "../../Core/Gui/GuiPluginContext.h"
#include "Shared/Core/Gui/GuiLevelMeter.h"

static std::vector<SelectItem> uiScaleItems = {
    {.name = "25%",  .value = 1 },
    {.name = "30%",  .value = 2 },
    {.name = "40%",  .value = 3 },
    {.name = "50%",  .value = 4 },
    {.name = "60%",  .value = 5 },
    {.name = "70%",  .value = 6 },
    {.name = "75%",  .value = 7 },
    {.name = "80%",  .value = 8 },
    {.name = "90%",  .value = 9 },
    {.name = "100%", .value = 10 },
    {.name = "125%", .value = 11 },
    {.name = "150%", .value = 12 },
    {.name = "175%", .value = 13 },
    {.name = "200%", .value = 14 },
    {.name = "250%", .value = 15 },
    {.name = "300%", .value = 16 }
};

static std::array<float, 16> uiScaleLUT = {
    0.25f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.75f, 0.8f, 0.9f, 1.00f, 1.25f, 1.50f, 1.75f, 2.00f, 2.50f, 3.00f
};

void GuiSettings::setup()
{
    std::vector<SelectItem> wpModeItems = {
        {.name = SettingsGuiText::wpStretch, .value = 1 },
        {.name = SettingsGuiText::wpFill,  .value = 2 },
        {.name = SettingsGuiText::wpFit,  .value = 3 },
        {.name = SettingsGuiText::wpOriginal,   .value = 4 },
    };

    int tabOrder = 1;
    float separatorThick = 3.0f;

    mainGroup.setup(*this, SettingsGuiText::Group::settingEnv);

    // 画面に出す文字列の言語
    //
    // 選択肢の名前は、その言語自身の表記で固定にしてある。読めない言語へ
    // 間違えて切り替えても、ここを見れば戻せる。
    std::vector<SelectItem> languageItems = {
        {.name = juce::String(u8"日本語"), .value = 1 },
        {.name = "English", .value = 2 },
    };

    languageSelector.setup({
        .parent = mainGroup.contentCanvas,
        .id = "",
        .title = SettingsGuiText::language,
        .items = languageItems,
        .isReset = false,
        .labelColor = GuiColor::SettingsTab::HeadingText
        });
    languageSelector.setSelectedId(I18n::isJa() ? 1 : 2, juce::dontSendNotification);
    languageSelector.setWantsKeyboardFocus(true);
    languageSelector.setExplicitFocusOrder(++tabOrder);
    languageSelector.onChange = [this] {
        const auto lang = languageSelector.getSelectedItemIndex() == 0 ? I18n::Lang::ja : I18n::Lang::en;

        pluginOf(ctx).languageCode = I18n::toCode(lang);

        // ここを境に画面が組み直される。この選択そのものも作り直されるので、
        // 知らせは後回しで届くようにしてある (GuiI18n.cpp を参照)。
        I18n::setCurrent(lang);
        };

    // UI拡大率
    uiScaleSelector.setup({
        .parent = mainGroup.contentCanvas,
        .id = "",
        .title = SettingsGuiText::uiScale,
        .items = uiScaleItems,
        .isReset = false,
        .labelColor = GuiColor::SettingsTab::HeadingText
        });
    uiScaleSelector.setSelectedId(pluginOf(ctx).uiScaleIndex + 1, juce::dontSendNotification);
    uiScaleSelector.setWantsKeyboardFocus(true);
    uiScaleSelector.setExplicitFocusOrder(++tabOrder);
    uiScaleSelector.onChange = [this] {
        int index = uiScaleSelector.getSelectedItemIndex();

        pluginOf(ctx).uiScaleIndex = index;
        editorOf(ctx).updateUiScale(uiScaleLUT[index]);
        editorOf(ctx).resized();

        };

    // パラメータファイルの形
    //
    // 読み込みは中身を見て振り分けるので、ここを変えても今までに
    // 書き出したファイルはそのまま読める。変わるのは書き出す形と
    // 拡張子だけ。
    std::vector<SelectItem> fileFormatItems = {
        {.name = "JSON", .value = 1 },
        {.name = "YAML", .value = 2 },
    };

    fileFormatSelector.setup({
        .parent = mainGroup.contentCanvas,
        .id = "",
        .title = SettingsGuiText::fileFormat,
        .items = fileFormatItems,
        .isReset = false,
        .labelColor = GuiColor::SettingsTab::HeadingText
        });
    fileFormatSelector.setSelectedId(pluginOf(ctx).fileFormatIndex + 1, juce::dontSendNotification);
    fileFormatSelector.setWantsKeyboardFocus(true);
    fileFormatSelector.setExplicitFocusOrder(++tabOrder);
    fileFormatSelector.onChange = [this] {
        pluginOf(ctx).fileFormatIndex = fileFormatSelector.getSelectedItemIndex();
        pluginOf(ctx).applyFileFormat();
        };

    // 大区分をすべて開く「<>」・閉じる「><」(4.5.0)。形は、枠をすべて開く・閉じるボタン
    // (GuiGroupFolds) と同じ。開くほうが先で濃い緑、閉じるほうは濃い青
    for (auto [btn, title, tooltip, open, bg] : std::initializer_list<std::tuple<GuiTextButton*, juce::String, juce::String, bool, GuiColor::Ref>>{
        { &openAllMajorsBtn, SettingsGuiText::openAllMajors, SettingsGuiText::openAllMajorsTooltip, true, GuiColor::GroupFoldBtn::OpenBg },
        { &closeAllMajorsBtn, SettingsGuiText::closeAllMajors, SettingsGuiText::closeAllMajorsTooltip, false, GuiColor::GroupFoldBtn::CloseBg } }) {
        btn->setup({ .parent = mainGroup.contentCanvas, .title = title, .textColor = GuiColor::GroupFoldBtn::Text, .textOnColor = GuiColor::GroupFoldBtn::Text, .bgColor = bg, .isReset = false });
        btn->setTooltip(tooltip);
        btn->setWantsKeyboardFocus(true);
        btn->setExplicitFocusOrder(++tabOrder);
        btn->onClick = [this, open = open] { setAllMajorsOpen(open); };
    }

    separator1.setupComponent(mainGroup.contentCanvas);

    // 大区分 (4.5.0)。どれも閉じた状態で始める
    for (auto [cat, title] : std::initializer_list<std::pair<GuiCategoryLabel*, juce::String>>{
        { &wallpaperMajorCat, SettingsGuiText::Major::wallpaper },
        { &displayMajorCat, SettingsGuiText::Major::display },
        { &headroomMajorCat, SettingsGuiText::Major::headroom },
        { &fmMajorCat, SettingsGuiText::Major::fm },
        { &fpsMajorCat, SettingsGuiText::Major::fps },
        { &browserMajorCat, SettingsGuiText::Major::browser },
        { &stageMajorCat, SettingsGuiText::Major::stage },
        { &wave3dMajorCat, SettingsGuiText::Major::wave3d },
        })
        cat->setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = title, .enableChangeDetailVisible = true });

    auto setupRow = [&](GuiLabel& lbl, juce::String title, GuiLabel& pathLbl, GuiTextButton& btn, juce::String btnText = SettingsGuiText::chooseFile) {
		lbl.setup({ .parent = mainGroup.contentCanvas, .title = title });
		pathLbl.setup({ .parent = mainGroup.contentCanvas, .title = Io::empty });
        GuiColor::bind(pathLbl, juce::Label::outlineColourId, GuiColor::SettingsTab::PathOutline);
        pathLbl.setJustificationType(juce::Justification::centredLeft);
		btn.setup({ .parent = mainGroup.contentCanvas, .title = btnText, .isReset = false });
    };

    auto setupFolderRow = [&](GuiLabel& lbl, juce::String title, GuiLabel& pathLbl, GuiTextButton& btn, juce::String btnText = SettingsGuiText::chooseFolder) {
        lbl.setup({ .parent = mainGroup.contentCanvas, .title = title });
        pathLbl.setup({ .parent = mainGroup.contentCanvas, .title = Io::empty });
        GuiColor::bind(pathLbl, juce::Label::outlineColourId, GuiColor::SettingsTab::PathOutline);
        pathLbl.setJustificationType(juce::Justification::centredLeft);
        btn.setup({ .parent = mainGroup.contentCanvas, .title = btnText, .isReset = false });
        };

    // --- Wallpaper Path ---
    setupRow(wallpaperLabel, SettingsGuiText::wallpaper, wallpaperPathLabel, wallpaperBrowseBtn);
    wallpaperPathLabel.setText(pluginOf(ctx).wallpaperPath, juce::dontSendNotification);
    wallpaperPathLabel.setWantsKeyboardFocus(false);
    wallpaperBrowseBtn.setWantsKeyboardFocus(true);
    wallpaperBrowseBtn.setExplicitFocusOrder(++tabOrder);
    wallpaperBrowseBtn.onClick = [this] {
        editorOf(ctx).openFileChooser(
            SettingsGuiText::wallpaperChoose,
            "*.png;*.jpg;*.jpeg",
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) {
                    pluginOf(ctx).wallpaperPath = file.getFullPathName();
                    wallpaperPathLabel.setText(file.getFileName(), juce::dontSendNotification);
                    editorOf(ctx).loadWallpaperImage();
                }
            }
        );
    };
    
	wallpaperClearBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::wallpaperClear, .textColor = GuiColor::Button::CautionText, .bgColor = GuiColor::Button::CautionBg, .isReset = false });
    wallpaperClearBtn.setWantsKeyboardFocus(true);
    wallpaperClearBtn.setExplicitFocusOrder(++tabOrder);
    wallpaperClearBtn.onClick = [this] {
        pluginOf(ctx).wallpaperPath = "";
        wallpaperPathLabel.setText(Io::empty, juce::dontSendNotification);
        editorOf(ctx).loadWallpaperImage();
    };

    // --- Wallpaper Mode ---
    wallpaperModeSelector.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::wallpaperMode, .items = wpModeItems, .isReset = false });
    wallpaperModeSelector.setSelectedId(pluginOf(ctx).wallpaperMode + 1, juce::dontSendNotification);
    wallpaperModeSelector.setWantsKeyboardFocus(true);
    wallpaperModeSelector.setExplicitFocusOrder(++tabOrder);
    wallpaperModeSelector.onChange = [this] {
        pluginOf(ctx).wallpaperMode = wallpaperModeSelector.getSelectedId() - 1;
        editorOf(ctx).repaint(); // Editor全体の再描画を呼び出す
    };


    // --- ADPCM Dir ---
    // フォルダ設定はまとめて畳めるようにする。板は敷かないので、
    // 見出しの下に中身が続くだけの形になる。
    dirCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::dirCat, .enableChangeDetailVisible = true });

    // 大区分の開閉は、SETTINGS を作り直しても (言語の切り替え) 引き継ぐ (4.5.0)
    for (auto [cat, key] : std::initializer_list<std::pair<GuiCategoryLabel*, const char*>>{
        { &wallpaperMajorCat, "wallpaper" }, { &dirCat, "folders" }, { &displayMajorCat, "display" }, { &headroomMajorCat, "headroom" }, { &fmMajorCat, "fm" }, { &fpsMajorCat, "fps" }, { &browserMajorCat, "browser" }, { &stageMajorCat, "stage" }, { &wave3dMajorCat, "wave3d" } })
        cat->rememberDetailVisible(pluginOf(ctx).settingsOpenCategories, key);
    
    // 相対パスの基準。フォルダ設定の先頭に置く
    pathRoot.setupComponent(mainGroup.contentCanvas, tabOrder);

    setupFolderRow(sampleDirLabel, SettingsGuiText::Dir::sample, sampleDirPathLabel, sampleDirBrowseBtn);
    sampleDirPathLabel.setText(pluginOf(ctx).defaultSampleDir, juce::dontSendNotification);
    sampleDirPathLabel.setWantsKeyboardFocus(false);
    sampleDirBrowseBtn.setWantsKeyboardFocus(true);
    sampleDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    sampleDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::sampleChoose,
            pluginOf(ctx).defaultSampleDir.isEmpty() ? juce::File::getSpecialLocation(juce::File::userHomeDirectory) : juce::File(pluginOf(ctx).defaultSampleDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultSampleDir = file.getFullPathName();
                    pluginOf(ctx).lastSampleDirectory = file;
                    sampleDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
    };

    // --- Preset Dir ---
    setupFolderRow(presetDirLabel, SettingsGuiText::Dir::preset, presetDirPathLabel, presetDirBrowseBtn);
    presetDirPathLabel.setText(pluginOf(ctx).defaultPresetDir, juce::dontSendNotification);
    presetDirPathLabel.setWantsKeyboardFocus(false);

    presetDirBrowseBtn.setWantsKeyboardFocus(true);
    presetDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    presetDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::presetChoose,
            pluginOf(ctx).defaultPresetDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultPresetDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultPresetDir = file.getFullPathName();
                    presetDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);

                    editorOf(ctx).setPresetDir(file);
                    presetDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                    editorOf(ctx).scanPresets();
                }
            }
        );
    };

    // --- Wavetable Dir ---
    setupFolderRow(wavetableDirLabel, SettingsGuiText::Dir::wavetable, wavetableDirPathLabel, wavetableDirBrowseBtn);
    wavetableDirPathLabel.setText(pluginOf(ctx).defaultWavetableDir, juce::dontSendNotification);
    wavetableDirPathLabel.setWantsKeyboardFocus(false);

    wavetableDirBrowseBtn.setWantsKeyboardFocus(true);
    wavetableDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    wavetableDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::wavetableChoose,
            pluginOf(ctx).defaultWavetableDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultWavetableDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultWavetableDir = file.getFullPathName();
                    wavetableDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
    };

    // --- Fx Order Dir ---
    setupFolderRow(fxOrderDirLabel, SettingsGuiText::Dir::fxOrder, fxOrderDirPathLabel, fxOrderDirBrowseBtn);
    fxOrderDirPathLabel.setText(pluginOf(ctx).defaultFxOrderDir, juce::dontSendNotification);
    fxOrderDirPathLabel.setWantsKeyboardFocus(false);

    fxOrderDirBrowseBtn.setWantsKeyboardFocus(true);
    fxOrderDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    fxOrderDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::fxOrderChoose,
            pluginOf(ctx).defaultFxOrderDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultFxOrderDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultFxOrderDir = file.getFullPathName();
                    fxOrderDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Fx Param Dir ---
    setupFolderRow(fxParamDirLabel, SettingsGuiText::Dir::fxParam, fxParamDirPathLabel, fxParamDirBrowseBtn);
    fxParamDirPathLabel.setText(pluginOf(ctx).defaultFxParamDir, juce::dontSendNotification);
    fxParamDirPathLabel.setWantsKeyboardFocus(false);

    fxParamDirBrowseBtn.setWantsKeyboardFocus(true);
    fxParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    fxParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::fxParamChoose,
            pluginOf(ctx).defaultFxParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultFxParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultFxParamDir = file.getFullPathName();
                    fxParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Channel Param Dir ---
    setupFolderRow(channelParamDirLabel, SettingsGuiText::Dir::channelParam, channelParamDirPathLabel, channelParamDirBrowseBtn);
    channelParamDirPathLabel.setText(pluginOf(ctx).defaultChannelParamDir, juce::dontSendNotification);
    channelParamDirPathLabel.setWantsKeyboardFocus(false);

    channelParamDirBrowseBtn.setWantsKeyboardFocus(true);
    channelParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    channelParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::channelParamChoose,
            pluginOf(ctx).defaultChannelParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultChannelParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultChannelParamDir = file.getFullPathName();
                    channelParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Curve Param Dir ---
    setupFolderRow(curveParamDirLabel, SettingsGuiText::Dir::curveParam, curveParamDirPathLabel, curveParamDirBrowseBtn);
    curveParamDirPathLabel.setText(pluginOf(ctx).defaultCurveParamDir, juce::dontSendNotification);
    curveParamDirPathLabel.setWantsKeyboardFocus(false);

    curveParamDirBrowseBtn.setWantsKeyboardFocus(true);
    curveParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    curveParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::curveParamChoose,
            pluginOf(ctx).defaultCurveParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultCurveParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultCurveParamDir = file.getFullPathName();
                    curveParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- LFO Param Dir ---
    setupFolderRow(lfoParamDirLabel, SettingsGuiText::Dir::lfoParam, lfoParamDirPathLabel, lfoParamDirBrowseBtn);
    lfoParamDirPathLabel.setText(pluginOf(ctx).defaultLfoParamDir, juce::dontSendNotification);
    lfoParamDirPathLabel.setWantsKeyboardFocus(false);

    lfoParamDirBrowseBtn.setWantsKeyboardFocus(true);
    lfoParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    lfoParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::lfoParamChoose,
            pluginOf(ctx).defaultLfoParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultLfoParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultLfoParamDir = file.getFullPathName();
                    lfoParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Amp Env Param Dir ---
    setupFolderRow(ampEnvParamDirLabel, SettingsGuiText::Dir::ampEnvParam, ampEnvParamDirPathLabel, ampEnvParamDirBrowseBtn);
    ampEnvParamDirPathLabel.setText(pluginOf(ctx).defaultAmpEnvParamDir, juce::dontSendNotification);
    ampEnvParamDirPathLabel.setWantsKeyboardFocus(false);

    ampEnvParamDirBrowseBtn.setWantsKeyboardFocus(true);
    ampEnvParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    ampEnvParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::ampEnvParamChoose,
            pluginOf(ctx).defaultAmpEnvParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultAmpEnvParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultAmpEnvParamDir = file.getFullPathName();
                    ampEnvParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Pitch Env Param Dir ---
    setupFolderRow(pitchEnvParamDirLabel, SettingsGuiText::Dir::pitchEnvParam, pitchEnvParamDirPathLabel, pitchEnvParamDirBrowseBtn);
    pitchEnvParamDirPathLabel.setText(pluginOf(ctx).defaultPitchEnvParamDir, juce::dontSendNotification);
    pitchEnvParamDirPathLabel.setWantsKeyboardFocus(false);

    pitchEnvParamDirBrowseBtn.setWantsKeyboardFocus(true);
    pitchEnvParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    pitchEnvParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::pitchEnvParamChoose,
            pluginOf(ctx).defaultPitchEnvParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultPitchEnvParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultPitchEnvParamDir = file.getFullPathName();
                    pitchEnvParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- SSG SW Env Param Dir ---
    setupFolderRow(ssgSwEnvParamDirLabel, SettingsGuiText::Dir::ssgSwEnvParam, ssgSwEnvParamDirPathLabel, ssgSwEnvParamDirBrowseBtn);
    ssgSwEnvParamDirPathLabel.setText(pluginOf(ctx).defaultSsgSwEnvParamDir, juce::dontSendNotification);
    ssgSwEnvParamDirPathLabel.setWantsKeyboardFocus(false);

    ssgSwEnvParamDirBrowseBtn.setWantsKeyboardFocus(true);
    ssgSwEnvParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    ssgSwEnvParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::ssgSwEnvParamChoose,
            pluginOf(ctx).defaultSsgSwEnvParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultSsgSwEnvParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultSsgSwEnvParamDir = file.getFullPathName();
                    ssgSwEnvParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- SSG HW Env Param Dir ---
    setupFolderRow(ssgHwEnvParamDirLabel, SettingsGuiText::Dir::ssgHwEnvParam, ssgHwEnvParamDirPathLabel, ssgHwEnvParamDirBrowseBtn);
    ssgHwEnvParamDirPathLabel.setText(pluginOf(ctx).defaultSsgHwEnvParamDir, juce::dontSendNotification);
    ssgHwEnvParamDirPathLabel.setWantsKeyboardFocus(false);

    ssgHwEnvParamDirBrowseBtn.setWantsKeyboardFocus(true);
    ssgHwEnvParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    ssgHwEnvParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::ssgHwEnvParamChoose,
            pluginOf(ctx).defaultSsgHwEnvParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultSsgHwEnvParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultSsgHwEnvParamDir = file.getFullPathName();
                    ssgHwEnvParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Detune Param Dir ---
    setupFolderRow(detuneParamDirLabel, SettingsGuiText::Dir::detuneParam, detuneParamDirPathLabel, detuneParamDirBrowseBtn);
    detuneParamDirPathLabel.setText(pluginOf(ctx).defaultDetuneParamDir, juce::dontSendNotification);
    detuneParamDirPathLabel.setWantsKeyboardFocus(false);

    detuneParamDirBrowseBtn.setWantsKeyboardFocus(true);
    detuneParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    detuneParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::detuneParamChoose,
            pluginOf(ctx).defaultDetuneParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultDetuneParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultDetuneParamDir = file.getFullPathName();
                    detuneParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Unison Param Dir ---
    setupFolderRow(unisonParamDirLabel, SettingsGuiText::Dir::unisonParam, unisonParamDirPathLabel, unisonParamDirBrowseBtn);
    unisonParamDirPathLabel.setText(pluginOf(ctx).defaultUnisonParamDir, juce::dontSendNotification);
    unisonParamDirPathLabel.setWantsKeyboardFocus(false);

    unisonParamDirBrowseBtn.setWantsKeyboardFocus(true);
    unisonParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    unisonParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::unisonParamChoose,
            pluginOf(ctx).defaultUnisonParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultUnisonParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultUnisonParamDir = file.getFullPathName();
                    unisonParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- MIDI Param Dir (4.5.0) ---
    setupFolderRow(midiParamDirLabel, SettingsGuiText::Dir::midiParam, midiParamDirPathLabel, midiParamDirBrowseBtn);
    midiParamDirPathLabel.setText(pluginOf(ctx).defaultMidiParamDir, juce::dontSendNotification);
    midiParamDirPathLabel.setWantsKeyboardFocus(false);

    midiParamDirBrowseBtn.setWantsKeyboardFocus(true);
    midiParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    midiParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::midiParamChoose,
            pluginOf(ctx).defaultMidiParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultMidiParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultMidiParamDir = file.getFullPathName();
                    midiParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Quality Param Dir ---
    setupFolderRow(qualityParamDirLabel, SettingsGuiText::Dir::qualityParam, qualityParamDirPathLabel, qualityParamDirBrowseBtn);
    qualityParamDirPathLabel.setText(pluginOf(ctx).defaultQualityParamDir, juce::dontSendNotification);
    qualityParamDirPathLabel.setWantsKeyboardFocus(false);

    qualityParamDirBrowseBtn.setWantsKeyboardFocus(true);
    qualityParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    qualityParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::qualityParamChoose,
            pluginOf(ctx).defaultQualityParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultQualityParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultQualityParamDir = file.getFullPathName();
                    qualityParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- PCM Play Param Dir ---
    setupFolderRow(pcmPlayParamDirLabel, SettingsGuiText::Dir::pcmPlayParam, pcmPlayParamDirPathLabel, pcmPlayParamDirBrowseBtn);
    pcmPlayParamDirPathLabel.setText(pluginOf(ctx).defaultPcmPlayParamDir, juce::dontSendNotification);
    pcmPlayParamDirPathLabel.setWantsKeyboardFocus(false);

    pcmPlayParamDirBrowseBtn.setWantsKeyboardFocus(true);
    pcmPlayParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    pcmPlayParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::pcmPlayParamChoose,
            pluginOf(ctx).defaultPcmPlayParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultPcmPlayParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultPcmPlayParamDir = file.getFullPathName();
                    pcmPlayParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Color Setting Dir ---
    setupFolderRow(colorSettingDirLabel, SettingsGuiText::Dir::colorSetting, colorSettingDirPathLabel, colorSettingDirBrowseBtn);
    colorSettingDirPathLabel.setText(pluginOf(ctx).defaultColorSettingDir, juce::dontSendNotification);
    colorSettingDirPathLabel.setWantsKeyboardFocus(false);

    colorSettingDirBrowseBtn.setWantsKeyboardFocus(true);
    colorSettingDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    colorSettingDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::colorSettingChoose,
            pluginOf(ctx).defaultColorSettingDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultColorSettingDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultColorSettingDir = file.getFullPathName();
                    colorSettingDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- Tone / Noise Param Dir ---
    setupFolderRow(toneNoiseParamDirLabel, SettingsGuiText::Dir::toneNoiseParam, toneNoiseParamDirPathLabel, toneNoiseParamDirBrowseBtn);
    toneNoiseParamDirPathLabel.setText(pluginOf(ctx).defaultToneNoiseParamDir, juce::dontSendNotification);
    toneNoiseParamDirPathLabel.setWantsKeyboardFocus(false);

    toneNoiseParamDirBrowseBtn.setWantsKeyboardFocus(true);
    toneNoiseParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    toneNoiseParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::toneNoiseParamChoose,
            pluginOf(ctx).defaultToneNoiseParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultToneNoiseParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultToneNoiseParamDir = file.getFullPathName();
                    toneNoiseParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- WT MOD Param Dir ---
    setupFolderRow(wtModParamDirLabel, SettingsGuiText::Dir::wtModParam, wtModParamDirPathLabel, wtModParamDirBrowseBtn);
    wtModParamDirPathLabel.setText(pluginOf(ctx).defaultWtModParamDir, juce::dontSendNotification);
    wtModParamDirPathLabel.setWantsKeyboardFocus(false);

    wtModParamDirBrowseBtn.setWantsKeyboardFocus(true);
    wtModParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    wtModParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::wtModParamChoose,
            pluginOf(ctx).defaultWtModParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultWtModParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultWtModParamDir = file.getFullPathName();
                    wtModParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };

    // --- ALG MATRIX Param Dir (ALG/FB のファイル, 4.5.0) ---
    setupFolderRow(algMatrixParamDirLabel, SettingsGuiText::Dir::algMatrixParam, algMatrixParamDirPathLabel, algMatrixParamDirBrowseBtn);
    algMatrixParamDirPathLabel.setText(pluginOf(ctx).defaultAlgMatrixParamDir, juce::dontSendNotification);
    algMatrixParamDirPathLabel.setWantsKeyboardFocus(false);

    algMatrixParamDirBrowseBtn.setWantsKeyboardFocus(true);
    algMatrixParamDirBrowseBtn.setExplicitFocusOrder(++tabOrder);
    algMatrixParamDirBrowseBtn.onClick = [this] {
        editorOf(ctx).openFolderChooser(
            SettingsGuiText::Dir::algMatrixParamChoose,
            pluginOf(ctx).defaultAlgMatrixParamDir.isEmpty() ? pluginOf(ctx).getPluginDirectory() : juce::File(pluginOf(ctx).defaultAlgMatrixParamDir),
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.isDirectory()) {
                    pluginOf(ctx).defaultAlgMatrixParamDir = file.getFullPathName();
                    algMatrixParamDirPathLabel.setText(file.getFullPathName(), juce::dontSendNotification);
                }
            }
        );
        };



    // --- 簡易表示モード ---
    // 区分を隠すだけの切り替え。音には影響しない。
    // 切り替えたら画面を組み直して、その場で反映する。
    simpleViewToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::simpleView, .font = toggleFont, .isReset = false });
    simpleViewToggle.setToggleState(pluginOf(ctx).simpleView, juce::dontSendNotification);
    simpleViewToggle.setWantsKeyboardFocus(true);
    simpleViewToggle.setExplicitFocusOrder(++tabOrder);
    simpleViewToggle.onClick = [this] {
        pluginOf(ctx).simpleView = simpleViewToggle.getToggleState();

        bypassHiddenBtn.setEnabled(pluginOf(ctx).simpleView);

        editorOf(ctx).resized();
        };

    // 隠れている区分をまとめて切る。簡易表示モードのときだけ押せる。
    bypassHiddenBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::bypassHidden, .isReset = false });
    bypassHiddenBtn.setWantsKeyboardFocus(true);
    bypassHiddenBtn.setExplicitFocusOrder(++tabOrder);
    bypassHiddenBtn.setEnabled(pluginOf(ctx).simpleView);
    bypassHiddenBtn.onClick = [this] {
        editorOf(ctx).bypassHiddenCategories();
        };

    simpleViewCat.setupCategory({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::simpleViewCat, .enableChangeDetailVisible = true }, GuiColor::Category::SettingsBg);

    // 隠す対象のうち、出したままにするものを選ぶ。
    // 入れておくと簡易表示モードでもその区分が残る。
    for (int i = 0; i < SimpleView::Size; ++i)
    {
        auto& toggle = simpleViewShowToggles[(size_t)i];

        toggle.setup({ .parent = mainGroup.contentCanvas,
            .title = SettingsGuiText::showItem.get().replace("%s", SimpleView::items()[(size_t)i].title),
            .font = toggleFont, .isReset = false });
        toggle.setToggleState(pluginOf(ctx).simpleViewShow[(size_t)i], juce::dontSendNotification);
        toggle.setWantsKeyboardFocus(true);
        toggle.setExplicitFocusOrder(++tabOrder);
        toggle.onClick = [this, i] {
            pluginOf(ctx).simpleViewShow[(size_t)i] = simpleViewShowToggles[(size_t)i].getToggleState();

            editorOf(ctx).resized();
            };
    }


    // --- トグルボタンの並べ方 ---
    // 画面じゅうのトグルを、中央寄せ (従来) か左寄せかで描き分ける。
    // 置き場所は変えないので、切り替えたら描き直すだけでよい。
    std::vector<SelectItem> toggleAlignItems = {
        {.name = SettingsGuiText::toggleAlignCentred, .value = ToggleAlign::Centred + 1 },
        {.name = SettingsGuiText::toggleAlignLeft,   .value = ToggleAlign::Left + 1 },
    };

    toggleAlignSelector.setup({
        .parent = mainGroup.contentCanvas,
        .id = "",
        .title = SettingsGuiText::toggleAlign,
        .items = toggleAlignItems,
        .isReset = false
        });
    toggleAlignSelector.setSelectedId(pluginOf(ctx).toggleAlign + 1, juce::dontSendNotification);
    toggleAlignSelector.setWantsKeyboardFocus(true);
    toggleAlignSelector.setExplicitFocusOrder(++tabOrder);
    toggleAlignSelector.onChange = [this] {
        pluginOf(ctx).toggleAlign = toggleAlignSelector.getSelectedItemIndex();

        editorOf(ctx).repaint();
        };


    // --- Toggle Tooltip Visible Toggle Button ---
    tooltipToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::showTooltips, .font = toggleFont, .isReset = false });
    tooltipToggle.setToggleState(pluginOf(ctx).showTooltips, juce::dontSendNotification);
    tooltipToggle.setWantsKeyboardFocus(true);
    tooltipToggle.setExplicitFocusOrder(++tabOrder);
    tooltipToggle.onClick = [this] {
        bool newState = tooltipToggle.getToggleState();
        pluginOf(ctx).showTooltips = newState;
        editorOf(ctx).setTooltipState(newState); // 即座に反映
        };


    useHeadroomToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::useHeadroom, .font = toggleFont, .isReset = false });
    useHeadroomToggle.setToggleState(pluginOf(ctx).useHeadroom, juce::dontSendNotification);
    useHeadroomToggle.setWantsKeyboardFocus(true);
    useHeadroomToggle.setExplicitFocusOrder(++tabOrder);
    useHeadroomToggle.onClick = [this] {
        bool state = useHeadroomToggle.getToggleState();
        pluginOf(ctx).useHeadroom = state;
        headroomGainSlider.setEnabledWithLabel(state); // OFFならスライダーも無効化
        };

    // --- Headroom Gain Slider---
    headroomGainSlider.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::headroomGain, .isReset = false });
    headroomGainSlider.setWantsKeyboardFocus(true);
    headroomGainSlider.setExplicitFocusOrder(++tabOrder);
    headroomGainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    headroomGainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    headroomGainSlider.setRange(0.0, 1.0, 0.01); // 0.0 ~ 1.0
    // プロセッサの値で初期化
    headroomGainSlider.setValue(pluginOf(ctx).headroomGain, juce::dontSendNotification);
    headroomGainSlider.setEnabledWithLabel(pluginOf(ctx).useHeadroom);

    headroomGainSlider.onValueChange = [this] {
        pluginOf(ctx).headroomGain = (float)headroomGainSlider.getValue();
        };


    // MUL/DET・FIX を鳴らしている最中にも反映するか。切っていれば、
    // 押したときの値のまま鳴らす (3.6.1 までと同じ)。
    liveDetuneToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::liveDetune, .font = toggleFont, .isReset = false });
    liveDetuneToggle.setToggleState(pluginOf(ctx).liveDetune, juce::dontSendNotification);
    liveDetuneToggle.setWantsKeyboardFocus(true);
    liveDetuneToggle.setExplicitFocusOrder(++tabOrder);
    liveDetuneToggle.onClick = [this] {
        pluginOf(ctx).liveDetune = liveDetuneToggle.getToggleState();
        };

    // 声を CPU スレッドで分けて鳴らす (4.5.0)。既定は切。切っているあいだはスレッド数を選べない
    {
        auto& plugin = pluginOf(ctx);

        voiceThreadsToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::voiceThreads, .font = toggleFont, .isReset = false });
        voiceThreadsToggle.setToggleState(plugin.voiceThreadsSetting.use, juce::dontSendNotification);
        voiceThreadsToggle.setTooltip(SettingsGuiText::voiceThreadsTooltip);
        voiceThreadsToggle.setWantsKeyboardFocus(true);
        voiceThreadsToggle.setExplicitFocusOrder(++tabOrder);

        std::vector<SelectItem> items;
        const int limit = VoiceThreadsSetting::countLimit(VoiceThreads::hardwareThreads());

        for (int n = std::min(2, limit); n <= limit; ++n) items.push_back({ .name = juce::String(n), .value = n });

        voiceThreadsSelector.setup({ .parent = mainGroup.contentCanvas, .id = "", .title = SettingsGuiText::voiceThreadsCount, .items = items, .isReset = false });
        voiceThreadsSelector.setSelectedId(plugin.voiceThreadsSetting.count, juce::dontSendNotification);
        voiceThreadsSelector.setTooltip(SettingsGuiText::voiceThreadsTooltip);
        voiceThreadsSelector.label.setTooltip(SettingsGuiText::voiceThreadsTooltip);
        voiceThreadsSelector.setWantsKeyboardFocus(true);
        voiceThreadsSelector.setExplicitFocusOrder(++tabOrder);
        voiceThreadsSelector.setEnabledWithLabel(plugin.voiceThreadsSetting.use);

        voiceThreadsToggle.onClick = [this] {
            auto& p = pluginOf(ctx);

            p.voiceThreadsSetting.use = voiceThreadsToggle.getToggleState();
            voiceThreadsSelector.setEnabledWithLabel(p.voiceThreadsSetting.use);
            p.syncVoiceThreads();
            };
        voiceThreadsSelector.onChange = [this] {
            auto& p = pluginOf(ctx);

            p.voiceThreadsSetting.count = voiceThreadsSelector.getSelectedId();
            p.syncVoiceThreads();
            };
    }


    // FM のレジスタの AR / DR / SR / RR / SL / TL を、98 の N88-BASIC(86) と
    // 同じ向きで見せる。見た目だけで、パラメータの値は変わらない。
    fmN88Toggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::fmN88Display, .font = toggleFont, .isReset = false });
    fmN88Toggle.setToggleState(pluginOf(ctx).fmN88Display, juce::dontSendNotification);
    fmN88Toggle.setWantsKeyboardFocus(true);
    fmN88Toggle.setExplicitFocusOrder(++tabOrder);
    fmN88Toggle.onClick = [this] {
        pluginOf(ctx).fmN88Display = fmN88Toggle.getToggleState();

        if (auto* editor = dynamic_cast<juce::Component*>(&ctx.editor)) GuiSlider::refreshN88Display(*editor);
        };


    // FM のレート (RR 0・1 と実効レート 60 以上) と DT / DT1 を実機の値にする (4.5.0)。
    // 鳴りが変わるので既定は切。次に鍵を押したときから効く
    fmHwToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::fmHwValues, .font = toggleFont, .isReset = false });
    fmHwToggle.setTooltip(SettingsGuiText::fmHwValuesTooltip);
    fmHwToggle.setToggleState(pluginOf(ctx).fmHwValues, juce::dontSendNotification);
    fmHwToggle.setWantsKeyboardFocus(true);
    fmHwToggle.setExplicitFocusOrder(++tabOrder);
    fmHwToggle.onClick = [this] { pluginOf(ctx).fmHwValues = fmHwToggle.getToggleState(); };
    initOpzx7Load(tabOrder);


    // グラフの、鳴っている位置を動かして見せるか (4.3.0)。見た目だけで、音は変わらない。
    // 動かすときの速さ (FPS) も選ぶ。切っているあいだは速さを選べない
    auto setupLive = [&](GuiToggleButton& toggle, GuiComboBox& selector, const I18n::Text& title, bool& live, int& fps) {
        toggle.setup({ .parent = mainGroup.contentCanvas, .title = title, .font = toggleFont, .isReset = false });
        toggle.setToggleState(live, juce::dontSendNotification);
        toggle.setWantsKeyboardFocus(true);
        toggle.setExplicitFocusOrder(++tabOrder);

        std::vector<SelectItem> items;

        for (int f : LiveGraph::fpsChoices) items.push_back({ .name = juce::String(f) + " FPS", .value = f });

        selector.setup({ .parent = mainGroup.contentCanvas, .id = "", .title = SettingsGuiText::liveGraphFps, .items = items, .isReset = false });
        selector.setSelectedId(LiveGraph::clampFps(fps), juce::dontSendNotification);
        selector.setWantsKeyboardFocus(true);
        selector.setExplicitFocusOrder(++tabOrder);
        selector.setEnabledWithLabel(live);

        toggle.onClick = [&toggle, &selector, &live] {
            live = toggle.getToggleState();
            selector.setEnabledWithLabel(live);
            };
        selector.onChange = [&selector, &fps] { fps = selector.getSelectedId(); };
        };

    setupLive(tapLiveToggle, tapLiveFpsSelector, SettingsGuiText::tapLiveGraph, pluginOf(ctx).tapLiveGraph, pluginOf(ctx).tapLiveFps);
    setupLive(paramEnvLiveToggle, paramEnvLiveFpsSelector, SettingsGuiText::paramEnvLiveGraph, pluginOf(ctx).paramEnvLiveGraph, pluginOf(ctx).paramEnvLiveFps);
    setupLive(envLiveToggle, envLiveFpsSelector, SettingsGuiText::envLiveGraph, pluginOf(ctx).envLiveGraph, pluginOf(ctx).envLiveFps);


    // レベルメーター (4.4.0)。壁紙と UI のあいだに出す。見た目だけで、音は変わらない。
    // 切っているあいだは、ほかの項目を選べない
    {
        auto& plugin = pluginOf(ctx);

        levelMeterToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::levelMeter, .font = toggleFont, .isReset = false });
        levelMeterToggle.setToggleState(plugin.levelMeterShow, juce::dontSendNotification);
        levelMeterToggle.setWantsKeyboardFocus(true);
        levelMeterToggle.setExplicitFocusOrder(++tabOrder);

        std::vector<SelectItem> fpsItems;

        for (int f : LiveGraph::fpsChoices) fpsItems.push_back({ .name = juce::String(f) + " FPS", .value = f });

        levelMeterFpsSelector.setup({ .parent = mainGroup.contentCanvas, .id = "", .title = SettingsGuiText::liveGraphFps, .items = fpsItems, .isReset = false });
        levelMeterFpsSelector.setSelectedId(LiveGraph::clampFps(plugin.levelMeterFps), juce::dontSendNotification);
        levelMeterFpsSelector.setWantsKeyboardFocus(true);
        levelMeterFpsSelector.setExplicitFocusOrder(++tabOrder);
        levelMeterFpsSelector.onChange = [this] { pluginOf(ctx).levelMeterFps = levelMeterFpsSelector.getSelectedId(); };

        // 番号は 1 から (0 は「選んでいない」になる)
        std::vector<SelectItem> styleItems;

        for (int i = 0; i < GuiLevelMeter::styleCount; ++i) styleItems.push_back({ .name = GuiLevelMeter::styleName(i), .value = i + 1 });

        levelMeterStyleSelector.setup({ .parent = mainGroup.contentCanvas, .id = "", .title = SettingsGuiText::levelMeterStyle, .items = styleItems, .isReset = false });
        levelMeterStyleSelector.setSelectedId(GuiLevelMeter::clampStyle(plugin.levelMeterStyle) + 1, juce::dontSendNotification);
        levelMeterStyleSelector.setWantsKeyboardFocus(true);
        levelMeterStyleSelector.setExplicitFocusOrder(++tabOrder);
        levelMeterStyleSelector.onChange = [this] { pluginOf(ctx).levelMeterStyle = levelMeterStyleSelector.getSelectedId() - 1; };

        std::vector<SelectItem> bandItems;

        for (int b : GuiLevelMeter::bandChoices) bandItems.push_back({ .name = juce::String(b), .value = b });

        levelMeterBandsSelector.setup({ .parent = mainGroup.contentCanvas, .id = "", .title = SettingsGuiText::levelMeterBands, .items = bandItems, .isReset = false });
        levelMeterBandsSelector.setSelectedId(GuiLevelMeter::clampBands(plugin.levelMeterBands), juce::dontSendNotification);
        levelMeterBandsSelector.setWantsKeyboardFocus(true);
        levelMeterBandsSelector.setExplicitFocusOrder(++tabOrder);
        levelMeterBandsSelector.onChange = [this] { pluginOf(ctx).levelMeterBands = levelMeterBandsSelector.getSelectedId(); };

        levelMeterPeakHoldToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::levelMeterPeakHold, .font = toggleFont, .isReset = false });
        levelMeterPeakHoldToggle.setToggleState(plugin.levelMeterPeakHold, juce::dontSendNotification);
        levelMeterPeakHoldToggle.setWantsKeyboardFocus(true);
        levelMeterPeakHoldToggle.setExplicitFocusOrder(++tabOrder);
        levelMeterPeakHoldToggle.onClick = [this] { pluginOf(ctx).levelMeterPeakHold = levelMeterPeakHoldToggle.getToggleState(); };

        levelMeterToggle.onClick = [this] {
            pluginOf(ctx).levelMeterShow = levelMeterToggle.getToggleState();
            enableLevelMeterRow();
            };

        enableLevelMeterRow();
    }


    // 生成過程プレビューの自動生成 (4.4.1)。切っているあいだは待ち時間を選べない
    stageAutoToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::stageAutoGenerate, .font = toggleFont, .isReset = false });
    stageAutoToggle.setToggleState(pluginOf(ctx).stageAutoGenerate, juce::dontSendNotification);
    stageAutoToggle.setWantsKeyboardFocus(true);
    stageAutoToggle.setExplicitFocusOrder(++tabOrder);
    stageAutoToggle.onClick = [this] {
        pluginOf(ctx).stageAutoGenerate = stageAutoToggle.getToggleState();
        stageAutoIntervalSlider.setEnabledWithLabel(pluginOf(ctx).stageAutoGenerate);
        };

    stageAutoIntervalSlider.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::stageAutoInterval, .isReset = false });
    stageAutoIntervalSlider.setWantsKeyboardFocus(true);
    stageAutoIntervalSlider.setExplicitFocusOrder(++tabOrder);
    stageAutoIntervalSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    stageAutoIntervalSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 60, 20);
    stageAutoIntervalSlider.setRange(GuiProcessorHost::stageAutoIntervalMin, GuiProcessorHost::stageAutoIntervalMax, 0.1); // 0.1 〜 5.0 秒
    stageAutoIntervalSlider.setNumDecimalPlacesToDisplay(1);
    stageAutoIntervalSlider.setTextValueSuffix(SettingsGuiText::stageAutoIntervalUnit);
    stageAutoIntervalSlider.setValue(pluginOf(ctx).stageAutoInterval, juce::dontSendNotification);
    stageAutoIntervalSlider.setEnabledWithLabel(pluginOf(ctx).stageAutoGenerate);
    stageAutoIntervalSlider.onValueChange = [this] {
        pluginOf(ctx).stageAutoInterval = (float)stageAutoIntervalSlider.getValue();
        };

    // ファイルブラウザーのプレビューの自動生成 (4.4.1)。既定は切
    browserAutoToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::browserAutoGenerate, .font = toggleFont, .isReset = false });
    browserAutoToggle.setToggleState(pluginOf(ctx).browserAutoGenerate, juce::dontSendNotification);
    browserAutoToggle.setWantsKeyboardFocus(true);
    browserAutoToggle.setExplicitFocusOrder(++tabOrder);
    browserAutoToggle.onClick = [this] { pluginOf(ctx).browserAutoGenerate = browserAutoToggle.getToggleState(); };

    // 生成過程プレビューの窓を必ず最前面にする (4.4.1)。既定は切。開いている窓にもすぐ当たる
    stageOnTopToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::stageAlwaysOnTop, .font = toggleFont, .isReset = false });
    stageOnTopToggle.setToggleState(pluginOf(ctx).stageAlwaysOnTop, juce::dontSendNotification);
    stageOnTopToggle.setWantsKeyboardFocus(true);
    stageOnTopToggle.setExplicitFocusOrder(++tabOrder);
    stageOnTopToggle.onClick = [this] { pluginOf(ctx).stageAlwaysOnTop = stageOnTopToggle.getToggleState(); };

    // 生成過程プレビューを作り終えたらすぐに再生する (4.5.0)。既定は入
    stageAutoPlayToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::stageAutoPlay, .font = toggleFont, .isReset = false });
    stageAutoPlayToggle.setToggleState(pluginOf(ctx).stageAutoPlay, juce::dontSendNotification);
    stageAutoPlayToggle.setWantsKeyboardFocus(true);
    stageAutoPlayToggle.setExplicitFocusOrder(++tabOrder);
    stageAutoPlayToggle.onClick = [this] { pluginOf(ctx).stageAutoPlay = stageAutoPlayToggle.getToggleState(); };

    // 生成過程プレビューの窓の壁紙 (4.5.0)。開いている窓には、窓の側が次の描き直しで当てる
    setupRow(stageWallpaperLabel, SettingsGuiText::stageWallpaper, stageWallpaperPathLabel, stageWallpaperBrowseBtn);
    stageWallpaperPathLabel.setText(pluginOf(ctx).stageWallpaperPath.isEmpty()
        ? Io::empty : juce::File(pluginOf(ctx).stageWallpaperPath).getFileName(), juce::dontSendNotification);
    stageWallpaperPathLabel.setWantsKeyboardFocus(false);
    stageWallpaperBrowseBtn.setWantsKeyboardFocus(true);
    stageWallpaperBrowseBtn.setExplicitFocusOrder(++tabOrder);
    stageWallpaperBrowseBtn.onClick = [this] {
        editorOf(ctx).openFileChooser(
            SettingsGuiText::stageWallpaperChoose,
            "*.png;*.jpg;*.jpeg",
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) {
                    pluginOf(ctx).stageWallpaperPath = file.getFullPathName();
                    stageWallpaperPathLabel.setText(file.getFileName(), juce::dontSendNotification);
                }
            }
        );
    };

    stageWallpaperClearBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::wallpaperClear, .textColor = GuiColor::Button::CautionText, .bgColor = GuiColor::Button::CautionBg, .isReset = false });
    stageWallpaperClearBtn.setWantsKeyboardFocus(true);
    stageWallpaperClearBtn.setExplicitFocusOrder(++tabOrder);
    stageWallpaperClearBtn.onClick = [this] {
        pluginOf(ctx).stageWallpaperPath = "";
        stageWallpaperPathLabel.setText(Io::empty, juce::dontSendNotification);
    };

    stageWallpaperModeSelector.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::stageWallpaperMode, .items = wpModeItems, .isReset = false });
    stageWallpaperModeSelector.setSelectedId(pluginOf(ctx).stageWallpaperMode + 1, juce::dontSendNotification);
    stageWallpaperModeSelector.setWantsKeyboardFocus(true);
    stageWallpaperModeSelector.setExplicitFocusOrder(++tabOrder);
    stageWallpaperModeSelector.onChange = [this] {
        pluginOf(ctx).stageWallpaperMode = stageWallpaperModeSelector.getSelectedId() - 1;
    };

    // 3D 波形表示の窓の壁紙 (4.5.0)。開いている窓には、窓の側が次の描き直しで当てる
    setupRow(wave3dWallpaperLabel, SettingsGuiText::wave3dWallpaper, wave3dWallpaperPathLabel, wave3dWallpaperBrowseBtn);
    wave3dWallpaperPathLabel.setText(pluginOf(ctx).wave3dWallpaperPath.isEmpty()
        ? Io::empty : juce::File(pluginOf(ctx).wave3dWallpaperPath).getFileName(), juce::dontSendNotification);
    wave3dWallpaperPathLabel.setWantsKeyboardFocus(false);
    wave3dWallpaperBrowseBtn.setWantsKeyboardFocus(true);
    wave3dWallpaperBrowseBtn.setExplicitFocusOrder(++tabOrder);
    wave3dWallpaperBrowseBtn.onClick = [this] {
        editorOf(ctx).openFileChooser(
            SettingsGuiText::wave3dWallpaperChoose,
            "*.png;*.jpg;*.jpeg",
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) {
                    pluginOf(ctx).wave3dWallpaperPath = file.getFullPathName();
                    wave3dWallpaperPathLabel.setText(file.getFileName(), juce::dontSendNotification);
                }
            }
        );
    };

    wave3dWallpaperClearBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::wallpaperClear, .textColor = GuiColor::Button::CautionText, .bgColor = GuiColor::Button::CautionBg, .isReset = false });
    wave3dWallpaperClearBtn.setWantsKeyboardFocus(true);
    wave3dWallpaperClearBtn.setExplicitFocusOrder(++tabOrder);
    wave3dWallpaperClearBtn.onClick = [this] {
        pluginOf(ctx).wave3dWallpaperPath = "";
        wave3dWallpaperPathLabel.setText(Io::empty, juce::dontSendNotification);
    };

    wave3dWallpaperModeSelector.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::wave3dWallpaperMode, .items = wpModeItems, .isReset = false });
    wave3dWallpaperModeSelector.setSelectedId(pluginOf(ctx).wave3dWallpaperMode + 1, juce::dontSendNotification);
    wave3dWallpaperModeSelector.setWantsKeyboardFocus(true);
    wave3dWallpaperModeSelector.setExplicitFocusOrder(++tabOrder);
    wave3dWallpaperModeSelector.onChange = [this] {
        pluginOf(ctx).wave3dWallpaperMode = wave3dWallpaperModeSelector.getSelectedId() - 1;
    };


    virtualMidiKeyboardToggle.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::showVirtualKeyboard, .font = toggleFont , .isReset = false });
    virtualMidiKeyboardToggle.setWantsKeyboardFocus(true);
    virtualMidiKeyboardToggle.setExplicitFocusOrder(++tabOrder);
    virtualMidiKeyboardToggle.setToggleState(pluginOf(ctx).showVirtualKeyboard, juce::dontSendNotification);
    virtualMidiKeyboardToggle.onClick = [this] {
        pluginOf(ctx).showVirtualKeyboard = !pluginOf(ctx).showVirtualKeyboard;

        editorOf(ctx).updateKeyboardVisibility();
        };

    separator6.setupComponent(mainGroup.contentCanvas);

    // --- Save Preference Button ---
    saveSettingsBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::saveSettings, .isReset = false });
    saveSettingsBtn.setWantsKeyboardFocus(true);
    saveSettingsBtn.setExplicitFocusOrder(++tabOrder);
    saveSettingsBtn.onClick = [this] {
        editorOf(ctx).openWriteFileChooser(
            SettingsGuiText::chooseSettingsFile,
            pluginOf(ctx).getStartupSettingsFileToWrite(),
            SettingsValue::File::glob,
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file != juce::File()) {
                    pluginOf(ctx).saveEnvironment(file);
                }
            }
        );
        };

    // --- Load Preference Button ---
    loadSettingsBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::loadSettings, .isReset = false });
    loadSettingsBtn.setWantsKeyboardFocus(true);
    loadSettingsBtn.setExplicitFocusOrder(++tabOrder);
    loadSettingsBtn.onClick = [this] {
        editorOf(ctx).openFileChooser(
            SettingsGuiText::chooseSettingsFile,
            pluginOf(ctx).getPluginDirectory(),
            SettingsValue::File::glob,
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) {
                    pluginOf(ctx).loadEnvironment(file);

                    // 反映は 1 か所へ寄せる。ここに並べ直していたため、
                    // 足した項目が読み込みのときだけ画面に出なかった。
                    setSettings();

                    // 読んだ値を画面へ効かせる。簡易表示モードは組み直さないと出てこない。
                    editorOf(ctx).setTooltipState(pluginOf(ctx).showTooltips);
                    editorOf(ctx).updateKeyboardVisibility();
                    editorOf(ctx).resized();

                    // 壁紙再描画
                    editorOf(ctx).loadWallpaperImage();

                    // プリセットリスト更新
                    if (juce::File(pluginOf(ctx).defaultPresetDir).isDirectory()) {
                        editorOf(ctx).setPresetDir(juce::File(pluginOf(ctx).defaultPresetDir));
                        editorOf(ctx).updatePresetPath();
                        editorOf(ctx).scanPresets(); // リスト更新関数を呼ぶ
                    }

                    // UIスケール反映
                    editorOf(ctx).updateUiScale(getUiScale(pluginOf(ctx).uiScaleIndex));
                }
            }

        );
        };

    saveStartupSettingsBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::saveStartup, .textColor = GuiColor::SettingsTab::ButtonText, .bgColor = GuiColor::Settings::SaveAsDefaultBtnBg, .isReset = false });
    saveStartupSettingsBtn.setWantsKeyboardFocus(true);
    saveStartupSettingsBtn.setExplicitFocusOrder(++tabOrder);
    saveStartupSettingsBtn.onClick = [this]
        {
            // 保存は 1 か所へ寄せる。ここで項目を並べ直していたため、
            // 足した項目が標準設定にだけ入らないことが起きていた。
            auto file = pluginOf(ctx).getStartupSettingsFileToWrite();

            if (pluginOf(ctx).saveEnvironment(file))
            {
                // OS 標準のダイアログはテーマの色が当たらないので、
                // 他と同じ AlertWindow で出す。
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::InfoIcon,
                    SettingsGuiText::saveStartupOkTitle,
                    // 場所と名前を分けて出す。ダイアログの本文は折り返らないので、
                    // 長いパスを 1 行で置くと末尾が見切れる。
                    SettingsGuiText::saveStartupOkBody.get() + "\n\n"
                    + SettingsGuiText::dialogPlace.get() + file.getParentDirectory().getFullPathName() + "\n"
                    + SettingsGuiText::dialogFileName.get() + file.getFileName(),
                    juce::String(),
                    this
                );
            }
            else
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::WarningIcon,
                    SettingsGuiText::saveStartupNgTitle,
                    SettingsGuiText::saveStartupNgBody.get() + "\n\n"
                    + SettingsGuiText::dialogPlace.get() + file.getParentDirectory().getFullPathName() + "\n"
                    + SettingsGuiText::dialogFileName.get() + file.getFileName(),
                    juce::String(),
                    this
                );
            }
        };

    separator7.setupComponent(mainGroup.contentCanvas);

    // --- Clear Undo/Redo History Button ---
    clearUndoHistoryBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::clearUndoHistory, .textColor = GuiColor::SettingsTab::ButtonText, .bgColor = GuiColor::SettingsTab::ClearUndoBg, .isReset = false});
    clearUndoHistoryBtn.setWantsKeyboardFocus(true);
    clearUndoHistoryBtn.setExplicitFocusOrder(++tabOrder);
    clearUndoHistoryBtn.onClick = [this] {
        pluginOf(ctx).undoManager.clearUndoHistory();
        };

    separator8.setupComponent(mainGroup.contentCanvas);

    // --- Clear All Wave Previews ---
    clearWavePreviewsBtn.setup({ .parent = mainGroup.contentCanvas, .title = SettingsGuiText::clearWavePreviews, .textColor = GuiColor::GenWave::DeleteText, .bgColor = GuiColor::GenWave::DeleteBg, .isReset = false });
    clearWavePreviewsBtn.setWantsKeyboardFocus(true);
    clearWavePreviewsBtn.setExplicitFocusOrder(++tabOrder);
    clearWavePreviewsBtn.onClick = [this] { clearWavePreviews(); };
}

// 作り置きした波形プレビューをまとめて捨てる。
//
// 消すのは自前の置き場の中だけで、ほかのファイルには触らない。
// 作り直せるものなので、消したあとは各画面の生成ボタンで作り直せる。
void GuiSettings::clearWavePreviews()
{
    const auto dir = GenWaveRender::cacheDirectory(pluginOf(ctx));
    const auto files = dir.findChildFiles(juce::File::findFiles, false,
        "*" + GenWaveRender::fileExtension);

    auto* window = new juce::AlertWindow(
        SettingsGuiText::clearWavePreviewsTitle,
        dir.getFullPathName() + "\n\n"
        + SettingsGuiText::clearWavePreviewsCount.get().replace("%d", juce::String(files.size())),
        juce::MessageBoxIconType::NoIcon);

    window->addButton(SettingsGuiText::clearWavePreviewsOk, 1);
    window->addButton(SettingsGuiText::clearWavePreviewsCancel, 0,
        juce::KeyPress(juce::KeyPress::escapeKey, 0, 0));

    GuiDialog::styleButtons(*window);

    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [files](int result) {
            if (result != 1) return;

            for (const auto& file : files) file.deleteFile();
        }), true);
}

// 大区分をすべて閉じる・開く (4.5.0)。見出しを押したときと同じ道を通すので、
// 開閉を覚える (言語を切り替えても引き継ぐ) のもそこでする
void GuiSettings::setAllMajorsOpen(bool open)
{
    for (auto* child : mainGroup.contentCanvas.getChildren())
        if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child); cat != nullptr && cat->isMajor() && cat->canChangeDetailVisible()
            && cat->isDetailVisible() != open && cat->onClick != nullptr)
            cat->onClick();
}

void GuiSettings::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    mainGroup.setBounds(pageArea);

    // 中身は縦にスクロールする欄へ並べる (4.5.0)。枠の見出しの下から内側いっぱいを欄にする
    auto viewArea = pageArea.reduced(SettingsGuiValue::Group::Padding::width, SettingsGuiValue::Group::Padding::height);
    viewArea.removeFromTop(SettingsGuiValue::Group::TitlePaddingTop);

    mainGroup.setViewportCustomBounds(viewArea.translated(-pageArea.getX(), -pageArea.getY()));

    // 欄の中は Y=0 から並べる
    juce::Rectangle<int> sRect(0, 0, mainGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    // 大区分を閉じているあいだは、中の部品を出さない
    auto showAll = [](bool visible, std::initializer_list<juce::Component*> components) {
        for (auto* c : components) c->setVisible(visible);
    };

    // 1. Language / UI Scale
    auto rowUiScale = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
    languageSelector.label.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::LanguageLabelWidth));
    languageSelector.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::LanguageSelectorWidth));

    rowUiScale.removeFromLeft(SettingsGuiValue::Settings::PaddingHeight);

    uiScaleSelector.label.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
    uiScaleSelector.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::UiScaleSelectorWidth));

    // 同じ行の余白へ置く。行を増やすと下がすべてずれるため。
    rowUiScale.removeFromLeft(SettingsGuiValue::Settings::PaddingHeight);
    fileFormatSelector.label.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::FileFormatLabelWidth));
    fileFormatSelector.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::FileFormatSelectorWidth));

    // 少し空けて、大区分をすべて開く「<>」・閉じる「><」。枠のボタンと同じく隙間なく並べる。
    // 枠のボタンの幅 (26) では文字が「..」に縮むので、ここでは広く取る
    rowUiScale.removeFromLeft(GuiGroupFolds::buttonGap);
    openAllMajorsBtn.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::AllMajorsButtonWidth));
    closeAllMajorsBtn.setBounds(rowUiScale.removeFromLeft(SettingsGuiValue::Settings::AllMajorsButtonWidth));

    separator1.layoutComponent(sRect);

    // [[壁紙設定(メイン)]]。壁紙ファイルと表示スケール
    {
        const bool open = layoutMajorCategory(wallpaperMajorCat, sRect, true);

        showAll(open, { &wallpaperLabel, &wallpaperPathLabel, &wallpaperBrowseBtn, &wallpaperClearBtn, &wallpaperModeSelector, &wallpaperModeSelector.label });

        if (open)
        {
            auto rowWpPath = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            wallpaperLabel.setBounds(rowWpPath.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
            wallpaperClearBtn.setBounds(rowWpPath.removeFromRight(SettingsGuiValue::Settings::ClearButtonWidth));
            wallpaperBrowseBtn.setBounds(rowWpPath.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
            wallpaperPathLabel.setBounds(rowWpPath);

            sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            auto rowWpMode = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            wallpaperModeSelector.label.setBounds(rowWpMode.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
            wallpaperModeSelector.setBounds(rowWpMode.removeFromLeft(SettingsGuiValue::Settings::ModeSelectorWidth));
        }

        wallpaperMajorCat.endMajor(sRect);
    }

    // ---------------- フォルダ設定 ----------------
    // 17 行あるので、まとめて畳めるようにしてある。閉じているときは
    // 隠すだけでなく、場所も取らないようにする。
    // [[フォルダ設定]]。見出しの幅と高さはほかの大区分と同じ
    const bool dirVisible = layoutMajorCategory(dirCat, sRect, true);

    pathRoot.setVisible(dirVisible);
    sampleDirLabel.setVisible(dirVisible);
    sampleDirPathLabel.setVisible(dirVisible);
    sampleDirBrowseBtn.setVisible(dirVisible);
    presetDirLabel.setVisible(dirVisible);
    presetDirPathLabel.setVisible(dirVisible);
    presetDirBrowseBtn.setVisible(dirVisible);
    wavetableDirLabel.setVisible(dirVisible);
    wavetableDirPathLabel.setVisible(dirVisible);
    wavetableDirBrowseBtn.setVisible(dirVisible);
    fxOrderDirLabel.setVisible(dirVisible);
    fxOrderDirPathLabel.setVisible(dirVisible);
    fxOrderDirBrowseBtn.setVisible(dirVisible);
    fxParamDirLabel.setVisible(dirVisible);
    fxParamDirPathLabel.setVisible(dirVisible);
    fxParamDirBrowseBtn.setVisible(dirVisible);
    channelParamDirLabel.setVisible(dirVisible);
    channelParamDirPathLabel.setVisible(dirVisible);
    channelParamDirBrowseBtn.setVisible(dirVisible);
    curveParamDirLabel.setVisible(dirVisible);
    curveParamDirPathLabel.setVisible(dirVisible);
    curveParamDirBrowseBtn.setVisible(dirVisible);
    lfoParamDirLabel.setVisible(dirVisible);
    lfoParamDirPathLabel.setVisible(dirVisible);
    lfoParamDirBrowseBtn.setVisible(dirVisible);
    ampEnvParamDirLabel.setVisible(dirVisible);
    ampEnvParamDirPathLabel.setVisible(dirVisible);
    ampEnvParamDirBrowseBtn.setVisible(dirVisible);
    pitchEnvParamDirLabel.setVisible(dirVisible);
    pitchEnvParamDirPathLabel.setVisible(dirVisible);
    pitchEnvParamDirBrowseBtn.setVisible(dirVisible);
    ssgSwEnvParamDirLabel.setVisible(dirVisible);
    ssgSwEnvParamDirPathLabel.setVisible(dirVisible);
    ssgSwEnvParamDirBrowseBtn.setVisible(dirVisible);
    ssgHwEnvParamDirLabel.setVisible(dirVisible);
    ssgHwEnvParamDirPathLabel.setVisible(dirVisible);
    ssgHwEnvParamDirBrowseBtn.setVisible(dirVisible);
    detuneParamDirLabel.setVisible(dirVisible);
    detuneParamDirPathLabel.setVisible(dirVisible);
    detuneParamDirBrowseBtn.setVisible(dirVisible);
    unisonParamDirLabel.setVisible(dirVisible);
    unisonParamDirPathLabel.setVisible(dirVisible);
    unisonParamDirBrowseBtn.setVisible(dirVisible);
    midiParamDirLabel.setVisible(dirVisible);
    midiParamDirPathLabel.setVisible(dirVisible);
    midiParamDirBrowseBtn.setVisible(dirVisible);
    qualityParamDirLabel.setVisible(dirVisible);
    qualityParamDirPathLabel.setVisible(dirVisible);
    qualityParamDirBrowseBtn.setVisible(dirVisible);
    pcmPlayParamDirLabel.setVisible(dirVisible);
    pcmPlayParamDirPathLabel.setVisible(dirVisible);
    pcmPlayParamDirBrowseBtn.setVisible(dirVisible);
    toneNoiseParamDirLabel.setVisible(dirVisible);
    toneNoiseParamDirPathLabel.setVisible(dirVisible);
    toneNoiseParamDirBrowseBtn.setVisible(dirVisible);
    wtModParamDirLabel.setVisible(dirVisible);
    wtModParamDirPathLabel.setVisible(dirVisible);
    wtModParamDirBrowseBtn.setVisible(dirVisible);
    algMatrixParamDirLabel.setVisible(dirVisible);
    algMatrixParamDirPathLabel.setVisible(dirVisible);
    algMatrixParamDirBrowseBtn.setVisible(dirVisible);

    colorSettingDirLabel.setVisible(dirVisible);
    colorSettingDirPathLabel.setVisible(dirVisible);
    colorSettingDirBrowseBtn.setVisible(dirVisible);

    if (dirVisible)
    {
        // 相対パスの基準
        pathRoot.layoutRow(sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight),
            SettingsGuiValue::Settings::LabelWidth, SettingsGuiValue::Settings::PathRootSelectorWidth);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 4. ADPCM Dir
        auto rowAdpcmDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        sampleDirLabel.setBounds(rowAdpcmDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        sampleDirBrowseBtn.setBounds(rowAdpcmDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        sampleDirPathLabel.setBounds(rowAdpcmDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 5. Preset Dir
        auto rowPresetDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        presetDirLabel.setBounds(rowPresetDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        presetDirBrowseBtn.setBounds(rowPresetDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        presetDirPathLabel.setBounds(rowPresetDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 6. Wavetable Dir
        auto rowWavetableDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        wavetableDirLabel.setBounds(rowWavetableDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        wavetableDirBrowseBtn.setBounds(rowWavetableDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        wavetableDirPathLabel.setBounds(rowWavetableDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 7. FX Order Dir
        auto rowFxOrderDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        fxOrderDirLabel.setBounds(rowFxOrderDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        fxOrderDirBrowseBtn.setBounds(rowFxOrderDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        fxOrderDirPathLabel.setBounds(rowFxOrderDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 8. FX Param Dir
        auto rowFxParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        fxParamDirLabel.setBounds(rowFxParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        fxParamDirBrowseBtn.setBounds(rowFxParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        fxParamDirPathLabel.setBounds(rowFxParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 9. Channel Param Dir
        auto rowChannelParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        channelParamDirLabel.setBounds(rowChannelParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        channelParamDirBrowseBtn.setBounds(rowChannelParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        channelParamDirPathLabel.setBounds(rowChannelParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 10. Curve Param Dir
        auto rowCurveParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        curveParamDirLabel.setBounds(rowCurveParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        curveParamDirBrowseBtn.setBounds(rowCurveParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        curveParamDirPathLabel.setBounds(rowCurveParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 11. LFO Param Dir
        auto rowLfoParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        lfoParamDirLabel.setBounds(rowLfoParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        lfoParamDirBrowseBtn.setBounds(rowLfoParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        lfoParamDirPathLabel.setBounds(rowLfoParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 12. Amp Env Param Dir
        auto rowAmpEnvParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        ampEnvParamDirLabel.setBounds(rowAmpEnvParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        ampEnvParamDirBrowseBtn.setBounds(rowAmpEnvParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        ampEnvParamDirPathLabel.setBounds(rowAmpEnvParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 13. Pitch Env Param Dir
        auto rowPitchEnvParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        pitchEnvParamDirLabel.setBounds(rowPitchEnvParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        pitchEnvParamDirBrowseBtn.setBounds(rowPitchEnvParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        pitchEnvParamDirPathLabel.setBounds(rowPitchEnvParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 14. Ssg Sw Env Param Dir
        auto rowSsgSwEnvParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        ssgSwEnvParamDirLabel.setBounds(rowSsgSwEnvParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        ssgSwEnvParamDirBrowseBtn.setBounds(rowSsgSwEnvParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        ssgSwEnvParamDirPathLabel.setBounds(rowSsgSwEnvParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 15. Ssg Hw Env Param Dir
        auto rowSsgHwEnvParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        ssgHwEnvParamDirLabel.setBounds(rowSsgHwEnvParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        ssgHwEnvParamDirBrowseBtn.setBounds(rowSsgHwEnvParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        ssgHwEnvParamDirPathLabel.setBounds(rowSsgHwEnvParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 16. Detune Param Dir
        auto rowDetuneParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        detuneParamDirLabel.setBounds(rowDetuneParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        detuneParamDirBrowseBtn.setBounds(rowDetuneParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        detuneParamDirPathLabel.setBounds(rowDetuneParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 17. Unison Param Dir
        auto rowUnisonParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        unisonParamDirLabel.setBounds(rowUnisonParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        unisonParamDirBrowseBtn.setBounds(rowUnisonParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        unisonParamDirPathLabel.setBounds(rowUnisonParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // MIDI Param Dir (4.5.0)
        auto rowMidiParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        midiParamDirLabel.setBounds(rowMidiParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        midiParamDirBrowseBtn.setBounds(rowMidiParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        midiParamDirPathLabel.setBounds(rowMidiParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 18. Quality Param Dir
        auto rowQualityParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        qualityParamDirLabel.setBounds(rowQualityParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        qualityParamDirBrowseBtn.setBounds(rowQualityParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        qualityParamDirPathLabel.setBounds(rowQualityParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 19. PCM Play Param Dir
        auto rowPcmPlayParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        pcmPlayParamDirLabel.setBounds(rowPcmPlayParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        pcmPlayParamDirBrowseBtn.setBounds(rowPcmPlayParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        pcmPlayParamDirPathLabel.setBounds(rowPcmPlayParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 20. Tone / Noise Param Dir
        auto rowToneNoiseParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        toneNoiseParamDirLabel.setBounds(rowToneNoiseParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        toneNoiseParamDirBrowseBtn.setBounds(rowToneNoiseParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        toneNoiseParamDirPathLabel.setBounds(rowToneNoiseParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // 21. WT MOD Param Dir
        auto rowWtModParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        wtModParamDirLabel.setBounds(rowWtModParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        wtModParamDirBrowseBtn.setBounds(rowWtModParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        wtModParamDirPathLabel.setBounds(rowWtModParamDir);

        sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

        // ALG MATRIX Param Dir (ALG/FB のファイル)。下の間も 1 つの文で取る
        auto rowAlgMatrixParamDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight + SettingsGuiValue::Settings::PaddingHeight)
                                         .withTrimmedBottom(SettingsGuiValue::Settings::PaddingHeight);
        algMatrixParamDirLabel.setBounds(rowAlgMatrixParamDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        algMatrixParamDirBrowseBtn.setBounds(rowAlgMatrixParamDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        algMatrixParamDirPathLabel.setBounds(rowAlgMatrixParamDir);

        // 色の設定ファイルディレクトリ
        auto rowColorSettingDir = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
        colorSettingDirLabel.setBounds(rowColorSettingDir.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
        colorSettingDirBrowseBtn.setBounds(rowColorSettingDir.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
        colorSettingDirPathLabel.setBounds(rowColorSettingDir);

    }

    dirCat.endMajor(sRect);

    // [[表示設定]]。簡易表示モード・ツールチップ・仮想 MIDI キーボード・レベルメーター・トグルボタン配置
    {
        const bool open = layoutMajorCategory(displayMajorCat, sRect, true);

        // カスタマイズは、簡易表示モードを入れているときだけ出す。
        const bool simpleOn = pluginOf(ctx).simpleView;

        showAll(open, { &simpleViewToggle, &bypassHiddenBtn, &toggleAlignSelector, &toggleAlignSelector.label, &tooltipToggle, &virtualMidiKeyboardToggle,
            &levelMeterToggle, &levelMeterFpsSelector, &levelMeterFpsSelector.label, &levelMeterStyleSelector, &levelMeterStyleSelector.label,
            &levelMeterBandsSelector, &levelMeterBandsSelector.label, &levelMeterPeakHoldToggle });

        simpleViewCat.setVisible(open && simpleOn);

        bool simpleCustomVisible = false;

        if (open)
        {
            auto rowSimpleView = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            // 非表示中の区分をバイパスの左端は、壁紙ファイルの入力欄にそろえる
            simpleViewToggle.setBounds(rowSimpleView.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
            bypassHiddenBtn.setBounds(rowSimpleView.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));

            if (simpleOn)
            {
                sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

                auto simpleCatRow = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

                // 見出しだけラベル幅では窮屈なので、行の中で広めに取る
                simpleViewCat.setBounds(simpleCatRow.removeFromLeft(SettingsGuiValue::Settings::LabelWidth * 3));

                simpleCustomVisible = simpleViewCat.isDetailVisible();
            }
        }

        for (int i = 0; i < SimpleView::Size; ++i)
        {
            auto& toggle = simpleViewShowToggles[(size_t)i];

            toggle.setVisible(simpleCustomVisible);

            if (!simpleCustomVisible) continue;

            if (i == 0) sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            toggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));
        }

        if (open)
        {
            // ツールチップを表示
            auto rowTooltip = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            tooltipToggle.setBounds(rowTooltip.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));

            sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            // 仮想 MIDI キーボード表示
            auto rowVirtualMidiKeyboard = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            virtualMidiKeyboardToggle.setBounds(rowVirtualMidiKeyboard.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));

            sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            // レベルメーター (4.4.0)。1 行に、出すか・速さ・描き方・帯の数・ピークホールド
            auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

            // 速さの左端は、壁紙ファイルの入力欄・トグルボタン配置の選択にそろえる
            levelMeterToggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
            levelMeterFpsSelector.label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LiveFpsLabelWidth));
            levelMeterFpsSelector.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LiveFpsSelectorWidth));
            row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
            levelMeterStyleSelector.label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LevelMeterLabelWidth));
            levelMeterStyleSelector.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LevelMeterStyleSelectorWidth));
            row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
            levelMeterBandsSelector.label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LevelMeterLabelWidth));
            levelMeterBandsSelector.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LevelMeterBandsSelectorWidth));
            row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth * 2);
            levelMeterPeakHoldToggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LevelMeterPeakHoldWidth));

            sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            // トグルボタン配置。ラベルは壁紙ファイルの行と同じ幅
            auto rowToggleAlign = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            toggleAlignSelector.label.setBounds(rowToggleAlign.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
            toggleAlignSelector.setBounds(rowToggleAlign.removeFromLeft(SettingsGuiValue::Settings::ToggleAlignSelectorWidth));
        }

        displayMajorCat.endMajor(sRect);
    }

    // [[ヘッドルーム設定]]。入り切りとゲインを 1 行に
    {
        const bool open = layoutMajorCategory(headroomMajorCat, sRect, true);

        showAll(open, { &useHeadroomToggle, &headroomGainSlider, &headroomGainSlider.label });

        if (open)
        {
            auto rowHeadroom = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
            // ヘッドルームゲインの左端は、壁紙ファイルの入力欄にそろえる
            useHeadroomToggle.setBounds(rowHeadroom.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
            headroomGainSlider.label.setBounds(rowHeadroom.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
            headroomGainSlider.setBounds(rowHeadroom.removeFromLeft(SettingsGuiValue::Settings::HeadroomGainSliderWidth));
        }

        headroomMajorCat.endMajor(sRect);
    }

    // [[FM パラメーター関連設定]]。MUL/DET・FIX のリアルタイム反映・N88-BASIC(86) の表示・実機のレートと DT
    {
        const bool open = layoutMajorCategory(fmMajorCat, sRect, true);

        showAll(open, { &liveDetuneToggle, &voiceThreadsToggle, &voiceThreadsSelector, &voiceThreadsSelector.label, &fmN88Toggle, &fmHwToggle });

        if (open)
        {
            for (auto* toggle : { &liveDetuneToggle, &fmN88Toggle, &fmHwToggle }) {
                if (toggle != &liveDetuneToggle) sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

                auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
                toggle->setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));

                // MUL/DET・FIX の行に、声を CPU スレッドで分けて鳴らすか (4.5.0) とスレッド数
                if (toggle == &liveDetuneToggle) {
                    row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
                    voiceThreadsToggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::VoiceThreadsToggleWidth));
                    row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
                    voiceThreadsSelector.label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::VoiceThreadsLabelWidth));
                    voiceThreadsSelector.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::VoiceThreadsSelectorWidth));
                }
            }
        }

        fmMajorCat.endMajor(sRect);
    }

    updateOpzx7LoadLayout(sRect);

    // [[各種 FPS 設定]]。グラフの、鳴っている位置を動かして見せる (4.3.0)。同じ行に速さ (FPS)
    {
        const bool open = layoutMajorCategory(fpsMajorCat, sRect, true);

        bool first = true;

        for (auto [toggle, selector] : std::initializer_list<std::pair<GuiToggleButton*, GuiComboBox*>>{ { &tapLiveToggle, &tapLiveFpsSelector }, { &paramEnvLiveToggle, &paramEnvLiveFpsSelector }, { &envLiveToggle, &envLiveFpsSelector } }) {
            showAll(open, { toggle, selector, &selector->label });

            if (!open) continue;

            if (!first) sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            first = false;

            auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

            toggle->setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));
            row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
            selector->label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LiveFpsLabelWidth));
            selector->setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LiveFpsSelectorWidth));
        }

        fpsMajorCat.endMajor(sRect);
    }

    // [[ファイルブラウザー設定]]。フォルダを開いたときのプレビューの自動生成 (4.4.1)
    {
        const bool open = layoutMajorCategory(browserMajorCat, sRect, true);

        showAll(open, { &browserAutoToggle });

        if (open)
        {
            auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

            browserAutoToggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));
        }

        browserMajorCat.endMajor(sRect);
    }

    // [[生成過程プレビュー設定]]。自動作成と待ち時間 (4.4.1)・最前面 (4.4.1)・即再生 (4.5.0)・壁紙 (4.5.0)
    {
        const bool open = layoutMajorCategory(stageMajorCat, sRect, true);

        showAll(open, { &stageAutoToggle, &stageAutoIntervalSlider, &stageAutoIntervalSlider.label, &stageOnTopToggle, &stageAutoPlayToggle,
            &stageWallpaperLabel, &stageWallpaperPathLabel, &stageWallpaperBrowseBtn, &stageWallpaperClearBtn, &stageWallpaperModeSelector, &stageWallpaperModeSelector.label });

        if (open)
        {
            {
                auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

                // 待ち時間の左端は、壁紙ファイルの入力欄にそろえる
                stageAutoToggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
                stageAutoIntervalSlider.label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::StageAutoLabelWidth));
                stageAutoIntervalSlider.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::StageAutoSliderWidth));
            }

            for (auto* toggle : { &stageOnTopToggle, &stageAutoPlayToggle }) {
                sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

                auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

                toggle->setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));
            }

            sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            // 壁紙と、その並べ方。プラグインの画面の壁紙の 2 行と同じ形
            {
                auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

                stageWallpaperLabel.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
                stageWallpaperClearBtn.setBounds(row.removeFromRight(SettingsGuiValue::Settings::ClearButtonWidth));
                stageWallpaperBrowseBtn.setBounds(row.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
                stageWallpaperPathLabel.setBounds(row);
            }

            sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            {
                auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

                stageWallpaperModeSelector.label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
                stageWallpaperModeSelector.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ModeSelectorWidth));
            }
        }

        stageMajorCat.endMajor(sRect);
    }

    // [[3D 波形プレビュー設定]]。3D 波形表示の窓の壁紙と、その並べ方 (4.5.0)
    {
        const bool open = layoutMajorCategory(wave3dMajorCat, sRect, true);

        showAll(open, { &wave3dWallpaperLabel, &wave3dWallpaperPathLabel, &wave3dWallpaperBrowseBtn, &wave3dWallpaperClearBtn, &wave3dWallpaperModeSelector, &wave3dWallpaperModeSelector.label });

        if (open)
        {
            {
                auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

                wave3dWallpaperLabel.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
                wave3dWallpaperClearBtn.setBounds(row.removeFromRight(SettingsGuiValue::Settings::ClearButtonWidth));
                wave3dWallpaperBrowseBtn.setBounds(row.removeFromRight(SettingsGuiValue::Settings::BrowseButtonWidth));
                wave3dWallpaperPathLabel.setBounds(row);
            }

            sRect.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

            {
                auto row = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

                wave3dWallpaperModeSelector.label.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
                wave3dWallpaperModeSelector.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ModeSelectorWidth));
            }
        }

        wave3dMajorCat.endMajor(sRect);
    }

    separator6.layoutComponent(sRect);

    // 設定ファイルの読み書き
    auto rowIoBtns = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);

    layoutRowSettingsIo({ .rect = rowIoBtns, .loadSettingsBtn = &loadSettingsBtn, .saveSettingsBtn = &saveSettingsBtn, .saveStartupSettingsBtn = &saveStartupSettingsBtn, .rowHeight = SettingsGuiValue::Settings::RowHeight });

    separator7.layoutComponent(sRect);

    // アンドゥ・リドゥ履歴の初期化
    auto rowClearHistoryBtns = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
    layoutRow({ .rowRect = rowClearHistoryBtns, .component = &clearUndoHistoryBtn, .rowHeight = SettingsGuiValue::Settings::RowHeight});

    separator8.layoutComponent(sRect);

    // プレビュー波形の全削除
    auto rowClearPreviewBtns = sRect.removeFromTop(SettingsGuiValue::Settings::RowHeight);
    layoutRow({ .rowRect = rowClearPreviewBtns, .component = &clearWavePreviewsBtn, .rowHeight = SettingsGuiValue::Settings::RowHeight});

    // 下の余白を足して、欄の高さを決める
    const int usedHeight = CoreGuiValue::Canvas::layoutHeight - sRect.getHeight();

    mainGroup.setContentHeight(usedHeight + categoryContentTrailingPadding);
}

// レベルメーターの行。切っているあいだは、ほかの項目を選べない (4.4.0)
void GuiSettings::enableLevelMeterRow()
{
    const bool show = pluginOf(ctx).levelMeterShow;

    levelMeterFpsSelector.setEnabledWithLabel(show);
    levelMeterStyleSelector.setEnabledWithLabel(show);
    levelMeterBandsSelector.setEnabledWithLabel(show);
    levelMeterPeakHoldToggle.setEnabled(show);
}

void GuiSettings::setSettings()
{
    // プロセッサから直に読む。引数を 18 個も並べていたときは、順番を
    // 間違えても、行を足し忘れても気づけなかった。
    languageSelector.setSelectedId(I18n::isJa() ? 1 : 2, juce::dontSendNotification);
    uiScaleSelector.setSelectedId(pluginOf(ctx).uiScaleIndex + 1, juce::dontSendNotification);
    fileFormatSelector.setSelectedId(pluginOf(ctx).fileFormatIndex + 1, juce::dontSendNotification);
    toggleAlignSelector.setSelectedId(pluginOf(ctx).toggleAlign + 1, juce::dontSendNotification);
    pathRoot.refresh();
    wallpaperModeSelector.setSelectedId(pluginOf(ctx).wallpaperMode + 1, juce::dontSendNotification);

    wallpaperPathLabel.setText(pluginOf(ctx).wallpaperPath.isEmpty()
        ? Io::empty : juce::File(pluginOf(ctx).wallpaperPath).getFileName(), juce::dontSendNotification);

    sampleDirPathLabel.setText(pluginOf(ctx).defaultSampleDir, juce::dontSendNotification);
    presetDirPathLabel.setText(pluginOf(ctx).defaultPresetDir, juce::dontSendNotification);
    wavetableDirPathLabel.setText(pluginOf(ctx).defaultWavetableDir, juce::dontSendNotification);
    fxOrderDirPathLabel.setText(pluginOf(ctx).defaultFxOrderDir, juce::dontSendNotification);
    fxParamDirPathLabel.setText(pluginOf(ctx).defaultFxParamDir, juce::dontSendNotification);
    channelParamDirPathLabel.setText(pluginOf(ctx).defaultChannelParamDir, juce::dontSendNotification);
    curveParamDirPathLabel.setText(pluginOf(ctx).defaultCurveParamDir, juce::dontSendNotification);
    lfoParamDirPathLabel.setText(pluginOf(ctx).defaultLfoParamDir, juce::dontSendNotification);
    ampEnvParamDirPathLabel.setText(pluginOf(ctx).defaultAmpEnvParamDir, juce::dontSendNotification);
    pitchEnvParamDirPathLabel.setText(pluginOf(ctx).defaultPitchEnvParamDir, juce::dontSendNotification);
    ssgSwEnvParamDirPathLabel.setText(pluginOf(ctx).defaultSsgSwEnvParamDir, juce::dontSendNotification);
    ssgHwEnvParamDirPathLabel.setText(pluginOf(ctx).defaultSsgHwEnvParamDir, juce::dontSendNotification);
    detuneParamDirPathLabel.setText(pluginOf(ctx).defaultDetuneParamDir, juce::dontSendNotification);
    unisonParamDirPathLabel.setText(pluginOf(ctx).defaultUnisonParamDir, juce::dontSendNotification);
    midiParamDirPathLabel.setText(pluginOf(ctx).defaultMidiParamDir, juce::dontSendNotification);
    qualityParamDirPathLabel.setText(pluginOf(ctx).defaultQualityParamDir, juce::dontSendNotification);
    pcmPlayParamDirPathLabel.setText(pluginOf(ctx).defaultPcmPlayParamDir, juce::dontSendNotification);
    toneNoiseParamDirPathLabel.setText(pluginOf(ctx).defaultToneNoiseParamDir, juce::dontSendNotification);
    wtModParamDirPathLabel.setText(pluginOf(ctx).defaultWtModParamDir, juce::dontSendNotification);
    algMatrixParamDirPathLabel.setText(pluginOf(ctx).defaultAlgMatrixParamDir, juce::dontSendNotification);
    colorSettingDirPathLabel.setText(pluginOf(ctx).defaultColorSettingDir, juce::dontSendNotification);

    // 入り切りもプロセッサから読み直す。ここに無かったため、設定ファイルを
    // 読んでも画面のトグルだけが前の値のまま残っていた。
    simpleViewToggle.setToggleState(pluginOf(ctx).simpleView, juce::dontSendNotification);
    bypassHiddenBtn.setEnabled(pluginOf(ctx).simpleView);

    for (int i = 0; i < SimpleView::Size; ++i) {
        simpleViewShowToggles[(size_t)i].setToggleState(pluginOf(ctx).simpleViewShow[(size_t)i], juce::dontSendNotification);
    }

    tooltipToggle.setToggleState(pluginOf(ctx).showTooltips, juce::dontSendNotification);
    useHeadroomToggle.setToggleState(pluginOf(ctx).useHeadroom, juce::dontSendNotification);
    headroomGainSlider.setValue(pluginOf(ctx).headroomGain, juce::dontSendNotification);
    headroomGainSlider.setEnabledWithLabel(pluginOf(ctx).useHeadroom);
    liveDetuneToggle.setToggleState(pluginOf(ctx).liveDetune, juce::dontSendNotification);
    voiceThreadsToggle.setToggleState(pluginOf(ctx).voiceThreadsSetting.use, juce::dontSendNotification);
    voiceThreadsSelector.setSelectedId(pluginOf(ctx).voiceThreadsSetting.count, juce::dontSendNotification);
    voiceThreadsSelector.setEnabledWithLabel(pluginOf(ctx).voiceThreadsSetting.use);
    fmN88Toggle.setToggleState(pluginOf(ctx).fmN88Display, juce::dontSendNotification);
    fmHwToggle.setToggleState(pluginOf(ctx).fmHwValues, juce::dontSendNotification);
    refreshOpzx7Load();
    tapLiveToggle.setToggleState(pluginOf(ctx).tapLiveGraph, juce::dontSendNotification);
    tapLiveFpsSelector.setSelectedId(LiveGraph::clampFps(pluginOf(ctx).tapLiveFps), juce::dontSendNotification);
    tapLiveFpsSelector.setEnabledWithLabel(pluginOf(ctx).tapLiveGraph);
    paramEnvLiveToggle.setToggleState(pluginOf(ctx).paramEnvLiveGraph, juce::dontSendNotification);
    paramEnvLiveFpsSelector.setSelectedId(LiveGraph::clampFps(pluginOf(ctx).paramEnvLiveFps), juce::dontSendNotification);
    paramEnvLiveFpsSelector.setEnabledWithLabel(pluginOf(ctx).paramEnvLiveGraph);
    envLiveToggle.setToggleState(pluginOf(ctx).envLiveGraph, juce::dontSendNotification);
    envLiveFpsSelector.setSelectedId(LiveGraph::clampFps(pluginOf(ctx).envLiveFps), juce::dontSendNotification);
    envLiveFpsSelector.setEnabledWithLabel(pluginOf(ctx).envLiveGraph);

    levelMeterToggle.setToggleState(pluginOf(ctx).levelMeterShow, juce::dontSendNotification);
    levelMeterFpsSelector.setSelectedId(LiveGraph::clampFps(pluginOf(ctx).levelMeterFps), juce::dontSendNotification);
    levelMeterStyleSelector.setSelectedId(GuiLevelMeter::clampStyle(pluginOf(ctx).levelMeterStyle) + 1, juce::dontSendNotification);
    levelMeterBandsSelector.setSelectedId(GuiLevelMeter::clampBands(pluginOf(ctx).levelMeterBands), juce::dontSendNotification);
    levelMeterPeakHoldToggle.setToggleState(pluginOf(ctx).levelMeterPeakHold, juce::dontSendNotification);
    enableLevelMeterRow();

    stageAutoToggle.setToggleState(pluginOf(ctx).stageAutoGenerate, juce::dontSendNotification);
    stageAutoIntervalSlider.setValue(pluginOf(ctx).stageAutoInterval, juce::dontSendNotification);
    stageAutoIntervalSlider.setEnabledWithLabel(pluginOf(ctx).stageAutoGenerate);
    browserAutoToggle.setToggleState(pluginOf(ctx).browserAutoGenerate, juce::dontSendNotification);
    stageOnTopToggle.setToggleState(pluginOf(ctx).stageAlwaysOnTop, juce::dontSendNotification);
    stageAutoPlayToggle.setToggleState(pluginOf(ctx).stageAutoPlay, juce::dontSendNotification);
    stageWallpaperPathLabel.setText(pluginOf(ctx).stageWallpaperPath.isEmpty()
        ? Io::empty : juce::File(pluginOf(ctx).stageWallpaperPath).getFileName(), juce::dontSendNotification);
    stageWallpaperModeSelector.setSelectedId(pluginOf(ctx).stageWallpaperMode + 1, juce::dontSendNotification);
    wave3dWallpaperPathLabel.setText(pluginOf(ctx).wave3dWallpaperPath.isEmpty()
        ? Io::empty : juce::File(pluginOf(ctx).wave3dWallpaperPath).getFileName(), juce::dontSendNotification);
    wave3dWallpaperModeSelector.setSelectedId(pluginOf(ctx).wave3dWallpaperMode + 1, juce::dontSendNotification);

    // 設定を読み込み直したときも、つまみの見せ方を合わせる
    if (auto* editor = dynamic_cast<juce::Component*>(&ctx.editor)) GuiSlider::refreshN88Display(*editor);

    virtualMidiKeyboardToggle.setToggleState(pluginOf(ctx).showVirtualKeyboard, juce::dontSendNotification);
}

void GuiSettings::setWallpaperPath(const juce::String& wallpaperPath)
{
    wallpaperPathLabel.setText(wallpaperPath, juce::dontSendNotification);
}

float GuiSettings::getUiScale(int index) {
    // 番号は設定ファイルから来ることがあり、表の範囲内とは限らない。
    // std::array の [] は範囲を見ないので、ここで丸めておく。
    // 壊れた設定ファイルを一度読むと、以後画面を開くたびに落ちていた。
    const int last = (int)uiScaleLUT.size() - 1;
    return uiScaleLUT[(size_t)std::clamp(index, 0, last)];
}
