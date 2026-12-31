// ============================================================================
// MIDI 区分のファイル (4.5.0)
// ============================================================================
// インポート・エクスポートと、起動時に読む標準設定ファイル (midi_std.params.json)。
// プラグインのフォルダーは GuiTestMain がテスト用のフォルダへ差し替えている。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <cstdlib>
#include <memory>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Core/Editor/EditorMidiText.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"
#include "Shared/Core/Io/IoMidiParam.h"
#include "Shared/Gui/Components/Midi/Midi.h"
#include "Shared/Gui/Components/ParamBrowser/ParamBrowser.h"

#if JUCE_WINDOWS
 #define NOMINMAX
 #define WIN32_LEAN_AND_MEAN
 #include <windows.h>
#endif

namespace
{
	struct Values { bool mono; bool velocity; float fixed; bool reset; };

	void setValues(AudioPlugin2686V& p, const Values& v)
	{
		const auto set = [&p](const juce::String& id, float value) {
			auto* param = p.apvts.getParameter(id);
			param->setValueNotifyingHost(param->convertTo0to1(value));
		};

		set(CPK::Midi::monoMode, v.mono ? 1.0f : 0.0f);
		set(CPK::Midi::useVelocity, v.velocity ? 1.0f : 0.0f);
		set(CPK::Midi::fixedVelocity, v.fixed);
		set(CPK::Midi::pitchResetOnLegato, v.reset ? 1.0f : 0.0f);
	}

	void checkValues(AudioPlugin2686V& p, const Values& v)
	{
		const auto get = [&p](const juce::String& id) { return p.apvts.getRawParameterValue(id)->load(); };

		CHECK((get(CPK::Midi::monoMode) >= 0.5f) == v.mono);
		CHECK((get(CPK::Midi::useVelocity) >= 0.5f) == v.velocity);
		CHECK(get(CPK::Midi::fixedVelocity) == doctest::Approx(v.fixed).epsilon(1.0e-3));
		CHECK((get(CPK::Midi::pitchResetOnLegato) >= 0.5f) == v.reset);
	}

	constexpr Values allOn{ true, true, 1.0f, true };
	constexpr Values custom{ false, false, 0.3f, false };
	constexpr Values other{ true, false, 0.7f, false };

	// プラグインの初期値。OP24V だけは MonoPhonic が切で始まる
	Values factoryOf(AudioPlugin2686V& p)
	{
		const auto initial = [&p](const juce::String& id) {
			auto* param = p.apvts.getParameter(id);
			return param->convertFrom0to1(param->getDefaultValue());
		};

		return { initial(CPK::Midi::monoMode) >= 0.5f, initial(CPK::Midi::useVelocity) >= 0.5f,
			initial(CPK::Midi::fixedVelocity), initial(CPK::Midi::pitchResetOnLegato) >= 0.5f };
	}

	// 標準設定ファイルを残さない (ほかのテストの初期値が変わってしまう)
	struct NoStandardFile
	{
		juce::File file = MidiParamFile::standardFile(Io::pluginDirectory());

		NoStandardFile() { file.deleteFile(); }
		~NoStandardFile() { file.deleteFile(); }
	};

	GuiTextButton* findButton(juce::Component& root, const juce::String& text)
	{
		for (auto* child : root.getChildren())
			if (auto* b = dynamic_cast<GuiTextButton*>(child); b != nullptr && b->getButtonText() == text) return b;

		return nullptr;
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

	// 出ているダイアログを閉じて、出ていた数を返す
	int closeDialogs()
	{
		pumpMessages();

		auto* modals = juce::ModalComponentManager::getInstance();
		const int count = modals->getNumModalComponents();

		modals->cancelAllModalComponents();
		pumpMessages();

		return count;
	}
}

TEST_CASE("MIDI の標準設定: 起動時に反映され、状態に書かれた MIDI の設定があればそちらが優先 (4.5.0)")
{
	const NoStandardFile guard;

	// ファイルが無ければ、これまでどおりの初期値
	{
		const auto processorOwner = std::make_unique<AudioPlugin2686V>(); // 大きいのでスタックに置かない
		auto& processor = *processorOwner;
		checkValues(processor, factoryOf(processor));
	}

	// 設定ファイルの形式を YAML にしていても、名前どおり JSON で書く
	{
		const auto processorOwner = std::make_unique<AudioPlugin2686V>(); // 大きいのでスタックに置かない
		auto& processor = *processorOwner;
		setValues(processor, custom);

		const auto format = Io::getFileFormat();

		Io::setFileFormat(Io::FileFormat::yaml);
		CHECK(MidiParamFile::saveStandard(processor.getPluginDirectory(), processor.apvts));
		Io::setFileFormat(format);
	}

	CHECK(guard.file.getFileName() == "midi_std.params.json");
	CHECK(juce::JSON::parse(guard.file).getDynamicObject() != nullptr);

	const auto processorOwner = std::make_unique<AudioPlugin2686V>(); // 大きいのでスタックに置かない
	auto& processor = *processorOwner;

	checkValues(processor, custom);
	CHECK_FALSE(processor.undoManager.canUndo());

	auto xml = processor.apvts.copyState().createXml();
	const auto loadState = [&processor](const juce::XmlElement& state) {
		juce::MemoryBlock block;
		juce::AudioProcessor::copyXmlToBinary(state, block);
		processor.setStateInformation(block.getData(), (int)block.getSize());
	};
	const auto child = [&xml](const juce::String& id) { return xml->getChildByAttribute("id", id); };

	// 書かれていれば、その値
	child(CPK::Midi::monoMode)->setAttribute("value", 1.0);
	child(CPK::Midi::useVelocity)->setAttribute("value", 1.0);
	child(CPK::Midi::fixedVelocity)->setAttribute("value", 1.0);
	child(CPK::Midi::pitchResetOnLegato)->setAttribute("value", 1.0);
	loadState(*xml);
	checkValues(processor, allOn);

	// 欠けている項目だけ、標準設定の値
	xml->removeChildElement(child(CPK::Midi::monoMode), true);
	child(CPK::Midi::fixedVelocity)->setAttribute("value", "");
	loadState(*xml);
	checkValues(processor, { false, true, 0.3f, true });

	// 標準設定ファイルも無ければ、初期値
	guard.file.deleteFile();
	loadState(*xml);
	checkValues(processor, factoryOf(processor));

	// 壊れたファイルでも、初期値で立ち上がる
	guard.file.replaceWithText("{ broken");
	{
		const auto freshOwner = std::make_unique<AudioPlugin2686V>(); // 大きいのでスタックに置かない
		auto& fresh = *freshOwner;
		checkValues(fresh, factoryOf(fresh));
	}
}

TEST_CASE("MIDI の標準設定: スタンドアロンの起動時は、読み戻した前回の状態より優先 (4.5.0)")
{
	const NoStandardFile guard;

	const auto make = [](juce::AudioProcessor::WrapperType type) {
		juce::AudioProcessor::setTypeOfNextNewPlugin(type);
		auto p = std::make_unique<AudioPlugin2686V>(); // 大きいのでスタックに置かない
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
		return p;
	};
	const auto load = [](AudioPlugin2686V& p, const juce::MemoryBlock& b) { p.setStateInformation(b.getData(), (int)b.getSize()); };

	constexpr auto standalone = juce::AudioProcessor::wrapperType_Standalone;

	// 前回の終了時の状態 (other) と、標準設定 (custom)
	juce::MemoryBlock last;

	{
		auto p = make(standalone);
		setValues(*p, other);
		p->getStateInformation(last);

		// 標準設定ファイルが無ければ、これまでどおり前回の状態
		auto next = make(standalone);
		load(*next, last);
		checkValues(*next, other);

		setValues(*p, custom);
		REQUIRE(MidiParamFile::saveStandard(p->getPluginDirectory(), p->apvts));
	}

	// 起動時の読み戻しは標準設定、そのあとに読む状態は書かれている値
	{
		auto p = make(standalone);
		load(*p, last);
		checkValues(*p, custom);
		CHECK_FALSE(p->undoManager.canUndo());
		load(*p, last);
		checkValues(*p, other);
	}

	// 読み戻すものが無いまま画面を作ったら、もう起動時ではない
	{
		auto p = make(standalone);
		std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
		load(*p, last);
		checkValues(*p, other);
		editor.reset();
	}

	// DAW では、プロジェクトに書かれている値
	{
		auto p = make(juce::AudioProcessor::wrapperType_VST3);
		load(*p, last);
		checkValues(*p, other);
	}
}

TEST_CASE("MIDI 区分: インポート・エクスポート・標準設定のボタンで読み書きできる (4.5.0)")
{
	const NoStandardFile guard;

	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());
	auto* host = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(host != nullptr);

#if JUCE_WINDOWS
	constexpr int expectedDialogs = 1;
#else
	constexpr int expectedDialogs = 0; // メッセージを流す手段が無いので数えない
#endif

	// 設定のファイルが無いフォルダーで最初に立ち上げると、初期設定を尋ねる画面が出る。数えないよう先に閉じる
	closeDialogs();

	const auto keptDir = processor->defaultMidiParamDir;

	CHECK(juce::File(keptDir).isDirectory());

	{
		GuiContext context(*processor, *host, processor->apvts);
		juce::Component parent;
		GuiComponentMidi midi(context);
		int tabOrder = 0;

		midi.setupComponent(parent, tabOrder);
		midi.category().setDetailVisible(true);

		juce::Rectangle<int> area(0, 0, 260, 700);

		midi.layoutComponent(area);

		auto* poly = findButton(parent, "-> Polyphonic");
		auto* importB = findButton(parent, EditorGuiText::Midi::importFile);
		auto* exportB = findButton(parent, EditorGuiText::Midi::exportFile);
		auto* saveB = findButton(parent, EditorGuiText::Midi::saveStandard);
		auto* loadB = findButton(parent, EditorGuiText::Midi::loadStandard);

		REQUIRE(poly != nullptr);
		REQUIRE(importB != nullptr);
		REQUIRE(exportB != nullptr);
		REQUIRE(saveB != nullptr);
		REQUIRE(loadB != nullptr);

		// 上から Polyphonic・区切り線・インポート・エクスポート・標準設定保存・標準設定読込
		CHECK(importB->getY() > poly->getBottom() + 1);
		CHECK(exportB->getY() >= importB->getBottom());
		CHECK(saveB->getY() >= exportB->getBottom());
		CHECK(loadB->getY() >= saveB->getBottom());
		CHECK(area.getY() >= loadB->getBottom());

		for (auto* b : { importB, exportB, saveB, loadB })
		{
			CHECK(b->isVisible());
			CHECK(b->getWidth() == poly->getWidth());
			CHECK(b->getHeight() == poly->getHeight());
		}

		if (const char* dir = std::getenv("MIDI_SNAPSHOT_DIR"))
		{
			parent.setSize(260, area.getY());
			const auto image = parent.createComponentSnapshot(parent.getLocalBounds(), true, 2.0f);
			juce::File out = juce::File(juce::String::fromUTF8(dir)).getChildFile("midi.png");
			out.deleteFile();
			juce::FileOutputStream stream(out);
			juce::PNGImageFormat().writeImageToStream(image, stream);
		}

		// 書き出して、読み戻す。JSON も YAML も
		const auto dir = guard.file.getParentDirectory().getChildFile("files");

		dir.createDirectory();

		const auto format = Io::getFileFormat();

		for (const auto f : { Io::FileFormat::json, Io::FileFormat::yaml })
		{
			Io::setFileFormat(f);

			const auto file = dir.getChildFile(Io::defaultFileName(Io::Extension::MidiParam));

			CHECK(GuiParamBrowser::categoryOf(file) == EditorGuiText::ParamBrowser::kindMidi);

			setValues(*processor, custom);
			midi.writeParamsFile(file);
			setValues(*processor, other);
			midi.applyParamsFile(file);
			checkValues(*processor, custom);
			CHECK(processor->defaultMidiParamDir == dir.getFullPathName());
		}

		Io::setFileFormat(format);

		// 標準設定がまだ無ければ、読込は値を変えずに知らせる
		setValues(*processor, other);
		loadB->onClick();
		checkValues(*processor, other);
		CHECK(closeDialogs() == expectedDialogs);

		// 保存すると、完了のダイアログ
		saveB->onClick();
		CHECK(guard.file.existsAsFile());
		CHECK(closeDialogs() == expectedDialogs);

		setValues(*processor, custom);
		loadB->onClick();
		checkValues(*processor, other);
		CHECK(closeDialogs() == 0);

		// 閉じると、足した部品も隠れる
		midi.category().setDetailVisible(false);
		juce::Rectangle<int> closed(0, 0, 260, 700);
		midi.layoutComponent(closed);
		for (auto* b : { importB, exportB, saveB, loadB }) CHECK_FALSE(b->isVisible());
	}

	processor->defaultMidiParamDir = keptDir;
	editor.reset();
}
