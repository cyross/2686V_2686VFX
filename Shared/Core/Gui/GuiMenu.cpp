#include "./GuiMenu.h"

namespace
{
	// 右端の三角と、その右の余白
	constexpr float arrowWidth = 9.0f;
	constexpr float arrowHeight = 5.0f;
	constexpr float arrowMargin = 4.0f;
}

void GuiMenuLF::setMenuColours(juce::Colour text, juce::Colour bg, juce::Colour selectedText, juce::Colour selectedBg, juce::Colour border)
{
	m_bg = bg;
	m_border = border;

	// 地が不透明だと JUCE は窓も不透明に作り、丸めた角の外が黒く残る。
	// 窓を透けさせるためにわずかに透けた色を渡し、描くときは元の色を使う
	setColour(juce::PopupMenu::backgroundColourId, bg.withAlpha(juce::jmin(bg.getAlpha(), (juce::uint8)0xfe)));
	setColour(juce::PopupMenu::textColourId, text);
	setColour(juce::PopupMenu::headerTextColourId, text);
	setColour(juce::PopupMenu::highlightedBackgroundColourId, selectedBg);
	setColour(juce::PopupMenu::highlightedTextColourId, selectedText);
}

void GuiMenuLF::applyColours()
{
	setMenuColours(GuiColor::PopupMenu::Text, GuiColor::PopupMenu::Bg, GuiColor::PopupMenu::SelectedText,
		GuiColor::PopupMenu::SelectedBg, GuiColor::PopupMenu::Border);
}

void GuiMenuLF::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
	// 窓を透けさせられない環境では、角を丸めずに塗る
	const float radius = juce::Desktop::canUseSemiTransparentWindows() ? guiControlRadius : 0.0f;
	const auto face = juce::Rectangle<int>(width, height).toFloat();

	g.setColour(m_bg);
	g.fillRoundedRectangle(face, radius);

	g.setColour(m_border);
	g.drawRoundedRectangle(face.reduced(0.5f), radius, 1.0f);
}

void GuiMenuLF::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
	bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
	const juce::String& text, const juce::String& shortcutKeyText,
	const juce::Drawable* icon, const juce::Colour* textColour)
{
	if (isSeparator)
	{
		g.setColour(GuiColor::PopupMenu::Separator);
		g.fillRect(area.reduced(5, 0).withSizeKeepingCentre(area.getWidth() - 10, 1));

		return;
	}

	// 選べない項目は、薄めるのではなく決めた色で描く。並べ方は JUCE の既定のまま
	const juce::Colour disabled = GuiColor::PopupMenu::TextDisabled;

	juce::LookAndFeel_V4::drawPopupMenuItem(g, area, false, true, isHighlighted && isActive, isTicked, hasSubMenu,
		text, shortcutKeyText, icon, isActive ? textColour : &disabled);
}

void GuiMenuLF::getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator,
	int standardMenuItemHeight, int& idealWidth, int& idealHeight)
{
	juce::LookAndFeel_V4::getIdealPopupMenuItemSize(text, isSeparator,
		standardMenuItemHeight > 0 ? standardMenuItemHeight : itemHeight, idealWidth, idealHeight);

	if (isSeparator) idealHeight = separatorHeight;
}

void GuiComboLF::applyColours()
{
	setMenuColours(GuiColor::ComboBox::Text, GuiColor::ComboBox::PopupBg, GuiColor::ComboBox::PopupSelectedText,
		GuiColor::ComboBox::PopupSelectedBg, GuiColor::ComboBox::PopupBorder);

	// 部品に色を付けていなければ、JUCE はここの色を使う
	setColour(juce::ComboBox::textColourId, GuiColor::ComboBox::Text);
	setColour(juce::ComboBox::backgroundColourId, GuiColor::ComboBox::Bg);
	setColour(juce::ComboBox::outlineColourId, GuiColor::ComboBox::Border);
	setColour(juce::ComboBox::arrowColourId, GuiColor::ComboBox::Arrow);
}

void GuiComboLF::drawFace(juce::Graphics& g, juce::Rectangle<float> face, juce::Colour bg, juce::Colour border, juce::Colour arrow)
{
	g.setColour(bg);
	g.fillRoundedRectangle(face, guiControlRadius);

	g.setColour(border);
	g.drawRoundedRectangle(face.reduced(0.5f), guiControlRadius, 1.0f);

	// 右端の三角
	const float right = face.getRight() - arrowMargin;
	const float top = std::round(face.getCentreY() - arrowHeight * 0.5f);

	juce::Path mark;

	mark.addTriangle(right - arrowWidth, top, right, top, right - arrowWidth * 0.5f, top + arrowHeight);

	g.setColour(arrow);
	g.fillPath(mark);
}

void GuiComboLF::drawComboBox(juce::Graphics& g, int width, int height, bool,
	int, int, int, int, juce::ComboBox& box)
{
	const float alpha = box.isEnabled() ? 1.0f : 0.4f;

	// マウスが乗っているときは、地と枠をそれぞれの色に合わせて変える
	const bool hovered = box.isEnabled() && box.isMouseOver(true);

	const juce::Colour bg = box.findColour(juce::ComboBox::backgroundColourId).withMultipliedAlpha(alpha);
	const juce::Colour border = box.findColour(juce::ComboBox::outlineColourId).withMultipliedAlpha(alpha);

	drawFace(g, juce::Rectangle<int>(width, height).toFloat(), hovered ? GuiColor::Hover::face(bg) : bg,
		hovered ? GuiColor::Hover::border(border) : border, box.findColour(juce::ComboBox::arrowColourId).withMultipliedAlpha(alpha));
}

void GuiComboLF::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
	label.setBounds(1, 1, box.getWidth() - 1 - (int)(arrowWidth + arrowMargin), box.getHeight() - 2);
	label.setFont(getComboBoxFont(box));
}

juce::PopupMenu::Options GuiComboLF::getOptionsForComboBoxPopupMenu(juce::ComboBox& box, juce::Label&)
{
	// 1 行の高さは文字に合わせる (+6 は上下の余白)
	return juce::PopupMenu::Options().withTargetComponent(&box)
		.withItemThatMustBeVisible(box.getSelectedId())
		.withMinimumWidth(box.getWidth())
		.withMaximumNumColumns(1)
		.withStandardItemHeight((int)dropdownFont.getHeight() + 6);
}
