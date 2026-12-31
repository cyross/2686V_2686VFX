#pragma once

#include "../NudgeSlider/NudgeSliderInt.h"
#include "../ValueNudge/ValueNudge.h"
#include <JuceHeader.h>

#include "../Pattern/Pattern.h"

#include "../../../Core/Io/ParamFile.h"
#include <array>
#include <vector>
#include <functional>

#include "Shared/Core/Const/ConstGlobal.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiValues.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "../../../Gui/Components/Separator/NormalSeparator.h"
#include "../../../Gui/Components/WaveHold/WaveHold.h"
#include "../../../Gui/Components/WavePreview/WavePreview.h"
#include "../../../Gui/Components/Separator/ShortSeparator.h"
#include "../../../Gui/Components/SsgSwButtons/SsgSwButtons.h"
#include "../../../Gui/Components/NudgeSlider/NudgeSliderFloat.h"
#include "../../../Gui/Components/PitchButtons/PitchButtons.h"

#include "Shared/Core/Gui/GuiCopyObj.h"

// ============================================================================
// SSG HW PITCH ENV
// ============================================================================
// SSG HW AMP ENV と同じ波形スロットを、音量ではなくピッチへ当てるもの。
// MIN / MAX はセント値なので、ピッチ系と同じ ±1200 / ±100 のボタンを添える。
class GuiComponentSsgHwPEnv : public GuiBase {
    juce::Font labelFont = juce::Font(juce::FontOptions(12.0f));

    GuiCategoryLabel cat;
    GuiToggleButton envEnableButton;
    GuiToggleButton smoothEnableButton;
    NormalSeparator hwEnvSeparator;
    GuiComboBox shapeSelector;
    GuiSlider periodSlider;

    // PERIOD の代わりに実機の設定値 Te で決める (Fenv = 667000 / (512 * Te))
    GuiToggleButton valueToggle;
    GuiComponentNudgeSliderInt valueSlider;

    // VALUE の N ボタンで出す値のボタン
    GuiComponentValueNudge valueNudge;
    GuiComponentNudgeSliderFloat minSlider;
    GuiComponentPitchButtons minButtons;
    GuiComponentNudgeSliderFloat maxSlider;
    GuiComponentPitchButtons maxButtons;

    // 選んだ Shape がどんな形かを見せる
    GuiWavePreview preview;

    // ホールドと部分再生。区分のいちばん下へ置く。
    GuiComponentWaveHold waveHold;

    // パターン (4.5.0)。区分の一番下に置く
    GuiComponentPattern patternParts;

    std::unique_ptr<juce::FileChooser> fileChooser;
public:
    // 区分の見出し。右クリックの IMPORT / EXPORT をつなぐのに使う
    GuiCategoryLabel& category() { return cat; }


    // 簡易表示モードで丸ごと隠す。見出しごと消え、縦の場所も取らない。
    //
    // 見出しを見せるかどうかはレイアウト側では戻らない (あちらは場所を
    // 決めるだけ) ので、ここで両方向とも面倒を見る。
    void setCategoryVisible(bool visible) {
        cat.setHidden(!visible);
        cat.setVisible(visible);
    }

    // 簡易表示モードの一括操作で使う口。
    //
    // 区分によって「バイパス」だったり「有効」だったりするので、
    // ここで意味を揃えて「切ってあるか」で答える。
    bool hasBypassSwitch() const { return true; }

    bool isCategoryBypassed() const { return !envEnableButton.getToggleState(); }

    void setCategoryBypassed(bool bypassed) {
        envEnableButton.setToggleState(!bypassed, juce::sendNotification);
    }

    // 見出しの開閉
    void setCategoryOpen(bool open) { cat.setDetailVisible(open); }
    GuiComponentSsgHwPEnv(const GuiContext& context) :
        GuiBase(context),
        cat(context),
        envEnableButton(context),
        smoothEnableButton(context),
        hwEnvSeparator(context),
        shapeSelector(context),
        periodSlider(context),
        valueToggle(context),
        valueSlider(context),
        valueNudge(context),
        minSlider(context),
        minButtons(context),
        maxSlider(context),
        maxButtons(context),
        preview(context),
        waveHold(context),
        patternParts(context)
    {
    }

    // categoryBg は見出しの背景色。実機由来ではなくこちらの追加分なので、
    // 既定はソフトウェア区分 (ピッチ系) の色を使う。
    void setupComponent(juce::Component& parent, const juce::String& code, int& tabOrder,
        GuiColor::Ref categoryBg = GuiColor::Category::SwPitchBg);
    // 束縛先を丸ごと差し替える。TARGET で指し先を切り替えるときに使う。
    void rebind(const juce::String& code);
    void layoutComponent(juce::Rectangle<int>& rect);
    void layoutComponentRow(juce::Rectangle<int>& rect);
    void setEnabled(bool enabled);

    // 外から止められているか (鳴っていないオペレーターなど)。setEnabled で入る。
    bool outerEnabled = true;

    // Enable が切れているあいだは、札のほか (波形プレビューも含む) を止める。
    // 札そのものは外から止められたときだけ止める。
    void applyActive();
    void copyParams(CopyPEnvSsgHw& copyObj);
    void pasteParams(CopyPEnvSsgHw& copyObj);
    void importParams();
    // ブラウザから直に読ませるための入口。
    void applyParamsFile(const juce::File& file);
    void exportParams();
    // ブラウザから直に渡せるようにした入口。
    void writeParamsFile(const juce::File& file);
    void setImportingParams(juce::StringArray& lines, int& index);

    // 名前で受け渡す。行の並びに頼ると、呼ぶ順番を間違えたときに
    // 黙って別の値が入り、項目を足すと後ろが全部ずれるため。
    void readParams(const Io::ParamReader& reader, const juce::String& key);
    void writeParams(Io::ParamWriter& writer, const juce::String& key);
    juce::String getExportedParams();

    // MIN と MAX が互いを押すときの、入れ子呼び出しを弾くための印
    bool isClampingRange = false;

    void updatePreview();
};
