#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "Shared/Core/Gui/GuiColor.h"

// 段ごとの値を格子に並べて描くだけの帯。
//
// SSG SW エンベロープのように「同じ形のつまみが段の数だけ並ぶ」場所で、
// つまみは対象を選ぶもの 1 つと値のもの 1 つに減らし、選んでいない段の値は
// ここへまとめて描く。段ごとにつまみを置くと、それだけで部品が 200 個近くになり、
// その一つ一つが束縛と描き方を抱えるため。
//
// 1 行に何個も詰めると桁が省略されてしまうので、行あたりの数を決めて折り返す。
//
// 自分では値を持たず、描くたびに呼び出し側が入れた中身をそのまま出す。
class GuiStepValues : public juce::Component
{
public:
    // 止めた区分の中では、ほかの部品と揃えて薄く描く。
    void enablementChanged() override { setAlpha(isEnabled() ? 1.0f : 0.4f); }

    // 1 行に並べる数。詰めすぎると桁が省略されて読めなくなる。
    // 4.0.0 でグループの幅を広げたので、3 から 4 にした。
    static inline constexpr int columns = 4;

    // 1 行の高さ。見出しと値を横に並べるので 1 行ぶんで足りる。
    static inline constexpr int rowHeight = 16;

    // 段の見出し (R1, L2, STL など)。values と同じ数だけ入れる。
    std::vector<juce::String> labels;
    std::vector<float> values;

    // 値の代わりに「SKIP」と出す段 (TAP SEQUENCER)。空なら無し。
    std::vector<bool> skipped;

    // 値の代わりに出す文字。空でない段だけ使う (RATE の段の D など)。空なら無し。
    std::vector<juce::String> texts;

    // いま値のつまみが束縛されている段。-1 なら無し。
    int selected = -1;

    // STEP で実際に使われている段数。これより後ろは薄く出す。
    // 負なら全部を通常の濃さで出す。
    int activeCount = -1;

    // 最後の段がリリースかどうか。SSG SW エンベロープでは R11 と L11
    // (6 段なら R6 と L6) がリリースで、STEP がいくつでも必ず使われる。
    // ここを立てておくと、STEP の外にあっても薄くしない。
    bool lastIsRelease = false;

    // 値の小数桁。
    int decimals = 2;

    // 値の書き方。空なら decimals の桁で書く (PARAM ENV は指し先のパラメータの書き方)
    std::function<juce::String(float)> format;

    // 折り返した結果の行数。
    int getRowCount() const
    {
        const int count = (int)values.size();

        return (count <= 0) ? 0 : ((count + columns - 1) / columns);
    }

    // 置き場所に必要な高さ。
    int getNaturalHeight() const { return getRowCount() * rowHeight; }

    // 段を押したときに呼ぶ (4.5.0)。押した段を TARGET にするのに使う。
    // 渡すと指の形のカーソルになる。空を渡すと元へ戻る。
    void setOnCellClicked(std::function<void(int)> callback);

    bool isClickable() const { return (bool)m_onCellClicked; }

    // その位置にある段。どれにも当たらなければ -1。
    int cellAt(juce::Point<int> pos) const;

    void mouseDown(const juce::MouseEvent& e) override;

    void paint(juce::Graphics& g) override;

private:
    std::function<void(int)> m_onCellClicked;
};
