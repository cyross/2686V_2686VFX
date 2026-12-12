#pragma once

#include <JuceHeader.h>

#include "../../../Core/Io/ParamFile.h"
#include <array>
#include <vector>
#include <functional>

#include "Shared/Core/Const/ConstGlobal.h"
#include "../StepSnap/StepSnap.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiValues.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "../../../Gui/Components/Separator/NormalSeparator.h"
#include "../../../Gui/Components/Separator/ShortSeparator.h"
#include "../../../Gui/Components/ShowHide/ShowHide.h"

#include "Shared/Core/Gui/GuiCopyObj.h"

class GuiComponentAmpEnv : public GuiBase {
    // AMP ENV
    GuiCategoryLabel cat;
    GuiToggleButton bypass;
	NormalSeparator separator1;
    GuiSlider startLevel;
    GuiSlider attack;
    GuiSlider decay;
    GuiSlider sustain;

    // SL を決まった刻みへ丸める
    GuiComponentStepSnap sustainSteps;

    GuiSlider release;

    // リリースを走り終えたあとに保つレベル。
    // 触っていないうちは、これまでどおり 0.0 で終わる。
    GuiSlider endLevel;

    // ENDL を使うかどうか。切のあいだは、これまでどおり 0.0 で終わる。
    GuiToggleButton endLevelEnable;

    NormalSeparator separator2;
    GuiToggleButton kor;

    // アタックが登り着くレベル (AL。4.5.0)。KOR の下に区切り線を引き、SHOW AL / HIDE AL で出し入れする。
    // 2686VFX の MOD の AMP ENV には持たせない (withAttackLevel = false)
    bool hasAttackLevel = true;
    NormalSeparator alSeparator;
    GuiShowHideButton alToggle;
    GuiToggleButton alEnable;
    GuiSlider attackLevel;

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

    bool isCategoryBypassed() const { return bypass.getToggleState(); }

    void setCategoryBypassed(bool bypassed) {
        bypass.setToggleState(bypassed, juce::sendNotification);
    }

    // 見出しの開閉
    void setCategoryOpen(bool open) { cat.setDetailVisible(open); }
    GuiComponentAmpEnv(const GuiContext& context) :
        GuiBase(context),
        cat(context),
        bypass(context),
        separator1(context),
        attack(context),
        decay(context),
        sustain(context),
        sustainSteps(context),
        release(context),
        endLevel(context),
        endLevelEnable(context),
        startLevel(context),
		separator2(context),
        kor(context),
        alSeparator(context),
        alToggle(context),
        alEnable(context),
        attackLevel(context)
    {
    }

    // 札の文言は外から渡せる。置いた先によって、英語のままがよいか
    // 日本語にそろえたいかが変わるため。既定は今までどおり。
    //
    // withAttackLevel を切ると AL のまとまりを置かない (パラメータを持たない 2686VFX 用)
    void setupComponent(juce::Component& parent, const juce::String& code, int& tabOrder,
        const juce::String& bypassText = "Bypass", bool withAttackLevel = true);
    // 束縛先を丸ごと差し替える。TARGET で指し先を切り替えるときに使う。
    void rebind(const juce::String& code);

    // 鳴っている位置を読む頭 (グラフの縦線。4.3.0)。setup / rebind で受けたもの
    juce::String liveCode;
    void layoutComponent(juce::Rectangle<int>& rect);
    void layoutComponentRow(juce::Rectangle<int>& rect);
    void setupGraph(std::function<void()> repaintGraph);

    // Curve を持たないプラグインは graph だけを渡す。
    void updateGraph(GuiEnvelopeGraph& graph, CurveCore* p_curveCore = nullptr, bool isCurveMode = false, int posIdx = 0);
    void setEnabled(bool enabled);

    // 外から止められているか (鳴っていないオペレーターなど)。setEnabled で入る。
    bool outerEnabled = true;

    // 札 (Bypass / Enable) が効いていないあいだは、札のほかをすべて止める。
    // 札そのものは外から止められたときだけ止める。
    void applyActive();

    void copyParams(CopyEnvAmpAdsr& copyObj);
    void pasteParams(CopyEnvAmpAdsr& copyObj);
    void importParams();
    // ブラウザから直に読ませるための入口。
    void applyParamFile(const juce::File& file);
    void exportParams();
    // ブラウザから直に渡せるようにした入口。
    void writeParamsFile(const juce::File& file);
    void setImportingParams(juce::StringArray& lines, int& index);

    // 名前で受け渡す。行の並びに頼ると、呼ぶ順番を間違えたときに
    // 黙って別の値が入り、項目を足すと後ろが全部ずれるため。
    void readParams(const Io::ParamReader& reader, const juce::String& key);
    void writeParams(Io::ParamWriter& writer, const juce::String& key);
    juce::String getExportedParams();
};
