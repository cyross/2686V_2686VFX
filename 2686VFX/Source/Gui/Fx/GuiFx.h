#pragma once

#include <JuceHeader.h>

#include "Shared/Core/Io/ParamFile.h"
#include <array>
#include <vector>
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiGroupFolds.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Gui/Components/AmpEnv/AmpEnv.h"
#include "Shared/Gui/Components/SsgHwEnv/SsgHwEnv.h"
#include "Shared/Gui/Components/SsgHwPEnv/SsgHwPEnv.h"
#include "Shared/Gui/Components/SsgSwEnv256/SsgSwEnv256.h"
#include "Shared/Gui/Components/TapSeq/TapSeq.h"
#include "Shared/Gui/Components/LfoOpzx7/LfoOpzx7.h"
#include "Shared/Gui/Components/PitchEnv/PitchEnv.h"
#include "Shared/Gui/Components/SsgSwPEnv256/SsgSwPEnv256.h"
#include "Shared/Gui/Components/WtMod/WtMod.h"
#include "Shared/Gui/Components/WtAmpMod/WtAmpMod.h"
#include "Shared/Gui/Components/MulDetune/MulDetune.h"
#include "Shared/Gui/Components/Unison/Unison.h"
#include "Shared/Gui/Components/Level/Level.h"
#include "Shared/Gui/Components/Quality/QualityPcm.h"
#include "Shared/Gui/Components/Quality/QualityDac.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "./GuiFxModText.h"
#include "../../Effect/Fx/Fx.h"
#include "Shared/Gui/Components/FileLabel/FileLabel.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"
#include "./GuiFxKeyAssign.h"
#include "Shared/Gui/Components/Separator/ShortSeparator.h"

class GuiFx : public GuiBase, private juce::Timer
{
    // テストから見出しの塗り直しを呼ぶ口。テストでは時計が回らないため。
    friend struct GuiFxTestAccess;

    // 順番の設定は最初から開いておく。メインが縦長の 1 列になり、丈が足りる。
    bool isShowRoute = true;
    std::vector<int> order = { 0 };
    // 掛ける順番の行に出す名前。区分の見出しと同じものを使う。
    //
    // 言語で変わるので、静的な置き場には持たない。プログラムが始まる前に
    // 作ると、言語が決まる前の文字列で固まってしまう。
    static std::array<juce::String, NumEffects> effectNames()
    {
        return {
            FxGuiText::Group::fxFilter,  // 0: FxType::Filter
            FxGuiText::Group::fxEq3B,    // 1: FxType::Eq3b
            FxGuiText::Group::fxTremolo, // 2: FxType::Tremolo
            FxGuiText::Group::fxVibrato, // 3: FxType::Vibrato
            FxGuiText::Group::fxMbc,     // 4: FxType::ModernBitCrusher
            FxGuiText::Group::fxDelay,   // 5: FxType::Delay
            FxGuiText::Group::fxReverb,  // 6: FxType::Reverb
            FxGuiText::Group::sfcEcho,   // 7: FxType::SpcEcho
            FxGuiText::Group::fxPcm,     // 8: FxType::PcmBitCrusher
            FxGuiText::Group::fxNr       // 9: FxType::NoiseReduction
        };
    }

    GuiGroup mainGroup;

    // ファイルの名前を持つラベル (4.5.0)
    GuiLabelRow effectLabel;
    GuiLabelRow fxOrderLabel;

    // メイン以外はここへ入れて、横へまとめてスクロールさせる。
    // 1 つの枠を上下いっぱいに使うので、縦には送らない。
    juce::Viewport stripViewport;
    juce::Component stripCanvas;

    // 作り終えた部品を、メインに残すもの以外まとめて移す。
    void moveToStrip();

    // 出力へ掛ける変調。音源ではチャンネルごとに持っていたものを、
    // ここでは出力に対して 1 組だけ持つ。
    //
    // 縦に積むと入りきらないので、機能ごとに列を分ける。列の中は
    // スクロールできるので、中身が伸びても見切れない。
    // 変調の入り切り。効果と同じくバイパスなので、エフェクターの枠へ
    // 一緒に置く。区切り線で本体のバイパスと分ける。
    NormalSeparator modSwitchSeparator;

    GuiToggleButton envBypassToggle;
    GuiToggleButton lfoBypassToggle;
    GuiToggleButton pitchBypassToggle;
    GuiToggleButton shiftBypassToggle;

    GuiScrollGroup modAmpEnvGroup;
    GuiScrollGroup modSsgHwEnvGroup;
    GuiScrollGroup modWtAmpModGroup;
    GuiScrollGroup modSsgSwEnv256Group;
    GuiScrollGroup modLfoGroup;
    GuiScrollGroup modPitchEnvGroup;
    GuiScrollGroup modSsgSwPEnv256Group;

    // AMP / PITCH SEQUENCER (4.0.0)
    GuiScrollGroup modTapAmpGroup;
    GuiScrollGroup modTapPitchGroup;
    GuiScrollGroup modWtModGroup;
    GuiScrollGroup modSsgHwPEnvGroup;
    GuiScrollGroup modMulDetuneGroup;
    GuiScrollGroup modUnisonGroup;

    GuiComponentAmpEnv ampEnvComponent;
    GuiComponentSsgHwEnv ssgHwEnvComponent;
    GuiComponentWtAmpMod wtAmpModComponent;
    GuiComponentSsgSwEnv256 ssgSwEnv256Component;
    GuiComponentLfoOpzx7 lfoComponent;
    GuiComponentPitchEnv pitchEnvComponent;
    GuiComponentSsgSwPEnv256 ssgSwPEnv256Component;
    GuiComponentTapSeq tapAmpSeq;
    GuiComponentTapSeq tapPitchSeq;
    GuiComponentWtMod wtModComponent;
    GuiComponentSsgHwPEnv ssgHwPEnvComponent;
    GuiComponentMulDetune mulDetuneComponent;
    GuiComponentUnison unisonComponent;

    // WT PITCH MOD の速さは実機では搬送波との比。エフェクトには搬送波が
    // 無いので、その代わりの周波数をここで決められるようにしてある。
    GuiSlider wtModBaseFreqSlider;

    // 「エフェクト」の枠 (4.5.0)。効果ごとの区分を、かける順に縦に積んで縦に送る。
    // 変調の列と一緒に横へ送る板の、いちばん左の列に置く
    GuiScrollGroup fxGroup;

    // 区分ごとの並べ方。FxType の番号で選ぶ
    void layoutEffectCat(juce::Rectangle<int>& rect, int type);

    GuiCategoryLabel tremCat;
    GuiCategoryLabel vibCat;
    GuiCategoryLabel mbcCat;
    GuiCategoryLabel delayCat;
    GuiCategoryLabel reverbCat;
    GuiCategoryLabel filterCat;
    GuiCategoryLabel eq3bCat;
    GuiCategoryLabel sfceCat;

    // 2686V PCM Bit Crusher。実機のレートとビットの刻みで落とす。
    GuiCategoryLabel pcmCat;

    // ノイズリダクション。音源の QUALITY (PCM) のゲートと高域カット。
    GuiCategoryLabel nrCat;

    GuiToggleButton bypassToggle;

    // 出力の音量 (LEVEL)。部品はチャンネルと同じものを、DELAY 抜きで使う。
    GuiComponentLevel levelComponent;

    // levelComponent がこの画面へ置いた部品。横へ送る板へ移さずに
    // メインへ残すため、作ったときに控えておく。
    std::vector<juce::Component*> levelParts;

    NormalSeparator mainSeparator;
    GuiTextButton resetBtn;
    NormalSeparator routeSeparator;
    GuiTextButton showRouteBtn;
    std::array<GuiLabel, NumEffects> routeFx;
    std::array<GuiTextButton, NumEffects> routeUp;
    std::array<GuiTextButton, NumEffects> routeDown;
    // 変調を動かす鍵盤の割り当て。ファイルの読み書きの上に置く。
    GuiFxKeyAssign keyAssign;

    // キーアサインのカスタマイズでは、割り当てた鍵盤が押されている区分
    // だけ見出しを明るくし、ほかは灰にする。シングルでは全部明るいまま。
    void updateKeyAssignTitles();

    // 鍵盤の押し離しを見に行く
    void timerCallback() override;
    static inline constexpr int keyAssignTitleHz = 30;

    NormalSeparator fileSeparator;
    GuiTextButton importFxOrderBtn;
    GuiTextButton exportFxOrderBtn;
    GuiTextButton importFxParamBtn;
    GuiTextButton exportFxParamBtn;
    std::unique_ptr<juce::FileChooser> fileChooser;

    // 以降、エフェクトごとの設定

    // トレモロ(Tremolo)
    GuiToggleButton tBypassBtn;
    NormalSeparator tSeparator;
    GuiSlider tRateSlider, tDepthSlider;
    GuiSlider tMixSlider;
    GuiTextButton tDryBtn, tHalfBtn, tWetBtn;

    // ビブラート(Vibrato)
    GuiToggleButton vBypassBtn;
    NormalSeparator vSeparator;
    GuiSlider vRateSlider, vDepthSlider;
    GuiSlider vMixSlider;
    GuiTextButton vDryBtn, vHalfBtn, vWetBtn;

    // ビットクラッシャー(Modern Bit Crusher)
    GuiToggleButton mbcBypassBtn;
    NormalSeparator mbcSeparator;
    GuiSlider mbcRateSlider, mbcBitsSlider;
    GuiSlider mbcMixSlider;
    GuiTextButton mbcDryBtn, mbcHalfBtn, mbcWetBtn;

    // ディレイ(Delay)
    GuiToggleButton dBypassBtn;
    NormalSeparator dSeparator;
    GuiSlider dTimeSlider, dFbSlider;
    GuiSlider dMixSlider;
    GuiTextButton dDryBtn, dHalfBtn, dWetBtn;

    // Reverb
    GuiToggleButton rBypassBtn;
    NormalSeparator rSeparator;
    GuiSlider rSizeSlider, rDampSlider;
    GuiSlider rMixSlider;
    GuiTextButton rDryBtn, rHalfBtn, rWetBtn;

    // Filter
    GuiToggleButton flBypassBtn;
    NormalSeparator flSeparator;
    GuiComboBox flTypeSelector;

    GuiToggleButton pcmBypassBtn;
    NormalSeparator pcmSeparator;

    // 実機に合わせて BIT・RATE・INTERP をまとめて入れる
    GuiComponentDac pcmDac;
    GuiComboBox pcmBitSelector, pcmRateSelector, pcmInterpSelector;

    // ビットの一覧は QUALITY のものを借りるが、頭の 12 個だけを出す。
    // 13 以降は ADPCM などの圧縮で、曲の頭から順に符号化するもの。
    // 流れてくる音を塊ごとに切って符号化すると継ぎ目で音が飛ぶため、
    // ここでは扱わない。
    static std::vector<SelectItem>& getPcmBitItems();
    GuiSlider pcmMixSlider;
    GuiTextButton pcmDryBtn, pcmHalfBtn, pcmWetBtn;

    // 間引く前に高域を切る (音源の QUALITY (PCM) の NR: Resample)
    GuiToggleButton pcmNrResampleToggle;

    // ノイズリダクション(Noise Reduction)
    GuiToggleButton nrBypassBtn;
    NormalSeparator nrSeparator;
    GuiComboBox nrRateSelector;

    // RATE を通さない (LPF はホストのレートを基準にする)
    GuiToggleButton nrRateBypassToggle;
    GuiToggleButton nrGateToggle;
    GuiSlider nrGateLevelSlider;
    GuiComboBox nrLpfSelector;
    GuiSlider nrMixSlider;
    GuiTextButton nrDryBtn, nrHalfBtn, nrWetBtn;
    GuiSlider flFreqSlider;
    GuiSlider flQSlider;
    GuiSlider flMixSlider;
    GuiTextButton flDryBtn, flHalfBtn, flWetBtn;

    // 3Band EQ
    GuiToggleButton eq3bBypassBtn;
    NormalSeparator eq3bSeparator;
    GuiSlider eq3bLowGainDbSlider;
    GuiSlider eq3bMidFreqSlider;
    GuiSlider eq3bMidGainDbSlider;
    GuiSlider eq3bHighGainDbSlider;
    GuiSlider eq3bMixSlider;
    GuiTextButton eq3bDryBtn, eq3bHalfBtn, eq3bWetBtn;

    // SFC Echo
    GuiToggleButton sfceBypassBtn;
    NormalSeparator sfceSeparator;
    GuiSlider sfceTimeSlider, sfceFbSlider;
    GuiSlider sfceFirCoef0Slider, sfceFirCoef1Slider;
    GuiSlider sfceFirCoef2Slider, sfceFirCoef3Slider;
    GuiSlider sfceFirCoef4Slider, sfceFirCoef5Slider;
    GuiSlider sfceFirCoef6Slider, sfceFirCoef7Slider;
    GuiSlider sfceMixSlider;
    GuiTextButton sfceDryBtn, sfceHalfBtn, sfceWetBtn;

    void updateFilterEnabled();
    void updateTremoloEnabled();
    void updateVibratoEnabled();
    void updateMBCEnabled();
    void updatePcmEnabled();
    void updateNrEnabled();
    void updateDelayEnabled();
    void updateReverbEnabled();
    void updateEq3bEnabled();
    void updateSfcEchoEnabled();
    void importFxOrder();

    // 3.0.0 より前の形式を読む
    void setImportingFxOrder(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeFxOrder(Io::ParamWriter& writer);
    void exportFxOrder();
    void importFxParam();

    // 3.0.0 より前の形式を読む
    void setImportingFxParams(juce::StringArray& lines, int& index);

    // 書き出す中身。エクスポートと変換の両方から使う。
    void writeFxParams(Io::ParamWriter& writer);

    // 読み込む中身
    void readFxParams(const Io::ParamReader& reader);
    void exportFxParam();
    // 枠の幅の畳み (4.3.0)。見出しを押すと幅が 30px になる。
    // 全て開く・全て閉じるのボタンは、編集画面の CPHIST の左にある
    GuiGroupFolds groupFolds{ ctx, GuiGroupFoldKey::fx };
public:
    // 枠を全て畳む / 全て開く。編集画面の「><」「<>」から呼ぶ
    void setAllGroupsFolded(bool folded) { groupFolds.setAllFolded(folded); }

    // FX のパラメータを初期値へ戻す。編集画面の INIT から呼ぶ。
    void initParams();
    GuiFx(const GuiContext& context);

    void setup() override;

    // 簡易表示モードで隠す区分への一括操作
    void bypassHiddenCategories() override;
    void openEnabledCategories() override;
    void closeBypassedCategories() override;
    void layout(juce::Rectangle<int> content) override;
    void layoutFxOrder(juce::Rectangle<int> rect);
    void updateFxOrder();

    // ファイルを読んで反映する。ブラウザからも、画面へ落としたファイルからも使う。
    void applyFxOrderFile(const juce::File& file);
    void applyFxParamFile(const juce::File& file);
};
