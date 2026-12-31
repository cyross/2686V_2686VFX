// ============================================================================
// 識別用ラベル (4.5.0)
// - オペレーター・RHYTHM のパッド・WT+ / ADPCM+ のスロット・WT AMP / PITCH MOD の波形
// - 付け方 (Enter と欄の外のクリックで確定、ESC とフォーカス外れで元へ)、同じ名前の確認、見出しと吹き出し
// - プリセット (state) とパラメータファイルの読み書き
// ============================================================================
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <algorithm>
#include <functional>
#include <set>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Processor/Opna/ProcessorOpnaKeys.h"
#include "Shared/Processor/Opn/ProcessorOpnKeys.h"
#include "Shared/Processor/Opl/ProcessorOplKeys.h"
#include "Shared/Processor/Opl3/ProcessorOpl3Keys.h"
#include "Shared/Processor/Opm/ProcessorOpmKeys.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7Keys.h"
#include "Shared/Processor/Op24/ProcessorOp24Keys.h"
#include "Shared/Gui/Components/NameLabel/NameLabel.h"
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgMatrixDialog.h"
#include "Shared/Gui/Components/PresetName/PresetName.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"
#include "Shared/Core/Gui/GuiTooltipWindow.h"
#include "Shared/Gui/Components/TargetCell/TargetCell.h"
#include "Shared/Gui/Components/WavePreview/WavePreviewGrid.h"
#include "./EditorTestAccess.h"

namespace
{
	template <typename T>
	std::vector<T*> findAll(juce::Component& root)
	{
		std::vector<T*> out;

		std::function<void(juce::Component&)> walk = [&](juce::Component& c) {
			for (auto* child : c.getChildren())
			{
				if (auto* t = dynamic_cast<T*>(child)) out.push_back(t);

				walk(*child);
			}

			if (auto* tabs = dynamic_cast<juce::TabbedComponent*>(&c))
			{
				for (int i = 0; i < tabs->getNumTabs(); ++i)
				{
					auto* content = tabs->getTabContentComponent(i);

					if (content == nullptr || content->getParentComponent() == &c) continue;
					if (auto* t = dynamic_cast<T*>(content)) out.push_back(t);

					walk(*content);
				}
			}
		};

		walk(root);

		return out;
	}

	struct Env
	{
		std::unique_ptr<AudioPlugin2686V> processor = std::make_unique<AudioPlugin2686V>();
		std::unique_ptr<juce::AudioProcessorEditor> editor;

		// 尋ねられた文面と、「はい」を押したときに進むところ
		juce::StringArray asked;
		std::function<void()> yes;

		Env()
		{
			EditorTestAccess::unfoldAllGroups(processor->apvts);
			editor.reset(processor->createEditor());
			EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));

			NameLabel::confirmOverride() = [this](const juce::String& message, std::function<void()> onYes) {
				asked.add(message);
				yes = std::move(onYes);
			};
		}

		~Env()
		{
			NameLabel::confirmOverride() = nullptr;
			NameLabel::clickedOutsideOverride() = nullptr;
			editor.reset();
		}

		NameLabelStore& labels() { return processor->nameLabels; }

		// まとまりごとに 1 つずつ
		std::vector<GuiNameLabelEdit*> edits()
		{
			std::vector<GuiNameLabelEdit*> out;
			std::set<juce::String> seen;

			for (auto* e : findAll<GuiNameLabelEdit>(*editor))
				if (e->group().count > 1 && seen.insert(e->group().head).second) out.push_back(e);

			return out;
		}

		// チャンネル自体のラベルの欄 (1 つのまとまりに 1 つだけ)
		std::vector<GuiNameLabelEdit*> channelEdits()
		{
			std::vector<GuiNameLabelEdit*> out;

			for (auto* e : findAll<GuiNameLabelEdit>(*editor))
				if (NameLabel::isChannelKey(e->group().key(0))) out.push_back(e);

			return out;
		}

		juce::MemoryBlock state()
		{
			juce::MemoryBlock block;
			processor->getStateInformation(block);
			return block;
		}
	};

	void type(GuiNameLabelEdit& e, const juce::String& text)
	{
		e.editor().setText(text, false);
		e.editor().onReturnKey();
	}

	struct Folder
	{
		juce::File dir = juce::File::createTempFile("nameLabel");

		Folder() { dir.createDirectory(); }
		~Folder() { dir.deleteRecursively(); }

		juce::File wave(const juce::String& name) const
		{
			juce::StringArray lines{ "32" };

			for (int i = 0; i < 32; ++i) lines.add(i < 16 ? "1.0" : "-1.0");

			auto file = dir.getChildFile(name + ".wt");
			file.replaceWithText(lines.joinIntoString("\n"));

			return file;
		}

		juce::File audio(const juce::String& name) const
		{
			auto file = dir.getChildFile(name + ".wav");
			juce::AudioBuffer<float> buffer(1, 4410);

			for (int i = 0; i < 4410; ++i) buffer.setSample(0, i, std::sin((float)i * 0.1f));

			juce::WavAudioFormat format;
			std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(new juce::FileOutputStream(file), 44100.0, 1, 16, {}, 0));

			REQUIRE(writer != nullptr);

			writer->writeFromAudioSampleBuffer(buffer, 0, 4410);

			return file;
		}
	};

	bool isModWave(const NameLabel::Group& g) { return g.head.endsWith("_WAVE"); }
	juce::String waveKeyOf(const NameLabel::Group& g) { return g.head.dropLastCharacters(5); }
}

TEST_CASE("NameLabel: Enter で確定、ESC とフォーカス外れで元へ戻る。同じ名前は尋ねてから")
{
	Env env;

	REQUIRE_FALSE(env.edits().empty());

	for (auto* e : env.edits())
	{
		const auto group = e->group();
		const int at = e->index();
		const int other = at == 0 ? 1 : 0;

		INFO(group.head.toStdString());

		CHECK(e->editor().getText() == group.defaultName(at));

		// 打っただけでは変わらない
		e->editor().setText("abc", false);
		CHECK(env.labels().get(group, at) == group.defaultName(at));
		e->editor().onEscapeKey();
		CHECK(e->editor().getText() == group.defaultName(at));

		e->editor().setText("abc", false);
		e->editor().onFocusLost();
		CHECK(e->editor().getText() == group.defaultName(at));

		type(*e, "  Lead  ");
		CHECK(env.labels().get(group, at) == "Lead");
		CHECK(e->editor().getText() == "Lead");
		CHECK(env.asked.isEmpty());

		// 同じまとまりの、ほかの番号と重なる
		env.labels().set(group.key(other), "Bass");
		type(*e, "Bass");
		REQUIRE(env.asked.size() == 1);
		CHECK(env.asked[0].contains("Lead"));
		CHECK(env.asked[0].contains("Bass"));

		// 答えるまで (いいえ なら、そのまま) 元のラベル
		CHECK(env.labels().get(group, at) == "Lead");
		CHECK(e->editor().getText() == "Lead");

		env.yes();
		CHECK(env.labels().get(group, at) == "Bass");
		CHECK(e->editor().getText() == "Bass");

		// 空へ戻すときは、ほかが空でも尋ねない
		type(*e, "");
		CHECK(env.labels().get(group, at).isEmpty());
		CHECK(env.asked.size() == 1);

		env.asked.clear();
	}
}

TEST_CASE("NameLabel: 枠の見出しは N: ラベル。大きな枠と吹き出しも追う")
{
	Env env;

	for (auto* e : env.edits())
	{
		if (!e->group().numberAlways) continue;

		const auto group = e->group();
		const auto text = juce::String(e->index() + 1) + ": " + juce::String::repeatedString("Long name ", 6).trim();

		INFO(group.head.toStdString());

		type(*e, text.fromFirstOccurrenceOf(": ", false, false));

		int titled = 0;

		for (auto* cell : findAll<GuiTargetCell>(*e->getParentComponent()->getParentComponent()))
		{
			if (cell->title().getText() != text) continue;

			++titled;
			CHECK(cell->getTooltip() == text);
			CHECK(cell->title().getMinimumHorizontalScale() == 1.0f);
		}

		CHECK(titled >= 1);
	}
}

TEST_CASE("NameLabel: 波形のスロットは、名前があるときだけ 番号: ラベル")
{
	Env env;
	Folder folder;

	const auto file = folder.wave("Organ");

	for (auto* e : env.edits())
	{
		const auto group = e->group();

		if (group.numberAlways) continue;

		INFO(group.head.toStdString());

		if (isModWave(group))
		{
			env.processor->loadWtModWaveFile(waveKeyOf(group), 3, file);
			CHECK(env.labels().get(group, 3) == "Organ");
		}

		env.labels().set(group.key(3), "Organ");
		CHECK(env.labels().text(group, 3) == "3: Organ");
		CHECK(env.labels().text(group, 2) == "2");

		int shown = 0;

		for (auto* grid : findAll<GuiWavePreviewGrid>(*e->getParentComponent())) shown += grid->slotText(3) == "3: Organ" ? 1 : 0;

		CHECK(shown >= 1);

		if (isModWave(group))
		{
			env.processor->unloadWtModWaveFile(waveKeyOf(group), 3);
			CHECK(env.labels().get(group, 3).isEmpty());
		}
	}
}

TEST_CASE("NameLabel: プリセットに書かれ、オートメーションのパラメータにはならない")
{
	Env env;
	Folder folder;

	const auto file = folder.wave("Organ");
	std::vector<NameLabel::Group> groups;

	for (auto* e : env.edits()) groups.push_back(e->group());

	const auto empty = env.state();

	for (const auto& g : groups)
	{
		if (isModWave(g)) env.processor->loadWtModWaveFile(waveKeyOf(g), 1, file);

		env.labels().set(g.key(0), juce::String::fromUTF8(u8"名前 <1> & \"x\""));
		env.labels().set(g.key(1), g.head + "x");
	}

	const auto saved = env.state();

	for (auto* param : env.processor->getParameters())
		if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*>(param)) CHECK_FALSE(p->paramID.contains("NAME_LABEL"));

	env.processor->setStateInformation(empty.getData(), (int)empty.getSize());

	for (const auto& g : groups) CHECK(env.labels().get(g, 1) == g.defaultName(1));

	env.processor->setStateInformation(saved.getData(), (int)saved.getSize());

	for (const auto& g : groups)
	{
		INFO(g.head.toStdString());
		CHECK(env.labels().get(g, 0) == juce::String::fromUTF8(u8"名前 <1> & \"x\""));
		CHECK(env.labels().get(g, 1) == g.head + "x");
	}

	CHECK(env.processor->apvts.state.getChildWithName(NameLabel::fileKey).isValid() == false);

	// ラベルの無かったころのプリセット。読み込んだ波形にはファイル名が付く
	std::unique_ptr<juce::XmlElement> xml(juce::AudioProcessor::getXmlFromBinary(saved.getData(), (int)saved.getSize()));

	REQUIRE(xml != nullptr);
	REQUIRE(NameLabelStore::take(*xml).has_value());

	juce::MemoryBlock old;
	juce::AudioProcessor::copyXmlToBinary(*xml, old);
	env.processor->setStateInformation(old.getData(), (int)old.getSize());

	for (const auto& g : groups)
	{
		INFO(g.head.toStdString());
		CHECK(env.labels().get(g, 0) == g.defaultName(0));
		CHECK(env.labels().get(g, 1) == (isModWave(g) ? juce::String("Organ") : g.defaultName(1)));
	}

	env.processor->initPreset();

	for (const auto& g : groups) CHECK(env.labels().get(g, 0) == g.defaultName(0));

	CHECK(env.asked.isEmpty());
}

namespace
{
	// 書き出して、消して、読み戻す。JSON と YAML の両方
	template <typename Tab>
	void checkChannelFile(Env& env, const Folder& folder, const std::vector<NameLabel::Group>& groups)
	{
		auto tabs = findAll<Tab>(*env.editor);

		REQUIRE(tabs.size() == 1);

		for (const char* ext : { ".json", ".yaml" })
		{
			for (const auto& g : groups)
			{
				env.labels().set(g.key(0), "12");
				env.labels().set(g.key(1), juce::String::fromUTF8(u8"音: \"a\" #1"));
				env.labels().set(g.key(2), "");
			}

			const auto file = folder.dir.getChildFile(juce::String("ch") + ext);

			tabs[0]->writeChParamFile(file);

			REQUIRE(file.existsAsFile());
			CHECK(file.loadFileAsString().contains("NAME_LABEL"));

			env.labels().replaceAll({});
			tabs[0]->applyChParamFile(file);

			for (const auto& g : groups)
			{
				INFO(ext << " " << g.head.toStdString());
				CHECK(env.labels().get(g, 0) == "12");
				CHECK(env.labels().get(g, 1) == juce::String::fromUTF8(u8"音: \"a\" #1"));
				CHECK(env.labels().get(g, 2).isEmpty());
			}
		}

		// まとめて読むときは尋ねない
		CHECK(env.asked.isEmpty());
	}

	template <typename Tab>
	void checkOpFile(Env& env, const Folder& folder, const NameLabel::Group& ops)
	{
		auto* tab = findAll<Tab>(*env.editor)[0];
		const auto file = folder.dir.getChildFile("op.json");

		env.labels().replaceAll({});
		env.labels().set(ops.key(0), "Lead");
		tab->writeOpChParamFile(0, file);

		// ほかに同じ名前があるので尋ねる
		env.labels().set(ops.key(1), "Bass");
		tab->applyOpChParamFile(1, file);
		REQUIRE(env.asked.size() == 1);
		CHECK(env.labels().get(ops, 1) == "Bass");
		env.yes();
		CHECK(env.labels().get(ops, 1) == "Lead");

		// 重ならなければそのまま入る
		env.labels().set(ops.key(0), "Other");
		env.labels().set(ops.key(1), "Bass");
		tab->applyOpChParamFile(1, file);
		CHECK(env.asked.size() == 1);
		CHECK(env.labels().get(ops, 1) == "Lead");

		env.asked.clear();
	}

	std::vector<NameLabel::Group> modGroups(Env& env, const juce::String& head)
	{
		std::vector<NameLabel::Group> out;

		for (auto* e : env.edits())
			if (isModWave(e->group()) && e->group().head.startsWith(head) && !e->group().head.contains("_OP")) out.push_back(e->group());

		return out;
	}
}

#define NAME_LABEL_FM(Tab, Keys, Values) \
	{ \
		auto groups = modGroups(env, Keys::prefix + "_"); \
		groups.push_back(NameLabel::ops(Keys::prefix, Values::ops)); \
		checkChannelFile<Tab>(env, folder, groups); \
		checkOpFile<Tab>(env, folder, NameLabel::ops(Keys::prefix, Values::ops)); \
	}

TEST_CASE("NameLabel: チャンネルとオペレーターのパラメータファイル")
{
	Env env;
	Folder folder;

#if __has_include("Gui/Opna/GuiOpna.h")
	NAME_LABEL_FM(GuiOpna, OpnaPrKey, OpnaPrValue)
#endif
#if __has_include("Gui/Opn/GuiOpn.h")
	NAME_LABEL_FM(GuiOpn, OpnPrKey, OpnPrValue)
#endif
#if __has_include("Gui/Opl/GuiOpl.h")
	NAME_LABEL_FM(GuiOpl, OplPrKey, OplPrValue)
#endif
#if __has_include("Gui/Opl3/GuiOpl3.h")
	NAME_LABEL_FM(GuiOpl3, Opl3PrKey, Opl3PrValue)
#endif
#if __has_include("Gui/Opm/GuiOpm.h")
	NAME_LABEL_FM(GuiOpm, OpmPrKey, OpmPrValue)
#endif
#if __has_include("Gui/Opzx7/GuiOpzx7.h")
	NAME_LABEL_FM(GuiOpzx7, Opzx7PrKey, Opzx7PrValue)
#endif
#if __has_include("Gui/Op24/GuiOp24.h")
	NAME_LABEL_FM(GuiOp24, Op24PrKey, Op24PrValue)
#endif
#if __has_include("Gui/WtPlus/GuiWtPlus.h")
	{
		auto groups = modGroups(env, "WTPLUS");
		groups.push_back(NameLabel::wtPlusSlots());
		checkChannelFile<GuiWtPlus>(env, folder, groups);
	}
#endif
#if __has_include("Gui/AdpcmPlus/GuiAdpcmPlus.h")
	{
		auto groups = modGroups(env, "ADPCMP");
		groups.push_back(NameLabel::adpcmPlusSlots());
		checkChannelFile<GuiAdpcmPlus>(env, folder, groups);

		// 一覧から選んで読む。名前はファイル名になり、重なるときだけ尋ねる
		auto* tab = findAll<GuiAdpcmPlus>(*env.editor)[0];
		const auto g = NameLabel::adpcmPlusSlots();

		env.labels().replaceAll({});
		tab->loadSlotFile(0, folder.audio("Snare"));
		CHECK(env.labels().get(g, 0) == "Snare");
		CHECK(env.asked.isEmpty());

		tab->loadSlotFile(1, folder.audio("Snare"));
		REQUIRE(env.asked.size() == 1);
		CHECK(env.labels().get(g, 1).isEmpty());
		CHECK(env.processor->isAdpcmPlusFileLoaded(1));
		env.yes();
		CHECK(env.labels().get(g, 1) == "Snare");
		env.asked.clear();
	}
#endif
#if __has_include("Gui/Rhythm/GuiRhythm.h")
	{
		const auto g = NameLabel::rhythmPads(RhythmPrValue::pads);
		checkChannelFile<GuiRhythm>(env, folder, { g });

		auto* tab = findAll<GuiRhythm>(*env.editor)[0];

		env.labels().replaceAll({});
		CHECK(env.labels().text(g, 0) == "1: BD");

		env.processor->loadRhythmFile(folder.audio("Kick"), 0);
		CHECK(env.labels().text(g, 0) == "1: Kick");

		const auto file = folder.dir.getChildFile("pad.json");
		tab->writePadChParamFile(0, file);

		tab->applyPadChParamFile(1, file);
		REQUIRE(env.asked.size() == 1);
		CHECK(env.labels().get(g, 1) == "SD");
		env.yes();
		CHECK(env.labels().get(g, 1) == "Kick");

		env.processor->unloadRhythmFile(1);
		CHECK(env.labels().get(g, 1) == "SD");
	}
#endif
}

TEST_CASE("NameLabel: 欄の外のクリックで確定する。クリックでなければ元へ戻る")
{
	Env env;
	bool clicked = false;

	NameLabel::clickedOutsideOverride() = [&clicked] { return clicked; };

	auto all = env.edits();

	for (auto* e : env.channelEdits()) all.push_back(e);

	for (auto* e : all)
	{
		const auto group = e->group();
		const int at = e->index();
		auto& editor = e->editor();

		INFO(group.head.toStdString());

		auto now = juce::Time::getCurrentTime();
		const juce::MouseEvent press(juce::Desktop::getInstance().getMainMouseSource(), {}, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
			e, e, now, {}, now, 1, false);

		// 焦点を取る部品を押した
		editor.focusGained(juce::Component::focusChangedDirectly);
		editor.setText("Lead", false);
		clicked = true;
		editor.focusLost(juce::Component::focusChangedByMouseClick);
		CHECK(env.labels().get(group, at) == "Lead");

		// 焦点を取らない部品を押した
		editor.focusGained(juce::Component::focusChangedDirectly);
		editor.setText("Pad", false);
		e->mouseDown(press);
		CHECK(env.labels().get(group, at) == "Pad");

		// 欄の中を押しても確定しない
		clicked = false;
		editor.focusGained(juce::Component::focusChangedDirectly);
		editor.setText("Organ", false);
		e->mouseDown(press);
		CHECK(env.labels().get(group, at) == "Pad");

		// ほかの窓へ移るなど、クリックのほかで外れた
		editor.focusLost(juce::Component::focusChangedDirectly);
		editor.onFocusLost();
		CHECK(env.labels().get(group, at) == "Pad");
		CHECK(editor.getText() == "Pad");

		// 焦点が無いあいだの字は拾わない
		clicked = true;
		editor.setText("Stale", false);
		e->mouseDown(press);
		CHECK(env.labels().get(group, at) == "Pad");
		e->refresh();

		// ほかの番号を選ぶ部品を押した。打っていた番号へ付く
		if (group.count > 1)
		{
			const int other = at == 0 ? 1 : 0;
			const auto before = env.labels().get(group, other);

			editor.focusGained(juce::Component::focusChangedDirectly);
			editor.setText("Bass", false);
			e->setIndex(other);
			CHECK(env.labels().get(group, at) == "Bass");
			CHECK(env.labels().get(group, other) == before);
			CHECK(editor.getText() == before);
			editor.focusLost(juce::Component::focusChangedByMouseClick);
			e->setIndex(at);
		}

		clicked = false;
	}

	CHECK(env.asked.isEmpty());
}

TEST_CASE("ChannelLabel: どのチャンネルにも、プリセット名と区切り線のあいだに欄がある")
{
	Env env;
	const auto edits = env.channelEdits();

	REQUIRE_FALSE(edits.empty());

	const auto rows = findAll<GuiLabelRow>(*env.editor);

	CHECK((int)edits.size() == (int)std::count_if(rows.begin(), rows.end(), [](GuiLabelRow* r) { return !r->slot().has_value(); }));

	std::set<juce::String> keys;

	for (auto* e : edits)
	{
		auto* row = e->getParentComponent();
		auto* tab = dynamic_cast<GuiBase*>(row->getParentComponent());

		REQUIRE(tab != nullptr);
		tab->setSize(1200, 800);
		tab->layout({ 0, 0, 1200, 800 });

		INFO(e->group().head.toStdString());
		CHECK(keys.insert(e->group().head).second);
		CHECK(row->getHeight() == 24);
		CHECK(e->getBounds() == row->getLocalBounds().reduced(3, 6));

		// 上のプリセット名 (高さ 24) と、下の区切り線から 2px ずつ
		bool above = false;
		bool below = false;

		for (auto* c : tab->getChildren())
		{
			if (dynamic_cast<GuiLabel*>(c) != nullptr && c->getHeight() == 24 && c->getBottom() == row->getY() - 2) above = true;
			if (dynamic_cast<NormalSeparator*>(c) != nullptr && c->getY() == row->getBottom() + 2) below = true;
		}

		CHECK(above);
		CHECK(below);
	}
}

TEST_CASE("ChannelLabel: プリセットは CHANNEL_LABEL に書き、無いプリセットでは空になる")
{
	Env env;
	const auto edits = env.channelEdits();

	for (auto* e : edits) type(*e, "My " + e->group().head);

	const auto saved = env.state();
	std::unique_ptr<juce::XmlElement> xml(juce::AudioProcessor::getXmlFromBinary(saved.getData(), (int)saved.getSize()));

	REQUIRE(xml != nullptr);

	auto* element = xml->getChildByName("CHANNEL_LABEL");

	REQUIRE(element != nullptr);
	CHECK(element->getNumAttributes() == (int)edits.size());

	for (int i = 0; i < xml->getChildByName("NAME_LABEL")->getNumAttributes(); ++i)
		CHECK_FALSE(xml->getChildByName("NAME_LABEL")->getAttributeName(i).contains("CHANNEL_LABEL"));

	env.processor->initPreset();
	for (auto* e : edits) CHECK(e->editor().getText().isEmpty());

	env.processor->setStateInformation(saved.getData(), (int)saved.getSize());

	for (auto* e : edits)
	{
		CHECK(e->editor().getText() == "My " + e->group().head);
		CHECK(element->getStringAttribute(e->group().head.upToFirstOccurrenceOf("_CHANNEL", false, false)) == "My " + e->group().head);
	}

	CHECK_FALSE(env.processor->apvts.state.getChildWithName("CHANNEL_LABEL").isValid());

	xml->removeChildElement(element, true);

	juce::MemoryBlock old;
	juce::AudioProcessor::copyXmlToBinary(*xml, old);
	env.processor->setStateInformation(old.getData(), (int)old.getSize());
	for (auto* e : edits) CHECK(e->editor().getText().isEmpty());

	// チャンネルの初期化でも外れる
	for (auto* e : edits)
	{
		type(*e, "Lead");
		env.processor->initParams(e->group().head.upToFirstOccurrenceOf("CHANNEL", false, false));
		CHECK(e->editor().getText().isEmpty());
	}
}

namespace
{
	template <typename Tab>
	void checkChannelLabelFile(Env& env, const Folder& folder, const juce::String& code, const juce::String& kind)
	{
		auto* tab = findAll<Tab>(*env.editor)[0];
		const auto g = NameLabel::channel(code);

		INFO(code.toStdString());

		for (const char* ext : { ".json", ".yaml" })
		{
			const auto file = folder.dir.getChildFile("Soft.Lead.param." + kind + ext);

			Io::setFileFormat(juce::String(ext) == ".json" ? Io::FileFormat::json : Io::FileFormat::yaml);
			env.labels().set(g.key(0), "12");
			tab->writeChParamFile(file);
			Io::setFileFormat(Io::FileFormat::json);

			CHECK(ChannelLabel::readFrom(file) == "12");

			// 同じなら尋ねない
			tab->applyChParamFile(file);
			CHECK(env.asked.isEmpty());

			// 違えば尋ね、答えるまで変えない
			env.labels().set(g.key(0), "Old");
			tab->applyChParamFile(file);
			REQUIRE(env.asked.size() == 1);
			CHECK(env.asked[0].contains("Old"));
			CHECK(env.asked[0].contains("12"));
			CHECK(env.labels().get(g, 0) == "Old");
			env.yes();
			CHECK(env.labels().get(g, 0) == "12");
			env.asked.clear();

			// 今のラベルが空なら、尋ねずに入れる
			env.labels().set(g.key(0), {});
			tab->applyChParamFile(file);
			CHECK(env.asked.isEmpty());
			CHECK(env.labels().get(g, 0) == "12");

			// ファイルブラウザーのプレビューのために当てたときは尋ねない
			env.labels().set(g.key(0), "Old");
			++env.processor->stagePreviewHold;
			tab->applyChParamFile(file);
			--env.processor->stagePreviewHold;
			CHECK(env.asked.isEmpty());
			CHECK(env.labels().get(g, 0) == "Old");
		}

		// ラベルのキーが無いファイルは、ファイル名 (種類と拡張子を除く)
		const auto file = folder.dir.getChildFile("Soft.Lead.param." + kind + ".json");
		auto root = Io::readValueFrom(file);

		root["values"].getDynamicObject()->removeProperty("CHANNEL_LABEL");
		file.replaceWithText(juce::JSON::toString(root));
		CHECK(ChannelLabel::readFrom(file).isEmpty());

		tab->applyChParamFile(file);
		REQUIRE(env.asked.size() == 1);
		env.yes();
		CHECK(env.labels().get(g, 0) == "Soft.Lead");
		env.asked.clear();

		env.labels().set(g.key(0), {});
		tab->applyChParamFile(file);
		CHECK(env.asked.isEmpty());
		CHECK(env.labels().get(g, 0) == "Soft.Lead");
	}
}

TEST_CASE("ChannelLabel: チャンネルのファイルを読むと、切り替えるかを尋ねる")
{
	Env env;
	Folder folder;

#if __has_include("Gui/Opna/GuiOpna.h")
	checkChannelLabelFile<GuiOpna>(env, folder, "OPNA", "opna");
#endif
#if __has_include("Gui/Opn/GuiOpn.h")
	checkChannelLabelFile<GuiOpn>(env, folder, "OPN", "opn");
#endif
#if __has_include("Gui/Opl/GuiOpl.h")
	checkChannelLabelFile<GuiOpl>(env, folder, "OPL", "opl");
#endif
#if __has_include("Gui/Opl3/GuiOpl3.h")
	checkChannelLabelFile<GuiOpl3>(env, folder, "OPL3", "opl3");
#endif
#if __has_include("Gui/Opm/GuiOpm.h")
	checkChannelLabelFile<GuiOpm>(env, folder, "OPM", "opm");
#endif
#if __has_include("Gui/Opzx7/GuiOpzx7.h")
	checkChannelLabelFile<GuiOpzx7>(env, folder, "OPZX7", "opzx7s");
#endif
#if __has_include("Gui/Op24/GuiOp24.h")
	checkChannelLabelFile<GuiOp24>(env, folder, "OP24", "op24");
#endif
#if __has_include("Gui/Ssg/GuiSsg.h")
	checkChannelLabelFile<GuiSsg>(env, folder, "SSG", "ssg");
#endif
#if __has_include("Gui/Beep/GuiBeep.h")
	checkChannelLabelFile<GuiBeep>(env, folder, "BEEP", "beep");
#endif
#if __has_include("Gui/Wavetable/GuiWt.h")
	checkChannelLabelFile<GuiWt>(env, folder, "WT", "wt");
#endif
#if __has_include("Gui/Wt2/GuiWt2.h")
	checkChannelLabelFile<GuiWt2>(env, folder, "WT2", "wt2");
#endif
#if __has_include("Gui/WtPlus/GuiWtPlus.h")
	checkChannelLabelFile<GuiWtPlus>(env, folder, "WTPLUS", "wtplus");
#endif
#if __has_include("Gui/Adpcm/GuiAdpcm.h")
	checkChannelLabelFile<GuiAdpcm>(env, folder, "ADPCM", "adpcm");
#endif
#if __has_include("Gui/AdpcmPlus/GuiAdpcmPlus.h")
	checkChannelLabelFile<GuiAdpcmPlus>(env, folder, "ADPCMP", "adpcmplus");
#endif
#if __has_include("Gui/Rhythm/GuiRhythm.h")
	checkChannelLabelFile<GuiRhythm>(env, folder, "RHYTHM", "rhythm");
#endif
}

TEST_CASE("アルゴリズムの図とマトリックスの吹き出しは、番号とラベル")
{
	Env env;

	// どのタブの図も、そのチャンネルのオペレーターのラベルを出す
	for (auto* e : env.edits())
	{
		if (!NameLabel::isOpKey(e->group().key(0))) continue;

		auto* tab = e->getParentComponent();

		while (tab != nullptr && findAll<GuiFmAlgGraph>(*tab).empty()) tab = tab->getParentComponent();

		REQUIRE(tab != nullptr);

		env.labels().set(e->group().key(1), "Mod");

		for (auto* graph : findAll<GuiFmAlgGraph>(*tab))
		{
			REQUIRE(graph->opTip);
			CHECK(graph->opTip(0) == "1");
			CHECK(graph->opTip(1) == "2: Mod");
		}
	}

	auto* host = dynamic_cast<GuiEditorHost*>(env.editor.get());
	GuiContext context(*env.processor, *host, env.processor->apvts);
	GuiFmAlgMatrix matrix(context, 4);
	GuiFmAlgMatrixDialog dialog(matrix, 4);

	matrix.opTip = [](int op) { return op == 1 ? juce::String("2: Mod") : juce::String(op + 1); };

	FmAlgState s;
	s.numOps = 4;
	s.isCarrier[3] = true;
	s.mod[1][3] = true;
	matrix.setState(s);
	dialog.setSize(900, 600);
	dialog.updateGraph(s);

	auto* graph = findAll<GuiFmAlgGraph>(dialog)[0];
	const auto layout = graph->computeLayout();

	CHECK(graph->tooltipAt(layout.pos[3]) == "4");
	CHECK(graph->tooltipAt(layout.pos[1]) == "2: Mod");
	CHECK(graph->tooltipAt(layout.pos[1] + juce::Point<float>(5.0f, -5.0f)) == "2: Mod");
	CHECK(graph->tooltipAt(layout.pos[1] + juce::Point<float>(12.0f, 0.0f)).isEmpty());

	// マス目を端から見て、出た文字を集める
	auto collect = [&matrix] {
		std::set<juce::String> out;

		for (int y = 0; y < matrix.getHeight(); ++y)
			for (int x = 0; x < matrix.getWidth(); ++x)
				if (const auto text = matrix.tooltipAt({ x, y }); text.isNotEmpty()) out.insert(text);

		return out;
	};

	CHECK(collect() == std::set<juce::String>{
		"1 -> 2: Mod", "1 -> 3", "1 -> 4", "2: Mod -> 3", "2: Mod -> 4", "3 -> 4",
		"1 -> OUT", "2: Mod -> OUT", "3 -> OUT", "4 -> OUT" });

	for (auto* button : findAll<GuiToggleButton>(matrix))
		if (button->getButtonText() == "FEEDBACK") button->setToggleState(true, juce::sendNotificationSync);

	CHECK(collect() == std::set<juce::String>{
		"1 -> 1", "2: Mod -> 1", "2: Mod -> 2: Mod", "3 -> 1", "3 -> 2: Mod", "3 -> 3",
		"4 -> 1", "4 -> 2: Mod", "4 -> 3", "4 -> 4" });

	// カーソルから 8px 離す。右と下では反対側へ
	const juce::Rectangle<int> area(0, 0, 1000, 800);

	CHECK(GuiTooltipWindow::nearBounds(60, 20, { 100, 100 }, area) == juce::Rectangle<int>(120, 108, 60, 20));
	CHECK(GuiTooltipWindow::nearBounds(60, 20, { 900, 700 }, area) == juce::Rectangle<int>(832, 672, 60, 20));
}
