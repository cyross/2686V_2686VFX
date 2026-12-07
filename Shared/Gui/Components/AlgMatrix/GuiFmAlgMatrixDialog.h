#pragma once
#include <JuceHeader.h>

#include <functional>

#include "./GuiFmAlgRouting.h"

// ==============================================================================
// アルゴリズムマトリックスを編集するダイアログ (4.5.0)
// ==============================================================================
// 左にマトリックス、右に OP 図を並べる。画面の上に重ねて出し、下の画面は
// 半透明の黒で覆う。閉じ方はファイルブラウザーと同じで、ESC か、枠の外を押す。
//
// マトリックスは画面 (GuiOpzx7 など) が持っているものを預かる。読み込み・
// 書き出し・SHIFT などはこれまでどおりその部品を通すので、ダイアログを
// 開いていないあいだも状態はそこにある。メイングループには OP 図だけを出す。
class GuiFmAlgMatrixDialog : public juce::Component
{
public:
    // 画面の縁から枠まで、枠から中身まで、マトリックスと OP 図のあいだ
    static constexpr int margin = 32;
    static constexpr int padding = 16;
    static constexpr int gap = 24;

    // OP 図の幅。8 オペレーターを横に並べても窮屈にならない幅
    static constexpr int graphWidth = 320;

    // メイングループに置く「編集」ボタン。ほかのボタン (13) より 2 大きい太字で、
    // 高さもそのぶん伸ばす (ほかの行は 15)
    static constexpr float editButtonFontSize = 15.0f;
    static constexpr int editButtonHeight = 19;

    GuiFmAlgMatrixDialog(GuiFmAlgMatrix& matrix, int numOps);

    // parent (エディタ) の全面に重ねて出す。OP 図はマトリックスのいまの状態から描く
    void open(juce::Component& parent);
    void close();

    // マトリックスを変えたときに、右の OP 図を描き直す
    void updateGraph(const FmAlgState& state) { graph.updateState(state); }

    // 閉じたときに呼ぶ。メイングループの OP 図を描き直すのに使う
    std::function<void()> onClosed;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    bool keyPressed(const juce::KeyPress& key) override;
    void parentSizeChanged() override;

private:
    GuiFmAlgMatrix& matrix;
    int numOps;
    GuiFmAlgGraph graph;

    juce::Rectangle<int> panelArea() const;
};
