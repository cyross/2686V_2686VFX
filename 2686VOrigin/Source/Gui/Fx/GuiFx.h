#pragma once

#include <JuceHeader.h>

#include "Shared/Core/Io/ParamFile.h"
#include <array>
#include <vector>
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Gui/Const/GuiFxText.h"
#include "../../Effect/Fx/Fx.h"
#include "Shared/Gui/Components/FileLabel/FileLabel.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"
#include "Shared/Gui/Components/Separator/ShortSeparator.h"

class GuiFx : public GuiBase
{
    bool isShowRoute = false;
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
            FxGuiText::Group::sfcEcho    // 7: FxType::SpcEcho
        };
    }

    // 「エフェクト」の枠 (4.5.0)。全体の設定 (メイン) と効果ごとの区分を縦に積み、
    // 縦に送る。効果の区分はかける順番に並べる
    GuiScrollGroup fxGroup;

    // ファイルの名前を持つラベル (4.5.0)
    GuiLabelRow effectLabel;
    GuiLabelRow fxOrderLabel;

    GuiCategoryLabel mainCat;

    GuiCategoryLabel tremCat;
    GuiCategoryLabel vibCat;
    GuiCategoryLabel mbcCat;
    GuiCategoryLabel delayCat;
    GuiCategoryLabel reverbCat;
    GuiCategoryLabel filterCat;
    GuiCategoryLabel eq3bCat;
    GuiCategoryLabel sfceCat;

    // 作り終えた部品を「エフェクト」の枠の中身へ移す
    void moveToGroup();

    // 区分ごとの並べ方。FxType の番号で選ぶ
    void layoutMainCat(juce::Rectangle<int>& rect);
    void layoutEffectCat(juce::Rectangle<int>& rect, int type);

    GuiToggleButton bypassToggle;
    NormalSeparator mainSeparator;
    GuiTextButton resetBtn;
    NormalSeparator routeSeparator;
    GuiTextButton showRouteBtn;
    std::array<GuiLabel, NumEffects> routeFx;
    std::array<GuiTextButton, NumEffects> routeUp;
    std::array<GuiTextButton, NumEffects> routeDown;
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
    void exportFxParam();
public:
    GuiFx(const GuiContext& context);

    void setup() override;
    void layout(juce::Rectangle<int> content) override;
    void layoutFxOrder(juce::Rectangle<int>& rect);
    void updateFxOrder();

    // 選んだファイルへ書く
    void writeFxOrderFile(const juce::File& file);
    void writeFxParamFile(const juce::File& file);

    // ファイルを読んで反映する。ブラウザからも、画面へ落としたファイルからも使う。
    void applyFxOrderFile(const juce::File& file);
    void applyFxParamFile(const juce::File& file);
};
