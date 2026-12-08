// ALG/FB (マトリックス) のパラメータファイル (4.5.0)
//
// 形は OPZX7 と OP24 で同じ。OP24 のファイルを OPZX7 で読むと OP9 以降は読み飛ばし、
// OPZX7 のファイルを OP24 で読むと残りの OP はつながりを外して FB を初期値へ戻す。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Gui/Components/AlgMatrix/FmAlgFbFile.h"
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgRouting.h"
#include "Shared/Gui/Components/ShowHide/ShowHide.h"
#include "Shared/Gui/Components/ParamBrowser/ParamBrowser.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "./EditorTestAccess.h"

namespace
{
	struct Files
	{
		juce::TemporaryFile temp{ ".algFb.json" };
		juce::File file() const { return temp.getFile(); }
	};

	void collect(juce::Component* root, std::vector<juce::Component*>& out)
	{
		for (auto* c : root->getChildren())
		{
			out.push_back(c);
			collect(c, out);
		}
	}

	juce::Button* findButton(juce::Component* root, const juce::String& text)
	{
		std::vector<juce::Component*> all;
		collect(root, all);

		for (auto* c : all)
		{
			if (auto* b = dynamic_cast<juce::Button*>(c); b != nullptr && b->getButtonText() == text) return b;
		}

		return nullptr;
	}
}

TEST_CASE("ALG/FB のファイル: OPZX7 と OP24 で同じ形。多い OP は読み飛ばし、少ないときは残りを初期へ戻す (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(*processor, *editorHost, processor->apvts);

	GuiFmAlgMatrix m24(context, 24);
	GuiFmAlgMatrix m8(context, 8);

	CHECK(GuiParamBrowser::categoryOf(juce::File("C:/x/a.algmatrix.json")) == EditorGuiText::ParamBrowser::kindAlgFb);

	SUBCASE("OP24 で書いたものを OPZX7 で読む: OP9 以降は読み飛ばす")
	{
		FmAlgState s;
		s.numOps = 24;
		s.isCarrier[1] = true;
		s.isCarrier[20] = true;
		s.mod[0][1] = true;
		s.mod[10][20] = true;
		s.fbMod[0][0] = true;
		s.fbMod[20][20] = true;
		m24.setState(s);

		Files f;
		FmAlgFbFile::write(f.file(), m24, [](int op) { return 0.1f + 0.01f * (float)op; });

		// 前の状態は消える
		FmAlgState old;
		old.numOps = 8;
		old.isCarrier[5] = true;
		m8.setState(old);

		std::vector<std::optional<float>> fb(8);

		REQUIRE(FmAlgFbFile::read(f.file(), m8, [&](int op, std::optional<float> v) { fb[(size_t)op] = v.value_or(-1.0f); }));

		const auto r = m8.getState();

		CHECK(r.isCarrier[1]);
		CHECK_FALSE(r.isCarrier[5]);
		CHECK(r.mod[0][1]);
		CHECK(r.fbMod[0][0]);

		for (int i = 0; i < 8; ++i)
		{
			REQUIRE(fb[(size_t)i].has_value());
			CHECK(*fb[(size_t)i] == doctest::Approx(0.1f + 0.01f * (float)i));
		}
	}

	SUBCASE("OPZX7 で書いたものを OP24 で読む: OP9 以降はつながりを外し、FB を初期値へ戻す")
	{
		FmAlgState s;
		s.numOps = 8;
		s.isCarrier[3] = true;
		s.mod[2][3] = true;
		s.fbMod[2][2] = true;
		m8.setState(s);

		Files f;
		FmAlgFbFile::write(f.file(), m8, [](int op) { return 0.5f + 0.01f * (float)op; });

		FmAlgState old;
		old.numOps = 24;
		old.isCarrier[20] = true;
		old.mod[12][20] = true;
		old.fbMod[20][20] = true;
		m24.setState(old);

		std::vector<int> resets;
		std::vector<float> values(24, -1.0f);

		REQUIRE(FmAlgFbFile::read(f.file(), m24, [&](int op, std::optional<float> v) {
			if (v.has_value()) values[(size_t)op] = *v;
			else resets.push_back(op);
		}));

		const auto r = m24.getState();

		CHECK(r.isCarrier[3]);
		CHECK(r.mod[2][3]);
		CHECK(r.fbMod[2][2]);
		CHECK_FALSE(r.isCarrier[20]);
		CHECK_FALSE(r.mod[12][20]);
		CHECK_FALSE(r.fbMod[20][20]);

		for (int i = 0; i < 8; ++i) CHECK(values[(size_t)i] == doctest::Approx(0.5f + 0.01f * (float)i));

		REQUIRE(resets.size() == 16);
		CHECK(resets.front() == 8);
		CHECK(resets.back() == 23);
	}

	SUBCASE("ほかの種類のファイルは読まない")
	{
		juce::TemporaryFile other(".ampEnv.json");
		other.getFile().replaceWithText(R"({ "format": "ampEnv", "version": 1, "values": { "attack": 1.0 } })");

		FmAlgState s;
		s.numOps = 8;
		s.isCarrier[4] = true;
		m8.setState(s);

		CHECK_FALSE(FmAlgFbFile::read(other.getFile(), m8, [](int, std::optional<float>) {}));
		CHECK(m8.getState().isCarrier[4]);
	}
}

TEST_CASE("ALG/FB のファイル: UTILITY のチャンネルの IM/EX で、AMP ENV のボタンの上にある (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	EditorTestAccess::unfoldAllGroups(processor->apvts);
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto& ed = *static_cast<AudioPlugin2686VEditor*>(editor.get());
	EditorTestAccess::materializeAll(ed);

	auto& tabs = EditorTestAccess::tabs(ed);
	int checked = 0;

	for (int i = 0; i < tabs.getNumTabs(); ++i)
	{
		const auto name = tabs.getTabNames()[i];

		if (name != "OPZX7" && name != "OPZX7S" && name != "OP24") continue;

		INFO(name.toStdString());

		tabs.setCurrentTabIndex(i);
		auto* root = tabs.getTabContentComponent(i);

		// IM/EX のまとまりを出す
		std::vector<juce::Component*> all;
		collect(root, all);

		for (auto* c : all)
		{
			if (auto* t = dynamic_cast<GuiShowHideButton*>(c)) t->setShown(true);
			if (auto* cat = dynamic_cast<GuiCategoryLabel*>(c)) cat->setDetailVisible(true);
		}

		ed.resized();

		auto* algIm = findButton(root, "[IM]ALG/FB");
		auto* algEx = findButton(root, "[EX]ALG/FB");
		auto* ampIm = findButton(root, "[IM]Amp Env");

		REQUIRE(algIm != nullptr);
		REQUIRE(algEx != nullptr);
		REQUIRE(ampIm != nullptr);

		CHECK(algIm->isVisible());
		CHECK(algIm->getParentComponent() == ampIm->getParentComponent());
		CHECK(algIm->getHeight() > 0);
		CHECK(algIm->getBottom() <= ampIm->getY());
		CHECK(algIm->getX() == ampIm->getX());
		CHECK(algIm->getWidth() == ampIm->getWidth());

		++checked;
	}

	MESSAGE("ALG/FB の IM/EX: " << checked << " タブ");
}
