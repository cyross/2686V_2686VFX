// ============================================================================
// OP24V のファイルの拡張子 (4.5.0)
// ============================================================================
// OPZX7S から作ったときの名残で、OPZX7S と同じ拡張子で書いていた。一覧は拡張子で
// 区分を見分けるので、書いたファイルが OP24V の一覧に出ない (OPZX7 として扱われる)。
// 書いたものが OP24 と見分けられ、読み戻せること、OPZX7S のものと混ざらないことを見る。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <memory>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Gui/Op24/GuiOp24.h"
#include "Gui/Preset/PresetValues.h"

#include "Shared/Core/Const/ConstFileValues.h"
#include "Shared/Gui/Components/FmToOp24/FmToOp24.h"
#include "Shared/Gui/Components/ParamBrowser/ParamBrowser.h"

#include "EditorTestAccess.h"

namespace
{
	GuiOp24* findOp24(juce::Component* c)
	{
		if (auto* g = dynamic_cast<GuiOp24*>(c)) return g;

		for (auto* child : c->getChildren())
			if (auto* g = findOp24(child)) return g;

		return nullptr;
	}
}

TEST_CASE("OP24V: プリセットの拡張子が OPZX7S と違う (4.5.0)")
{
	CHECK(PresetValue::File::extension().startsWith(".op24v."));
	CHECK(PresetValue::File::glob.contains("*.op24v.json"));
	CHECK_FALSE(PresetValue::File::glob.contains("opzx7s"));
}

TEST_CASE("OP24V: チャンネルとオペレータのファイルが、一覧で OP24 と見分けられる (4.5.0)")
{
	const auto kindOf = [](const juce::String& ext) { return GuiParamBrowser::categoryOf(juce::File("C:/x/a." + ext)); };

	for (const auto* format : { "json", "yaml" })
	{
		const juce::String tail = juce::String(".") + format;

		CHECK(kindOf(Io::Extension::op24Param + tail) == "OP24");
		CHECK(kindOf(FmToOp24::extension + tail) == FmToOp24::kind);
		CHECK(kindOf(Io::Extension::op24OpParam + tail) == EditorGuiText::ParamBrowser::kindOp24Op);
		CHECK(kindOf(Io::Extension::opzx7sParam + tail) == "OPZX7");
		CHECK(kindOf(Io::Extension::opzx7sOpParam + tail) == EditorGuiText::ParamBrowser::kindOpzx7Op);
	}
}

TEST_CASE("OP24V: 書き出したチャンネルのファイルを読み戻せる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());
	auto& ed = *static_cast<AudioPlugin2686VEditor*>(editor.get());
	EditorTestAccess::materializeAll(ed);

	auto* gui = findOp24(&ed);
	REQUIRE(gui != nullptr);

	auto* fb = processor->apvts.getParameter("OP24_FB24");
	REQUIRE(fb != nullptr);

	const juce::TemporaryFile temp("." + Io::Extension::op24Param + ".json");
	const auto file = temp.getFile();

	fb->setValueNotifyingHost(0.75f);
	gui->writeChParamFile(file);

	REQUIRE(file.existsAsFile());
	CHECK(juce::JSON::parse(file)["format"].toString() == "op24");

	fb->setValueNotifyingHost(0.25f);
	gui->applyChParamFile(file);
	CHECK(fb->getValue() == doctest::Approx(0.75f).epsilon(0.01));
}
