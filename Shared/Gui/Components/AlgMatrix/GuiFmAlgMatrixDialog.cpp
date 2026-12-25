#include "./GuiFmAlgMatrixDialog.h"

#include "Shared/Core/Gui/GuiColor.h"
#include "./GuiFmAlgMatrixText.h"

GuiFmAlgMatrixDialog::GuiFmAlgMatrixDialog(GuiFmAlgMatrix& m, int ops)
    : matrix(m), numOps(ops)
{
    // 開くまでは出さない。マトリックスはここへ預けたままにする
    setVisible(false);
    setWantsKeyboardFocus(true);

    addAndMakeVisible(matrix);
    addAndMakeVisible(graph);

    // 吹き出しの名前はマトリックスと同じもの
    graph.opTip = [this](int op) { return matrix.opTip ? matrix.opTip(op) : juce::String(op + 1); };

    using Bulk = GuiFmAlgMatrix::Bulk;

    const std::array<std::pair<const I18n::Text*, Bulk>, bulkButtonCount> items{ {
        { &FmAlgMatrixText::Bulk::clearAll, Bulk::ClearAll },
        { &FmAlgMatrixText::Bulk::clearRouting, Bulk::ClearRouting },
        { &FmAlgMatrixText::Bulk::clearFeedback, Bulk::ClearFeedback },
        { &FmAlgMatrixText::Bulk::clearCarriers, Bulk::ClearCarriers },
        { &FmAlgMatrixText::Bulk::clearModulators, Bulk::ClearModulators },
        { &FmAlgMatrixText::Bulk::selfFeedback, Bulk::SelfFeedback },
        { &FmAlgMatrixText::Bulk::headFeedback, Bulk::HeadFeedback },
    } };

    for (size_t i = 0; i < items.size(); ++i)
    {
        auto& button = bulkButtons[i];
        const Bulk bulk = items[i].second;

        button = std::make_unique<GuiTextButton>(matrix.context());
        button->setup({ .parent = *this, .title = *items[i].first,
            .font = juce::Font(juce::FontOptions(bulkButtonFontSize, juce::Font::bold)),
            .textColor = GuiColor::AlgMatrix::BulkButtonText, .textOnColor = GuiColor::AlgMatrix::BulkButtonText,
            .bgColor = GuiColor::AlgMatrix::BulkButtonBg, .isReset = false });
        button->onClick = [this, bulk] { matrix.applyBulk(bulk); };
    }
}

int GuiFmAlgMatrixDialog::leftColumnHeight() const
{
    return matrix.getNaturalHeight() + bulkGap
        + bulkButtonCount * bulkButtonHeight + (bulkButtonCount - 1) * bulkSpacing;
}

void GuiFmAlgMatrixDialog::open(juce::Component& parent)
{
    graph.updateState(matrix.getState());

    parent.addAndMakeVisible(*this);

    setBounds(parent.getLocalBounds());

    // 大きさが前と同じだと setBounds は resized を呼ばない
    resized();

    toFront(true);
    setVisible(true);

    // ESC を受け取れるよう、焦点をこちらへ持ってくる
    grabKeyboardFocus();
}

void GuiFmAlgMatrixDialog::close()
{
    if (!isVisible()) return;

    setVisible(false);

    if (onClosed) onClosed();
}

juce::Rectangle<int> GuiFmAlgMatrixDialog::panelArea() const
{
    // 中身の大きさで枠を決め、画面の真ん中へ置く。画面より大きければ画面に収める
    const int contentW = matrix.getNaturalWidth() + gap + graphWidth;
    const int contentH = juce::jmax(leftColumnHeight(), GuiFmAlgGraph::preferredHeight(numOps));

    const auto area = getLocalBounds().reduced(margin);

    return area.withSizeKeepingCentre(juce::jmin(area.getWidth(), contentW + padding * 2),
        juce::jmin(area.getHeight(), contentH + padding * 2));
}

void GuiFmAlgMatrixDialog::resized()
{
    auto inner = panelArea().reduced(padding);

    // 左にマトリックスと、その下にボタン。合わせたまとまりを上下の真ん中へ寄せる。
    // ボタンの幅はマトリックスと同じ
    auto left = inner.removeFromLeft(matrix.getNaturalWidth());
    auto column = left.withSizeKeepingCentre(left.getWidth(), juce::jmin(left.getHeight(), leftColumnHeight()));

    matrix.setBounds(column.removeFromTop(matrix.getNaturalHeight()));
    column.removeFromTop(bulkGap);

    for (auto& button : bulkButtons)
    {
        button->setBounds(column.removeFromTop(bulkButtonHeight));
        column.removeFromTop(bulkSpacing);
    }

    inner.removeFromLeft(gap);

    // 右に OP 図。描くのに要る高さだけ取り、上下は真ん中へ寄せる
    graph.setBounds(inner.withSizeKeepingCentre(inner.getWidth(),
        juce::jmin(inner.getHeight(), GuiFmAlgGraph::preferredHeight(numOps))));
}

void GuiFmAlgMatrixDialog::paint(juce::Graphics& g)
{
    // 下の画面は半透明の黒で覆う。色はファイルブラウザーと同じものを使う
    g.fillAll(GuiColor::ParamBrowser::Backdrop);

    const auto panel = panelArea().toFloat();

    g.setColour(GuiColor::ParamBrowser::PanelBg);
    g.fillRoundedRectangle(panel, 6.0f);

    g.setColour(GuiColor::ParamBrowser::Border);
    g.drawRoundedRectangle(panel, 6.0f, 1.0f);
}

void GuiFmAlgMatrixDialog::mouseDown(const juce::MouseEvent& event)
{
    // 外を押したら閉じる
    if (!panelArea().contains(event.getPosition())) close();
}

bool GuiFmAlgMatrixDialog::keyPressed(const juce::KeyPress& key)
{
    if (key.isKeyCode(juce::KeyPress::escapeKey))
    {
        close();

        return true;
    }

    return false;
}

void GuiFmAlgMatrixDialog::parentSizeChanged()
{
    // エディタの大きさが変わったら、全面を覆い直す
    if (auto* parent = getParentComponent()) setBounds(parent->getLocalBounds());
}
