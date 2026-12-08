// ============================================================================
// OP24 のメイングループの OP 図と、その下のボタン (4.5.0)
// ============================================================================
// 「高さの自動調整」は「編集」の真上に、同じ幅・高さで置く。押すと、ドラッグで決めた高さを
// 消して、OP 図をつないだ段の数に合わせた高さへ戻す。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Core/Processor/PluginProcessor.h"
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgMatrixText.h"
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgRouting.h"

namespace
{
    template <typename T>
    T* findIn(juce::Component& root, const std::function<bool(T&)>& match)
    {
        for (auto* child : root.getChildren())
        {
            if (auto* t = dynamic_cast<T*>(child); t != nullptr && match(*t)) return t;
            if (auto* found = findIn<T>(*child, match)) return found;
        }

        return nullptr;
    }
}

TEST_CASE("OP24: 「高さの自動調整」は「編集」の真上に同じ大きさで並び、押すと OP 図の高さをつながり方に合わせ直す")
{
    auto processor = std::make_unique<AudioPlugin2686V>();
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

    auto* view = findIn<GuiFmAlgGraphView>(*editor, [](auto&) { return true; });
    auto* autoHeight = findIn<GuiTextButton>(*editor, [](GuiTextButton& b) { return b.getButtonText() == FmAlgMatrixText::autoHeight.get(); });
    auto* edit = findIn<GuiTextButton>(*editor, [](GuiTextButton& b) { return b.getButtonText() == I18n::Text(u8"編集", u8"Edit").get(); });

    REQUIRE(view != nullptr);
    REQUIRE(autoHeight != nullptr);
    REQUIRE(edit != nullptr);

    // 見えているときに、並びを見る
    if (edit->isVisible())
    {
        CHECK(autoHeight->isVisible());
        CHECK(autoHeight->getX() == edit->getX());
        CHECK(autoHeight->getWidth() == edit->getWidth());
        CHECK(autoHeight->getHeight() == edit->getHeight());
        CHECK(autoHeight->getBottom() <= edit->getY());
        CHECK(autoHeight->getY() >= view->getBottom());
    }

    view->setUserHeight(60);
    REQUIRE(view->getUserHeight() == 60);

    REQUIRE(autoHeight->onClick != nullptr);
    autoHeight->onClick();

    CHECK(view->getUserHeight() == 0);
    CHECK(view->getLayoutHeight() == GuiFmAlgGraph::contentHeight(view->getState()) + GuiFmAlgGraphView::gripHeight);
    CHECK((int)processor->apvts.state.getProperty(GuiFmAlgGraphView::heightStateKey, -1) == 0);

    editor.reset();
}
