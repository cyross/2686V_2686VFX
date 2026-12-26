// ============================================================================
// 色の変更ダイアログ (COLORS タブ。Alpha のスライダーは 4.5.0)
// ============================================================================
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <memory>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Gui/Colors/GuiColors.h"
#include "./EditorTestAccess.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #define WIN32_LEAN_AND_MEAN
 #include <windows.h>
#endif

namespace
{
	template <typename T>
	void findAll(juce::Component& c, std::vector<T*>& out)
	{
		for (auto* child : c.getChildren())
		{
			if (auto* t = dynamic_cast<T*>(child)) out.push_back(t);

			findAll(*child, out);
		}

		if (auto* tabs = dynamic_cast<juce::TabbedComponent*>(&c))
		{
			for (int i = 0; i < tabs->getNumTabs(); ++i)
			{
				auto* content = tabs->getTabContentComponent(i);

				if (content == nullptr || content->getParentComponent() == &c) continue;
				if (auto* t = dynamic_cast<T*>(content)) out.push_back(t);

				findAll(*content, out);
			}
		}
	}

	template <typename T>
	std::vector<T*> all(juce::Component& root)
	{
		std::vector<T*> out;
		findAll(root, out);
		return out;
	}

	// ダイアログは後から出る (callAsync) ので、溜まっているメッセージを流す
	void pumpMessages()
	{
#if JUCE_WINDOWS
		const auto until = juce::Time::getMillisecondCounter() + 200;

		while (juce::Time::getMillisecondCounter() < until)
		{
			MSG message;

			while (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessage(&message);

			juce::Thread::sleep(5);
		}
#endif
	}
}

TEST_CASE("色の変更ダイアログ: RGB と Alpha の 4 本のスライダーが、パラメーターと同じ見た目で並ぶ")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));

	auto tabs = all<GuiColors>(*editor);

	REQUIRE(tabs.size() == 1);

	GuiTableList* table = nullptr;

	for (auto* t : all<GuiTableList>(*tabs[0])) table = t;

	REQUIRE(table != nullptr);
	REQUIRE(table->onDoubleClicked != nullptr);
	table->onDoubleClicked(0);

	auto* modal = juce::ModalComponentManager::getInstance()->getModalComponent(0);

	REQUIRE(modal != nullptr);

	const auto selectors = all<juce::ColourSelector>(*modal);

	REQUIRE(selectors.size() == 1);

	// 透けた色を、不透明へ直さずに持つ
	selectors[0]->setCurrentColour(juce::Colour(0x80112233), juce::dontSendNotification);
	CHECK(selectors[0]->getCurrentColour() == juce::Colour(0x80112233));

	int shown = 0;

	for (auto* child : selectors[0]->getChildren())
	{
		auto* slider = dynamic_cast<juce::Slider*>(child);

		if (slider == nullptr || !slider->isVisible()) continue;

		++shown;
		CHECK(slider->getHeight() >= 18);
		CHECK(slider->findColour(juce::Slider::trackColourId) == GuiColor::Slider::Track.get());
	}

	CHECK(shown == 4);

	// 目で見たいときは、書き出す先を環境変数で渡す
	if (const auto path = juce::SystemStats::getEnvironmentVariable("CY_COLOUR_DIALOG_PNG", {}); path.isNotEmpty())
	{
		juce::FileOutputStream out{ juce::File(path) };

		juce::PNGImageFormat().writeImageToStream(modal->createComponentSnapshot(modal->getLocalBounds()), out);
	}

	juce::ModalComponentManager::getInstance()->cancelAllModalComponents();
	pumpMessages();
}
