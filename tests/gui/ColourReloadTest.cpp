// ============================================================================
// 色を続けて変えたときに、作ってある画面がすべて新しい色になるか (4.5.0)
// ============================================================================
// タブの中身は最初に開いたときに作られる。部品が作られたときの色を抱えていると、
// 開いたことのあるタブだけ、2 つ目に読み込んだ色設定が反映されない。
// 色を変えたあとに作り直した画面と、1 部品ずつ見比べる。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <map>
#include <memory>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "./EditorTestAccess.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #define WIN32_LEAN_AND_MEAN
 #include <windows.h>
#endif

namespace
{
	// 色の知らせは後から届く (ChangeBroadcaster) ので、溜まっているメッセージを流す
	void pumpColourMessages()
	{
#if JUCE_WINDOWS
		const auto until = juce::Time::getMillisecondCounter() + 300;

		while (juce::Time::getMillisecondCounter() < until)
		{
			MSG message;

			while (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessage(&message);

			juce::Thread::sleep(5);
		}
#endif
	}

	// どの色も、名前と seed で決まる別々の色にする。濃さは既定のまま
	void paintEverything(int seed)
	{
		for (const auto& kv : GuiColor::registry())
		{
			const auto hash = (juce::uint32)(kv.first + juce::String(seed)).hashCode();

			GuiColor::setColour(kv.first, juce::Colour(hash | 0xff000000u).withAlpha(kv.second->defaultColour().getAlpha()));
		}

		pumpColourMessages();
	}

	void openCategories(juce::Component& c)
	{
		for (auto* child : c.getChildren())
		{
			if (auto* cat = dynamic_cast<GuiCategoryLabel*>(child); cat != nullptr && cat->canChangeDetailVisible()) cat->setDetailVisible(true);

			openCategories(*child);
		}
	}

	std::unique_ptr<juce::AudioProcessorEditor> makeEditor(AudioPlugin2686V& processor)
	{
		std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
		auto& e = *static_cast<AudioPlugin2686VEditor*>(editor.get());

		editor->setVisible(true);

		EditorTestAccess::materializeAll(e);

		auto& tabs = EditorTestAccess::tabs(e);

		for (int i = 0; i < tabs.getNumTabs(); ++i)
		{
			tabs.setCurrentTabIndex(i);
			openCategories(*tabs.getTabContentComponent(i));
			e.resized();
		}

		pumpColourMessages();

		return editor;
	}

	bool sameImage(const juce::Image& a, const juce::Image& b)
	{
		if (a.getBounds() != b.getBounds()) return false;

		const juce::Image::BitmapData da(a, juce::Image::BitmapData::readOnly), db(b, juce::Image::BitmapData::readOnly);

		for (int y = 0; y < a.getHeight(); ++y)
			if (std::memcmp(da.getLinePointer(y), db.getLinePointer(y), (size_t)(da.pixelStride * a.getWidth())) != 0) return false;

		return true;
	}

	// 違う部品のうち、いちばん内側のものを数える。返すのは「中に違いがあったか」
	bool collect(juce::Component& a, juce::Component& b, const juce::String& path, std::map<juce::String, int>& out)
	{
		if (!a.isVisible() || !b.isVisible() || a.getWidth() <= 0 || a.getHeight() <= 0) return false;
		if (sameImage(a.createComponentSnapshot(a.getLocalBounds()), b.createComponentSnapshot(b.getLocalBounds()))) return false;

		bool inner = false;

		if (a.getNumChildComponents() == b.getNumChildComponents())
			for (int i = 0; i < a.getNumChildComponents(); ++i)
				inner = collect(*a.getChildComponent(i), *b.getChildComponent(i), path, out) || inner;

		if (!inner)
		{
			juce::String text = a.getName();

			if (auto* button = dynamic_cast<juce::Button*>(&a)) text = button->getButtonText();
			if (auto* label = dynamic_cast<juce::Label*>(&a)) text = label->getText();
			if (auto* group = dynamic_cast<juce::GroupComponent*>(&a)) text = group->getText();

			++out[path + " | " + juce::String(typeid(a).name()) + " | " + text.substring(0, 24)];
		}

		return true;
	}
}

TEST_CASE("色を続けて変えると、開いたことのあるタブもすべて新しい色になる")
{
	const juce::ScopeGuard restore{ [] { GuiColor::resetAllColours(); pumpColourMessages(); } };

	auto processor = std::make_unique<AudioPlugin2686V>();

	paintEverything(1);

	auto kept = makeEditor(*processor);

	paintEverything(2);

	auto fresh = makeEditor(*processor);

	auto& keptTabs = EditorTestAccess::tabs(*static_cast<AudioPlugin2686VEditor*>(kept.get()));
	auto& freshTabs = EditorTestAccess::tabs(*static_cast<AudioPlugin2686VEditor*>(fresh.get()));

	std::map<juce::String, int> stale;

	REQUIRE(keptTabs.getNumTabs() == freshTabs.getNumTabs());

	for (int i = 0; i < keptTabs.getNumTabs(); ++i)
	{
		keptTabs.setCurrentTabIndex(i);
		freshTabs.setCurrentTabIndex(i);
		pumpColourMessages();

		collect(*keptTabs.getTabContentComponent(i), *freshTabs.getTabContentComponent(i), keptTabs.getTabNames()[i], stale);
	}

	// タブの外 (見出しのボタン・プレビュー・FX の枠)
	collect(*kept, *fresh, "EDITOR", stale);

	for (const auto& [name, count] : stale) MESSAGE(name.toStdString() << " x" << count);

	CHECK(stale.empty());
}
