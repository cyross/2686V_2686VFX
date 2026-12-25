#pragma once

#include <JuceHeader.h>
#include "Shared/Gui/Components/ShowHide/ShowHide.h"
#include <array>

#include "Shared/Gui/Components/TapSeq/TapSeq.h"
#include "Shared/Gui/Components/TapParam/TapParam.h"
#include "Shared/Gui/Components/RatioEnv/RatioEnv.h"
#include "Shared/Gui/Components/PathRoot/PathRoot.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Gui/Components/ParamBarEditor/ParamBarEditor.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "../../Gui/Curve/GuiCurve.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "Shared/Gui/Components/Fix/Fix.h"
#include "Shared/Gui/Components/Unison/Unison.h"
#include "Shared/Gui/Components/MulDetune/MulDetune.h"
#include "Shared/Gui/Components/AmpEnv/AmpEnv.h"
#include "Shared/Gui/Components/PitchEnv/PitchEnv.h"
#include "Shared/Gui/Components/Midi/Midi.h"
#include "Shared/Gui/Components/Edit/Edit.h"
#include "Shared/Gui/Components/LfoOpzx7/LfoOpzx7.h"
#include "Shared/Gui/Components/PresetName/PresetName.h"
#include "Shared/Gui/Components/ImportExport/ImportExport.h"
#include "Shared/Gui/Components/Level/Level.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"
#include "Shared/Gui/Components/WaveHold/WaveHold.h"
#include "Shared/Gui/Components/Separator/ShortSeparator.h"
#include "Shared/Gui/Components/Quality/Quality.h"
#include "Shared/Gui/Components/WtMod/WtMod.h"
#include "Shared/Gui/Components/WtAmpMod/WtAmpMod.h"
#include "Shared/Gui/Components/SsgSwEnv256/SsgSwEnv256.h"
#include "Shared/Gui/Components/SsgSwPEnv256/SsgSwPEnv256.h"
#include "Shared/Gui/Components/SsgHwEnv/SsgHwEnv.h"
#include "Shared/Gui/Components/SsgHwPEnv/SsgHwPEnv.h"

class AudioPlugin2686V;
class AudioPlugin2686VEditor;

// ==========================================================
// Waveform Drawing Container (Super Lightweight Custom Paint)
// ==========================================================
template <size_t tableSize>
class WaveformContainer : public ParamBarEditorBase
{

public:
    int steps = 0;

    WaveformContainer(const GuiContext& context);

    struct Config {
        juce::Component& parent;
        juce::String idPrefix;
    };

    void setup(const Config& c);
    void applySmoothing();
    void setAllValues(float val);
    void setValues(const std::vector<float>& values);
    std::vector<float> getValues();
    void paint(juce::Graphics& g) override;

    void updateSliderValue(const juce::MouseEvent& e) override;
    void updateHoverState(const juce::MouseEvent& e) override;
    void paintOverChildren(juce::Graphics& g) override;
};

class GuiWt : public GuiBase
{
    juce::Font labelFont = juce::Font(juce::FontOptions(16.0f));

    // Groups
    GuiScrollGroup mainGroup;

    GuiComponentPresetName presetName;

    GuiGroup customWaveGroup;
    GuiLabelRow waveLabel;    // 波形メモリラベル (4.5.0)

    WaveformContainer<32> customSliders32;
    WaveformContainer<64> customSliders64;
    WaveformContainer<128> customSliders128;
    WaveformContainer<256> customSliders256;

    GuiComponentLevel levelComponent;

    Quality qualityComponent;

    // OPTIONAL。いまは再生速度だけだが、この先もここへ足していく。
    GuiCategoryLabel optionalCat;
    GuiSlider speedSlider;
    NormalSeparator optSpeedSeparator;

    // ホールドと部分再生。SPEED の下へ置く。
    GuiComponentWaveHold waveHold;

    GuiCategoryLabel formCat;
    GuiComponentWtMod modComponent;
    GuiComponentWtAmpMod ampModComponent;

    GuiComponentFix fixComponent;

    // UNISON/HARMONY
    GuiComponentUnison unisonComponent;

    // Amp ADSR
    GuiComponentAmpEnv ampEnvComponent;

    // Pitch ADSR
    GuiComponentPitchEnv pitchEnvComponent;

    // SSG SW Env

    GuiComponentSsgSwEnv256 ssgSwEnv256Component;
    GuiComponentSsgSwPEnv256 ssgSwPEnv256Component;

    // Detune
    GuiComponentMulDetune mulDetuneComponent;

    // LFO
    GuiComponentLfoOpzx7 lfo;

    // SSG Hw Env
    GuiComponentSsgHwEnv ssgHwEnv;
    GuiComponentSsgHwPEnv ssgHwPEnv;

    GuiComboBox sizeSelector;
    GuiComboBox stepsSelector;

    GuiComboBox waveSelector;

    NormalSeparator formSeparator;


	// Custom Waveform Reset
    GuiTextButton customWaveResetTo0Btn;
    GuiTextButton customWaveResetTo1Btn;
    GuiTextButton customWaveResetToM1Btn;

	// Custom Waveform Smoothing
    GuiTextButton customWaveSmoothBtn;

    GuiCategoryLabel utilityCat;

    // UTILITY の IM/EX のまとまりを出し入れするボタン (4.5.0)
    GuiShowHideButton chIeToggle;
    GuiComponentPathRoot pathRoot;

    // 大区分。[[AMP ENV]] と [[PITCH ENV]]
    GuiCategoryLabel ampMajorCat;
    GuiCategoryLabel pitchMajorCat;

    // [[TAP SEQUENCER]]。[[PITCH ENV]] の下 (RHYTHM はグローバルの UNISON の下)
    GuiCategoryLabel tapMajorCat;
    GuiComponentTapSeq tapAmpSeq;
    GuiComponentTapSeq tapPitchSeq;

    // TAP PARAM SEQUENCER と、チャンネルの PARAM ENV[256] (4.3.0)
    GuiComponentTapParam tapParamSeq;
    GuiCategoryLabel paramEnvMajorCat;
    GuiComponentParamEnv paramEnv;
    GuiTextButton broadcastLevelButton;
    GuiTextButton customWaveImportBtn;
    GuiTextButton customWaveExportBtn;
    NormalSeparator uSep002;
    GuiComponentImportExport ieLfo;
    GuiComponentImportExport ieAmpEnv;
    GuiComponentImportExport iePitchEnv;
    GuiComponentImportExport ieSsgHwEnv;
    GuiComponentImportExport ieSsgHwPEnv;
    GuiComponentImportExport ieWtMod;
    GuiComponentImportExport ieWtAmpMod;
    GuiComponentImportExport ieSsgSwEnv256;
    GuiComponentImportExport ieSsgSwPEnv256;
    GuiComponentImportExport ieDetune;
    GuiComponentImportExport ieUnison;
    GuiComponentImportExport ieQuality;
    GuiComponentImportExport ieChParam;
    std::unique_ptr<juce::FileChooser> fileChooser;

    GuiComponentMidi midiComponent;

    // EDIT 区分 (切り取り・コピー・貼り付け・初期化)
    GuiComponentEdit editComponent;

    GuiEnvelopeGraph graph;
    GuiToggleButton graphBtnAmp;
    GuiToggleButton graphBtnPitch;
    GuiToggleButton graphBtnSsg256;
    GuiToggleButton graphBtnSsgP256;
    GuiToggleButton graphBtnParam;
    NormalSeparator graphSeparator;

    enum class GraphMode { Amp, Pitch, SsgSw256, SsgSwP256, ParamEnv256 };
    GraphMode currentGraphMode;

    CurveCore* p_curveCore = nullptr;

    bool isUpdatingGraph = false;

    void updateGraph();
    void setGraphMode(GraphMode mode);
public:
	GuiWt(const GuiContext& context) :
        GuiBase(context),
        mainGroup(context),
        presetName(context),
        customWaveGroup(context),
        waveLabel(context, GuiColor::WaveMemoryLabel::Bg),
        customSliders32(context),
        customSliders64(context),
        customSliders128(context),
        customSliders256(context),
        levelComponent(context),
        qualityComponent(context),
        optionalCat(context),
        speedSlider(context),
        optSpeedSeparator(context),
        waveHold(context),
        formCat(context),
        modComponent(context),
        ampModComponent(context),
        fixComponent(context),
        ssgHwEnv(context),
        ssgHwPEnv(context),
        unisonComponent(context),
        ampEnvComponent(context),
        pitchEnvComponent(context),
        ssgSwEnv256Component(context),
        ssgSwPEnv256Component(context),
        mulDetuneComponent(context),
        lfo(context),
        utilityCat(context),
        chIeToggle(context),
        pathRoot(context),
        ampMajorCat(context),
        pitchMajorCat(context),
        tapMajorCat(context),
        tapAmpSeq(context, GuiComponentTapSeq::Kind::Amp),
        tapPitchSeq(context, GuiComponentTapSeq::Kind::Pitch),
        tapParamSeq(context, ParamModCatalog::wt()),
        paramEnvMajorCat(context),
        paramEnv(context, GuiComponentParamEnv::channelSpec(ParamModCatalog::wt(), 0)),
        broadcastLevelButton(context),
        customWaveSmoothBtn(context),
        customWaveImportBtn(context),
        customWaveExportBtn(context),
        uSep002(context),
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
        ieUnison(context),
        ieQuality(context),
        ieChParam(context),
        sizeSelector(context),
        stepsSelector(context),
        waveSelector(context),
        formSeparator(context),
        customWaveResetTo0Btn(context),
        customWaveResetTo1Btn(context),
        customWaveResetToM1Btn(context),
        midiComponent(context),
        editComponent(context),
        graphBtnAmp(context),
        graphBtnPitch(context),
        graphBtnSsg256(context),
        graphBtnSsgP256(context),
        graphBtnParam(context),
        graphSeparator(context)
    {
        currentGraphMode = GraphMode::Amp; // 初期状態はAmp
        setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    }

    void setup() override;

    // 簡易表示モードで隠す区分への一括操作
    void bypassHiddenCategories() override;
    void openEnabledCategories() override;
    void closeBypassedCategories() override;
    void layout(juce::Rectangle<int> content) override;
    void updatePresetName(const juce::String& name);
    void importWavetable();
    // ブラウザから直に渡せるようにした入口。
    void applyWavetableFile(const juce::File& file);
    void exportWavetable();
    // ブラウザから直に渡せるようにした入口。
    void writeWavetableFile(const juce::File& file);
    void initParams();
    void layoutFormCat(Rectangle<int>& rect);
    void layoutOptionalCat(Rectangle<int>& rect);
    void layoutQualityCat(juce::Rectangle<int>& rect);
    void layoutUtilityCat(Rectangle<int>& rect);
    void setupGraph();
    void layoutGraph(juce::Rectangle<int>& rect);
    void setLevel(float level);
    void importQualityParam();

    // ブラウザから直に読ませるための入口。
    void applyQualityParamFile(const juce::File& file);
    // 3.0.0 より前の形式を読む
    void setImportingQualityParams(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeQualityParams(Io::ParamWriter& writer);
    void exportQualityParam();
    // ブラウザから直に渡せるようにした入口。
    void writeQualityParamFile(const juce::File& file);
    void importChParam();

    // ブラウザから直に読ませるための入口。
    // importChParam() からダイアログを外したもの。
    void applyChParamFile(const juce::File& file) override;
    // 3.0.0 より前の形式を読む
    void setImportingChParams(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeChParams(Io::ParamWriter& writer);
    void exportChParam();
    // ブラウザから直に渡せるようにした入口。
    void writeChParamFile(const juce::File& file);
};
