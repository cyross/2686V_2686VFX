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
// SSG チャンネルから移してまとめたもの。ほかの波形 (PCM / WT) の設定と同じく、
// WAVE SHAPE のグループの中へ、WAVE SHAPE の区分に続けて縦に並べる。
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
    explicit GuiComponentOpSsgWave(const GuiContext& context);

    // parent は WAVE SHAPE のグループの中身の板。code はオペレーターの頭 (OPZX7_OP0 など)。
    // paramDir は区分のファイルの置き場 (TONE/NOISE と同じところ)。
    // onChanged は波形の形が変わりうる値が動いたときに呼ぶ (プレビューの描き直し)
    void setupComponent(juce::Component& parent, const juce::String& code, int& tabOrder,
        juce::String& paramDir, std::function<void()> onChanged);

    void rebind(const juce::String& code);

    // 区分を上から積む。selected は WAVE SHAPE で PSG/SSG を選んでいるか、wsOpen は WAVE SHAPE の
    // 区分が開いているか。どちらかが偽なら、見出しごと隠して場所も取らない。
    // FORM が Pulse なら DUTY の 2 区分、Triangle / Saw なら TRIANGLE / SAW の 2 区分を出す。
    // PSG/SSG でない波形から PSG/SSG へ変わったときは、区分をすべて閉じてから並べる
    void layoutComponent(juce::Rectangle<int>& rect, bool selected, bool wsOpen);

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

    // 前に並べたとき PSG/SSG を選んでいたか。PSG/SSG へ変わったのを見分けるのに使う
    bool wasSelected = false;

    // 区分をすべて閉じる
    void closeSections();

    // 区分ごとの並べ方。show が偽なら見出しを隠す
    void layoutForm(juce::Rectangle<int>& rect, bool show);
    void layoutOptional(juce::Rectangle<int>& rect, bool show);
    void layoutDuty(juce::Rectangle<int>& rect, bool show);
    void layoutTri(juce::Rectangle<int>& rect, bool show);
    void layoutNoise(juce::Rectangle<int>& rect, bool show);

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
