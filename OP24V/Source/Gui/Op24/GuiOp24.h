#pragma once

#include "Shared/Gui/Components/TapSeq/TapSeq.h"
#include "Shared/Gui/Components/TapParam/TapParam.h"
#include "Shared/Gui/Components/PathRoot/PathRoot.h"
#include "Shared/Core/Gui/GuiI18n.h"
#include <JuceHeader.h>
#include "Shared/Gui/Components/ShowHide/ShowHide.h"

#include "Shared/Core/Io/ParamFile.h"
#include "Shared/Gui/Components/FmToOp24/FmToOp24.h"
#include <array>

#include "Shared/Core/Const/ConstGlobal.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiGroupFolds.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiValues.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "../../Gui/Curve/GuiCurve.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "Shared/Gui/Components/StepValues/StepValues.h"
#include "Shared/Gui/Components/Unison/Unison.h"
#include "Shared/Gui/Components/Fix/Fix.h"
#include "Shared/Gui/Components/PitchEnv/PitchEnv.h"
#include "Shared/Gui/Components/Midi/Midi.h"
#include "Shared/Gui/Components/Edit/Edit.h"
#include "Shared/Gui/Components/PitchButtons/PitchButtons.h"
#include "Shared/Gui/Components/LfoOp24/LfoOp24.h"
#include "Shared/Gui/Components/MulDetune/MulDetune.h"
#include "Shared/Processor/Op24/ProcessorOp24Values.h"
#include "Shared/Gui/Components/PresetName/PresetName.h"
#include "Shared/Gui/Components/ImportExport/ImportExport.h"
#include "Shared/Gui/Components/Level/Level.h"
#include "Shared/Gui/Components/CountButtons/CountButtons.h"
#include "Shared/Gui/Components/NudgeSlider/NudgeSliderInt.h"
#include "Shared/Gui/Components/NudgeButtons/NudgeButtons.h"
#include "Shared/Gui/Components/NudgeSlider/NudgeSliderFloat.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"
#include "Shared/Gui/Components/OpSsgWave/OpSsgWave.h"
#include "Shared/Gui/Components/Separator/ShortSeparator.h"
#include "Shared/Gui/Components/Quality/Quality.h"
#include "Shared/Gui/Components/SsgSwEnv256/SsgSwEnv256.h"
#include "Shared/Gui/Components/SsgSwPEnv256/SsgSwPEnv256.h"
#include "Shared/Gui/Components/SsgSwPEnv256/SsgSwPEnv256.h"
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgRouting.h"
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgMatrixDialog.h"
#include "Shared/Gui/Components/AmpEnv/AmpEnv.h"
#include "Shared/Gui/Components/WtMod/WtMod.h"
#include "Shared/Gui/Components/WtAmpMod/WtAmpMod.h"
#include "Shared/Gui/Components/RatioEnv/RatioEnv.h"
#include "Shared/Gui/Components/WavePreview/WavePreview.h"
#include "Shared/Gui/Components/TargetCell/TargetCell.h"
#include "Shared/Gui/Components/NameLabel/NameLabel.h"
#include "Shared/Gui/Components/SsgHwEnv/SsgHwEnv.h"
#include "Shared/Gui/Components/SsgHwPEnv/SsgHwPEnv.h"
#include "Shared/Gui/Components/NudgeButtons/NudgeButtons.h"
#include "Shared/Gui/Components/NudgeSlider/NudgeSliderFloat.h"

#include "Shared/Core/Gui/GuiCopyObj.h"

class AudioPlugin2686V;
class AudioPlugin2686VEditor;

class GuiOp24 : public GuiBase
{
    GuiScrollGroup mainGroup;

    GuiComponentPresetName presetName;

    GuiComponentLevel levelComponent;

    Quality qualityComponent;

    GuiCategoryLabel algFbCat;

    // AlgMatrix。OP24 は決まったアルゴリズムを持たず、いつもマトリックスで組む (4.5.0)
    GuiFmAlgMatrix algMatrixComp;
    GuiFmAlgGraphView algGraphComp;

    // マトリックスはダイアログで編集する (4.5.0)。メイングループには OP 図と、
    // その下にダイアログを開く「編集」ボタンだけを出す
    GuiTextButton algGraphAutoHeightBtn;
    GuiTextButton algMatrixEditBtn;
    GuiFmAlgMatrixDialog algMatrixDialog;

    // Global
    NormalSeparator algFbSep;
    // オペレータごとにつまみを並べる代わりに、対象を選ぶつまみと値のつまみを
    // 1 組ずつ置く。選んでいない OP の値は帯へまとめて描く。
    GuiSlider feedbackTarget;
    GuiComponentNudgeSliderFloat feedbackSlider;
    GuiComponentNudgeButtons feedbackNudge;
    GuiStepValues feedbackValues;

    GuiCategoryLabel panCat;
    GuiToggleButton panpotEnableToggle;
    GuiSlider panpotSlider;
    GuiTextButton panToLBtn;
    GuiTextButton panToCBtn;
    GuiTextButton panToRBtn;

    // オペレーター単位のステレオ化の入り切り (4.5.0)。位置は PANNER の区分で決める
    GuiToggleButton opStereoToggle;

    // SSG Hw Env
    // チップ全体へ掛かる AMP ENV
    GuiComponentAmpEnv ampEnvComponent;
    // チップ全体へ掛かる MODULATION
    GuiComponentWtMod modComponent;
    GuiComponentWtAmpMod ampModComponent;
    GuiComponentSsgHwEnv ssgHwEnv;
    GuiComponentSsgHwPEnv ssgHwPEnv;
    // SSG Sw Env
    GuiComponentSsgSwEnv256 ssgSwEnv256g;
    // チップ全体へ掛かるピッチ側
    GuiComponentSsgSwPEnv256 ssgSwPEnv256g;

    // LFO
    GuiComponentLfoOp24 glLfo;

    // UNISON/HARMONY
    GuiComponentUnison unisonComponent;

    GuiComponentMidi midiComponent;

    // EDIT 区分 (切り取り・コピー・貼り付け・初期化)
    GuiComponentEdit editComponent;

    // オペレーター 1 つぶんの EDIT 区分 (MASK の下)
    GuiComponentUnitEdit opEditComponent;

    // Duplicate Ops Params。フィードバックとアルゴリズムマトリックスも写す
    void duplicateOpsParams(const GuiComponentEdit::OpGroup& from, const GuiComponentEdit::OpGroup& to);

    GuiCategoryLabel utilityCat;

    // UTILITY の IM/EX のまとまりを出し入れするボタン (4.5.0)
    GuiShowHideButton opIeToggle;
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

    // FM 音源のパラメータファイルを読み込む
    GuiTextButton importFmBtn;

    void importFmParams();
    GuiTextButton broadcastLevelButton;
    GuiTextButton copyOpParamBtn;
    GuiSlider copyOpFromSlider;
    GuiSlider copyOpToSlider;
    GuiComponentImportExport ieOpLfo;
    GuiComponentImportExport ieOpDetune;
    GuiComponentImportExport ieOpPitchEnv;
    GuiComponentImportExport ieOpSsgSwEnv256;
    GuiComponentImportExport ieOpSsgSwPEnv256;
    GuiComponentImportExport ieOpSsgHwPEnv;
    GuiComponentImportExport ieOpWtAmpMod;
    GuiComponentImportExport ieOpSsgHwEnv;
    GuiComponentImportExport ieOpWtMod;
    GuiComponentImportExport ieOpPcmPlay;
    GuiComponentImportExport ieOpChParam;
    GuiSlider targerOpSlider;
    NormalSeparator uSep003;
    // ALG/FB (マトリックス) のパラメータファイル (4.5.0)
    GuiComponentImportExport ieAlgFb;
    GuiComponentImportExport ieAmpEnvG;
    GuiComponentImportExport ieSsgHwEnv;
    GuiComponentImportExport ieSsgHwPEnv;
    GuiComponentImportExport ieWtMod;
    GuiComponentImportExport ieWtAmpMod;
    GuiComponentImportExport ieSsgSwEnv256;
    GuiComponentImportExport ieSsgSwPEnv256g;
    GuiComponentImportExport ieLfo;
    GuiComponentImportExport ieUnison;
    GuiComponentImportExport ieQuality;
    GuiComponentImportExport ieChParam;
    std::unique_ptr<juce::FileChooser> fileChooser;

    // 今指しているオペレータの名前。TARGET の隣に出す。
    // ラベル (4.5.0) はここで付ける。枠の見出しにも同じものが出る
    GuiNameLabelEdit opNameLabel;
    static NameLabel::Group opLabels();
    NormalSeparator opTargetSeparator;

    // 一番上の帯の背後へ敷く板。壁紙の上でも読めるようにする
    GuiRowBoard opTargetBoard;

    // 区分を横へ並べる送り台。縦へは送らず、あふれたぶんは横へ送る。
    juce::Viewport stripViewport;
    juce::Component stripCanvas;

    // 区分ごとの枠。基本は 1 列 1 区分。
    GuiScrollGroup colAmp;
    GuiScrollGroup colWs;
    GuiScrollGroup colSsgHwEnv;
    GuiScrollGroup colSsgSwEnv256;
    GuiScrollGroup colAmpMod;
    GuiScrollGroup colPitchEnv;
    GuiScrollGroup colSsgHwPEnv;
    GuiScrollGroup colSsgSwPEnv256;
    GuiScrollGroup colMod;
    GuiScrollGroup colKs;

    // PARAM ENV[256] (4.3.0)。KEY SCALE / MUL/DET / FIX の右に、独立した列で置く
    GuiScrollGroup colParamEnv;
    GuiScrollGroup colTapParam;
    GuiScrollGroup colLfo;
    GuiScrollGroup colMask;

    // WAVE SHAPE の「PSG/SSG」(4.5.0) の区分。選んでいるときだけ WAVE SHAPE の右へ列で並べる
    GuiComponentOpSsgWave opSsgWave;
    // Operator Sliders
    // dr => d1r, sl => d1l, sr => d2r
    GuiComponentMulDetune mulDetune;
    GuiCategoryLabel catAmp;
    GuiSlider tl;
    GuiSlider ar;
    GuiSlider d1r;
    GuiSlider d1l;
    GuiSlider d2r;
    GuiSlider rr;

    GuiCategoryLabel ksCat;
    GuiToggleButton ksEn;
    GuiComboBox ksMode;
    GuiToggleButton ksrMA7;
    GuiComboBox kslMA7;
    GuiSlider ksrOPZ;
    GuiSlider kslOPZ;
    GuiSlider ksBp;
    GuiComboBox ksLc;
    GuiComboBox ksRc;
    GuiSlider ksLd;
    GuiSlider ksRd;
    GuiSlider ksRs;

    GuiCategoryLabel catOptional;
    GuiToggleButton bypass;
    GuiComponentFix fix;
    GuiCategoryLabel catWaveShape;
    GuiComboBox ws;
    NormalSeparator wsSeparator;

    // PCM の等速・音色モード・1 秒モード・ループポイントの上の区切り線 (4.5.0)
    NormalSeparator pcmFixedSpeedSeparator;
    NormalSeparator pcmToneSeparator;
    NormalSeparator pcmOneSecSeparator;
    NormalSeparator pcmLoopPointSeparator;

    // 選んでいる WS の波形を見せるプレビュー
    GuiWavePreview wsPreview;
    GuiTextButton loadPcmBtn;
    GuiTextButton clearPcmBtn;
    GuiLabel pcmFileNameLabel;
    // 再生速度。WS が PCM・WT・WT2 のときだけ効く。
    // ループカウンター。WS の POFF の上に置く。
    GuiComponentNudgeSliderInt loopCount;
    GuiComponentCountButtons loopCountButtons;

    GuiSlider speed;

    GuiSlider pcmOffset;
    GuiSlider pcmRatio;

    // 等速・音色モードと、その端折り方 (4.5.0)。WS が PCM のときだけ出す
    GuiToggleButton pcmFixedSpeed;
    GuiToggleButton pcmTone;
    GuiComboBox pcmToneFit;
    GuiToggleButton pcmOneSec;
    GuiComboBox pcmOneSecLong;
    GuiComboBox pcmOneSecShort;

    // 音色モードではループポイントと等速が効かないので、使えない表示にする
    void updatePcmToneEnabled();

    GuiToggleButton loopPointEnable;
    GuiSlider loopPointStart;
    GuiSlider loopPointEnd;
    GuiTextButton loadWtBtn;
    GuiTextButton clearWtBtn;
    GuiLabel wtFileNameLabel;
    GuiTextButton loadWt2Btn;
    GuiTextButton clearWt2Btn;
    GuiLabel wt2FileNameLabel;
    GuiCategoryLabel catSsgEnv;
    GuiComboBox se;
    GuiSlider seFreq;

    // 選んだ形を見せる。チャンネル全体のほうには前からあるが、
    // オペレータごとのものには無かった。
    GuiWavePreview sePreview;

    // LFO
    GuiComponentLfoOp24 lfo;

    // Pitch ADSR
    GuiComponentPitchEnv pitchEnv;
    // SSG SW Env

    GuiComponentSsgSwEnv256 ssgSwEnv256;
    GuiComponentSsgSwPEnv256 ssgSwPEnv256;
    GuiComponentSsgHwPEnv ssgHwPEnvOp;
    GuiComponentWtAmpMod wtAmpModOp;

    // TL ENV。オペレーターの AMP ENV 区分のすぐ下 (同じ列)
    // PARAM ENV[256] (オペレーター)。4.0.0 の TL ENV の代わり。TARGET の初期値は TL
    GuiComponentParamEnv opParamEnv;

    // TAP PARAM SEQUENCER (オペレーター)。そのオペレーターのパラメータを打鍵ごとに置き換える
    GuiComponentTapParam opTapParam;

    GuiComponentSsgHwEnv ssgHwEnvOp;
    GuiComponentWtMod wtModOp;

    // 左右と前後の位置と、横幅 (メートル, 4.5.0)。キャリアとして出力へ足すときだけ効く
    GuiCategoryLabel catPanner;
    GuiSlider stereoPan;
    GuiSlider stereoDepth;
    GuiToggleButton stereoUseWidth;
    GuiSlider stereoWidth;

    // OP STEREO が入っていて、OP がキャリアのときだけ動かせる
    void updateStereoEnabled();

    GuiCategoryLabel catMask;
    GuiToggleButton mask; // Mask
    NormalSeparator mmlSeparator;
    GuiMmlButton mml;

    GuiToggleButton rgEn;
    NormalSeparator rgSeparator;
    GuiSlider rgAr;
    GuiSlider rgD1r;
    GuiSlider rgD2r;
    GuiSlider rgD1l;
    GuiSlider rgRr;
    GuiSlider rgTl;

    NormalSeparator optionalSeparator;
    GuiToggleButton sus; // Sus
    // 押してから鳴り始めるまでの間 (秒)。OPTIONAL の一番上に置く。
    GuiComponentNudgeSliderFloat opDelay;
    GuiComponentNudgeButtons opDelayNudge;
    NormalSeparator opDelaySeparator;

    GuiToggleButton xof; // Xof
    GuiToggleButton kor;

    // アタックが登り着くレベル (AL。4.5.0)。KOR の下に区切り線を引き、SHOW AL / HIDE AL で出し入れする
    NormalSeparator alSeparator;
    GuiShowHideButton alToggle;
    GuiToggleButton alEnable;
    GuiSlider attackLevel;

    // AL は USE AL が入っていて、OP が鳴るときだけ動かせる
    void updateAttackLevelEnabled();

    void applyMmlString(const juce::String& mml);

    // チップ全体のエンベロープを見るグラフ
    GuiEnvelopeGraph gGraph;
    GuiToggleButton gGraphBtnAmp;
    GuiToggleButton gGraphBtnSsg256;
    GuiToggleButton gGraphBtnSsgP256;
    GuiToggleButton gGraphBtnParam;
    NormalSeparator gGraphSeparator;

    enum class GlobalGraphMode { Amp, SsgSw256, SsgSwP256, ParamEnv256 };
    GlobalGraphMode currentGlobalGraphMode = GlobalGraphMode::Amp;

    // 上に並ぶ絵。オペレータの数だけ置く。
    std::array<GuiTargetCell, Op24PrValue::ops> cells;

    // GuiTargetCell は既定の作り方を持たないので、オペレーターの数だけ並べて作る
    template <size_t... Is>
    static std::array<GuiTargetCell, sizeof...(Is)> makeCells(const GuiContext& context, std::index_sequence<Is...>)
    {
        return { ((void)Is, GuiTargetCell(context))... };
    }

    // 4.0.0: TARGET の大きな枠。指している小さな枠を写す
    GuiTargetCell bigCell;

    // どのエンベロープを映すかの切り替え。絵ごとではなく、まとめて 1 つ。
    // TARGET のすぐ右へ置く。
    GuiToggleButton graphBtnAmp;
    GuiToggleButton graphBtnPitch;
    GuiToggleButton graphBtnSsg256;
    GuiToggleButton graphBtnSsgP256;
    GuiToggleButton graphBtnParam;

    GuiEnvGraphMode currentGraphMode = GuiEnvGraphMode::Amp;

    // 枠の幅の畳み (4.3.0)。見出しを押すと幅が 30px になる
    GuiGroupFolds groupFolds{ ctx, GuiGroupFoldKey::opzx7 };

    CurveCore* p_curveCore = nullptr;

    bool isUpdatingGraph = false;

    // アルゴリズムから出した「鳴っているオペレータ」の表。
    //
    // つまみは TARGET のぶんしか無くなったので、押せるかどうかで
    // 判じられない。鍵で番号を押したときの入り口で見る。
    std::array<bool, Op24PrValue::ops> opActive{};

    // 出力へ直に音を足しているオペレーター (キャリア)
    std::array<bool, Op24PrValue::ops> opCarrier{};

    // MML の窓へ出す案内。札からも鍵からも同じものを使う。
    static inline const juce::String mmlHint =
        I18n::pick(u8"MML風にパラメータを入力してください。 例: AR:31 AR31 DT-1 等", u8"Type the parameters MML-style. For example: AR:31 AR31 DT-1");

    void updateOpGraph(int opIndex);
    void updateOpGraphs();
    void setGraphMode(GuiEnvGraphMode mode);

    // TARGET が今どのオペレータを指しているか (0 から数える)。
    int currentOp() const;

    // TARGET が指すオペレータへ、設定の束縛を丸ごと移す。
    void rebind(int opIndex);

    // 指し先を切り替える。束縛と枠線の付け替えをまとめて行う。
    void applyOpTarget();

    // 指し先を一時的に動かして何かをする。
    //
    // 設定はひとそろいしか無いので、TARGET が指していないオペレータを
    // 読み書きするには、いったんそこへ繋ぎ替えるしかない。
    void withOp(int opIndex, const std::function<void()>& fn);

    // 設定ひとそろいの置き方
    void layoutOpPanel(juce::Rectangle<int> area);
public:
    // 区分の外に持っている素材 (ParamEdit の切り取り・コピー・貼り付け)
    void collectClipAssets(const juce::String& prefix, bool wholeChannel,
        std::map<juce::String, juce::String>& out) override;
    void applyClipAssets(const juce::String& prefix, bool wholeChannel,
        const std::map<juce::String, juce::String>& assets, bool clearOthers) override;

private:
    std::vector<ParamEdit::AssetSlot> clipAssetSlots(const juce::String& prefix, bool wholeChannel);
public:
    GuiOp24(const GuiContext& context);

    void setup() override;

    // 簡易表示モードで隠す区分への一括操作
    void bypassHiddenCategories() override;
    void openEnabledCategories() override;
    void closeBypassedCategories() override;
    void layout(juce::Rectangle<int> content) override;

    // 選んだ OP へ FB のつまみを束縛し直す。帯の描き直しもここでやる。
    void rebindFeedback();
    void refreshFeedbackValues();

    // FB の量を初期値へ戻す (ALG/FB のファイルに無い OP)
    void resetFeedbackValue(int opIndex);

    // OP ごとの FB。つまみは 1 組しか束縛されていないので APVTS から直に読み書きする。
    float getFeedbackValue(int opIndex) const;
    void setFeedbackValue(int opIndex, float value);
    // 素材の名前を出す枠はひとそろいしか無い。指していないオペレータの
    // 名前が来ても、画面に出すところが無いので何もしない。
    // 指し先が変わったときは rebind が引き直す。
    void updatePcmFileName(int opIndex, const juce::String& fileName) {
        // 素材が変わったので、そのオペレータの枠の波形を描き直す。
        // 枠は TARGET と関係なく全部出ているので、名前より先に行う。
        updateCellWs(opIndex);

        if (opIndex != currentOp()) return;

        pcmFileNameLabel.setText(fileName, juce::dontSendNotification);

        // 波形メモリ / PCM が入れ替わったので、WS のプレビューも合わせる
        updateWsPreview();
    }
    void updateWtFileName(int opIndex, const juce::String& fileName) {
        // 素材が変わったので、そのオペレータの枠の波形を描き直す。
        // 枠は TARGET と関係なく全部出ているので、名前より先に行う。
        updateCellWs(opIndex);

        if (opIndex != currentOp()) return;

        wtFileNameLabel.setText(fileName, juce::dontSendNotification);

        // 波形メモリ / PCM が入れ替わったので、WS のプレビューも合わせる
        updateWsPreview();
    }
    void updateWt2FileName(int opIndex, const juce::String& fileName) {
        // 素材が変わったので、そのオペレータの枠の波形を描き直す。
        // 枠は TARGET と関係なく全部出ているので、名前より先に行う。
        updateCellWs(opIndex);

        if (opIndex != currentOp()) return;

        wt2FileNameLabel.setText(fileName, juce::dontSendNotification);

        // 波形メモリ / PCM が入れ替わったので、WS のプレビューも合わせる
        updateWsPreview();
    }
    void updateAllPcmFileName(const juce::String& fileName) {
        pcmFileNameLabel.setText(fileName, juce::dontSendNotification);
    }
    void updateAllWtFileName(const juce::String& fileName) {
        wtFileNameLabel.setText(fileName, juce::dontSendNotification);
    }
    void updateAllWt2FileName(const juce::String& fileName) {
        wt2FileNameLabel.setText(fileName, juce::dontSendNotification);
    }
    void updateOpEnable(int idx, bool enable);
    void updateOnWsChange();
    void updateWsPreview();
    void updateCellWs(int opIndex);
    void fillWsPreview(GuiWavePreview& preview, int opIndex);
    void updateAlgorithmMatrixDisplay();
    void updateRgDisplayAsOp(bool rgMode);
    void updatePresetName(const juce::String& name);
    bool keyPressed(const juce::KeyPress& key) override;
    void copyFmParamsToString();
    void copyFmParamsToObject();
    void pasteFmParamsFromObject();
    void initParams();
    void layoutUtilityCat(Rectangle<int>& rect);
    void layoutOpMaskCat(juce::Rectangle<int>& rect);
    void layoutQualityCat(juce::Rectangle<int>& rect);
    void layoutPanpotCat(juce::Rectangle<int>& rect);
    void updateSePreview();
    void layoutOpSsgEnvCat(juce::Rectangle<int>& rect);
    void layoutOpOptionalCat(juce::Rectangle<int>& rect);
    void layoutOpPannerCat(juce::Rectangle<int>& rect);
    void layoutOpKsCat(juce::Rectangle<int>& rect, bool rgMode);
    void layoutOpAmpCat(juce::Rectangle<int>& rect, bool rgMode);
    void layoutOpWsCat(juce::Rectangle<int>& rect, int selectedWs);
    void setupOpGraphWiring();

    // チップ全体のグラフ
    void setupGlobalGraph();
    void layoutGlobalGraph(juce::Rectangle<int>& rect);
    void updateGlobalGraph();
    void setGlobalGraphMode(GlobalGraphMode mode);
    void setLevel(float level);
    void copyParams(CopyOp24& copyObj);
    void copyOpParams(int p, CopyOp24Op& copyObj);
    void pasteParams(CopyOp24& copyObj);
    void pasteOpParams(int p, CopyOp24Op& copyObj);
    void importOpLfoParam(int opIndex);
    void exportOpLfoParam(int opIndex);
    void importPitchEnvParam(int opIndex);
    void exportPitchEnvParam(int opIndex);
    void importSsgSwEnv256Param(int opIndex);
    void exportSsgSwEnv256Param(int opIndex);
    void importSsgSwPEnv256Param(int opIndex);
    void exportSsgSwPEnv256Param(int opIndex);
    void importOpSsgHwPEnvParam(int opIndex);
    void exportOpSsgHwPEnvParam(int opIndex);
    void importOpWtAmpModParam(int opIndex);
    void exportOpWtAmpModParam(int opIndex);
    void importOpSsgHwEnvParam(int opIndex);
    void exportOpSsgHwEnvParam(int opIndex);
    void importOpWtModParam(int opIndex);
    void exportOpWtModParam(int opIndex);
    void importDetuneParam(int opIndex);
    void exportDetuneParam(int opIndex);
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
    void importOpPcmPlayParam(int opIndex);

    // ブラウザから直に読ませるための入口。
    void applyOpPcmPlayParamFile(int opIndex, const juce::File& file);
    // 3.0.0 より前の形式を読む
    void setImportingOpPcmPlayParams(int opIndex, juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeOpPcmPlayParams(int opIndex, Io::ParamWriter& writer);
    void exportOpPcmPlayParam(int opIndex);
    // ブラウザから直に渡せるようにした入口。
    void writeOpPcmPlayParamFile(int opIndex, const juce::File& file);
    void importChParam();

    // ブラウザから直に読ませるための入口。
    // importChParam() からダイアログを外したもの。
    void applyChParamFile(const juce::File& file) override;
    // 3.0.0 より前の形式を読む
    void getImportingOpParams(int opIndex, juce::StringArray& lines, int& index);
    void setImportingChParams(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeChParams(Io::ParamWriter& writer);
    void exportChParam();
    // ブラウザから直に渡せるようにした入口。
    void writeChParamFile(const juce::File& file);
    void importOpChParam(int opIndex);

    // ブラウザから直に読ませるための入口。
    void applyOpChParamFile(int opIndex, const juce::File& file);
    // 3.0.0 より前の形式を読む
    void setImportingOpChFileParams(int opIndex, juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeOpChFileParams(int opIndex, Io::ParamWriter& writer);
    void exportOpChParam(int opIndex);
    // ブラウザから直に渡せるようにした入口。
    void writeOpChParamFile(int opIndex, const juce::File& file);
    // 名前で受け渡す。オペレータは並びの中のひとつを渡す。
    void readOpParams(int opIndex, const Io::ParamReader& r);
    void writeOpParams(int opIndex, Io::ParamWriter& w);

    // チャンネル 1 つぶん。
    void readChParams(const Io::ParamReader& reader);
};
