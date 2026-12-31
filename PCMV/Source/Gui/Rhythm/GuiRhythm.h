#pragma once

#include "Shared/Gui/Components/TapSeq/TapSeq.h"
#include "Shared/Gui/Components/TapParam/TapParam.h"
#include "Shared/Gui/Components/RatioEnv/RatioEnv.h"
#include "Shared/Gui/Components/ToneNoiseValue/ToneNoiseValue.h"
#include <JuceHeader.h>
#include "Shared/Gui/Components/ShowHide/ShowHide.h"
#include "../../Processor/Rhythm/ProcessorRhythmPads.h"

#include "Shared/Gui/Components/PathRoot/PathRoot.h"
#include "Shared/Core/Io/ParamFile.h"
#include <array>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiGroupFolds.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "../../Gui/Curve/GuiCurve.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "Shared/Gui/Components/Fix/Fix.h"
#include "Shared/Gui/Components/MulDetune/MulDetune.h"
#include "Shared/Gui/Components/Unison/Unison.h"
#include "Shared/Gui/Components/AmpEnv/AmpEnv.h"
#include "Shared/Gui/Components/PitchEnv/PitchEnv.h"
#include "Shared/Gui/Components/LfoOpzx7/LfoOpzx7.h"
#include "Shared/Gui/Components/Midi/Midi.h"
#include "Shared/Gui/Components/Edit/Edit.h"
#include "Shared/Processor/Rhythm/ProcessorRhythmValues.h"
#include "Shared/Gui/Components/PresetName/PresetName.h"
#include "Shared/Gui/Components/ImportExport/ImportExport.h"
#include "Shared/Gui/Components/Level/Level.h"
#include "Shared/Gui/Components/Level/LevelNudge.h"
#include "Shared/Gui/Components/CountButtons/CountButtons.h"
#include "Shared/Gui/Components/NudgeButtons/NudgeButtons.h"
#include "Shared/Gui/Components/NudgeSlider/NudgeSliderFloat.h"
#include "Shared/Gui/Components/NudgeSlider/NudgeSliderInt.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"
#include "Shared/Gui/Components/Separator/ShortSeparator.h"
#include "Shared/Gui/Components/Quality/QualityPcm.h"
#include "Shared/Gui/Components/SsgSwEnv256/SsgSwEnv256.h"
#include "Shared/Gui/Components/SsgSwPEnv256/SsgSwPEnv256.h"
#include "Shared/Gui/Components/SsgHwEnv/SsgHwEnv.h"
#include "Shared/Gui/Components/SsgHwPEnv/SsgHwPEnv.h"
#include "Shared/Gui/Components/WtMod/WtMod.h"
#include "Shared/Gui/Components/WtAmpMod/WtAmpMod.h"
#include "Shared/Gui/Components/WavePreview/WavePreview.h"
#include "Shared/Gui/Components/TargetCell/TargetCell.h"
#include "Shared/Gui/Components/NameLabel/NameLabel.h"

#include "Shared/Core/Gui/GuiCopyObj.h"

class AudioPlugin2686V;
class AudioPlugin2686VEditor;

class RhythmPadGui: public GuiBase
{
    // タブが区分の見出しへ UTILITY の [IM] / [EX] をつなぐため
    friend class GuiRhythm;

    // 今指しているパッドの名前。TARGET の隣に出す。
    // ラベル (4.5.0) はここで付ける。枠の見出しにも同じものが出る
    GuiNameLabelEdit padNameLabel;

    // どのエンベロープを映すかの切り替え。絵ごとではなく、まとめて 1 つ。
    // TARGET のすぐ右へ置く。
    //
    // 絵ごとに札を並べると、枠の丈をそのぶん食われるうえ、
    // どれがどれを映しているのかを一枚ずつ確かめることになる。
    GuiToggleButton graphBtnAmp;
    GuiToggleButton graphBtnPitch;
    GuiToggleButton graphBtnSsg256;
    GuiToggleButton graphBtnSsgP256;
    GuiToggleButton graphBtnParam;

    GuiEnvGraphMode currentGraphMode = GuiEnvGraphMode::Amp;

    // 枠の幅の畳み (4.3.0)。見出しを押すと幅が 30px になる
    GuiGroupFolds groupFolds{ ctx, GuiGroupFoldKey::rhythm };

    // 札を押したときに、絵をまとめて切り替えてもらう。
    void setGraphMode(GuiEnvGraphMode mode);
public:
    // 今どれを映しているか。枠を描く側が見る。
    GuiEnvGraphMode graphMode() const { return currentGraphMode; }
private:

    // 区分を横へ並べる送り台。縦へは送らず、あふれたぶんは横へ送る。
    //
    // 縦に積むと、下のほうの区分が畳まれた見出しの列に埋もれて
    // 見つけられない。横に並べれば、どの区分も丈をいっぱいに使える。
    juce::Viewport stripViewport;
    juce::Component stripCanvas;

    // 区分ごとの枠。基本は 1 列 1 区分。
    GuiScrollGroup colForm;
    GuiScrollGroup colOptional;
    GuiScrollGroup colAmpEnv;
    GuiScrollGroup colSsgHwEnv;
    GuiScrollGroup colSsgSwEnv256;
    GuiScrollGroup colAmpMod;
    GuiScrollGroup colPitchEnv;
    GuiScrollGroup colSsgHwPEnv;
    GuiScrollGroup colSsgSwPEnv256;
    GuiScrollGroup colMod;
    GuiScrollGroup colLfo;
    GuiScrollGroup colParamEnv;
    GuiScrollGroup colTapParam;
    GuiScrollGroup colEdit;

    GuiLabel fileNameLabel;
    GuiTextButton loadButton;
    GuiTextButton clearButton;

    NormalSeparator formSeparator;

    // OPTIONAL の「One Shot」を挟む区切り線。
    // 上は再生位置・倍率、下はループの話で、まとまりが変わる。
    NormalSeparator optOneShotSepTop;
    NormalSeparator optOneShotSepBottom;

    GuiCategoryLabel formCat;
    GuiCategoryLabel optionalCat;

    // どのパッドかを覚えておく。プレビューで読むサンプルを選ぶのに使う。
    int m_padIndex = 0;

    // 読み込んだサンプルを見せるプレビュー。
    // P.OF / P.RT で切り出した範囲を描き、ループ位置を縦線で出す。
    GuiWavePreview samplePreview;

    // 押してから鳴り始めるまでの間 (秒)。OPTIONAL の一番上に置く。
    GuiComponentNudgeSliderFloat padDelaySlider;
    GuiComponentNudgeButtons padDelayNudge;
    NormalSeparator optDelaySeparator;

    // 再生速度。
    GuiSlider speedSlider;
    NormalSeparator optSpeedSeparator;

    // ループカウンター。SPEED のひとつ下に置く。
    GuiComponentNudgeSliderInt loopCountSlider;
    GuiComponentCountButtons loopCountButtons;
    NormalSeparator optCountSeparator;

    GuiSlider pcmOffsetSlider;
    GuiSlider pcmRatioSlider;
    GuiToggleButton loopPointEnableButton;
    GuiSlider loopPointStartSlider;
    GuiSlider loopPointEndSlider;

    QualityPcm qualityPcmComponent;

    // パッド 1 つぶんの EDIT 区分。区分の並びの一番右に、独立した列で置く。
    GuiComponentUnitEdit padEditComponent;

    GuiCategoryLabel panCat;

    GuiSlider noteSlider;

    GuiSlider panSlider;

    GuiTextButton panToLBtn;
    GuiTextButton panToCBtn;
    GuiTextButton panToRBtn;

    GuiComponentNudgeSliderFloat volSlider;
    GuiComponentLevelNudge volNudge;
    GuiSlider toneSlider;
    GuiSlider noiseSlider;
    GuiSlider noiseFreqSlider;

    // TONE / NOISE を実機の設定値で決める (N.FREQ の下)
    GuiComponentToneNoiseValue toneNoiseValue;
    GuiSlider mixSlider;
    GuiTextButton mixSetTone;  // 0.0
    GuiTextButton mixSetMix;   // 0.5
    GuiTextButton mixSetNoise; // 1.0

    GuiToggleButton oneShotButton;

    GuiComponentFix fixComponent;

    // Amp ADSR
    GuiComponentAmpEnv ampEnvComponent;
    // パッドごとの MODULATION
    GuiComponentWtMod modComponent;
    GuiComponentWtAmpMod ampModComponent;

    // Pitch ADSR
    GuiComponentPitchEnv pitchEnvComponent;

    // SSG SW Env

    GuiComponentSsgSwEnv256 ssgSwEnv256Component;
    GuiComponentSsgSwPEnv256 ssgSwPEnv256Component;

    // PARAM ENV[256] (パッド)。そのパッドのパラメータを段ごとに動かす
    GuiComponentParamEnv paramEnvComponent;

    // TAP PARAM SEQUENCER (パッド)。そのパッドのパラメータを打鍵ごとに置き換える
    GuiComponentTapParam tapParamComponent;

    // Detune
    GuiComponentMulDetune mulDetuneComponent;

    GuiComponentLfoOpzx7 lfoComponent;

    // SSG Hw Env
    GuiComponentSsgHwEnv ssgHwEnv;
    GuiComponentSsgHwPEnv ssgHwPEnv;

    std::unique_ptr<juce::FileChooser> fileChooser;

    // TARGET のつまみ。見出しのすぐ下、区切り線の上に置く。
    //
    // 設定はひとそろいしか無いので、どのパッドを触っているのかは
    // ここでしか分からない。中身より先に目へ入る場所へ出す。
    GuiSlider padTarget;
    NormalSeparator padTargetSeparator;

    // 一番上の帯の背後へ敷く板。壁紙の上でも読めるようにする
    GuiRowBoard padTargetBoard;

    // 描き直しが入れ子で走らないようにする印。
    bool isUpdatingGraph = false;
public:
    void setImportingParams(int p, juce::StringArray& lines, int& index);
    RhythmPadGui(const GuiContext& context) :
		GuiBase(context),
        padNameLabel(context),
        graphBtnAmp(context),
        graphBtnPitch(context),
        graphBtnSsg256(context),
        graphBtnSsgP256(context),
        graphBtnParam(context),
        colForm(context),
        colOptional(context),
        colAmpEnv(context),
        colSsgHwEnv(context),
        colSsgSwEnv256(context),
        colAmpMod(context),
        colPitchEnv(context),
        colSsgHwPEnv(context),
        colSsgSwPEnv256(context),
        colMod(context),
        colLfo(context),
        colParamEnv(context),
        colTapParam(context),
        colEdit(context),
        fileNameLabel(context),
        loadButton(context),
        clearButton(context),
        formSeparator(context),
        optOneShotSepTop(context),
        optOneShotSepBottom(context),
        formCat(context),
        optionalCat(context),
        samplePreview(context),
        padDelaySlider(context),
        padDelayNudge(context),
        optDelaySeparator(context),
        speedSlider(context),
        optSpeedSeparator(context),
        loopCountSlider(context),
        loopCountButtons(context),
        optCountSeparator(context),
        pcmOffsetSlider(context),
        pcmRatioSlider(context),
        loopPointEnableButton(context),
        loopPointStartSlider(context),
        loopPointEndSlider(context),
		qualityPcmComponent(context),
		padEditComponent(context),
        panCat(context),
        noteSlider(context),
        panSlider(context),
        panToLBtn(context),
        panToCBtn(context),
        panToRBtn(context),
        volSlider(context),
        volNudge(context),
        toneSlider(context),
        noiseSlider(context),
        noiseFreqSlider(context),
        toneNoiseValue(context),
        mixSlider(context),
        mixSetTone(context),
        mixSetMix(context),
        mixSetNoise(context),
        oneShotButton(context),
        fixComponent(context),
        ampEnvComponent(context),
        modComponent(context),
        ampModComponent(context),
        pitchEnvComponent(context),
        ssgSwEnv256Component(context),
        ssgSwPEnv256Component(context),
        paramEnvComponent(context, GuiComponentParamEnv::padSpec(ParamModCatalog::rhythm())),
        tapParamComponent(context, ParamModCatalog::rhythm(), true),
        mulDetuneComponent(context),
        lfoComponent(context),
        ssgHwEnv(context),
        ssgHwPEnv(context),
        padTarget(context),
        padTargetSeparator(context)
    {
    }

    void updatePadFileName(const juce::String& fileName);
    void updateSamplePreview();
    void setup(juce::Component& parent, int& tabOrder);

    // TARGET が指すパッドへ、束縛を丸ごと移す。
    void rebind(int index);

    // 読んでいるファイルの名前を処理側から取り直す。
    void updateFileNameFromProcessor();

    // TARGET のつまみ。鍵で動かすために外から触れるようにしてある。
    GuiSlider& targetSlider() { return padTarget; }

    // PARAM ENV[256] (パッド) の形。グラフを描くときに使う
    const GuiComponentStepEnv::Spec& paramEnvSpec() const { return paramEnvComponent.getSpec(); }

    // TARGET の値 (1 から数える)。
    double getTargetValue() const { return padTarget.getValue(); }

    // TARGET が動いたときに呼ぶ。
    std::function<void()> onTargetChange;

    // つまみが動いたときに呼ぶ。上の絵を描き直してもらう。
    std::function<void()> onParamsChanged;

    // 映すものが変わったときに呼ぶ。絵は入れ物のほうが持っている。
    std::function<void(GuiEnvGraphMode)> onGraphModeChange;

    // 簡易表示モードで隠す区分への一括操作
    void bypassHiddenCategories() override;
    void openEnabledCategories() override;
    void closeBypassedCategories() override;
	void layout(juce::Rectangle<int> content);
    void removeLoadButtonListener(AudioPlugin2686VEditor* editor);
    bool isThis(juce::Button* button);
    void layoutFormCat(Rectangle<int>& rect);
    void layoutQualityCat(juce::Rectangle<int>& rect);
    void layoutPanCat(juce::Rectangle<int>& rect);
    void layoutOptionalCat(juce::Rectangle<int>& rect);
    void setupGraph();
    void importToneNoiseParam();

    // ブラウザから直に読ませるための入口。
    void applyToneNoiseParamFile(const juce::File& file);
    // 3.0.0 より前の形式を読む
    void setImportingToneNoiseParams(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeToneNoiseParams(Io::ParamWriter& writer);
    void exportToneNoiseParam();
    // ブラウザから直に渡せるようにした入口。
    void writeToneNoiseParamFile(const juce::File& file);
    void importLfoParam();
    void exportLfoParam();
    void importAmpEnvParam();
    void exportAmpEnvParam();
    void importPitchEnvParam();
    void exportPitchEnvParam();
    void importSsgHwEnvParam();
    void importSsgHwPEnvParam();
    void importWtModParam();
    void importWtAmpModParam();
    void exportSsgHwEnvParam();
    void exportSsgHwPEnvParam();
    void exportWtModParam();
    void exportWtAmpModParam();
    void importSsgSwEnv256Param();
    void exportSsgSwEnv256Param();
    void importSsgSwPEnv256Param();
    void exportSsgSwPEnv256Param();
    void importDetuneParam();
    void exportDetuneParam();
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
    void importPcmPlayParam();

    // ブラウザから直に読ませるための入口。
    void applyPcmPlayParamFile(const juce::File& file);
    // 3.0.0 より前の形式を読む
    void setImportingPcmPlayParams(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writePcmPlayParams(Io::ParamWriter& writer);
    void exportPcmPlayParam();
    // ブラウザから直に渡せるようにした入口。
    void writePcmPlayParamFile(const juce::File& file);
    // 名前で受け渡す。パッドは並びの中のひとつを渡す。
    void readParams(int p, const Io::ParamReader& r);
    void writeParams(int p, Io::ParamWriter& w);
};

class GuiRhythm : public GuiBase
{
    GuiScrollGroup mainGroup;

    GuiComponentPresetName presetName;

    GuiComponentLevel levelComponent;

    // UNISON/HARMONY
    GuiComponentUnison unisonComponent;

    // [[TAP SEQUENCER]]。[[PITCH ENV]] の下 (RHYTHM はグローバルの UNISON の下)
    GuiCategoryLabel tapMajorCat;
    GuiComponentTapSeq tapAmpSeq;
    GuiComponentTapSeq tapPitchSeq;

    // TAP PARAM SEQUENCER と、チャンネルの PARAM ENV[256] (4.3.0)
    GuiComponentTapParam tapParamSeq;
    GuiCategoryLabel paramEnvMajorCat;
    GuiComponentParamEnv paramEnv;

    GuiComponentMidi midiComponent;

    // EDIT 区分 (切り取り・コピー・貼り付け・初期化)
    GuiComponentEdit editComponent;

    GuiCategoryLabel utilityCat;

    // UTILITY の IM/EX のまとまりを出し入れするボタン (4.5.0)
    GuiShowHideButton padIeToggle;
    GuiShowHideButton chIeToggle;
    GuiComponentPathRoot pathRoot;
    GuiTextButton broadcastLevelButton;
    GuiComponentImportExport ieToneNoise;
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
    GuiComponentImportExport ieQuality;
    GuiComponentImportExport iePcmPlay;
    GuiComponentImportExport ieChPadParam;
    NormalSeparator uSep003;
    GuiComponentImportExport ieUnison;
    GuiComponentImportExport ieChParam;
    std::unique_ptr<juce::FileChooser> fileChooser;

    // 設定はひとそろいだけ。TARGET で指し先を切り替える。
    RhythmPadGui padPanel;

    CurveCore* p_curveCore = nullptr;

    // 上に並ぶ絵。こちらはパッドの数だけ置く。
    std::array<GuiTargetCell, RhythmPrValue::pads> cells;

    // 4.0.0: TARGET の大きな枠。指している小さな枠を写す
    GuiTargetCell bigCell;


    // 指し先を一時的に動かして何かをする。
    //
    // 設定はひとそろいしか無いので、TARGET が指していないパッドを
    // 読み書きするには、いったんそこへ繋ぎ替えるしかない。
    // 終わったら必ず元へ戻す。
    void withPad(int index, const std::function<void(RhythmPadGui&)>& fn);
public:
    // 区分の外に持っている素材 (ParamEdit の切り取り・コピー・貼り付け)
    void collectClipAssets(const juce::String& prefix, bool wholeChannel,
        std::map<juce::String, juce::String>& out) override;
    void applyClipAssets(const juce::String& prefix, bool wholeChannel,
        const std::map<juce::String, juce::String>& assets, bool clearOthers) override;

private:
    std::vector<ParamEdit::AssetSlot> clipAssetSlots(const juce::String& prefix, bool wholeChannel);
public:
    GuiRhythm(const GuiContext& context);
                     
    void setup() override;

    // Ctrl + ← / → などで TARGET を動かす
    bool keyPressed(const juce::KeyPress& key) override;

    // 簡易表示モードで隠す区分への一括操作
    void bypassHiddenCategories() override;
    void openEnabledCategories() override;
    void closeBypassedCategories() override;
    void layout(juce::Rectangle<int> content) override;

    // TARGET が今どのパッドを指しているか (0 から数える)。
    int currentPad() const;

    // 指し先を切り替える。設定の束縛と枠線の付け替えをまとめて行う。
    void applyPadTarget();

    // 枠に出す波形とエンベロープを作り直す。
    //
    // 枠はパッドの数だけ同時に出るので、値はつまみからではなく
    // パラメータから直に採る。
    void updatePadPreview(int p);
    void updatePadGraph(int p);
    void layoutUtilityCat(Rectangle<int>& rect);
    void removeLoadButtonListener(AudioPlugin2686VEditor* editor);
    void buttonClicked(juce::Button* button);
	void updatePadFileName(int padIndex, const juce::String& fileName);
    bool isThis(int padIndex, juce::Button* button);
    void updatePresetName(const juce::String& name);
    void initParams();
    void setLevel(float level);
    void importToneNoiseParam(int p);
    void exportToneNoiseParam(int p);
    void importLfoParam(int p);
    void exportLfoParam(int p);
    void importAmpEnvParam(int p);
    void exportAmpEnvParam(int p);
    void importPitchEnvParam(int p);
    void exportPitchEnvParam(int p);
    void importSsgSwEnv256Param(int p);
    void exportSsgSwEnv256Param(int p);
    void importSsgSwPEnv256Param(int p);
    void exportSsgSwPEnv256Param(int p);
    void importDetuneParam(int p);
    void exportDetuneParam(int p);
    void importQualityParam(int p);
    void exportQualityParam(int p);
    void importPcmPlayParam(int p);
    void exportPcmPlayParam(int p);
    void importChParam();

    // ブラウザから直に読ませるための入口。
    // importChParam() からダイアログを外したもの。
    void applyChParamFile(const juce::File& file) override;
    // 3.0.0 より前の形式を読む
    void getImportingPadParams(int p, juce::StringArray& lines, int& index);
    void setImportingChParams(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeChParams(Io::ParamWriter& writer);
    void exportChParam();
    // ブラウザから直に渡せるようにした入口。
    void writeChParamFile(const juce::File& file);
    void importPadChParam(int p);

    // ブラウザから直に読ませるための入口。
    void applyPadChParamFile(int p, const juce::File& file);
    // 3.0.0 より前の形式を読む
    void setImportingPadChParams(int p, juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writePadChParams(int p, Io::ParamWriter& writer);
    void exportPadChParam(int p);
    // ブラウザから直に渡せるようにした入口。
    void writePadChParamFile(int p, const juce::File& file);
};
