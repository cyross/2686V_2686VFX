#include "./GuiFmAlgMatrixDialog.h"

#include "Shared/Core/Gui/GuiColor.h"

GuiFmAlgMatrixDialog::GuiFmAlgMatrixDialog(GuiFmAlgMatrix& m, int ops)
    : matrix(m), numOps(ops)
{
    // 開くまでは出さない。マトリックスはここへ預けたままにする
    setVisible(false);
    setWantsKeyboardFocus(true);

    addAndMakeVisible(matrix);
    addAndMakeVisible(graph);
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
    const int contentH = juce::jmax(matrix.getNaturalHeight(), GuiFmAlgGraph::preferredHeight(numOps));

    const auto area = getLocalBounds().reduced(margin);

    return area.withSizeKeepingCentre(juce::jmin(area.getWidth(), contentW + padding * 2),
        juce::jmin(area.getHeight(), contentH + padding * 2));
}

void GuiFmAlgMatrixDialog::resized()
{
    auto inner = panelArea().reduced(padding);

    // 左にマトリックス。固定寸法なので、上下は真ん中へ寄せる
    auto left = inner.removeFromLeft(matrix.getNaturalWidth());
    matrix.setBounds(left.withSizeKeepingCentre(left.getWidth(), juce::jmin(left.getHeight(), matrix.getNaturalHeight())));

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
