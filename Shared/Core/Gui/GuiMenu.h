#pragma once

#include <JuceHeader.h>

#include "./GuiColor.h"

// ============================================================================
// ポップアップメニューとコンボボックスの絵 (4.5.0)
// ============================================================================
// 影は付けず、角を丸めた面と 1px の細い縁だけで描く。

// 角の丸み。ポップアップメニュー・コンボボックス・標準のテキストボタンで揃える
inline constexpr float guiControlRadius = 4.0f;

// ポップアップメニュー。字の欄の右クリックもここを通るよう、
// つまみと入力欄の LookAndFeel もこれを受け継ぐ。
class GuiMenuLF : public juce::LookAndFeel_V4
{
public:
	static inline constexpr int itemHeight = 22;
	static inline constexpr int separatorHeight = 10;

	GuiMenuLF() { applyColours(); }

	juce::Font getPopupMenuFont() override { return juce::Font(juce::FontOptions(16.0f)); }

	void drawPopupMenuBackground(juce::Graphics& g, int width, int height) override;
	void drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area,
		bool isSeparator, bool isActive, bool isHighlighted, bool isTicked, bool hasSubMenu,
		const juce::String& text, const juce::String& shortcutKeyText,
		const juce::Drawable* icon, const juce::Colour* textColour) override;
	void getIdealPopupMenuItemSize(const juce::String& text, bool isSeparator,
		int standardMenuItemHeight, int& idealWidth, int& idealHeight) override;

	void applyColours();

protected:
	void setMenuColours(juce::Colour text, juce::Colour bg, juce::Colour selectedText, juce::Colour selectedBg, juce::Colour border);

private:
	juce::Colour m_bg, m_border;

	GuiColor::Refresher m_refresher{ [this] { applyColours(); } };
};

// コンボボックス。開いた一覧の色は ComboBox.Popup〜 を使う
class GuiComboLF : public GuiMenuLF
{
public:
	GuiComboLF() { applyColours(); }

	juce::Font selectedFont = juce::Font(juce::FontOptions(13.0f));
	juce::Font dropdownFont = juce::Font(juce::FontOptions(16.0f));

	juce::Font getPopupMenuFont() override { return dropdownFont; }
	juce::Font getComboBoxFont(juce::ComboBox&) override { return selectedFont; }

	// 面・縁・右端の三角だけを描く。部品を置かずに同じ絵を出したい所もこれを使う
	static void drawFace(juce::Graphics& g, juce::Rectangle<float> face, juce::Colour bg, juce::Colour border, juce::Colour arrow);

	void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
		int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box) override;
	void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override;
	juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox& box, juce::Label& label) override;

	void applyColours();

private:
	GuiColor::Refresher m_refresher{ [this] { applyColours(); } };
};
