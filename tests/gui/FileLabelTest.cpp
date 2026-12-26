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
#include "Shared/Core/Gui/GuiColorTheme.h"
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
	GuiColorFile::applyOnce(juce::AudioProcessor::wrapperType_Undefined, env.dir, settings, env.dir.getFullPathName());
	CHECK_FALSE(file.existsAsFile());
	CHECK(env.dir.findChildFiles(juce::File::findFiles, false, "*.ccolor.json").isEmpty());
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

TEST_CASE("色の値: Alpha の無い 6 桁は不透明 (0xFF)、8 桁は Alpha ごと読む")
{
	CHECK(GuiColorFile::parseColour("112233") == juce::Colour(0xff112233));
	CHECK(GuiColorFile::parseColour("80112233") == juce::Colour(0x80112233));
	CHECK(GuiColorFile::parseColour("00000000").isTransparent());
	CHECK(GuiColor::Palette::OffBlack.defaultColour() == juce::Colour(0xff010405));
	CHECK(GuiColor::GenWave::StageOpenBg.defaultColour() == juce::Colour(0xffa8a8ff));
}

TEST_CASE("色のひな形: 21 種を書き、手を付けたファイルは残し、付けていないものだけ書き直す")
{
	const auto dir = juce::File::createTempFile("themes");

	dir.createDirectory();
	GuiColorFile::writeThemes(dir);

	for (const auto* name : { "default_colors", "vivid", "win95_sys", "win11_sys", "mac_sys", "web", "red", "blue", "green", "yellow", "pink", "purple",
		"vivid_red", "vivid_blue", "vivid_green", "vivid_yellow", "vivid_pink", "vivid_purple", "high_contrast", "monochrome", "mono" })
	{
		INFO(name);
		CHECK(GuiColorFile::isUntouched(dir.getChildFile(juce::String(name) + ".ccolor.json")));
	}

	CHECK(dir.getNumberOfChildFiles(juce::File::findFiles) == 21);

	// 当てて戻すと既定の色。元になる色を変えても、ほかの色の既定値は変わらない
	const auto before = GuiColor::TextButton::Text.defaultColour();

	CHECK(GuiColorFile::apply(dir.getChildFile("vivid_red.ccolor.json")));
	CHECK(GuiColor::Tab::Fm.get() != GuiColor::Tab::Fm.defaultColour());
	GuiColor::setColour("Palette.OffBlack", juce::Colours::red);
	CHECK(GuiColor::TextButton::Text.defaultColour() == before);
	CHECK(GuiColorFile::apply(dir.getChildFile("default_colors.ccolor.json")));
	for (const auto& [id, entry] : GuiColor::registry()) CHECK(entry->get() == entry->defaultColour());
	GuiColor::resetAllColours();

	// 直したファイルは残す
	const auto red = dir.getChildFile("red.ccolor.json");
	const auto edited = red.loadFileAsString().replace("\"Tab.Fm\": \"", "\"Tab.Fm\": \"ff112233\", \"Old\": \"");

	REQUIRE(edited != red.loadFileAsString());
	red.replaceWithText(edited);

	// 前の版が書いたままのファイルは、今の色で書き直す
	const auto blue = dir.getChildFile("blue.ccolor.json");

	GuiColorFile::saveAll(blue, [](const juce::String&, juce::Colour) { return juce::Colours::green; });
	GuiColorFile::writeThemes(dir);
	CHECK(red.loadFileAsString() == edited);
	CHECK(GuiColorFile::parseColour(Io::readValueFrom(blue)["colors"]["Tab.Fm"].toString()) != juce::Colours::green);

	dir.deleteRecursively();
}

TEST_CASE("色のひな形: 文字と地の対比は、既定より大きく下がらない")
{
	const auto ratio = [](juce::Colour text, juce::Colour face, juce::Colour back) {
		face = back.overlaidWith(face);

		const float a = GuiColorTheme::luminance(face.overlaidWith(text)), b = GuiColorTheme::luminance(face);

		return (juce::jmax(a, b) + 0.05f) / (juce::jmin(a, b) + 0.05f);
	};

	// 同じ名前で始まる「〜Text」と「〜Bg」の組。無いものは名指し
	std::vector<std::pair<juce::String, juce::String>> pairs{
		{ "Label.Text", "Editor.defaultBg" }, { "Label.Text", "Group.Bg" }, { "Label.CategoryText", "Editor.defaultBg" }, { "Slider.Value.Text", "Group.Bg" }, { "ToggleButton.Fg", "Group.Bg" },
		{ "Group.TitleText", "Group.TitleBgIdle" }, { "Group.TitleText", "Group.TitleBgFoldedHover" }, { "ParamBrowser.Text", "ParamBrowser.PanelBg" }, { "ParamBrowser.LabelText", "ParamBrowser.PanelBg" },
		{ "ComboBox.Text", "ComboBox.PopupBg" }, { "ComboBox.Arrow", "ComboBox.Bg" }, { "TextButton.Text", "TextButton.BgDown" }, { "PopupMenu.TextDisabled", "PopupMenu.Bg" } };

	for (const auto& [id, entry] : GuiColor::registry())
	{
		if (id.endsWith("Bg") && GuiColor::registry().count(id.dropLastCharacters(2) + "Text") > 0) pairs.push_back({ id.dropLastCharacters(2) + "Text", id });
		if (id.startsWith("Tab.")) pairs.push_back({ "TabBar.TextFront", id });
		if (id.startsWith("Category.") && id.endsWith("Bg") && !id.contains("Content")) pairs.push_back({ "Category.Text", id });
		if (id.startsWith("FileButton.") && id.endsWith("Bg")) pairs.push_back({ "FileButton.Text", id });
	}

	auto& table = GuiColor::registry();

	for (const auto& theme : GuiColorTheme::all())
	{
		const auto of = [&](const juce::String& id) { return GuiColorTheme::colourFor(theme, id, table.at(id)->defaultColour()); };

		for (const auto& [text, face] : pairs)
		{
			INFO((theme.name + ": " + text + " / " + face).toStdString());

			const float normal = ratio(table.at(text)->defaultColour(), table.at(face)->defaultColour(), GuiColor::Editor::defaultBg.defaultColour());

			CHECK(ratio(of(text), of(face), of("Editor.defaultBg")) >= juce::jmin(4.5f, normal * 0.9f));
		}
	}
}

TEST_CASE("1 つを選ぶボタンは、点くと全面が明るく、消えると全面が暗い")
{
	Env env;
	int count = 0;

	for (auto* toggle : all<GuiToggleButton>(*env.editor))
	{
		if (!toggle->isRadio()) continue;

		++count;
		CHECK(toggle->getButtonText().isNotEmpty());
	}

	// 2686VFX には、グラフの切り替えもアルゴリズムも無い
	if (juce::String(JucePlugin_Name) != "2686VFX") CHECK(count > 0);

	for (const bool on : { true, false })
	{
		juce::Image image(juce::Image::ARGB, 13, 14, true, juce::SoftwareImageType());

		{
			juce::Graphics g(image);

			GuiToggleSwitch::drawRadio(g, { 0.0f, 0.0f, 13.0f, 14.0f }, on, 1.0f, false);
		}

		const auto face = (on ? GuiColor::ToggleButton::Knob : GuiColor::ToggleButton::Track).get();

		CHECK(image.getPixelAt(3, 6) == face);
		CHECK(image.getPixelAt(9, 6) == face);
		CHECK(image.getPixelAt(1, 6) == GuiColor::ToggleButton::Edge.get());
	}
}

TEST_CASE("標準のテキストボタン: 隣どうしはつながって黒い線で仕切られ、押すと地が暗くなる")
{
	Env env;
	juce::Component parent;
	GuiContext context(*env.processor, *dynamic_cast<GuiEditorHost*>(env.editor.get()), env.processor->apvts);
	GuiTextButton a(context), b(context), far(context), coloured(context);

	parent.setSize(400, 40);
	parent.setVisible(true); // 隠れた親からは、隣の部品を引けない
	a.setup({ .parent = parent });
	b.setup({ .parent = parent });
	far.setup({ .parent = parent });
	coloured.setup({ .parent = parent, .bgColor = GuiColor::Button::CopyBg });

	CHECK(a.standardFace);
	CHECK_FALSE(coloured.standardFace);

	// a と b のあいだは 1px、far とは離れている
	a.setBounds(0, 0, 50, 15);
	b.setBounds(51, 0, 50, 15);
	far.setBounds(110, 0, 50, 15);
	coloured.setBounds(161, 0, 50, 15);

	juce::Image image(juce::Image::ARGB, 400, 40, true, juce::SoftwareImageType());

	const auto paint = [&] {
		image.clear(image.getBounds());
		juce::Graphics g(image);
		parent.paintEntireComponent(g, false);
	};
	const auto at = [&](int x, int y) { return image.getPixelAt(x, y).toString().toStdString(); };
	const auto of = [](juce::Colour c) { return c.toString().toStdString(); };

	paint();
	CHECK(at(10, 3) == of(GuiColor::TextButton::Bg));
	CHECK(at(10, 14) == of(GuiColor::TextButton::Border));
	CHECK(at(50, 7) == of(GuiColor::TextButton::Separator));
	CHECK(at(49, 0) == of(GuiColor::TextButton::Bg));  // つながった側は丸めない
	CHECK(image.getPixelAt(0, 0).getAlpha() < 255);    // 端は丸める
	CHECK(image.getPixelAt(110, 0).getAlpha() < 255);
	CHECK(image.getPixelAt(159, 0).getAlpha() < 255);  // 色付きのボタンとはつながらない

	a.setToggleState(true, juce::dontSendNotification);
	paint();
	CHECK(at(10, 3) == of(GuiColor::TextButton::BgDown));
}

TEST_CASE("コンボボックスとメニュー: 色の設定どおりに、影を付けずに描く")
{
	const auto pixels = [](int w, int h, const std::function<void(juce::Graphics&)>& draw) {
		juce::Image image(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
		{ juce::Graphics g(image); draw(g); }
		return image;
	};
	const auto same = [](juce::Colour a, juce::Colour b) { return a.toString() == b.toString(); };

	juce::ComboBox box;
	GuiComboSkin skin(box);

	box.setSize(190, 15);

	const auto closed = pixels(190, 15, [&](juce::Graphics& g) { box.getLookAndFeel().drawComboBox(g, 190, 15, false, 0, 0, 0, 0, box); });

	CHECK(same(closed.getPixelAt(90, 7), GuiColor::ComboBox::Bg));
	CHECK(same(closed.getPixelAt(90, 0), GuiColor::ComboBox::Border));
	CHECK(same(closed.getPixelAt(90, 14), GuiColor::ComboBox::Border));
	CHECK(same(closed.getPixelAt(181, 6), GuiColor::ComboBox::Arrow));

	GuiMenuLF menu;
	const auto opened = pixels(170, 80, [&](juce::Graphics& g) {
		menu.drawPopupMenuBackground(g, 170, 80);
		menu.drawPopupMenuItem(g, { 0, 2, 170, 22 }, false, true, true, false, false, {}, {}, nullptr, nullptr);
		menu.drawPopupMenuItem(g, { 0, 24, 170, 22 }, false, false, true, false, false, {}, {}, nullptr, nullptr);
		menu.drawPopupMenuItem(g, { 0, 46, 170, 10 }, true, false, false, false, false, {}, {}, nullptr, nullptr);
	});

	CHECK(same(opened.getPixelAt(80, 0), GuiColor::PopupMenu::Border));
	CHECK(same(opened.getPixelAt(80, 12), GuiColor::PopupMenu::SelectedBg));
	CHECK(same(opened.getPixelAt(80, 34), GuiColor::PopupMenu::Bg));  // 選べない項目は明るくしない
	CHECK(same(opened.getPixelAt(80, 50), GuiColor::PopupMenu::Separator));
	CHECK(same(opened.getPixelAt(80, 70), GuiColor::PopupMenu::Bg));

	// 目で見たいときは、書き出す先を環境変数で渡す
	if (const auto path = juce::SystemStats::getEnvironmentVariable("CY_MENU_PNG", {}); path.isNotEmpty())
	{
		const auto sample = pixels(400, 180, [&](juce::Graphics& g) {
			g.fillAll(juce::Colour(0xff39423f));
			menu.drawPopupMenuBackground(g, 171, 124);

			const char* names[] = { "CUT", "COPY", "PASTE", "CLEAR", "", "IMPORT" };
			int y = 2;

			for (int i = 0; i < 6; ++i)
			{
				const bool separator = i == 4;
				const int h = separator ? 10 : 22;

				menu.drawPopupMenuItem(g, { 0, y, 171, h }, separator, i != 2 && i != 5, i == 1, i == 0, false, names[i], {}, nullptr, nullptr);
				y += h;
			}
		});
		juce::FileOutputStream out{ juce::File(path) };

		juce::PNGImageFormat().writeImageToStream(sample, out);
	}

	// 窓を透けさせるための色 (角の外が黒く残らないように)
	CHECK_FALSE(menu.findColour(juce::PopupMenu::backgroundColourId).isOpaque());

	for (const bool separator : { true, false })
	{
		int w = 0, h = 0;

		menu.getIdealPopupMenuItemSize("a", separator, 0, w, h);
		CHECK(h == (separator ? 10 : 22));
	}
}
