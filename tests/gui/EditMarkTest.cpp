// ============================================================================
// 変更ありの印「*」(EditMark) と、Undo の 1 手の分け方 (4.5.0)
// ============================================================================
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Gui/Components/TargetCell/TargetCell.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"
#include "Shared/Gui/Components/GenWave/GenWaveRender.h"
#include "Shared/Gui/Components/ParamBrowser/ParamBrowser.h"
#include "Shared/Gui/Components/StageWave/StageWaveRender.h"
#include "./EditorTestAccess.h"

#if __has_include("Gui/Ssg/GuiSsg.h")
 #include "Gui/Ssg/GuiSsg.h"
 #define HAS_SSG_TAB 1
#endif

#if JUCE_WINDOWS
 #define NOMINMAX
 #define WIN32_LEAN_AND_MEAN
 #include <windows.h>
#endif

namespace
{
	// 溜まっているメッセージを流す
	void pump(int ms)
	{
#if JUCE_WINDOWS
		const auto until = juce::Time::getMillisecondCounter() + (juce::uint32)ms;

		do
		{
			MSG message;

			while (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessage(&message);

			juce::Thread::sleep(1);
		}
		while (juce::Time::getMillisecondCounter() < until);
#else
		juce::ignoreUnused(ms);
#endif
	}

	template <typename T>
	void collectAll(juce::Component& c, std::vector<T*>& out)
	{
		for (auto* child : c.getChildren())
		{
			if (auto* t = dynamic_cast<T*>(child)) out.push_back(t);

			collectAll(*child, out);
		}
	}

	struct Env
	{
		std::unique_ptr<AudioPlugin2686V> processor = std::make_unique<AudioPlugin2686V>();
		std::unique_ptr<juce::AudioProcessorEditor> editor;

		juce::UndoManager& undo() { return processor->undoManager; }
		bool dirty() const { return processor->editMark.isDirty(); }

		AudioPlugin2686VEditor& view() { return *static_cast<AudioPlugin2686VEditor*>(editor.get()); }

		void open()
		{
			editor.reset(processor->createEditor());
			EditorTestAccess::materializeAll(view());

			// APVTS が溜まった値を履歴へ移す間隔 (最大 0.5 秒) より長く待つ
			pump(700);
		}

		// 画面のつまみが付いている、動かせるパラメータ
		std::vector<GuiSlider*> sliders()
		{
			std::vector<GuiSlider*> all;
			std::vector<GuiSlider*> out;

			collectAll<GuiSlider>(*editor, all);

			for (auto* s : all)
				if (processor->apvts.getParameter(s->getComponentID()) != nullptr && s->isEnabled()
					&& s->getMaximum() - s->getMinimum() >= 4.0) out.push_back(s);

			return out;
		}

		~Env() { editor.reset(); }
	};

	void drag(GuiSlider& s, double value)
	{
		const juce::Slider::ScopedDragNotification notification(s);

		s.setValue(value, juce::sendNotificationSync);
	}

	double otherEnd(const GuiSlider& s)
	{
		return s.getValue() > (s.getMinimum() + s.getMaximum()) * 0.5 ? s.getMinimum() : s.getMaximum();
	}
}

TEST_CASE("EditMark: 開いただけでは付かず、変えると付き、保存か全部戻すと外れる")
{
	Env env;

	env.open();

	// タブを開いただけで値を書き換えない
	CHECK_FALSE(env.undo().canUndo());
	CHECK_FALSE(env.dirty());
	CHECK(env.processor->editMark.titled("Bass") == "Bass");

	// まだ保存していない (名前が無い) とき
	const auto untitled = I18n::pick(u8"[名称未設定]", u8"[Untitled]");

	CHECK(env.processor->editMark.titled({}) == untitled);

	auto sliders = env.sliders();

	REQUIRE(sliders.size() >= 2);

	auto& a = *sliders[0];
	const double before = a.getValue();

	// 最初の 1 手。離してすぐ Undo できる (0.5 秒待たない)
	drag(a, otherEnd(a));
	pump(20);
	CHECK(env.undo().canUndo());
	CHECK(env.dirty());
	CHECK(env.processor->editMark.titled("Bass") == "*Bass");
	CHECK(env.processor->editMark.titled({}) == "*" + untitled);

	env.undo().undo();
	pump(20);
	CHECK(std::abs(a.getValue() - before) < 1.0e-3);
	CHECK_FALSE(env.undo().canUndo());
	CHECK_FALSE(env.dirty());

	// 変えた直後 (まだ履歴に載っていない) に保存しても、あとから付き直さない
	juce::TemporaryFile temp(".json");

	drag(a, otherEnd(a));
	env.processor->savePreset(temp.getFile());
	CHECK_FALSE(env.dirty());
	pump(700);
	CHECK_FALSE(env.dirty());

	// 履歴が残っていても、保存したあとにまた変えれば付く
	drag(a, otherEnd(a));
	pump(20);
	CHECK(env.dirty());

	// プリセットを読むと履歴が空になるので外れる
	env.processor->loadPreset(temp.getFile());
	pump(700);
	CHECK_FALSE(env.dirty());
}

TEST_CASE("EditMark: 画面を閉じても印は残る")
{
	Env env;

	env.open();

	auto sliders = env.sliders();

	REQUIRE(!sliders.empty());

	drag(*sliders[0], otherEnd(*sliders[0]));
	pump(20);
	CHECK(env.dirty());

	env.editor.reset();
	pump(20);
	CHECK(env.dirty());
}

TEST_CASE("Undo: 続けて動かしたつまみは 1 つずつ戻る")
{
	Env env;

	env.open();

	auto sliders = env.sliders();

	REQUIRE(sliders.size() >= 2);

	auto& a = *sliders[0];
	auto& b = *sliders[1];

	REQUIRE(a.getComponentID() != b.getComponentID());

	const double a0 = a.getValue();
	const double b0 = b.getValue();

	SUBCASE("帯のドラッグ")
	{
		drag(a, otherEnd(a));
		pump(20);
		drag(b, otherEnd(b));
		pump(20);
	}

	SUBCASE("N のボタン")
	{
		GuiSlider::NudgeSpec spec;

		spec.isSet = true;
		spec.value = otherEnd(a);
		a.applyNudge(spec);
		pump(20);
		spec.value = otherEnd(b);
		b.applyNudge(spec);
		pump(20);
	}

	const double a1 = a.getValue();

	REQUIRE(a1 != a0);
	REQUIRE(b.getValue() != b0);

	env.undo().undo();
	pump(20);
	CHECK(std::abs(b.getValue() - b0) < 1.0e-3);
	CHECK(a.getValue() == a1);

	env.undo().undo();
	pump(20);
	CHECK(std::abs(a.getValue() - a0) < 1.0e-3);
	CHECK_FALSE(env.undo().canUndo());
}

TEST_CASE("Undo: 保存してある FIX の FREQ は、タブを開いても書き換わらない")
{
	Env env;
	std::vector<juce::RangedAudioParameter*> freqs;

	for (auto* each : env.processor->getParameters())
	{
		auto* p = dynamic_cast<juce::RangedAudioParameter*>(each);

		if (p == nullptr || !p->paramID.endsWith(CPK::fixFreq) || p->paramID.contains("_LFO_") || p->paramID.containsIgnoreCase("FILTER")) continue;

		p->setValueNotifyingHost(p->convertTo0to1(1234.0f));
		freqs.push_back(p);
	}

	env.processor->apvts.copyState();
	env.undo().clearUndoHistory();
	env.open();

	for (auto* p : freqs)
	{
		CAPTURE(p->paramID);
		CHECK(std::abs(p->convertFrom0to1(p->getValue()) - 1234.0f) < 1.0f);
	}
}

TEST_CASE("Undo: パターンの数を変えた手は 1 回で戻る")
{
	Env env;

	env.open();

	GuiSlider* patterns = nullptr;

	for (auto* s : env.sliders()) if (s->getComponentID().endsWith("_PATTERNS")) { patterns = s; break; }

	if (patterns == nullptr) return; // パターンを持たない本 (2686VFX)

	const double before = patterns->getValue();

	drag(*patterns, patterns->getMaximum());

	// 表の見張り (0.1 秒おき) が回るまで待つ
	pump(300);
	env.undo().undo();
	pump(300);
	CHECK(patterns->getValue() == before);
	CHECK_FALSE(env.undo().canUndo());
}

namespace
{
	// 枠の絵の形 (段の幅と高さ)
	std::vector<float> shapeOf(GuiTargetCell& cell)
	{
		std::vector<float> out;

		for (const auto& p : cell.graph().phases())
		{
			out.push_back(p.widthPx);
			out.push_back(p.startLevel);
			out.push_back(p.endLevel);
		}

		return out;
	}
}

TEST_CASE("Undo: パッド・オペレーターの絵も、値と一緒にその場で戻る")
{
	Env env;

	env.open();

	auto& tabs = EditorTestAccess::tabs(env.view());
	const juce::KeyPress undoKey('Z', juce::ModifierKeys::commandModifier, 0);
	const juce::KeyPress redoKey('Y', juce::ModifierKeys::commandModifier, 0);

	for (int i = 0; i < tabs.getNumTabs(); ++i)
	{
		auto* content = tabs.getTabContentComponent(i);

		if (content == nullptr) continue;

		std::vector<GuiTargetCell*> cells;
		std::vector<GuiTargetCell*> found;
		std::vector<GuiSlider*> sliders;

		collectAll(*content, found);
		collectAll(*content, sliders);

		// 押しても何もしない大きな枠は除く
		for (auto* c : found) if (c->onSelect != nullptr) cells.push_back(c);

		if (cells.size() < 2) continue;

		CAPTURE(tabs.getTabNames()[i]);

		tabs.setCurrentTabIndex(i);
		cells[0]->onSelect(0);
		pump(50);

		const auto before = shapeOf(*cells[0]);
		GuiSlider* attack = nullptr;

		// 1 つ目の枠の絵を変える AR を探す
		for (auto* s : sliders)
		{
			if (!s->getComponentID().endsWith(CPK::Adsr::ar)) continue;

			const double value = s->getValue();

			drag(*s, otherEnd(*s));

			const bool hit = shapeOf(*cells[0]) != before;

			drag(*s, value);

			if (hit) { attack = s; break; }
		}

		REQUIRE(attack != nullptr);
		pump(50);
		env.undo().clearUndoHistory();

		drag(*attack, otherEnd(*attack));
		pump(50);

		const auto after = shapeOf(*cells[0]);

		REQUIRE(after != before);

		// 指したまま。戻した時点で絵も変わっていること (待たない)
		env.view().keyPressed(undoKey);
		CHECK(shapeOf(*cells[0]) == before);
		env.view().keyPressed(redoKey);
		CHECK(shapeOf(*cells[0]) == after);

		// TARGET をほかへ移してから
		cells[1]->onSelect(1);
		pump(50);
		env.view().keyPressed(undoKey);
		CHECK(shapeOf(*cells[0]) == before);
		env.view().keyPressed(redoKey);
		CHECK(shapeOf(*cells[0]) == after);
	}
}

#if HAS_SSG_TAB
TEST_CASE("EditMark: チャンネルのパラメータを書き出すと外れ、プリセット名の欄にも出る")
{
	Env env;

	env.processor->presetName = "Lead 01";
	env.open();

	std::vector<juce::TabbedComponent*> tabs;
	std::vector<GuiSsg*> ssgs;

	collectAll(*env.editor, tabs);
	REQUIRE(!tabs.empty());

	for (int i = 0; i < tabs[0]->getNumTabs(); ++i)
		if (auto* content = tabs[0]->getTabContentComponent(i))
		{
			if (auto* gui = dynamic_cast<GuiSsg*>(content)) ssgs.push_back(gui);

			collectAll(*content, ssgs);
		}

	REQUIRE(!ssgs.empty());

	const auto shows = [&](const juce::String& text) {
		std::vector<juce::Label*> labels;

		collectAll<juce::Label>(*ssgs[0], labels);

		for (auto* l : labels) if (l->getText() == text) return true;

		return false;
	};

	CHECK(shows("Lead 01"));

	auto* level = env.processor->apvts.getParameter("SSG" + CPK::level);

	REQUIRE(level != nullptr);

	level->beginChangeGesture();
	level->setValueNotifyingHost(level->getValue() > 0.5f ? 0.0f : 1.0f);
	level->endChangeGesture();
	pump(50);
	CHECK(shows("*Lead 01"));

	juce::TemporaryFile temp(".param.ssg.json");

	ssgs[0]->writeChParamFile(temp.getFile());
	pump(50);
	CHECK_FALSE(env.dirty());
	CHECK(shows("Lead 01"));
}
#endif

#if HAS_SSG_TAB
TEST_CASE("ファイルブラウザー: 種類の絞り込みは、開いたタブの音源に合わせる")
{
	Env env;

	env.open();

	static_cast<GuiProcessorHost&>(*env.processor).browserAutoGenerate = false;

	juce::TemporaryFile tempDir;
	const auto root = tempDir.getFile();

	root.createDirectory();
	root.getChildFile("a.param.rhythm.json").replaceWithText("{}");
	root.getChildFile("b.param.adpcm.json").replaceWithText("{}");

	// ブラウザの実体を受け取るために、一度だけ画面から開く
	static_cast<GuiEditorHost&>(env.view()).openParamBrowser(juce::StringArray{}, [](const juce::File&) {});

	std::vector<GuiParamBrowser*> browsers;

	collectAll(*env.editor, browsers);
	REQUIRE(browsers.size() == 1);

	auto& browser = *browsers[0];

	browser.close();

	const auto all = EditorGuiText::ParamBrowser::filterAll.get();

	const auto filterBox = [&]() -> juce::ComboBox& {
		std::vector<juce::ComboBox*> boxes;

		collectAll(browser, boxes);

		// 「種類」の欄だけが PCM か RHYTHM を選べる
		for (auto* box : boxes)
			for (int i = 0; i < box->getNumItems(); ++i)
				if (box->getItemText(i) == "PCM" || box->getItemText(i) == "RHYTHM") return *box;

		REQUIRE(false);

		return *boxes[0];
	};

	const auto open = [&](const juce::StringArray& allowed, GuiParamBrowser::Mode mode) {
		GuiParamBrowser::Request request;

		request.root = root;
		request.allowed = allowed;
		request.mode = mode;

		browser.close();
		browser.open(*env.editor, request);

		return filterBox().getText();
	};

	using Mode = GuiParamBrowser::Mode;

	CHECK(open({ "RHYTHM" }, Mode::save) == "RHYTHM");
	CHECK(open({ "PCM" }, Mode::save) == "PCM");
	CHECK(open({ "RHYTHM" }, Mode::open) == "RHYTHM");

	// 扱える区分がいくつかあるときは、その中の選択だけを引き継ぐ
	CHECK(open({ "PCM", "RHYTHM" }, Mode::open) == "RHYTHM");
	CHECK(open({ "PCM", "SSG" }, Mode::open) == all);

	// 「すべて」を選んで閉じても、次はその音源で開く
	CHECK(open({ "PCM" }, Mode::open) == "PCM");
	filterBox().setSelectedId(1, juce::sendNotificationSync);
	CHECK(open({ "RHYTHM" }, Mode::open) == "RHYTHM");

	browser.close();
	root.deleteRecursively();
}

TEST_CASE("Undo: ファイルブラウザーでプレビューを作っても、履歴と「*」が残る")
{
	Env env;

	env.open();

	auto& host = static_cast<GuiProcessorHost&>(*env.processor);
	auto& apvts = env.processor->apvts;
	auto& tabs = EditorTestAccess::tabs(env.view());

	host.stageAutoGenerate = false;
	host.browserAutoGenerate = false;
	host.browserBpm = 240.0f;
	host.browserBars = 1;

	std::vector<GuiSsg*> ssgs;
	int ssgTab = -1;

	for (int i = 0; i < tabs.getNumTabs(); ++i)
		if (auto* content = tabs.getTabContentComponent(i))
		{
			if (auto* gui = dynamic_cast<GuiSsg*>(content)) ssgs.push_back(gui);
			else collectAll(*content, ssgs);

			if (!ssgs.empty() && ssgTab < 0) ssgTab = i;
		}

	REQUIRE(!ssgs.empty());

	auto* level = apvts.getParameter("SSG" + CPK::level);
	auto* patterns = apvts.getParameter("SSG" + EnvPattern::unison + EnvPattern::patternsKey);
	auto* table = host.stepTables.find("SSG" + CPK::ssgSwEnv256);

	REQUIRE(level != nullptr);
	REQUIRE(patterns != nullptr);
	REQUIRE(table != nullptr);

	const auto edit = [&](juce::AudioProcessorParameter& p, float v) {
		env.undo().beginNewTransaction();
		p.beginChangeGesture();
		p.setValueNotifyingHost(v);
		p.endChangeGesture();
		pump(300);
	};

	const float first = level->getValue();
	const auto firstTable = StepTableUndo::Snapshot::take(*table);

	// 当てるファイル。音量・表・組の数が、あとで見るものとどれも違う
	juce::TemporaryFile tempDir;
	const auto root = tempDir.getFile();

	root.createDirectory();

	edit(*level, 0.9f);
	edit(*patterns, 1.0f);
	StepTableIo::fromText(*table, "3 7 11");
	pump(300);
	REQUIRE(StepTableUndo::Snapshot::take(*table) != firstTable);

	for (int i = 0; i < 2; ++i) ssgs[0]->writeChParamFile(root.getChildFile("tone" + juce::String(i) + ".param.ssg.json"));

	while (env.undo().canUndo()) { env.undo().undo(); pump(20); }

	pump(700);
	env.undo().clearUndoHistory();
	pump(50);
	REQUIRE_FALSE(env.dirty());
	REQUIRE(level->getValue() == first);

	// 3 手進めて 1 手戻す。やり直しも残るかを見る
	edit(*level, 0.25f);
	StepTableIo::fromText(*table, "5 9");
	pump(300);
	edit(*level, 0.5f);

	const auto secondTable = StepTableUndo::Snapshot::take(*table);
	const float third = level->getValue();

	env.undo().undo();
	pump(300);

	const float second = level->getValue();

	REQUIRE(second != third);
	REQUIRE(env.undo().canRedo());
	REQUIRE(env.dirty());

	const auto generate = [&](bool closeEarly) {
		GuiParamBrowser::Request request;

		request.root = root;

		static_cast<GuiEditorHost&>(env.view()).openParamBrowser(juce::StringArray{}, [](const juce::File&) {});

		std::vector<GuiParamBrowser*> browsers;
		std::vector<juce::TextButton*> buttons;

		collectAll(*env.editor, browsers);
		REQUIRE(browsers.size() == 1);

		auto& browser = *browsers[0];

		browser.open(*env.editor, request);
		collectAll(browser, buttons);

		for (auto* b : buttons) if (b->getButtonText() == EditorGuiText::ParamBrowser::bulkGenerate.get()) b->onClick();

		REQUIRE(browser.isBusy());

		if (!closeEarly) for (int i = 0; i < 200 && browser.isBusy(); ++i) pump(100);

		if (!closeEarly) CHECK_FALSE(browser.isBusy());

		browser.close();
		pump(700);
	};

	const auto cacheOf = [&](int i) {
		const auto key = StageWaveRender::patternKey(StageWaveRender::browserPattern(host));

		return GenWaveRender::cacheFileFor(GenWaveRender::cacheDirectory(host), root.getChildFile("tone" + juce::String(i) + ".param.ssg.json"), key);
	};

	const auto checkKept = [&] {
		CHECK(level->getValue() == second);
		CHECK(patterns->getValue() == 0.0f);
		CHECK(StepTableUndo::Snapshot::take(*table) == secondTable);
		CHECK(env.dirty());
		CHECK(env.undo().canUndo());
		CHECK(env.undo().canRedo());

		// やり直し → 全部戻す。余計な手が挟まっていれば数が合わない
		env.undo().redo();
		pump(50);
		CHECK(level->getValue() == third);

		for (int i = 0; i < 3; ++i) { CHECK(env.undo().canUndo()); env.undo().undo(); pump(50); }

		CHECK_FALSE(env.undo().canUndo());
		CHECK_FALSE(env.dirty());
		CHECK(level->getValue() == first);
		CHECK(StepTableUndo::Snapshot::take(*table) == firstTable);
	};

	const int shownTab = tabs.getCurrentTabIndex();

	SUBCASE("作り終える")
	{
		generate(false);
		CHECK(tabs.getCurrentTabIndex() == shownTab);
		checkKept();
	}

	SUBCASE("途中で閉じる")
	{
		generate(true);
		CHECK(tabs.getCurrentTabIndex() == shownTab);
		checkKept();
	}

	SUBCASE("どのタブから作っても、ファイルの音源で鳴らす")
	{
		juce::MemoryBlock fromFirst, fromSsg;

		generate(false);
		REQUIRE(cacheOf(0).loadFileAsData(fromFirst));

		tabs.setCurrentTabIndex(ssgTab);
		pump(300);
		generate(false);
		REQUIRE(cacheOf(0).loadFileAsData(fromSsg));

		CHECK(fromFirst.getSize() > 0);
		CHECK(fromFirst == fromSsg);

		// ファイルを本当に読み込んで作った音と同じ
		const auto made = GenWaveRender::read(cacheOf(0));

		ssgs[0]->applyChParamFile(root.getChildFile("tone0.param.ssg.json"));
		pump(700);
		CHECK(std::abs(level->getValue() - 0.9f) < 1.0e-3f);

		auto rig = env.processor->createRenderRig(GenWaveRender::renderRate);
		const auto truth = StageWaveRender::renderPattern(*rig, StageWaveRender::browserPattern(host));

		REQUIRE(made.size() == truth.size());

		float worst = 0.0f;
		float peak = 0.0f;

		for (size_t i = 0; i < made.size(); ++i)
		{
			worst = std::max(worst, std::abs(made.left[i] - truth.left[i]));
			peak = std::max(peak, std::abs(truth.left[i]));
		}

		CHECK(peak > 0.01f);
		CHECK(worst < peak * 0.01f);
	}

	for (int i = 0; i < 2; ++i) cacheOf(i).deleteFile();

	env.editor.reset();
	root.deleteRecursively();
}
#endif
