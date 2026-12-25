#pragma once
#include <JuceHeader.h>

#include "../../../Core/Io/ParamFile.h"
#include <array>
#include <vector>
#include <functional>
#include <optional>

#include "./FmAlgState.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiTooltipWindow.h"

// ==============================================================================
// アルゴリズムを可視化する汎用グラフコンポーネント
// ==============================================================================
// オペレーターの箱にマウスを乗せると「番号: ラベル」を出す (4.5.0)
class GuiFmAlgGraph : public juce::Component, public GuiNearTooltipClient {
public:
    FmAlgState state;

    // 吹き出しに出す、オペレーターの「N: ラベル」。無ければ番号だけ
    std::function<juce::String(int op)> opTip;

    // その場所にある箱のオペレーター (0 から)。無ければ -1
    int opAt(juce::Point<float> at) const;
    juce::String tooltipAt(juce::Point<float> at) const;

    juce::String getTooltip() override { return tooltipAt(getMouseXYRelative().toFloat()); }

    // 箱の中心と段。描くときと、マウスの下の箱を探すときで同じものを使う
    struct Layout
    {
        std::array<juce::Point<float>, FmAlgState::maxOps> pos;
        std::array<int, FmAlgState::maxOps> depths; // 描かないオペレーターは -1
        float yStep = 0.0f;
    };

    Layout computeLayout() const;

    // オペレータ数 numOps の図を描くのに要る高さ。置く側が上下に取る
    // 余白 (reduced(margin)) の分も含める。直列につないだときがいちばん
    // 縦に伸びるので、それが収まる高さにしてある。
    static int preferredHeight(int numOps, int margin = 10);

    // 段を決める。キャリアが 0 段目で、上へ行くほど大きい。描かないオペレーターは -1。
    // いちばん上の段の番号を返す。描くときと高さを出すときで、同じ数え方をする
    static int computeDepths(const FmAlgState& s, std::array<int, FmAlgState::maxOps>& depths);

    // この構造を段の間隔を詰めずに描くのに要る高さ (置く側の余白は含めない) (4.5.0)
    static int contentHeight(const FmAlgState& s);

    void paint(juce::Graphics& g) override;
    void updateState(const FmAlgState& s) {
        state = s;
        repaint();
    }
};

// ==============================================================================
// メイングループに置く OP 図 (4.5.0)
// ==============================================================================
// 高さは、つながり方 (段の数) に合わせて変える。下端のつまみをドラッグすると高さを
// 決められ、ダブルクリックで構造に合わせた高さへ戻る。図が入りきらないときは縦に
// スクロールさせる。決めた高さは置く側が覚えておく (heightStateKey)。
class GuiFmAlgGraphView : public juce::Component
{
public:
    // 高さを変えるつまみの高さと、図の高さの下限 (1 段ぶん)
    static constexpr int gripHeight = 8;
    static constexpr int minViewHeight = 28;

    // 決めた高さを覚えておく、プラグインの状態の名前。0 は「構造に合わせる」
    static inline const juce::String heightStateKey = "algGraphHeight";

    GuiFmAlgGraphView();

    void updateState(const FmAlgState& s);
    const FmAlgState& getState() const { return graph.state; }

    void setOpTip(std::function<juce::String(int op)> tip) { graph.opTip = std::move(tip); }

    // 置く側が縦に取る高さ (図とつまみ)
    int getLayoutHeight() const { return viewHeight() + gripHeight; }

    // ドラッグで決めた高さ。0 なら構造に合わせる
    int getUserHeight() const { return userHeight; }
    void setUserHeight(int height);

    // つながり方に合わせた高さへ戻し、覚えている高さも消す (つまみのダブルクリック・「高さの自動調整」)
    void resetHeight();

    // 縦に取る高さが変わった (置く側で組み直す)
    std::function<void()> onLayoutHeightChanged;

    // ドラッグかダブルクリックで高さを決め終えた (置く側で覚えておく)
    std::function<void(int)> onUserHeightChanged;

    void resized() override;

private:
    class Grip : public juce::Component
    {
    public:
        explicit Grip(GuiFmAlgGraphView& owner);

        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void mouseUp(const juce::MouseEvent& e) override;
        void mouseDoubleClick(const juce::MouseEvent& e) override;
        void mouseEnter(const juce::MouseEvent&) override { repaint(); }
        void mouseExit(const juce::MouseEvent&) override { repaint(); }

    private:
        GuiFmAlgGraphView& owner;
        int startHeight = 0;
    };

    GuiFmAlgGraph graph;
    juce::Viewport viewport;
    Grip grip;
    int userHeight = 0;

    int viewHeight() const;
    int clampHeight(int height) const;
    void applyScrollBarColour();

    GuiColor::Refresher colourRefresher{ [this] { applyScrollBarColour(); grip.repaint(); } };
};

// ==============================================================================
// NxN マトリックス入力汎用コンポーネント
// ==============================================================================
// マス目にマウスを乗せると、つなぐ元と先の「番号: ラベル」を出す (4.5.0)
class GuiFmAlgMatrix : public juce::Component, public GuiBaseComponent, public GuiNearTooltipClient {
public:
    // 吹き出しに出す、オペレーターの「N: ラベル」。無ければ番号だけ
    std::function<juce::String(int op)> opTip;

    juce::String tooltipAt(juce::Point<int> at) const;
    juce::String getTooltip() override { return tooltipAt(getMouseXYRelative()); }

    int numOps;
    GuiFmAlgMatrix(const GuiContext& context, int ops = 8);

    // マトリックスが必要とする高さ。余白の取りすぎを防ぐために使う。
    int getNaturalHeight() const { return gridStartY + gridTotalH; }

    // マトリックスは固定寸法なので、必要な幅も外へ出す。
    // 部品ごと中央へ寄せるために親が使う。
    int getNaturalWidth() const { return naturalW; }
    void paint(juce::Graphics& g) override;
    void resized() override;

    // マス目をクリックしたら、そこだけ入切する。
    void mouseDown(const juce::MouseEvent& e) override;

    // 入切はここに持ち、自分で描いてクリックを拾う。
    //
    // 以前はマス目ごとにトグルを置いていた。8 オペレータならキャリア 8 +
    // モジュレーション 64 + フィードバック 64 で 136 個になり、部品の数が
    // そのまま画面の重さになっていた。枠と地の色は元から paint で描いていて、
    // トグルが描いていたのは小さな四角だけだった。
    FmAlgState m_state;

    // 押せるマスかどうか。updateValidity が組み立てる。
    std::vector<std::vector<bool>> m_modEnabled;
    std::vector<std::vector<bool>> m_fbEnabled;

    std::function<void(const FmAlgState&)> onMatrixChanged;

    // ダイアログのボタンでまとめて入切する (4.5.0)
    enum class Bulk
    {
        ClearAll,          // ROUTING (OUT を含む) と FEEDBACK のすべて
        ClearRouting,      // ROUTING (OUT を含む) のすべて
        ClearFeedback,     // FEEDBACK のすべて
        ClearCarriers,     // OUT のすべて
        ClearModulators,   // ROUTING のうち OUT を除くすべて
        SelfFeedback,      // FEEDBACK を消し、すべての OP を自分へ戻す
        HeadFeedback,      // FEEDBACK を消し、変調の先頭の OP だけを自分へ戻す
    };

    void applyBulk(Bulk bulk);

    // ダイアログのボタンを作るのに使う
    const GuiContext& context() const { return ctx; }

    void updateValidity();
    FmAlgState getState() const;
    void setState(const FmAlgState& s);
    void setImportingParams(juce::StringArray& lines, int& index);

    // 名前で受け渡す。行の並びに頼ると、呼ぶ順番を間違えたときに
    // 黙って別の値が入り、項目を足すと後ろが全部ずれるため。
    void readParams(const Io::ParamReader& reader, const juce::String& key);
    void writeParams(Io::ParamWriter& writer, const juce::String& key);
    juce::String getExportedParams();

private:
    std::vector<bool> m_opReachable;

    // ルーティングとフィードバックは同じ大きさのマス目なので、1 つの場所に
    // 切り替えて出す。以前は上下に 2 つ並べていて、縦に場所を取っていた。
    // どちらを出しているかは画面だけの状態で、保存はしない。
    GuiToggleButton routingSw;
    GuiToggleButton feedbackSw;

    // その場所のマス。src は列、row は行 (0 から)。マス目の外なら空
    struct Cell { int src = 0; int row = 0; };
    std::optional<Cell> cellAt(juce::Point<int> at) const;

    bool isFeedbackShown() const { return feedbackSw.getToggleState(); }

    // マス目の左端。切り替えのスイッチの方が幅を取るので、マス目はその中央へ寄せる。
    int gridX = 0;
    int naturalW, gridW, gridStartY, gridChkStartY, gridTotalH;
};
