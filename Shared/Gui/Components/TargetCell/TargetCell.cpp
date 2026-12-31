#include "./TargetCell.h"

#include "Shared/Core/Gui/GuiColor.h"

namespace
{
    // 枠の内側へ残す余白。枠線が見切れないだけの幅を取る。
    constexpr int inset = GuiTargetCell::insetPx;

    constexpr int titleHeight = 14;
    constexpr int gap = 2;

    // グラフの丈。オペレータやパッドを 4 つ横に並べても縦に収まる高さ。
    constexpr int graphHeight = 120;
}

int GuiTargetCell::naturalHeight(bool withPreview)
{
    int h = inset * 2 + titleHeight + gap + graphHeight;

    if (withPreview) h += GuiWavePreview::defaultHeight + gap;

    return h;
}

int GuiTargetCell::chromeHeight(bool withPreview)
{
    return naturalHeight(withPreview) - graphHeight;
}

void GuiTargetCell::setup(juce::Component& parent, int index, const juce::String& title, bool withPreview)
{
    m_index = index;
    hasPreview = withPreview;

    parent.addAndMakeVisible(this);

    titleLabel.setup({ .parent = *this, .title = title });

    // 収まらない見出しは縮めず、後ろを省く (4.5.0)
    titleLabel.setMinimumHorizontalScale(1.0f);

    if (hasPreview) m_preview.setup(*this, GuiColor::WavePreview::AudioFile);

    addAndMakeVisible(&m_graph);

    // 枠のどこを押しても TARGET が動くようにする。
    // 見出しとグラフが押下を食べてしまうと、隙間しか当たらない。
    titleLabel.setInterceptsMouseClicks(false, false);

    // TARGET の大きな枠 (番号が負) だけ、絵を横へ広げられる。小さな枠は押すと TARGET が移る
    if (index < 0) m_graph.setZoomable(true);
    else m_graph.setInterceptsMouseClicks(false, false);
}

void GuiTargetCell::layout(juce::Rectangle<int> rect)
{
    setBounds(rect);

    auto area = getLocalBounds().reduced(inset);

    titleLabel.setBounds(area.removeFromTop(titleHeight));

    area.removeFromTop(gap);

    if (hasPreview) {
        m_preview.setBounds(area.removeFromTop(GuiWavePreview::defaultHeight));

        area.removeFromTop(gap);
    }

    m_graph.setBounds(area);
}

void GuiTargetCell::useNameLabels(const NameLabel::Group& group)
{
    m_labels = group;

    ctx.audioProcessor.nameLabels.addChangeListener(this);

    updateTitle();
}

void GuiTargetCell::updateTitle()
{
    if (m_labels.count > 0) showTitle(ctx.audioProcessor.nameLabels.text(m_labels, m_index));
}

void GuiTargetCell::showTitle(const juce::String& title)
{
    titleLabel.setText(title, juce::dontSendNotification);

    // 大きな枠は絵がマウスを受けるので、絵にも同じ吹き出しを持たせる
    setTooltip(title);
    m_graph.setTooltip(title);
}

void GuiTargetCell::setActive(bool active)
{
    if (isActive == active) return;

    isActive = active;

    repaint();
}

void GuiTargetCell::paint(juce::Graphics& g)
{
    // TARGET が指している枠だけ濃く囲う。指していない枠も薄く囲って
    // おかないと、どこまでが 1 枚なのか分からなくなる。
    g.setColour(isActive ? GuiColor::TargetFrame::Active.get() : GuiColor::TargetFrame::Border.get());
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 3.0f, isActive ? 2.0f : 1.0f);
}

void GuiTargetCell::mouseDown(const juce::MouseEvent&)
{
    // 枠を押したらそこへ TARGET を移す。下の設定もまとめて切り替わる。
    if (onSelect) onSelect(m_index);
}

void GuiTargetCell::follow(const GuiTargetCell* source)
{
    m_source = source;
    copied = false;

    timerCallback();

    if (m_source != nullptr) startTimerHz(10);
    else stopTimer();
}

void GuiTargetCell::timerCallback()
{
    // 見えていないあいだは写さない (見えたときの次の回で写す)
    if (m_source == nullptr || !isShowing()) return;

    if (titleLabel.getText() != m_source->titleLabel.getText()) showTitle(m_source->titleLabel.getText());

    // 写し元が変わっていなければ写さない。写すと描き直しになり、エンベロープの絵は重い
    const auto& graph = m_source->m_graph;

    if (!copied || graph.revision() != seenGraphRevision || graph.isEnabled() != seenGraphEnabled) {
        seenGraphRevision = graph.revision();
        seenGraphEnabled = graph.isEnabled();
        m_graph.copyFrom(graph);
    }

    if (hasPreview && m_source->hasPreview) {
        const auto& preview = m_source->m_preview;

        if (!copied || preview.revision() != seenPreviewRevision || preview.isEnabled() != seenPreviewEnabled) {
            seenPreviewRevision = preview.revision();
            seenPreviewEnabled = preview.isEnabled();
            m_preview.copyFrom(preview);
        }
    }

    copied = true;
}
