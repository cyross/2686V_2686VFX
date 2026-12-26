#include "./ShowHide.h"

#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiValues.h"

void GuiShowHideButton::setupComponent(juce::Component& parent, const juce::String& name, int& tabOrder)
{
    partsName = name;

    setup({
        .parent = parent,
        .title = {},
        .font = juce::Font(juce::FontOptions(CoreGuiValue::ShowHide::fontSize, juce::Font::bold)),
        });

    setWantsKeyboardFocus(true);
    setExplicitFocusOrder(++tabOrder);

    onClick = [this] { setShown(!shown); };

    applyLook();
}

void GuiShowHideButton::setShown(bool shouldShow)
{
    if (shown == shouldShow) return;

    shown = shouldShow;

    applyLook();

    ctx.editor.resized();
}

void GuiShowHideButton::applyLook()
{
    setButtonText((shown ? "HIDE " : "SHOW ") + partsName);

    const GuiColor::Ref text = shown ? GuiColor::ShowHide::HideText : GuiColor::ShowHide::ShowText;
    const GuiColor::Ref bg = shown ? GuiColor::ShowHide::HideBg : GuiColor::ShowHide::ShowBg;

    GuiColor::bind(*this, juce::TextButton::textColourOffId, text);
    GuiColor::bind(*this, juce::TextButton::textColourOnId, text);
    GuiColor::bind(*this, juce::TextButton::buttonColourId, bg);

    repaint();
}

void GuiShowHideButton::layoutComponent(juce::Rectangle<int>& rect)
{
    rect.removeFromTop(CoreGuiValue::ShowHide::gapAbove);

    layoutMain({ .mainRect = rect, .component = this, .rowHeight = CoreGuiValue::ShowHide::height });
}

void GuiShowHideButton::layoutComponentRow(juce::Rectangle<int>& rect)
{
    rect.removeFromTop(CoreGuiValue::ShowHide::gapAbove);

    layoutRow({ .rowRect = rect, .component = this, .rowHeight = CoreGuiValue::ShowHide::height });
}
