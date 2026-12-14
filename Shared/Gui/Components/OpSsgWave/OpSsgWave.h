#pragma once

#include <JuceHeader.h>

#include <functional>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Fm/FmSsgWaveParams.h"
#include "Shared/Core/Io/ParamFile.h"
#include "../ToneNoiseValue/ToneNoiseValue.h"
#include "../WaveHold/WaveHold.h"
#include "../RatioEnv/RatioEnv.h"
#include "../Separator/NormalSeparator.h"

// ============================================================================
// FM のオペレーターの波形「PSG/SSG」の区分 (4.5.0)
// ============================================================================
// OPZX7 / OP24 の WAVE SHAPE で「73 ★★ PSG/SSG」を選んだときに出す区分を、
// SSG チャンネルから移してまとめたもの。1 区分を 1 列にして、タブの帯へ横に並べる。
//
//   FORM                  : FORM (Pulse / Triangle・Saw)・T.LEVEL・N.LEVEL・N.FREQ・VALUE・MIX
//   OPTIONAL              : SPEED (オペレーターの SPEED) とホールド
//   DUTY                  : 矩形波のデューティ比          (FORM が Pulse のとき)
//   DUTY RATIO ENVELOPE   : デューティ比のエンベロープ    (FORM が Pulse のとき)
//   TRIANGLE / SAW        : 三角波 / ノコギリ波           (FORM が Triangle / Saw のとき)
//   PEAK RATIO ENVELOPE   : 頂点のエンベロープ            (FORM が Triangle / Saw のとき)
//   NOISE                 : ノイズ
//
// つまみはひとそろいだけ持ち、TARGET のオペレーターへ rebind で付け替える。
// 区分の右クリックで、区分ごとにファイルへ読み書きできる (UTILITY には置かない)。
class GuiComponentOpSsgWave
{
public:
    enum Column { Form, Optional, Duty, DutyEnv, Tri, PeakEnv, Noise, ColumnCount };

    explicit GuiComponentOpSsgWave(const GuiContext& context);

    // strip は列を並べる板。code はオペレーターの頭 (OPZX7_OP0 など)。
    // paramDir は区分のファイルの置き場 (TONE/NOISE と同じところ)。
    // onChanged は波形の形が変わりうる値が動いたときに呼ぶ (プレビューの描き直し)
    void setupComponent(juce::Component& strip, const juce::String& code, int& tabOrder,
        juce::String& paramDir, std::function<void()> onChanged);

    void rebind(const juce::String& code);

    GuiScrollGroup& column(Column c);

    // 列の畳み具合を覚える名前
    static const char* foldName(Column c);

    // FORM で出す列が変わる。WAVE SHAPE が PSG/SSG でないときは、どの列も出さない
    bool isColumnShown(Column c) const;

    void layoutColumn(Column c, juce::Rectangle<int>& rect);

    // オペレーターのパラメータファイルの中身 ("ssg" のまとまり)
    void readParams(const Io::ParamReader& reader);
    void writeParams(Io::ParamWriter& writer);

    // プレビュー用に、オペレーターの設定をパラメータから組む
    static FmSsgWaveParams paramsOf(juce::AudioProcessorValueTreeState& apvts, const juce::String& code);

private:
    // 部品はみな値で持つ (タブへ渡される GuiContext は組み立ての間だけの一時のもの)
    GuiContext ctx;

    juce::String* paramDir = nullptr;
    std::function<void()> onChanged;

    GuiScrollGroup colForm;
    GuiScrollGroup colOptional;
    GuiScrollGroup colDuty;
    GuiScrollGroup colDutyEnv;
    GuiScrollGroup colTri;
    GuiScrollGroup colPeakEnv;
    GuiScrollGroup colNoise;

    // ---- FORM
    GuiCategoryLabel formCat;
    GuiComboBox waveSelector;
    NormalSeparator formSeparator;
    GuiSlider toneSlider;
    GuiSlider noiseSlider;
    GuiSlider noiseFreqSlider;
    GuiComponentToneNoiseValue toneNoiseValue;
    GuiToggleButton noiseOnNoteButton;
    GuiSlider mixSlider;
    GuiTextButton mixSetTone;
    GuiTextButton mixSetMix;
    GuiTextButton mixSetNoise;

    // ---- OPTIONAL
    GuiCategoryLabel optionalCat;
    GuiSlider speedSlider;
    GuiComponentWaveHold waveHold;

    // ---- DUTY
    GuiCategoryLabel dutyCat;
    GuiComboBox dutyModeSelector;
    GuiComboBox dutyPresetSelector;
    GuiSlider dutyVarSlider;
    GuiToggleButton dutyFcButton;
    GuiSlider dutyFcFlucSlider;
    GuiToggleButton dutyMoreFcButton;
    GuiToggleButton dutyMoreNesButton;
    GuiToggleButton dutyMoreSsgButton;
    GuiToggleButton dutyInvertButton;

    // ---- DUTY RATIO ENVELOPE
    GuiComponentDutyRatioEnv dutyEnv;

    // ---- TRIANGLE / SAW
    GuiCategoryLabel triCat;
    GuiToggleButton triKeyTrackButton;
    GuiSlider triFreqSlider;
    GuiToggleButton triMoreFcButton;
    GuiSlider triPeakSlider;
    GuiTextButton triSetSawDown;
    GuiTextButton triSetTri;
    GuiTextButton triSetSawUp;

    // ---- PEAK RATIO ENVELOPE
    GuiComponentPeakRatioEnv peakEnv;

    // ---- NOISE
    GuiCategoryLabel noiseCat;
    GuiToggleButton noiseMoreFcButton;

    void changed() { if (onChanged) onChanged(); }

    bool isPulse() const { return waveSelector.getSelectedItemIndex() == 0; }

    // 区分ごとのファイル
    void importFile(const juce::String& kind, std::function<void(const juce::File&)> apply);
    void exportFile(const juce::String& kind, const juce::String& extension, std::function<void(const juce::File&)> write);

    void readForm(const Io::ParamReader& r);
    void writeForm(Io::ParamWriter& w);
    void readOptional(const Io::ParamReader& r);
    void writeOptional(Io::ParamWriter& w);
    void readDuty(const Io::ParamReader& r);
    void writeDuty(Io::ParamWriter& w);
    void readTri(const Io::ParamReader& r);
    void writeTri(Io::ParamWriter& w);
    void readNoise(const Io::ParamReader& r);
    void writeNoise(Io::ParamWriter& w);
};
