#pragma once

#include <JuceHeader.h>
#include <vector>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"

// ============================================================================
// 波形プレビュー
// ============================================================================
// 選んだ Shape や読み込んだ波形が「どんな形か」を見せるための小さな表示。
//
// 描画のたびに波形を計算し直すと重くなるので、値が変わったときに描くものを
// 1 つ作り置きし、paint() は持っているものを描くだけにしてある。
//
// 描き方は 2 通りある。
//   折れ線   : 1 点ずつ結ぶ。波形やエンベロープなど、点をそのまま拾って
//              形が分かるもの向け。
//   上下幅   : 区間ごとの最小値と最大値を縦線で結ぶ。オーディオファイルの
//              ように 1 点ずつ拾っても形が分からないもの向け。
//
// 値は -1.0〜1.0 で受け取る。片側だけの波形 (エンベロープなど) は
// bipolar = false を渡すと下端を 0 として描く。
class GuiWavePreview : public juce::Component, public GuiBaseComponent
{
    std::vector<float> m_points;

    // 上下幅で描くときの区間ごとの最小値 / 最大値
    std::vector<float> m_mins;
    std::vector<float> m_maxs;

    // 0.0〜1.0 の位置に引く縦線
    std::vector<float> m_markers;

    bool m_bipolar = true;
    bool m_hasData = false;
    bool m_isEnvelope = false;

    // 折れ線の色。何を映しているかで変える。
    GuiColor::Ref m_lineColour = GuiColor::WavePreview::AmpEnv;

    // 中身を変えるたびに進む番号 (revision)
    std::uint32_t m_revision = 0;
public:
    // 写す側 (TARGET の大きな枠) が、変わったときだけ写すのに使う
    std::uint32_t revision() const { return m_revision; }

    GuiWavePreview(const GuiContext& context) : GuiBaseComponent(context)
    {
        setInterceptsMouseClicks(false, false);
    }

    // 止めた区分の中では、ほかの部品と揃えて薄く描く。
    void enablementChanged() override { setAlpha(isEnabled() ? 1.0f : 0.4f); }

    // 高さの目安。呼び出し側はこれを使って区画を取る。
    static inline constexpr int defaultHeight = 34;

    // lineColour は GuiColor::WavePreview から用途に合うものを渡す。
    // 何を映しているかを色で示すので、既定値は用意していない。
    void setup(juce::Component& parent, GuiColor::Ref lineColour);

    // 同じ枠が別のものを映すとき (OPZX7 の WS など) に切り替える
    void setLineColour(GuiColor::Ref lineColour);

    // 折れ線を差し替える。空を渡すと「データ無し」の表示になる。
    void setPoints(const std::vector<float>& points, bool bipolar = true);

    // 上下幅で描くものへ差し替える。mins と maxs は同じ長さで渡すこと。
    void setEnvelope(const std::vector<float>& mins, const std::vector<float>& maxs);

    // 縦線を引く位置 (0.0〜1.0)。ループ範囲などの目印に使う。
    // 空を渡すと消える。
    void setMarkers(const std::vector<float>& positions);

    void clear();

    // ほかの波形と同じものを描く
    void copyFrom(const GuiWavePreview& other)
    {
        m_points = other.m_points;
        m_mins = other.m_mins;
        m_maxs = other.m_maxs;
        m_markers = other.m_markers;
        m_bipolar = other.m_bipolar;
        m_hasData = other.m_hasData;
        m_isEnvelope = other.m_isEnvelope;
        m_lineColour = other.m_lineColour;
        setEnabled(other.isEnabled());
        repaint();
    }

    void paint(juce::Graphics& g) override;
};
