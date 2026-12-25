// ============================================================================
// ファイルの名前を持つラベル (4.5.0)
// - 波形メモリ・エフェクト・FX の順番・区分
// - ファイルの読み書き、切り替えの確認、プリセット、オペレーターごとの分け方
// - 順番の読み込みで .2fx を選んだとき
// ============================================================================
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <functional>
#include <map>
#include <set>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Gui/Fx/GuiFx.h"
#include "Shared/Core/Gui/GuiColorFile.h"
#include "Shared/Core/Io/IoFxOrder.h"
#include "Shared/Gui/Components/FileLabel/FileLabel.h"
#include "./EditorTestAccess.h"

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

	struct Env
	{
		std::unique_ptr<AudioPlugin2686V> processor = std::make_unique<AudioPlugin2686V>();
		std::unique_ptr<juce::AudioProcessorEditor> editor;
		juce::File dir = juce::File::createTempFile("fileLabel");

		juce::StringArray asked;
		std::function<void()> yes;

		Env()
		{
			EditorTestAccess::unfoldAllGroups(processor->apvts);
			editor.reset(processor->createEditor());
			EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));
			dir.createDirectory();

			NameLabel::confirmOverride() = [this](const juce::String& message, std::function<void()> onYes) {
				asked.add(message);
				yes = std::move(onYes);
			};
		}

		~Env()
		{
			NameLabel::confirmOverride() = nullptr;
			editor.reset();
			dir.deleteRecursively();
		}

		juce::String at(const NameLabel::Slot& slot) { return processor->nameLabels.find(slot.labelKey()).value_or(juce::String()); }
		juce::String fileAt(const NameLabel::Slot& slot) { return processor->nameLabels.find(slot.fileKey()).value_or(juce::String()); }

		std::vector<GuiLabelRow*> rows()
		{
			std::vector<GuiLabelRow*> out;

			for (auto* row : all<GuiLabelRow>(*editor)) if (row->slot().has_value()) out.push_back(row);

			return out;
		}

		GuiLabelRow* rowOf(const NameLabel::Slot& slot)
		{
			for (auto* row : rows()) if (row->slot()->labelKey() == slot.labelKey()) return row;

			return nullptr;
		}
	};

	void type(GuiLabelRow& row, const juce::String& text)
	{
		row.edit().editor().setText(text, false);
		row.edit().editor().onReturnKey();
	}

	// ラベルのキーを落とした写しを、別の名前で作る
	juce::File withoutLabels(const juce::File& file, const juce::String& name)
	{
		auto root = Io::readValueFrom(file);
		auto* values = root["values"].getDynamicObject();

		REQUIRE(values != nullptr);

		juce::StringArray keys;

		for (const auto& p : values->getProperties())
			if (p.name.toString().endsWith("_LABEL") || p.name.toString().endsWith("_FILENAME")) keys.add(p.name.toString());

		CHECK_FALSE(keys.isEmpty());

		for (const auto& key : keys) values->removeProperty(key);

		auto out = file.getSiblingFile(name);

		out.replaceWithText(juce::JSON::toString(root));

		return out;
	}

	// 読むと切り替えるかを尋ね、答えるまで変えない。空なら尋ねずに入れる
	void checkAsks(Env& env, const NameLabel::Slot& slot, const juce::String& expected, const juce::File& file, const std::function<void()>& load)
	{
		INFO(slot.labelKey().toStdString());

		env.asked.clear();
		env.processor->nameLabels.set(slot.labelKey(), "Old");
		load();
		REQUIRE(env.asked.size() == 1);
		CHECK(env.asked[0].contains("Old"));
		CHECK(env.asked[0].contains(expected));
		CHECK(env.at(slot) == "Old");
		env.yes();
		CHECK(env.at(slot) == expected);
		CHECK(env.fileAt(slot) == file.getFileName());

		env.asked.clear();
		env.processor->nameLabels.set(slot.labelKey(), {});
		load();
		CHECK(env.asked.isEmpty());
		CHECK(env.at(slot) == expected);
	}
}

TEST_CASE("FileLabel: 欄は 24px (余白 3px ずつ) で、常に打てる。吹き出しはラベル(ファイル名)")
{
	Env env;
	const auto rows = env.rows();

	REQUIRE_FALSE(rows.empty());
	CHECK(env.rowOf(NameLabel::effect()) != nullptr);
	CHECK(env.rowOf(NameLabel::fxOrder()) != nullptr);

	juce::Rectangle<int> rect(0, 0, 200, 100);
	auto* row = env.rowOf(NameLabel::effect());

	row->place(rect, 4);
	CHECK(row->getBounds() == juce::Rectangle<int>(0, 0, 200, 24));
	CHECK(row->edit().getBounds() == juce::Rectangle<int>(3, 6, 194, 12));
	CHECK(rect.getY() == 28);
	CHECK(row->edit().editor().isEnabled());
	CHECK_FALSE(row->edit().editor().isReadOnly());

	env.processor->nameLabels.set(NameLabel::effect().fileKey(), "Hall.2fx.json");
	type(*row, "Room");
	env.processor->nameLabels.dispatchPendingMessages();
	CHECK(FileLabel::tipText(GuiContext(*env.processor, *dynamic_cast<GuiEditorHost*>(env.editor.get()), env.processor->apvts), NameLabel::effect()) == "Room(Hall.2fx.json)");
}

TEST_CASE("CategoryLabel: 読み書きできる区分には必ず欄があり、置き場が重ならない")
{
	CHECK(CategoryLabel::nameOf("ALGORITHM/FEEDBACK") == "CATEGORY_ALGORITHM_FEEDBACK");
	CHECK(CategoryLabel::nameOf("[[Wt Pitch Mod]]") == "CATEGORY_WT_PITCH_MOD");

	Env env;
	int count = 0;
	std::map<juce::String, std::set<juce::String>> seen; // タブごとの鍵

	for (auto* category : all<GuiCategoryLabel>(*env.editor))
	{
		if (category->onImport == nullptr) continue;

		INFO(category->getCaption().toStdString());

		auto* row = dynamic_cast<GuiLabelRow*>(category->getLabelRow());

		REQUIRE(row != nullptr);
		REQUIRE(row->slot().has_value());
		CHECK(row->slot()->name.length() > juce::String("CATEGORY_").length());
		CHECK(row->slot()->scope.isNotEmpty());

		juce::Component* tab = category;

		while (tab != nullptr && dynamic_cast<GuiBase*>(tab) == nullptr) tab = tab->getParentComponent();

		REQUIRE(tab != nullptr);
		CHECK(seen[juce::String::toHexString((juce::pointer_sized_int)tab)].insert(row->slot()->labelKey()).second);
		++count;
	}

	CHECK(count > 0);
}

TEST_CASE("CategoryLabel: 区分のファイルは、ラベルとファイル名を書き、読むと尋ねる")
{
	Env env;

	for (auto* category : all<GuiCategoryLabel>(*env.editor))
	{
		auto* row = dynamic_cast<GuiLabelRow*>(category->getLabelRow());

		if (row == nullptr) continue;

		const auto slot = *row->slot();
		const auto file = env.dir.getChildFile("Soft.Lead.kind.json");
		Io::ParamWriter writer{ Io::ParamFormat{ "kind", 1 } };

		type(*row, "Mine");
		CHECK(env.at(slot) == "Mine");
		CategoryLabel::write(*category, writer, file);
		REQUIRE(writer.writeTo(file));
		CHECK(env.fileAt(slot) == file.getFileName());

		checkAsks(env, slot, "Mine", file, [&] { CategoryLabel::LoadScope scope(*category, file, "kind"); });

		const auto bare = withoutLabels(file, "Other.Name.kind.json");
		checkAsks(env, slot, "Other.Name", bare, [&] { CategoryLabel::LoadScope scope(*category, bare, "kind"); });

		// 別の種類のファイル・プレビュー中は、何も変えない
		env.asked.clear();
		CategoryLabel::afterLoad(*category, file, "different");
		++env.processor->stagePreviewHold;
		CategoryLabel::afterLoad(*category, file, "kind");
		--env.processor->stagePreviewHold;
		CHECK(env.asked.isEmpty());
		CHECK(env.at(slot) == "Other.Name");
	}
}

TEST_CASE("FileLabel: プリセット (state) に入り、無い state では空になる")
{
	Env env;
	std::map<juce::String, juce::String> expected;

	for (auto* row : env.rows())
	{
		const auto slot = *row->slot();
		const auto label = "L" + juce::String((int)expected.size());

		if (expected.count(slot.labelKey()) != 0) continue;

		env.processor->nameLabels.set(slot.labelKey(), label);
		env.processor->nameLabels.set(slot.fileKey(), label + ".json");
		expected[slot.labelKey()] = label;
		expected[slot.fileKey()] = label + ".json";
	}

	juce::MemoryBlock saved;
	env.processor->getStateInformation(saved);
	env.processor->initPreset();

	for (const auto& [key, label] : expected) CHECK(env.processor->nameLabels.find(key).value_or(juce::String()).isEmpty());

	juce::MemoryBlock empty;
	env.processor->getStateInformation(empty);

	env.processor->setStateInformation(saved.getData(), (int)saved.getSize());
	for (const auto& [key, label] : expected) CHECK(env.processor->nameLabels.find(key).value_or(juce::String()) == label);

	env.processor->setStateInformation(empty.getData(), (int)empty.getSize());
	for (const auto& [key, label] : expected) CHECK(env.processor->nameLabels.find(key).value_or(juce::String()).isEmpty());
}

TEST_CASE("FX の順番: .2fx も読めるが、エフェクトの設定なら何も変えない")
{
	Env env;
	auto* fx = all<GuiFx>(*env.editor)[0];

	const auto order = env.dir.getChildFile("Wide.2fx.json");
	const auto param = env.dir.getChildFile("Hall.2fx.json");

	Io::ParamWriter orderWriter{ Io::ParamFormat{ "fxOrder", 1 } };
	Io::ParamWriter paramWriter{ Io::ParamFormat{ "fxParam", 1 } };

	orderWriter.set("FX_ORDER_LABEL", juce::String("My order"));
	paramWriter.set("EFFECT_LABEL", juce::String("My hall"));
	REQUIRE(orderWriter.writeTo(order));
	REQUIRE(paramWriter.writeTo(param));

	CHECK(FxOrderFile::isOrder(order));
	CHECK_FALSE(FxOrderFile::isOrder(param));

	// 3.0.0 より前の、数の並び
	const auto oldOrder = env.dir.getChildFile("Old.fxo");
	const auto oldParam = env.dir.getChildFile("Old.2fx");
	oldOrder.replaceWithText("3\n2\n0\n1\n");
	oldParam.replaceWithText("3\n0.5\n0.25\n1\n0\n0.75\n");
	CHECK(FxOrderFile::isOrder(oldOrder));
	CHECK_FALSE(FxOrderFile::isOrder(oldParam));

	checkAsks(env, NameLabel::fxOrder(), "My order", order, [&] { fx->applyFxOrderFile(order); });
	checkAsks(env, NameLabel::effect(), "My hall", param, [&] { fx->applyFxParamFile(param); });

	const auto bare = withoutLabels(order, "Narrow.fxo.json");
	checkAsks(env, NameLabel::fxOrder(), "Narrow", bare, [&] { fx->applyFxOrderFile(bare); });
}

#ifndef GUI_TEST_IS_FX
TEST_CASE("CategoryLabel: FM のオペレーターの区分は、オペレーターごとに持つ")
{
	Env env;
	int checked = 0;

	for (auto* edit : all<GuiNameLabelEdit>(*env.editor))
	{
		if (!edit->group().numberAlways || edit->group().count < 2) continue;

		const auto scope = [edit] { return edit->group().key(edit->index()) + "_"; };
		GuiLabelRow* row = nullptr;

		edit->setIndex(0);

		for (auto* r : env.rows()) if (row == nullptr && r->slot()->scope == scope()) row = r;

		if (row == nullptr) continue;

		type(*row, "First");
		edit->setIndex(1);
		CHECK(row->slot()->scope == scope());
		CHECK(row->edit().editor().getText().isEmpty());
		type(*row, "Second");
		edit->setIndex(0);
		CHECK(row->edit().editor().getText() == "First");
		++checked;
	}

#ifdef GUI_TEST_REQUIRE_ALL
	CHECK(checked >= 7);
#endif
}

namespace
{
	template <typename Tab>
	void checkWaveMemory(const juce::String& code, const juce::String& kind)
	{
		Env env;
		auto* tab = all<Tab>(*env.editor)[0];
		const auto slot = NameLabel::waveMemory(code);
		auto* row = env.rowOf(slot);

		REQUIRE(row != nullptr);

		const auto wave = env.dir.getChildFile("Saw." + kind + ".json");

		tab->writeWavetableFile(wave);
		REQUIRE(wave.existsAsFile());
		CHECK(env.fileAt(slot) == wave.getFileName());

		checkAsks(env, slot, "Saw", wave, [&] { tab->applyWavetableFile(wave); });

		// チャンネルのファイルでは尋ねずに戻し、書かれていなければ空にする
		const auto channel = env.dir.getChildFile("Lead.param." + kind + ".json");

		type(*row, "Bright");
		tab->writeChParamFile(channel);
		type(*row, "Other");
		tab->applyChParamFile(channel);
		CHECK(env.at(slot) == "Bright");
		CHECK(env.fileAt(slot) == wave.getFileName());

		tab->applyChParamFile(withoutLabels(channel, "Bare.param." + kind + ".json"));
		CHECK(env.at(slot).isEmpty());
	}
}

#if __has_include("Gui/Wavetable/GuiWt.h")
#include "Gui/Wavetable/GuiWt.h"
TEST_CASE("FileLabel: 波形メモリ (WT)") { checkWaveMemory<GuiWt>("WT", "wt"); }
#endif
#if __has_include("Gui/Wt2/GuiWt2.h")
#include "Gui/Wt2/GuiWt2.h"
TEST_CASE("FileLabel: 波形メモリ (WT2)") { checkWaveMemory<GuiWt2>("WT2", "wt2"); }
#endif

TEST_CASE("エフェクトと FX の順番は、書き出すとラベルとファイル名が入る")
{
	Env env;
	auto* fx = all<GuiFx>(*env.editor)[0];
	const auto param = env.dir.getChildFile("Hall.2fx.json");
	const auto order = env.dir.getChildFile("Wide.fxo.json");

	type(*env.rowOf(NameLabel::effect()), "Big hall");
	type(*env.rowOf(NameLabel::fxOrder()), "Reverb first");
	fx->writeFxParamFile(param);
	fx->writeFxOrderFile(order);

	const auto effect = Io::readValueFrom(param)["values"];
	const auto fxOrder = Io::readValueFrom(order)["values"];

	CHECK(effect["EFFECT_LABEL"].toString() == "Big hall");
	CHECK(effect["EFFECT_FILENAME"].toString() == param.getFileName());
	CHECK(fxOrder["FX_ORDER_LABEL"].toString() == "Reverb first");
	CHECK(fxOrder["FX_ORDER_FILENAME"].toString() == order.getFileName());
	CHECK(FxOrderFile::isOrder(order));
	CHECK_FALSE(FxOrderFile::isOrder(param));
}
#endif

TEST_CASE("起動時の色: 無ければ作り、あれば読む。環境設定の色が優先")
{
	Env env;
	const auto file = env.dir.getChildFile("init_colors.ccolor.json");
	const auto settings = env.dir.getChildFile("settings.json");
	auto& first = GuiColor::Tab::Fm;
	auto& second = GuiColor::Tab::Ssg;

	GuiColorFile::applyAtStartup(env.dir, settings);
	REQUIRE(file.existsAsFile());
	CHECK(Io::readValueFrom(file)["colors"].getDynamicObject()->getProperties().size() == (int)GuiColor::registry().size());

	file.replaceWithText(R"({"format":"2686V color settings","version":1,"colors":{"Tab.Fm":"ff112233","Tab.Ssg":"ff445566","Tab.Wt":"broken!","No.Such":"ff000000"}})");
	settings.replaceWithText(R"({"colors":{"Tab.Ssg":"ff778899"}})");

	const auto third = GuiColor::Tab::Wt.get();

	GuiColorFile::applyAtStartup(env.dir, settings);
	CHECK(first.get() == juce::Colour(0xff112233));
	CHECK(second.get() == juce::Colour(0xff778899));
	CHECK(GuiColor::Tab::Wt.get() == third);

	// 違う印のファイルは読まない
	GuiColor::resetAllColours();
	file.replaceWithText(R"({"format":"other","colors":{"Tab.Fm":"ff112233"}})");
	CHECK_FALSE(GuiColorFile::apply(file));
	CHECK(first.get() == first.defaultColour());

	// テストや道具から作ったときは、ユーザーのフォルダーへ触らない
	file.deleteFile();
	GuiColorFile::applyOnce(juce::AudioProcessor::wrapperType_Undefined, env.dir, settings);
	CHECK_FALSE(file.existsAsFile());
}

TEST_CASE("ボタン・タブ・区分名の地はパステル調で、オフブラックの文字が読める")
{
	const auto luminance = [](juce::Colour c) {
		const auto linear = [](float v) { return v <= 0.03928f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); };
		return 0.2126f * linear(c.getFloatRed()) + 0.7152f * linear(c.getFloatGreen()) + 0.0722f * linear(c.getFloatBlue());
	};
	const float ink = luminance(GuiColor::Palette::OffBlack.defaultColour());

	for (const auto& [id, entry] : GuiColor::registry())
	{
		const bool face = id.startsWith("Tab.") || id.startsWith("FileButton.Import") || id.startsWith("FileButton.Export")
			|| (id.startsWith("Header.") && (id.endsWith("PanicBg") || id.endsWith("UndoBg") || id.endsWith("ToggleBg")))
			|| (id.startsWith("Category.") && id.endsWith("Bg") && !id.contains("Content"));

		if (!face) continue;

		INFO(id.toStdString());

		const auto c = entry->defaultColour();

		CHECK(c.getSaturation() <= 0.5f);
		CHECK(c.getBrightness() >= 0.8f);
		CHECK((luminance(c) + 0.05f) / (ink + 0.05f) >= 4.5f);
	}
}

TEST_CASE("ON/OFF ボタンは、ON でつまみが左、OFF で右")
{
	GuiSwitchToggle toggle;

	toggle.setSize(22, 14);

	const auto knobAt = [&toggle](int x) {
		const auto image = toggle.createComponentSnapshot(toggle.getLocalBounds(), true, 1.0f);
		return image.getPixelAt(x, 7) == GuiColor::ToggleButton::Knob.get();
	};

	toggle.setToggleState(true, juce::dontSendNotification);
	CHECK(knobAt(6));
	CHECK_FALSE(knobAt(15));
	toggle.setToggleState(false, juce::dontSendNotification);
	CHECK_FALSE(knobAt(6));
	CHECK(knobAt(15));
}

TEST_CASE("ON/OFF ボタンの文字は、どこでも「...」に省かれない")
{
	Env env;

	for (auto* toggle : all<GuiToggleButton>(*env.editor))
	{
		if (!toggle->isVisible() || toggle->getWidth() == 0 || toggle->getButtonText().isEmpty()) continue;

		INFO(toggle->getButtonText().toStdString());

		// 1 行で描くとき、横は 0.7 倍まで縮めて収める
		const float room = (float)toggle->getWidth() - GuiToggleSwitch::width - 4.0f - 4.0f; // 左の余白と、文字との隙間

		CHECK(toggle->getTextWidth() * 0.7f <= room);
	}
}
