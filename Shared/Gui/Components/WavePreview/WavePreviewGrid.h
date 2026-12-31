#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "./WavePreview.h"
#include "Shared/Core/Processor/NameLabelStore.h"

// ============================================================================
// 波形プレビューを並べて 1 つの区画へ描く
// ============================================================================
// スロットごとに GuiWavePreview を置くと、スロットの数だけ部品が増える。
// 中身は同じ描き方なので、1 つの部品へまとめて格子に並べる。
//
// 値は GuiWavePreview と同じく -1.0〜1.0 で受け取る。
class GuiWavePreviewGrid : public juce::Component, public GuiBaseComponent, public juce::TooltipClient, private juce::ChangeListener
{
    std::vector<std::vector<float>> m_slots;

    // 上下幅で描くときの、区間ごとの最小値 / 最大値。
    // 折れ線と上下幅はスロットごとに選べる。空でない方を描く。
    std::vector<std::vector<float>> m_mins;
    std::vector<std::vector<float>> m_maxs;

    GuiColor::Ref m_lineColour = GuiColor::WavePreview::WaveMemory;

    int m_selected = -1;

    // いま鳴っているスロット。読み込み・消去の対象とは別物なので分けて持つ。
    int m_active = -1;

    std::function<void(int)> m_onSlotClicked;

    // スロットに付けた名前 (4.5.0)。入れてあれば「番号: ラベル」で出す
    NameLabel::Group m_labels;

    void changeListenerCallback(juce::ChangeBroadcaster*) override { repaint(); }
public:
    GuiWavePreviewGrid(const GuiContext& context) : GuiBaseComponent(context)
    {
        setInterceptsMouseClicks(false, false);
    }

    ~GuiWavePreviewGrid() override;

    // 番号の横に識別用ラベル (4.5.0) を出す。変わればその場で追う
    void useNameLabels(const NameLabel::Group& group);

    // スロットの左上に出す字。収まらないぶんは描くときに省く
    juce::String slotText(int slot) const;

    // 名前の付いたスロットに乗せると、「番号: ラベル」を全部出す
    juce::String getTooltip() override;

    // 1 行に並べる数。既定は値の帯と同じ 3。スロットが多いところ (WT+ の
    // WAVE MEMORY は 32 個) では縦に伸びすぎるので、setup で増やせるようにしてある。
    int columns = 3;

    // 1 つぶんの高さ。GuiWavePreview と同じ。
    static inline constexpr int cellHeight = GuiWavePreview::defaultHeight;

    void setup(juce::Component& parent, GuiColor::Ref lineColour, int slotCount, int columnCount = 3);

    // 1 つぶんの波形を差し替える。空を渡すと「データ無し」になる。
    void setPoints(int slot, const std::vector<float>& points);

    // 1 つぶんを上下幅で差し替える。読み込んだ音のように、
    // 1 点ずつ拾っても形が分からないもの向け。
    void setEnvelope(int slot, const std::vector<float>& mins, const std::vector<float>& maxs);

    // いま読み込み・クリアの対象になっているスロット。枠を強調する。
    void setSelected(int slot);

    // いま鳴っているスロット (SLOT のつまみが指しているもの)。
    void setActive(int slot);

    int getRowCount() const
    {
        const int n = (int)m_slots.size();

        return (n <= 0) ? 0 : ((n + columns - 1) / columns);
    }

    int getNaturalHeight() const { return getRowCount() * cellHeight; }

    // スロットを押したときに呼ぶ (4.5.0)。押したスロットを TARGET にするのに使う。
    // 渡すとクリックを受けるようになり、指の形のカーソルになる。空を渡すと元へ戻る。
    void setOnSlotClicked(std::function<void(int)> callback);

    bool isClickable() const { return (bool)m_onSlotClicked; }

    int getSelected() const { return m_selected; }

    // その位置にあるスロット。どれにも当たらなければ -1。
    int slotAt(juce::Point<int> pos) const;

    void mouseDown(const juce::MouseEvent& e) override;

    void paint(juce::Graphics& g) override;
};
