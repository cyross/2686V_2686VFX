#pragma once

#include <JuceHeader.h>

// ============================================================================
// ツールチップの窓 (4.5.0)
// ============================================================================
// 見た目は JUCE の既定のまま。GuiNearTooltipClient の部品の吹き出しだけ、
// マウスカーソルのすぐそば (8px ほど) に出す。

// 吹き出しをカーソルのそばに出す部品。アルゴリズムの図とマトリックス
class GuiNearTooltipClient : public juce::TooltipClient {};

class GuiTooltipWindow : public juce::TooltipWindow
{
public:
	// カーソルの絵とのあいだと、矢印の幅 (右に出すときは矢印のぶんも空ける)
	static constexpr int nearGap = 8;
	static constexpr int cursorWidth = 12;

	GuiTooltipWindow(juce::Component* parent, int delayMs) : juce::TooltipWindow(parent, delayMs) { setLookAndFeel(&m_lf); }
	~GuiTooltipWindow() override { setLookAndFeel(nullptr); }

	// 画面の右・下の半分では、カーソルの左・上へ出す
	static juce::Rectangle<int> nearBounds(int width, int height, juce::Point<int> at, juce::Rectangle<int> area)
	{
		return juce::Rectangle<int>(
			at.x > area.getCentreX() ? at.x - (width + nearGap) : at.x + cursorWidth + nearGap,
			at.y > area.getCentreY() ? at.y - (height + nearGap) : at.y + nearGap,
			width, height).constrainedWithin(area);
	}

private:
	class LF : public juce::LookAndFeel_V4
	{
	public:
		juce::Rectangle<int> getTooltipBounds(const juce::String& text, juce::Point<int> at, juce::Rectangle<int> area) override
		{
			const auto bounds = getDefaultLookAndFeel().getTooltipBounds(text, at, area);
			auto* under = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();

			if (dynamic_cast<GuiNearTooltipClient*>(under) == nullptr) return bounds;

			return nearBounds(bounds.getWidth(), bounds.getHeight(), at, area);
		}

		void drawTooltip(juce::Graphics& g, const juce::String& text, int width, int height) override
		{
			getDefaultLookAndFeel().drawTooltip(g, text, width, height);
		}
	};

	LF m_lf;
};
