#include "doctest/doctest.h"
#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>
#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Gui/Components/GenWave/GenWave.h"
#include "Shared/Gui/Components/Wave3D/Wave3D.h"
#include "Shared/Gui/Components/Wave3D/Wave3DMath.h"
#include "Shared/Gui/Components/Wave3D/Wave3DPaint.h"
#include "Shared/Gui/Components/Wave3D/Wave3DRows.h"
#include "Shared/Gui/Components/Wave3D/Wave3DTable.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Processor/AdpcmPlus/ProcessorAdpcmPlusKeys.h"
#include "Shared/Processor/Wavetable/ProcessorWtKeys.h"
#include "Shared/Gui/Components/StageWave/StageWave.h"
#include "Shared/Gui/Components/StageWave/StageWaveRender.h"
#include "Shared/Gui/Components/ParamBrowser/ParamBrowser.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Gui/Const/GuiSettingsText.h"
#include "./EditorTestAccess.h"
#include "Shared/Core/Editor/EditorStageWaveText.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Editor/EditorGuiValues.h"

namespace
{
	std::vector<float> sine(double hz, double rate, int count, float amplitude = 0.8f, double phase = 0.3)
	{
		std::vector<float> out((size_t)count);

		for (int i = 0; i < count; ++i)
		{
			out[(size_t)i] = amplitude * (float)std::sin(phase + juce::MathConstants<double>::twoPi * hz * i / rate);
		}

		return out;
	}

	// 作った波形と同じ形 (16kHz・左右同じ) の正弦波
	GenWaveRender::Wave madeSine(double hz, double seconds, double noteHz)
	{
		GenWaveRender::Wave wave;

		wave.sampleRate = GenWaveRender::storeRate;
		wave.noteHz = noteHz;
		wave.left = sine(hz, wave.sampleRate, (int)(seconds * wave.sampleRate));
		wave.right = wave.left;

		return wave;
	}

	// 枠の段の上でカーソルを動かし、値の札が出たところの字を集める (4.5.0)。
	// x を決め、y を上から 3 画素ずつ動かして描く (線から 3.5 画素までは拾うので、どの線も通る)
	std::vector<juce::String> hoverTexts(GuiStageWave& stage, int x, int fromY, int toY)
	{
		std::vector<juce::String> found;
		juce::Image image(juce::Image::ARGB, stage.getWidth(), stage.getHeight(), true);

		for (int y = fromY; y < toY; y += 3)
		{
			const juce::Point<float> p((float)x, (float)y);
			const auto now = juce::Time::getCurrentTime();

			stage.mouseMove(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), p, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
				&stage, &stage, now, p, now, 0, false));

			juce::Graphics g(image);
			stage.paintEntireComponent(g, true);

			if (stage.hoverText().isNotEmpty()) found.push_back(stage.hoverText());
		}

		return found;
	}

	template <typename T>
	void findAllInto(juce::Component& root, const std::function<bool(T&)>& match, std::vector<T*>& out)
	{
		for (auto* child : root.getChildren())
		{
			if (auto* t = dynamic_cast<T*>(child); t != nullptr && match(*t)) out.push_back(t);

			findAllInto<T>(*child, match, out);
		}

		// 裏のタブ (SETTINGS など) の中身は、表に出るまで子に入っていない
		if (auto* tabs = dynamic_cast<juce::TabbedComponent*>(&root))
		{
			for (int i = 0; i < tabs->getNumTabs(); ++i)
				if (auto* content = tabs->getTabContentComponent(i); content != nullptr && content->getParentComponent() != &root)
					findAllInto<T>(*content, match, out);
		}
	}

	// 描画のコンボボックス (2D・ウォーターフォール・3D オシロ)
	std::vector<juce::ComboBox*> drawStyleBoxes(juce::Component& root)
	{
		std::vector<juce::ComboBox*> out;

		findAllInto<juce::ComboBox>(root, [](juce::ComboBox& b) {
			return b.getNumItems() == wave3DStyleCount && b.getItemText(0) == EditorGuiText::Wave3D::styleFlatAmplitude.get()
				&& b.getItemText(1) == EditorGuiText::Wave3D::styleFlatFrequency.get()
				&& b.getItemText(3) == EditorGuiText::Wave3D::styleCyclesAmplitude.get()
				&& b.getItemText(4) == EditorGuiText::Wave3D::styleCyclesFrequency.get();
		}, out);

		return out;
	}

	void writeSnapshot(const juce::Image& image, const juce::String& name)
	{
		const auto dir = juce::SystemStats::getEnvironmentVariable("WAVE3D_SNAPSHOT_DIR", {});

		if (dir.isEmpty()) return;

		auto file = juce::File(dir).getChildFile(name);

		file.deleteFile();

		juce::FileOutputStream out(file);
		juce::PNGImageFormat().writeImageToStream(image, out);
	}
}

TEST_CASE("3D 波形表示: 周期の検出は正弦波の高さを読み、無音では 0 を返す (4.5.0)")
{
	constexpr double rate = 48000.0;

	for (double hz : { 55.0, 220.0, 440.0, 1000.0 })
	{
		const auto wave = sine(hz, rate, 4096);
		const double period = Wave3DMath::detectPeriod(wave.data(), (int)wave.size(), rate);

		CAPTURE(hz);
		REQUIRE(period > 0.0);
		CHECK(rate / period == doctest::Approx(hz).epsilon(0.01));
	}

	const std::vector<float> silent(4096, 0.0f);

	CHECK(Wave3DMath::detectPeriod(silent.data(), (int)silent.size(), rate) == 0.0);
}

TEST_CASE("3D 波形表示: 周期の検出は、倍音の多い音でも高いサンプリング周波数でも総当たりと同じ高さを読む (4.5.0)")
{
	for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
	{
		for (double hz : { 130.8, 261.6, 987.8 })
		{
			auto wave = sine(hz, rate, 4096, 0.02f);
			const auto third = sine(hz * 3.0, rate, 4096, 0.015f, 1.1);

			// 直流のずれと倍音を足す
			for (size_t i = 0; i < wave.size(); ++i) wave[i] += third[i] + 0.05f;

			const double period = Wave3DMath::detectPeriod(wave.data(), (int)wave.size(), rate);

			CAPTURE(rate);
			CAPTURE(hz);
			REQUIRE(period > 0.0);
			CHECK(rate / period == doctest::Approx(hz).epsilon(0.003));
		}
	}
}

TEST_CASE("3D 波形表示: 「ピーク値表示」は手前の段の山と谷を読み、既定で出す (4.5.0)")
{
	// 際立つ順。平らな山は真ん中、小さなこぶは拾わない
	const std::vector<float> hills{ 0.0f, 0.5f, 0.2f, 0.22f, 0.1f, 0.9f, 0.9f, 0.9f, 0.0f };

	CHECK(Wave3DMath::findPeaks(hills, 0.1f, 8) == std::vector<int>{ 6, 1 });
	CHECK(Wave3DMath::findPeaks(hills, 0.1f, 1) == std::vector<int>{ 6 });
	CHECK(Wave3DMath::findPeaks(hills, 0.1f, 8, -1.0f) == std::vector<int>{ 4 });
	CHECK(Wave3DMath::findPeaks(std::vector<float>(16, 0.0f), 0.1f, 8).empty());

	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	{
		GuiWave3D view(context);

		constexpr double rate = 48000.0;
		auto wave = sine(440.0, rate, 8192, 0.5f);
		const auto third = sine(1320.0, rate, 8192, 0.05f);

		for (size_t i = 0; i < wave.size(); ++i) wave[i] += third[i];

		host.levelMeterFeed.push(wave.data(), wave.data(), (int)wave.size(), rate);

		// ウォーターフォール: 440Hz と 3 倍音。レベルは振幅の dB (窓の山の外れで 1.5dB まで低く出る)
		view.setMode(GuiWave3D::Mode::waterfall);
		view.tick();

		const auto spectrum = view.peaks();

		REQUIRE(spectrum.size() == 2);
		CHECK(spectrum[0].text.upToFirstOccurrenceOf(" ", false, false).getDoubleValue() == doctest::Approx(440.0).epsilon(0.005));
		CHECK(Wave3DMath::levelToDb(spectrum[0].value) == doctest::Approx(-6.8).epsilon(0.15));
		CHECK(spectrum[1].text.startsWith("1.3"));

		// 3D オシロ: 山と谷。縦の倍率を変えても値は変わらない
		const auto pure = sine(440.0, rate, 8192, 0.02f);

		host.levelMeterFeed.push(pure.data(), pure.data(), (int)pure.size(), rate);
		view.setMode(GuiWave3D::Mode::cycles);
		view.setZoom(8.0f);
		view.tick();

		const auto cycle = view.peaks();

		REQUIRE(cycle.size() == 2);
		CHECK(cycle[0].text == "+0.020");
		CHECK(cycle[1].text == "-0.020");
		CHECK(cycle[1].dip);

		// 切り替え。はじめは入
		std::vector<juce::ToggleButton*> toggles;

		findAllInto<juce::ToggleButton>(view, [](juce::ToggleButton& t) { return t.getButtonText() == EditorGuiText::Wave3D::peakValues.get(); }, toggles);

		REQUIRE(toggles.size() == 1);
		CHECK(host.wave3dPeakValues);
		CHECK(toggles[0]->getToggleState());

		view.setSize(GuiWave3D::minWidth, GuiWave3D::minHeight);
		CHECK(toggles[0]->getRight() <= view.getWidth());
		CHECK(toggles[0]->getWidth() > 100);

		const auto draw = [&] {
			juce::Image image(juce::Image::ARGB, view.getWidth(), view.getHeight(), true);

			{
				juce::Graphics g(image);
				view.paintEntireComponent(g, true);
			}

			int count = 0;

			for (int y = GuiWave3D::minHeight / 4; y < image.getHeight(); ++y)
				for (int x = 0; x < image.getWidth(); ++x)
					if (image.getPixelAt(x, y) == GuiColor::Wave3D::PeakMark.get()) ++count;

			return count;
		};

		CHECK(draw() > 0);

		toggles[0]->setToggleState(false, juce::sendNotificationSync);
		CHECK_FALSE(host.wave3dPeakValues);
		CHECK(draw() == 0);

		// 無音では何も出さない
		const std::vector<float> silent(8192, 0.0f);

		host.levelMeterFeed.push(silent.data(), silent.data(), (int)silent.size(), rate);
		view.tick();
		CHECK(view.peaks().empty());
	}

	editor.reset();
}

TEST_CASE("3D 波形表示・生成過程プレビュー: キーで再生・停止・ループ・頭出し・倍率を操作できる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	host.stageAutoGenerate = false;
	host.stageBpm = 240.0f;
	host.stageBars = 1;
	processor->prepareToPlay(48000.0, 512);

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	const juce::KeyPress space(juce::KeyPress::spaceKey);
	const auto letter = [](int code) { return juce::KeyPress(code); };
	const auto ctrl = [](int code) { return juce::KeyPress(code, juce::ModifierKeys::ctrlModifier, 0); };
	const auto shift = [](int code) { return juce::KeyPress(code, juce::ModifierKeys::shiftModifier, 0); };

	// 中の部品がキーを取らない (コンボボックスは矢印キーで選択を変えてしまう)
	const auto noChildTakesKeys = [](juce::Component& root) {
		std::vector<juce::ComboBox*> boxes;
		std::vector<juce::Button*> buttons;

		findAllInto<juce::ComboBox>(root, [](juce::ComboBox& c) { return c.getWantsKeyboardFocus(); }, boxes);
		findAllInto<juce::Button>(root, [](juce::Button& c) { return c.getWantsKeyboardFocus(); }, buttons);

		return root.getWantsKeyboardFocus() && boxes.empty() && buttons.empty();
	};

	// 3D 波形表示。開いた直後は窓そのものがキーを受けるので、窓へ送る
	{
		GuiWave3DWindow window(context, [] {});
		auto& view = window.content();

		CHECK(noChildTakesKeys(view));

		CHECK(window.keyPressed(space));
		CHECK(view.isPaused());

		// 押しっぱなしの繰り返しでは切り替わらず、離して押せば切り替わる
		CHECK(window.keyPressed(space));
		CHECK(view.isPaused());
		window.keyStateChanged(false);
		CHECK(window.keyPressed(space));
		CHECK_FALSE(view.isPaused());

		// Ctrl + ↑・↓ で 0.1、Ctrl + →・← で 1.0
		CHECK(window.keyPressed(ctrl(juce::KeyPress::upKey)));
		CHECK(host.wave3dZoom == doctest::Approx(1.1f));
		CHECK(window.keyPressed(ctrl(juce::KeyPress::rightKey)));
		CHECK(host.wave3dZoom == doctest::Approx(2.1f));
		view.setZoom(3.0f);
		CHECK(window.keyPressed(ctrl(juce::KeyPress::downKey)));
		CHECK(host.wave3dZoom == doctest::Approx(2.9f));
		CHECK(window.keyPressed(ctrl(juce::KeyPress::leftKey)));
		CHECK(host.wave3dZoom == doctest::Approx(1.9f));

		// Ctrl なしと、番号の似た F2 には応えない
		for (const int code : { (int)'q', juce::KeyPress::upKey, juce::KeyPress::downKey, juce::KeyPress::leftKey, juce::KeyPress::rightKey })
			CHECK_FALSE(view.keyPressed(letter(code)));

		CHECK_FALSE(view.keyPressed(ctrl(juce::KeyPress::F2Key)));
		CHECK(host.wave3dZoom == doctest::Approx(1.9f));

		CHECK(window.keyPressed(ctrl('q')));
		CHECK(host.wave3dZoom == doctest::Approx(1.0f));

		// 端で止まる
		CHECK(window.keyPressed(ctrl(juce::KeyPress::leftKey)));
		CHECK(host.wave3dZoom == doctest::Approx(0.1f));
		view.setZoom(15.5f);
		CHECK(window.keyPressed(ctrl(juce::KeyPress::rightKey)));
		CHECK(host.wave3dZoom == doctest::Approx(16.0f));
		CHECK(window.keyPressed(ctrl('Q')));
		CHECK(host.wave3dZoom == doctest::Approx(1.0f));
	}

	// 生成過程プレビュー
	{
		GuiStageWaveWindow window(context, 1, [] {});
		auto& stage = window.content();

		CHECK(noChildTakesKeys(stage));

		// まだ作っていなければ何も起きない
		CHECK(window.keyPressed(space));
		CHECK_FALSE(stage.isPlayerPaused());
		window.keyStateChanged(false);

		auto job = StageWaveRender::prepare(host, stage.currentOptions());

		REQUIRE(job != nullptr);

		const auto result = StageWaveRender::run(*job);

		REQUIRE_FALSE(result.isEmpty());

		stage.finishGenerate(result);

		const auto now = [] { return juce::Time::getMillisecondCounterHiRes(); };

		juce::Thread::sleep(120);
		CHECK(window.keyPressed(space));
		CHECK(stage.isPlayerPaused());
		CHECK(stage.playerFrame(now()) > 0);

		// 止めたまま 0 で頭へ (キーボードもテンキーも)
		CHECK(window.keyPressed(letter('0')));
		CHECK(stage.isPlayerPaused());
		CHECK(stage.playerFrame(now()) == 0);

		// 止めたまま →・← で 1 コマ、Shift で 10 コマ。頭と終わりで止まる
		CHECK(window.keyPressed(letter(juce::KeyPress::leftKey)));
		CHECK(stage.playerFrame(now()) == 0);
		CHECK(window.keyPressed(letter(juce::KeyPress::rightKey)));
		CHECK(stage.playerFrame(now()) == 1);
		CHECK(window.keyPressed(shift(juce::KeyPress::rightKey)));
		CHECK(stage.playerFrame(now()) == 11);
		CHECK(window.keyPressed(letter(juce::KeyPress::leftKey)));
		CHECK(stage.playerFrame(now()) == 10);
		CHECK(window.keyPressed(shift(juce::KeyPress::leftKey)));
		CHECK(stage.playerFrame(now()) == 0);
		CHECK(stage.isPlayerPaused());
		CHECK(stage.playerZoom() == 1.0f);

		for (int i = 0; i < 1000; ++i) window.keyPressed(shift(juce::KeyPress::rightKey));

		const int last = stage.playerFrame(now());

		CHECK(last > 11);
		CHECK(window.keyPressed(letter(juce::KeyPress::rightKey)));
		CHECK(stage.playerFrame(now()) == last);
		CHECK(window.keyPressed(letter('0')));

		// 動かしているときは、送った先から動き続ける
		window.keyStateChanged(false);
		CHECK(window.keyPressed(space));
		CHECK(window.keyPressed(shift(juce::KeyPress::rightKey)));
		CHECK_FALSE(stage.isPlayerPaused());
		CHECK(stage.playerFrame(now()) >= 10);
		window.keyStateChanged(false);
		CHECK(window.keyPressed(space));
		CHECK(stage.isPlayerPaused());

		// 動かしているときの 0 は、頭から動き続ける
		window.keyStateChanged(false);
		CHECK(window.keyPressed(space));
		CHECK_FALSE(stage.isPlayerPaused());

		const double before = now();

		CHECK(window.keyPressed(letter(juce::KeyPress::numberPad0)));
		CHECK_FALSE(stage.isPlayerPaused());
		CHECK(stage.playerFrame(before) == 0);

		// R でループの入り切り。設定にも残る
		REQUIRE(host.stageLoop);
		CHECK(window.keyPressed(letter('r')));
		CHECK_FALSE(host.stageLoop);
		CHECK(window.keyPressed(letter('r')));
		CHECK_FALSE(host.stageLoop);
		window.keyStateChanged(false);
		CHECK(window.keyPressed(letter('R')));
		CHECK(host.stageLoop);

		// Ctrl + →・← で 1.0 ずつ。選択肢に無い x9 も通り、下は x0.1・上は x32 で止まる
		const auto right = ctrl(juce::KeyPress::rightKey);
		const auto left = ctrl(juce::KeyPress::leftKey);

		for (int zoom = 2; zoom <= 9; ++zoom)
		{
			CHECK(window.keyPressed(right));
			CHECK(stage.playerZoom() == (float)zoom);
		}

		CHECK(window.keyPressed(left));
		CHECK(stage.playerZoom() == 8.0f);

		for (int i = 0; i < 40; ++i) window.keyPressed(right);

		CHECK(stage.playerZoom() == 32.0f);

		// Ctrl なしの Q と、番号の似た F2・F3 には応えない
		CHECK_FALSE(stage.keyPressed(letter('q')));
		CHECK_FALSE(stage.keyPressed(letter(juce::KeyPress::F2Key)));
		CHECK_FALSE(stage.keyPressed(letter(juce::KeyPress::F3Key)));
		CHECK(stage.playerZoom() == 32.0f);
		CHECK(window.keyPressed(ctrl('q')));
		CHECK(stage.playerZoom() == 1.0f);
		CHECK(window.keyPressed(left));
		CHECK(stage.playerZoom() == 0.1f);
		CHECK(window.keyPressed(right));
		CHECK(stage.playerZoom() == 1.0f);
	}

	editor.reset();
}

TEST_CASE("3D 波形表示: 1 周期の切り出しは上がりのゼロ交差から始まる (4.5.0)")
{
	constexpr double rate = 48000.0;
	constexpr double hz = 440.0;

	const auto wave = sine(hz, rate, 4096, 1.0f, 1.234);
	const auto cycle = Wave3DMath::latestCycle(wave.data(), (int)wave.size(), rate / hz, 128);

	REQUIRE(cycle.size() == 128);

	// 頭は 0、4 分の 1 で山、半分で 0、4 分の 3 で谷
	CHECK(cycle[0] == doctest::Approx(0.0f).epsilon(0.05));
	CHECK(cycle[32] == doctest::Approx(1.0f).epsilon(0.02));
	CHECK(std::abs(cycle[64]) < 0.05f);
	CHECK(cycle[96] == doctest::Approx(-1.0f).epsilon(0.02));

	// 周期が分からなければ切り出さない
	CHECK(Wave3DMath::latestCycle(wave.data(), (int)wave.size(), 0.0, 128).empty());
}

TEST_CASE("3D 波形表示: スペクトルは対数の周波数の軸に並べ、0dB が 1、-90dB 以下が 0 (4.5.0)")
{
	constexpr double rate = 48000.0;
	constexpr int fftSize = 4096;
	constexpr int columns = 160;

	std::vector<float> magnitudes(fftSize / 2, 0.0f);

	// 1kHz の bin だけ 0dB
	const int bin = (int)std::lround(1000.0 * fftSize / rate);
	magnitudes[(size_t)bin] = 1.0f;

	const auto row = Wave3DMath::spectrumRow(magnitudes.data(), (int)magnitudes.size(), rate, fftSize, columns);

	REQUIRE(row.size() == (size_t)columns);

	const int peak = (int)(std::max_element(row.begin(), row.end()) - row.begin());
	const double expected = Wave3DMath::frequencyToPosition(1000.0) * columns;

	CHECK(row[(size_t)peak] == doctest::Approx(1.0f).epsilon(0.01));
	CHECK(std::abs(peak - expected) <= 2.0);

	// 遠く (100Hz) は何も無い
	CHECK(row[(size_t)(Wave3DMath::frequencyToPosition(100.0) * columns)] == 0.0f);

	// 軸の両端
	CHECK(Wave3DMath::frequencyToPosition(Wave3DMath::minFreqHz) == doctest::Approx(0.0));
	CHECK(Wave3DMath::frequencyToPosition(Wave3DMath::maxFreqHz) == doctest::Approx(1.0));
}

TEST_CASE("3D 波形表示: 窓を開いているあいだは音を書いてもらい、3D オシロとウォーターフォールの段を奥へ送る (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	CHECK_FALSE(host.levelMeterFeed.wave3d.load());

	{
		GuiWave3D view(context);

		view.setSize(GuiWave3D::contentWidth, GuiWave3D::contentHeight);

		// 開いているあいだは、メーターを切っていても書いてもらう
		CHECK(host.levelMeterFeed.wave3d.load());

		// 既定はウォーターフォール
		CHECK(view.mode() == GuiWave3D::Mode::waterfall);

		// 440Hz を書いてから送る
		constexpr double rate = 48000.0;
		const auto wave = sine(440.0, rate, 8192);

		host.levelMeterFeed.push(wave.data(), wave.data(), (int)wave.size(), rate);

		view.tick();

		REQUIRE(view.rows().size() == 1);
		CHECK(view.rows().front().size() == (size_t)GuiWave3D::spectrumColumns);

		view.setMode(GuiWave3D::Mode::cycles);

		// 絵を変えると、送ってきた段は捨てる
		CHECK(view.rows().empty());

		view.tick();
		view.tick();

		REQUIRE(view.rows().size() == 2);
		CHECK(view.rows().front().size() == (size_t)GuiWave3D::cyclePoints);
		CHECK(view.detectedHz() == doctest::Approx(440.0).epsilon(0.01));

		// 段は決めた数までしか持たない
		for (int i = 0; i < GuiWave3D::historyRows + 10; ++i) view.tick();

		CHECK((int)view.rows().size() == GuiWave3D::historyRows);

		// ウェーブテーブルは、並べる表 (WT+・WT・WT2 の変調波形・ADPCM+ のスロット) を持つプラグインだけ選べる。
		// 無ければウォーターフォールのまま
		view.setMode(GuiWave3D::Mode::wavetable);

		if (GuiWave3DTable(context).anyAvailable()) CHECK(view.mode() == GuiWave3D::Mode::wavetable);
		else CHECK(view.mode() == GuiWave3D::Mode::waterfall);

		// 描いても落ちない (3 つとも)。見た目を確かめたいときは、置き場を環境変数で渡すと PNG に書き出す
		const auto snapshotDir = juce::SystemStats::getEnvironmentVariable("WAVE3D_SNAPSHOT_DIR", {});

		if (snapshotDir.isNotEmpty())
		{
			// ウェーブテーブルに形を入れる (正弦波から矩形へ少しずつ移す)
			if (auto* slots = const_cast<WtPlusWaveSlots*>(host.wtPlusWaveSlotsForView()))
			{
				for (int s = 0; s < Global::WtPlus::slots; s += 2)
				{
					auto& slot = (*slots)[(size_t)s];
					const float t = (float)s / (float)(Global::WtPlus::slots - 1);

					slot.data.resize(Global::WtPlus::waveResolution);
					slot.sampleCount = 32;

					for (int i = 0; i < Global::WtPlus::waveResolution; ++i)
					{
						const float sn = (float)std::sin(juce::MathConstants<double>::twoPi * i / Global::WtPlus::waveResolution);
						const float sq = sn >= 0.0f ? 0.9f : -0.9f;

						slot.data[(size_t)i] = sn * (1.0f - t) + sq * t;
					}
				}
			}
		}

		juce::Image image(juce::Image::ARGB, view.getWidth(), view.getHeight(), true);

		for (auto mode : { GuiWave3D::Mode::wavetable, GuiWave3D::Mode::waterfall, GuiWave3D::Mode::cycles })
		{
			view.setMode(mode);

			// 音を変えながら段を送る (高さと倍音が移っていく)
			for (int i = 0; i < GuiWave3D::historyRows; ++i)
			{
				const double hz = 220.0 + i * 2.0;
				auto w = sine(hz, rate, 8192, 0.7f * (1.0f - (float)i / GuiWave3D::historyRows) + 0.1f);
				const auto h = sine(hz * 3.0, rate, 8192, 0.3f * (float)i / GuiWave3D::historyRows);

				for (size_t k = 0; k < w.size(); ++k) w[k] += h[k];

				host.levelMeterFeed.push(w.data(), w.data(), (int)w.size(), rate);
				view.tick();
			}

			{
				juce::Graphics g(image);
				view.paintEntireComponent(g, true);
			}

			if (snapshotDir.isNotEmpty())
			{
				const auto file = juce::File(snapshotDir).getChildFile("wave3d_" + juce::String((int)mode) + ".png");
				file.deleteFile();
				juce::FileOutputStream out(file);
				juce::PNGImageFormat().writeImageToStream(image, out);
			}
		}
	}

	// 閉じれば書くのをやめてもらう
	CHECK_FALSE(host.levelMeterFeed.wave3d.load());

	editor.reset();
}

TEST_CASE("3D 波形表示: 生成過程プレビューのボタンの上に、窓を開け閉めするボタンを置く (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	juce::Component parent;
	GuiGenWave launcher(context);

	launcher.setup(parent);
	launcher.layout(0, 0, 240);

	CHECK(launcher.getHeight() == GuiGenWave::totalHeight);

	juce::TextButton* stageButton = nullptr;
	juce::TextButton* wave3dButton = nullptr;

	for (auto* child : launcher.getChildren())
	{
		if (auto* button = dynamic_cast<juce::TextButton*>(child))
		{
			if (button->getButtonText() == EditorGuiText::StageWave::open.get()) stageButton = button;
			if (button->getButtonText() == EditorGuiText::Wave3D::open.get()) wave3dButton = button;
		}
	}

	REQUIRE(stageButton != nullptr);
	REQUIRE(wave3dButton != nullptr);

	// 上が 3D 波形表示 (ダークグリーン)、下が生成過程プレビュー (ダークレッド)
	CHECK(stageButton->getY() >= wave3dButton->getBottom());
	CHECK(stageButton->getBottom() <= launcher.getHeight());
	CHECK(wave3dButton->findColour(juce::TextButton::buttonColourId) == GuiColor::GenWave::Wave3DOpenBg.get());
	CHECK(stageButton->findColour(juce::TextButton::buttonColourId) == GuiColor::GenWave::StageOpenBg.get());

	// 写しのボタン (3DV・過程) は parent に置き、ランプの右へ 4px 空けて左から並べる
	juce::TextButton* wave3dShort = nullptr;
	juce::TextButton* stageShort = nullptr;

	for (auto* child : parent.getChildren())
	{
		if (auto* button = dynamic_cast<juce::TextButton*>(child))
		{
			if (button->getButtonText() == "3DV") wave3dShort = button;
			if (button->getButtonText() == EditorGuiText::StageWave::openShort.get()) stageShort = button;
		}
	}

	REQUIRE(wave3dShort != nullptr);
	REQUIRE(stageShort != nullptr);

	launcher.layoutShortcuts(40, 100, 20);

	CHECK(wave3dShort->getX() == 44);
	CHECK(stageShort->getX() == wave3dShort->getRight() + GuiGenWave::shortcutGap);
	CHECK(stageShort->getY() == 100);
	CHECK(wave3dShort->getHeight() == 20);
	CHECK(wave3dShort->findColour(juce::TextButton::buttonColourId) == GuiColor::GenWave::Wave3DOpenBg.get());
	CHECK(stageShort->findColour(juce::TextButton::buttonColourId) == GuiColor::GenWave::StageOpenBg.get());

	// 写しを押しても同じ窓を開け閉めする
	wave3dShort->onClick();

	CHECK(launcher.isWave3DOpen());

	wave3dShort->onClick();

	CHECK_FALSE(launcher.isWave3DOpen());

	launcher.setWave3DOpen(true);

	CHECK(launcher.isWave3DOpen());
	CHECK(launcher.wave3D() != nullptr);
	CHECK(wave3dButton->getButtonText() == EditorGuiText::Wave3D::close.get());
	CHECK(host.levelMeterFeed.wave3d.load());

	launcher.setWave3DOpen(false);

	CHECK_FALSE(launcher.isWave3DOpen());
	CHECK(wave3dButton->getButtonText() == EditorGuiText::Wave3D::open.get());
	CHECK_FALSE(host.levelMeterFeed.wave3d.load());

	editor.reset();
}

TEST_CASE("3D 波形表示: 作った波形から、今から前へ 1/30 秒おきの段を作って覚えておく (4.5.0)")
{
	constexpr int points = 128;

	const auto wave = madeSine(440.0, 2.0, 440.0);
	const double step = wave.sampleRate / Wave3DRows::rowsPerSecond;

	Wave3DRowMaker maker;
	Wave3DRows rows;

	// 2D では段を作らない
	CHECK(rows.update(maker, wave, Wave3DStyle::flat, wave.size(), 1, points).empty());

	// 3D オシロ: 段は決めた数。1 周期は弾いた高さで切り、頭は波形の頭から数えた周期の
	// 切れ目 (2D の窓と同じ)。正弦波の初めの位相 (0.3) がそのまま頭に来て、段ごとに揺れない
	const auto& cycles = rows.update(maker, wave, Wave3DStyle::cycles, wave.size(), 1, points);

	REQUIRE((int)cycles.size() == Wave3DRows::rowCount);

	const float head = 0.8f * (float)std::sin(0.3);
	const float quarter = 0.8f * (float)std::cos(0.3);

	for (const auto& row : cycles)
	{
		REQUIRE((int)row.size() == points);
		CHECK(row[0] == doctest::Approx(head).epsilon(0.03));
		CHECK(row[points / 4] == doctest::Approx(quarter).epsilon(0.03));
		CHECK(row[points / 2] == doctest::Approx(-head).epsilon(0.03));
	}

	// 「表示周期」の数だけ周期を並べる (2 周期なら 1/8 で 4 分の 1 周期)
	const auto& two = rows.update(maker, wave, Wave3DStyle::cycles, wave.size(), 2, points);

	REQUIRE(!two.empty());
	CHECK(two.front()[points / 8] == doctest::Approx(quarter).epsilon(0.03));
	CHECK(two.front()[points / 2] == doctest::Approx(head).epsilon(0.03));

	// 頭から少ししか進んでいなければ、段は進んだぶんだけ
	CHECK(rows.update(maker, wave, Wave3DStyle::cycles, (size_t)(step * 2.5), 1, points).size() == 3);

	// 高さの分からない音 (RHYTHM) は推定し、上がりのゼロ交差から切り出す
	const auto unknown = madeSine(440.0, 2.0, 0.0);
	Wave3DRows guessed;
	const auto& guessedRows = guessed.update(maker, unknown, Wave3DStyle::cycles, unknown.size(), 1, points);

	REQUIRE(!guessedRows.empty());
	CHECK(guessedRows.front()[0] == doctest::Approx(0.0f).epsilon(0.05));
	CHECK(guessedRows.front()[points / 4] == doctest::Approx(0.8f).epsilon(0.03));

	// ウォーターフォール: 山は 440Hz の位置。軸の上は持っている音の上限 (8kHz)
	const auto& spectrum = rows.update(maker, wave, Wave3DStyle::waterfall, wave.size(), 1, points);

	REQUIRE((int)spectrum.size() == Wave3DRows::rowCount);

	const auto& front = spectrum.front();
	const int peak = (int)(std::max_element(front.begin(), front.end()) - front.begin());
	const double expected = Wave3DMath::frequencyToPosition(440.0, wave.sampleRate * 0.5) * points;

	CHECK(std::abs(peak - expected) <= 2.0);
	CHECK(front[(size_t)peak] > 0.9f);

	// 覚えた段は同じ時刻なら作り直さず、同じものを返す
	const auto before = spectrum;

	CHECK(rows.update(maker, wave, Wave3DStyle::waterfall, wave.size(), 1, points) == before);

	// 捨てても作り直せば同じ
	rows.clear();

	CHECK(rows.rows().empty());
	CHECK(rows.update(maker, wave, Wave3DStyle::waterfall, wave.size(), 1, points) == before);

	// 描いた絵は作り置きし、段が送られるまでは作り直さない
	juce::Image image(juce::Image::ARGB, 220, 140, true);
	juce::Graphics g(image);
	const auto area = image.getBounds();
	const auto draw = [&] { rows.paint(g, area, 0, Wave3DStyle::waterfall, 1.0f, juce::Colours::green, juce::Colours::grey, juce::Colours::white); };

	draw();
	CHECK(rows.renderCount() == 1);

	// 同じ段のうち (1/30 秒より細かく進めても) は貼るだけ
	const auto revision = rows.revision();

	rows.update(maker, wave, Wave3DStyle::waterfall, wave.size() - 10, 1, points);
	draw();
	CHECK(rows.revision() == revision);
	CHECK(rows.renderCount() == 1);

	// 段が送られたら作り直す
	rows.update(maker, wave, Wave3DStyle::waterfall, (size_t)((double)wave.size() - step * 2.0), 1, points);
	draw();
	CHECK(rows.revision() != revision);
	CHECK(rows.renderCount() == 2);

	// 倍率・色が変わっても作り直す
	rows.paint(g, area, 0, Wave3DStyle::waterfall, 2.0f, juce::Colours::green, juce::Colours::grey, juce::Colours::white);
	CHECK(rows.renderCount() == 3);
}

TEST_CASE("3D 波形表示: 線形の周波数の列は 0Hz〜上限を等間隔に並べ、倍音が等間隔の位置に立つ (4.5.0)")
{
	constexpr double rate = 16000.0;
	constexpr int fftSize = 2048;
	constexpr int columns = 129;
	constexpr double topHz = 1600.0;

	std::vector<float> magnitudes(fftSize / 2, 0.0f);

	// 200Hz (0dB) と 600Hz (-20dB)
	magnitudes[(size_t)std::lround(200.0 * fftSize / rate)] = 1.0f;
	magnitudes[(size_t)std::lround(600.0 * fftSize / rate)] = 0.1f;

	const auto row = Wave3DMath::spectrumRowLinear(magnitudes.data(), (int)magnitudes.size(), rate, fftSize, columns, topHz);

	REQUIRE(row.size() == (size_t)columns);

	// 列 c は topHz × c / (columns - 1)。200Hz は 1/8、600Hz は 3/8 のところ
	const auto column = [&](double hz) { return (size_t)std::lround(hz / topHz * (columns - 1)); };

	CHECK(row[column(200.0)] == doctest::Approx(1.0f).epsilon(0.01));
	CHECK(Wave3DMath::levelToDb(row[column(600.0)]) == doctest::Approx(-20.0f).epsilon(0.02));
	CHECK(row[column(400.0)] == 0.0f);

	// 対数の軸の逆
	CHECK(Wave3DMath::positionToFrequency(Wave3DMath::frequencyToPosition(1000.0)) == doctest::Approx(1000.0).epsilon(0.001));
}

TEST_CASE("3D 波形表示: 3D オシロ (周波数) は基音の何倍かまでを線形に並べ、表示周期で何倍までかが変わる (4.5.0)")
{
	constexpr int points = 129;

	// 220Hz と、その 3 倍 (660Hz) を半分の大きさで
	auto wave = madeSine(220.0, 1.0, 220.0);
	const auto third = sine(660.0, wave.sampleRate, (int)wave.size(), 0.4f);

	for (size_t i = 0; i < wave.size(); ++i) wave.left[i] = wave.right[i] = wave.left[i] + third[i];

	CHECK(Wave3DRows::harmonicsFor(1) == 8);
	CHECK(Wave3DRows::harmonicsFor(2) == 16);
	CHECK(Wave3DRows::harmonicsFor(5) == 32);
	CHECK(Wave3DRows::harmonicsFor(10) == 64);

	// 右端は基音の 8 倍。持っている音の上限を超えるなら、その上限
	CHECK(Wave3DRowMaker::harmonicTopHz(wave, 8) == doctest::Approx(1760.0));
	CHECK(Wave3DRowMaker::harmonicTopHz(wave, 64) == doctest::Approx(wave.sampleRate * 0.5));

	// 高さの無い音は上限まで
	auto unknown = wave;
	unknown.noteHz = 0.0;
	CHECK(Wave3DRowMaker::harmonicTopHz(unknown, 8) == doctest::Approx(wave.sampleRate * 0.5));

	Wave3DRowMaker maker;
	Wave3DRows rows;

	const auto& front = rows.update(maker, wave, Wave3DStyle::harmonics, wave.size(), 1, points);

	REQUIRE((int)front.size() == Wave3DRows::rowCount);

	const auto& row = front.front();

	REQUIRE((int)row.size() == points);

	// 1 倍は 1/8、3 倍は 3/8 のところに立ち、2 倍 (2/8) は低い
	const auto at = [&](double multiple) { return row[(size_t)std::lround(multiple / 8.0 * (points - 1))]; };

	CHECK(at(1.0) > at(2.0) + 0.3f);
	CHECK(at(3.0) > at(2.0) + 0.3f);
	CHECK(at(1.0) > at(3.0));

	// 表示周期を変えれば、何倍までかが変わり、作り直す (16 倍なら 1 倍は 1/16)
	const auto& wide = rows.update(maker, wave, Wave3DStyle::harmonics, wave.size(), 2, points);

	REQUIRE(!wide.empty());
	CHECK(wide.front()[(size_t)std::lround(1.0 / 16.0 * (points - 1))] > wide.front()[(size_t)std::lround(1.5 / 16.0 * (points - 1))] + 0.3f);

	// 3D オシロ (周波数) だけ別の色で描く
	CHECK(wave3DPreviewLine(Wave3DStyle::harmonics) == GuiColor::Wave3D::PreviewFrequencyLine.get());
	CHECK(wave3DPreviewLine(Wave3DStyle::waterfall) == GuiColor::Wave3D::PreviewLine.get());
}

TEST_CASE("3D 波形表示: 枠の中の 3D は、線の上の点からその段の横の位置と値を読める (4.5.0)")
{
	constexpr int points = 128;

	const auto wave = madeSine(440.0, 2.0, 440.0);

	Wave3DRowMaker maker;
	Wave3DRows rows;

	const juce::Rectangle<int> area(10, 20, 400, 200);
	constexpr int topInset = 12;

	for (const auto style : { Wave3DStyle::waterfall, Wave3DStyle::cycles, Wave3DStyle::harmonics })
	{
		INFO("style: ", (int)style);

		const auto& made = rows.update(maker, wave, style, wave.size(), 1, points);

		REQUIRE(!made.empty());

		const bool bipolar = Wave3DRows::isBipolar(style);
		const float zoom = bipolar ? 2.0f : 1.0f;
		const auto frame = Wave3DPaint::makeCompactFrame(area.toFloat().reduced(3.0f).withTrimmedTop((float)topInset), bipolar);

		// 手前の段の、横 1/4 のところ
		const auto& row = made.front();
		const float position = 32.0f / (float)(points - 1);
		const float value = row[32];
		const auto onLine = frame.at(0.0f, position, value * (bipolar ? zoom : 1.0f));

		float gotPosition = -1.0f;
		float gotValue = -1.0f;

		REQUIRE(rows.hitTest(area, topInset, style, zoom, onLine, gotPosition, gotValue));
		CHECK(gotPosition == doctest::Approx(position).epsilon(0.01));
		CHECK(gotValue == doctest::Approx(value).epsilon(0.01));

		// 線から離れたところ (面の左上の外) では拾わない
		CHECK_FALSE(rows.hitTest(area, topInset, style, zoom, { (float)area.getX() + 1.0f, (float)area.getY() + 1.0f }, gotPosition, gotValue));
	}

	// 2D では拾わない (段が無い)
	rows.update(maker, wave, Wave3DStyle::flat, wave.size(), 1, points);

	float p = 0.0f, v = 0.0f;
	CHECK_FALSE(rows.hitTest(area, topInset, Wave3DStyle::flat, 1.0f, area.getCentre().toFloat(), p, v));
}

TEST_CASE("3D 波形表示: タイマーが揺れても段は 1/30 秒おきに並び、時間の目盛りは動かない (4.5.0)")
{
	// 目盛りの位置は決まった値 (30 段 / 秒)
	static_assert(GuiWave3D::tickDepth(0.0) == 0.0f);
	CHECK(GuiWave3D::tickDepth(1.0) == doctest::Approx((double)GuiWave3D::framesPerSecond / (GuiWave3D::historyRows - 1)));

	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	{
		GuiWave3D view(context);

		constexpr double stepMs = 1000.0 / (double)GuiWave3D::framesPerSecond;

		juce::Random random(1234);
		double now = 1000.0;
		int sent = view.advance(now);

		CHECK(sent == 1);

		// 間隔が 33ms ± 12ms で揺れても、送った段の数は経った時間どおり (ずれは半段まで)
		for (int i = 0; i < 300; ++i)
		{
			now += 33.0 + (random.nextDouble() - 0.5) * 24.0;
			sent += view.advance(now);

			CHECK(std::abs((double)(sent - 1) - (now - 1000.0) / stepMs) <= 0.5 + 1.0e-6);
		}

		// 早すぎれば送らず、遅れれば抜けたぶんも埋める。長く止まっても画面に入るぶんまで
		view.setMode(GuiWave3D::Mode::cycles);
		CHECK(view.advance(5000.0) == 1);
		CHECK(view.advance(5005.0) == 0);
		CHECK(view.advance(5000.0 + stepMs * 3.0) == 3);
		CHECK(view.rows().size() == 4);

		// 段は 48 でも、音から計算するのは残っている音のぶんだけ (遅れるほど重くならないように)
		const int analysed = view.analysedRows();

		CHECK(view.advance(90000.0) == GuiWave3D::historyRows);
		CHECK(view.analysedRows() - analysed <= 4);
		CHECK(view.advance(90000.0 + stepMs) == 1);

		// 止めたまま絵を変えても、軸だけにならずに段が来る
		juce::TextButton* pause = nullptr;

		for (auto* child : view.getChildren())
			if (auto* b = dynamic_cast<juce::TextButton*>(child); b != nullptr && b->getButtonText() == EditorGuiText::Wave3D::pause.get()) pause = b;

		REQUIRE(pause != nullptr);

		for (const auto mode : { GuiWave3D::Mode::waterfall, GuiWave3D::Mode::cycles })
		{
			pause->onClick();
			CHECK(view.isPaused());
			CHECK(view.advance(95000.0) == 0);

			view.setMode(mode);
			CHECK_FALSE(view.isPaused());
			CHECK(view.advance(96000.0) == 1);
			CHECK(view.rows().size() == 1);
		}
	}

	editor.reset();
}

TEST_CASE("3D 波形表示: 縦の倍率はつまみとホイールで変え、設定に残る。縦軸は前の 1.5 倍の高さ (4.5.0)")
{
	// 開いたときの大きさで、前 (高さ 600 の窓) の 1.5 倍。奥へのずらしは前と同じ
	constexpr float plotHeight = (float)(GuiWave3D::contentHeight - 140);
	constexpr float oldPlotHeight = 600.0f - 112.0f;
	const juce::Rectangle<float> plot(0.0f, 0.0f, 746.0f, plotHeight);

	CHECK(Wave3DPaint::makeFrame(plot, false).rowHeight == doctest::Approx(oldPlotHeight * 0.45f * 1.5f).epsilon(0.01));
	CHECK(Wave3DPaint::makeFrame(plot, true).rowHeight == doctest::Approx(oldPlotHeight * 0.4f * 1.5f).epsilon(0.01));
	CHECK(Wave3DPaint::makeFrame(plot, false).depthDy == doctest::Approx(oldPlotHeight * 0.5f).epsilon(0.01));

	// いちばん奥の段も面からはみ出さない
	CHECK(Wave3DPaint::makeFrame(plot, false).at(1.0f, 0.0f, 1.0f).y >= 0.0f);
	CHECK(Wave3DPaint::makeFrame(plot, true).at(1.0f, 0.0f, 1.0f).y >= 0.0f);

	// 振幅は枠で切り、レベルは床から上へ伸ばす
	CHECK(GuiWave3D::zoomedValue(0.25f, 2.0f, true) == doctest::Approx(0.5f));
	CHECK(GuiWave3D::zoomedValue(-0.8f, 2.0f, true) == doctest::Approx(-1.0f));
	CHECK(GuiWave3D::zoomedValue(0.8f, 2.0f, false) == doctest::Approx(1.6f));

	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	CHECK(host.wave3dZoom == 1.0f);

	{
		GuiWave3D view(context);

		std::vector<GuiZoomSlider*> sliders;

		findAllInto<GuiZoomSlider>(view, [](GuiZoomSlider&) { return true; }, sliders);

		REQUIRE(sliders.size() == 1);

		// いちばん狭い窓でも、つまみが使える幅で収まる
		view.setSize(GuiWave3D::minWidth, GuiWave3D::minHeight);
		CHECK(sliders[0]->getWidth() >= 100);
		CHECK(sliders[0]->getRight() <= view.getWidth());

		// ナッジはつまみの右に重ならずに並び、いちばん狭い窓でも収まる
		std::vector<GuiTextButton*> nudges;

		findAllInto<GuiTextButton>(view, [](GuiTextButton&) { return true; }, nudges);

		REQUIRE((int)nudges.size() == GuiWave3D::zoomNudgeCount);
		CHECK(nudges.front()->getX() >= sliders[0]->getRight());
		CHECK(nudges.back()->getRight() <= view.getWidth());

		for (size_t i = 1; i < nudges.size(); ++i) CHECK(nudges[i]->getX() >= nudges[i - 1]->getRight());

		// 押すと倍率・つまみ・設定がそろって変わる。増減は 0.1 の刻みで、端で止まる
		const auto press = [&](const juce::String& title) {
			for (auto* n : nudges) if (n->getButtonText() == title) n->onClick();

			CHECK(sliders[0]->getValue() == doctest::Approx(host.wave3dZoom).epsilon(0.001));

			return host.wave3dZoom;
		};

		CHECK(press("x4.0") == doctest::Approx(4.0f));
		CHECK(press("x1.0") == doctest::Approx(1.0f));
		CHECK(press("+0.1") == doctest::Approx(1.1f));
		view.setZoom(1.23f);
		CHECK(press("-0.1") == doctest::Approx(1.1f));
		CHECK(press("x0.1") == doctest::Approx(0.1f));
		CHECK(press("-0.1") == doctest::Approx(0.1f));
		CHECK(press("x16") == doctest::Approx(16.0f));
		CHECK(press("+0.1") == doctest::Approx(16.0f));

		view.setSize(GuiWave3D::contentWidth, GuiWave3D::contentHeight);

		sliders[0]->setValue(2.0, juce::sendNotificationSync);
		CHECK(host.wave3dZoom == doctest::Approx(2.0f));

		// 絵の上のホイールで変わり、操作の段の上では変わらない
		const auto wheelAt = [&](juce::Point<float> p, float delta) {
			const auto now = juce::Time::getCurrentTime();
			juce::MouseWheelDetails wheel{};

			wheel.deltaY = delta;
			view.mouseWheelMove(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), p, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
				&view, &view, now, p, now, 0, false), wheel);
		};

		wheelAt({ 400.0f, 300.0f }, 0.5f);
		CHECK(host.wave3dZoom == doctest::Approx(4.0f));
		CHECK(sliders[0]->getValue() == doctest::Approx(4.0));

		wheelAt({ 400.0f, 10.0f }, 0.5f);
		CHECK(host.wave3dZoom == doctest::Approx(4.0f));

		wheelAt({ 400.0f, 300.0f }, 10.0f);
		CHECK(host.wave3dZoom == doctest::Approx(16.0f));

		// 倍率を変えて描いても落ちない。見た目は環境変数で PNG に書き出す
		constexpr double rate = 48000.0;
		const auto wave = sine(440.0, rate, 8192, 0.2f);

		for (auto mode : { GuiWave3D::Mode::waterfall, GuiWave3D::Mode::cycles })
		{
			view.setMode(mode);

			for (int i = 0; i < GuiWave3D::historyRows; ++i)
			{
				host.levelMeterFeed.push(wave.data(), wave.data(), (int)wave.size(), rate);
				view.tick();
			}

			for (const float zoom : { 0.5f, 1.0f, 1.5f, 4.0f })
			{
				view.setZoom(zoom);

				juce::Image image(juce::Image::ARGB, view.getWidth(), view.getHeight(), true);

				{
					juce::Graphics g(image);
					view.paintEntireComponent(g, true);
				}

				writeSnapshot(image, "wave3d_zoom_" + juce::String((int)mode) + "_" + juce::String(zoom, 1) + ".png");
			}
		}
	}

	// 開き直しても、選んだ倍率のまま
	{
		GuiWave3D reopened(context);

		CHECK(reopened.zoom() == doctest::Approx(4.0f));
	}

	editor.reset();
}

TEST_CASE("3D 波形表示: 音の輪は、最新から少し前で終わる音も読める (4.5.0)")
{
	auto feed = std::make_unique<LevelMeterFeed>();

	feed->wave3d.store(true);

	std::vector<float> ramp(10000);

	for (size_t i = 0; i < ramp.size(); ++i) ramp[i] = (float)i;

	feed->push(ramp.data(), ramp.data(), (int)ramp.size(), 48000.0);

	std::array<float, 4> got{};

	feed->copyLatest(got.data(), 4);
	CHECK(got[3] == 9999.0f);

	feed->copyLatest(got.data(), 4, 1600);
	CHECK(got[0] == 8396.0f);
	CHECK(got[3] == 8399.0f);

	// 輪に残っているいちばん古いところで止まる
	feed->copyLatest(got.data(), 4, 100000);
	CHECK(got[0] == (float)(10000 - LevelMeterFeed::ringSize));
}

TEST_CASE("3D 波形表示: 2D (周波数) は今の音の倍音を等間隔に並べ、線の上から値を読める (4.5.0)")
{
	// L は 220Hz、R は 440Hz (基音は 220Hz)
	auto wave = madeSine(220.0, 1.0, 220.0);

	wave.right = sine(440.0, wave.sampleRate, (int)wave.size());

	Wave3DRowMaker maker;

	constexpr int columns = 201;

	const auto left = maker.harmonics(wave, (double)wave.size(), 8, columns, 0);
	const auto right = maker.harmonics(wave, (double)wave.size(), 8, columns, 2);

	REQUIRE((int)left.size() == columns);

	// 1 倍は 1/8、2 倍は 2/8 のところ
	CHECK(std::max_element(left.begin(), left.end()) - left.begin() == doctest::Approx(25).epsilon(0.05));
	CHECK(std::max_element(right.begin(), right.end()) - right.begin() == doctest::Approx(50).epsilon(0.05));

	const juce::Rectangle<int> area(10, 20, columns, 100);

	float y = 0.0f;
	float value = 0.0f;

	REQUIRE(flatSpectrumAt(area, left, 35.0f, y, value));
	CHECK(value == doctest::Approx(left[25]));
	CHECK(y == doctest::Approx(120.0f - left[25] * 100.0f));
	CHECK_FALSE(flatSpectrumAt(area, left, 9.0f, y, value));

	// 段は並べない
	Wave3DRows rows;

	CHECK(rows.update(maker, wave, Wave3DStyle::flatHarmonics, wave.size(), 1, 128).empty());
}

TEST_CASE("生成過程プレビュー: FPS の右の「描画」で枠を 2D・ウォーターフォール・3D オシロに描き替える (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	host.stageAutoGenerate = false;

	// 既定は 2D (これまでどおり)
	CHECK(host.stageDrawStyle == 0);

	processor->prepareToPlay(48000.0, 512);

	host.stageBpm = 240.0f;
	host.stageBars = 1;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	GuiStageWave stage(context);

	auto boxes = drawStyleBoxes(stage);

	REQUIRE(boxes.size() == 1);

	auto& box = *boxes[0];

	CHECK(box.getText() == EditorGuiText::Wave3D::styleFlatAmplitude.get());

	// FPS の右、同じ段
	std::vector<juce::ComboBox*> fps;

	findAllInto<juce::ComboBox>(stage, [](juce::ComboBox& b) { return b.getNumItems() == 5 && b.getItemText(0) == "15" && b.getItemText(4) == "240"; }, fps);

	REQUIRE(fps.size() == 1);
	CHECK(box.getY() == fps[0]->getY());
	CHECK(box.getX() > fps[0]->getRight());
	CHECK(box.getRight() <= stage.controlsWidth());

	// 作ってから、3 つとも描く
	auto job = StageWaveRender::prepare(host, stage.currentOptions());

	REQUIRE(job != nullptr);

	const auto result = StageWaveRender::run(*job);

	REQUIRE_FALSE(result.isEmpty());

	stage.finishGenerate(result);

	// 再生で描き直すのは再生の段から下だけ (操作の段・コンボボックスは描き直さない)
	CHECK_FALSE(stage.playbackArea().intersects(box.getBounds()));
	CHECK_FALSE(stage.playbackArea().intersects(fps[0]->getBounds()));
	CHECK(stage.playbackArea().getBottom() == stage.getHeight());

	const juce::String names[] = { "stage_2d.png", "stage_waterfall.png", "stage_cycles.png", "stage_frequency.png", "stage_2d_frequency.png" };

	static_assert(std::size(names) == wave3DStyleCount);

	// 「3D オシロ (周波数)」がきれいに収まる幅
	CHECK(box.getWidth() >= juce::GlyphArrangement::getStringWidthInt(box.getLookAndFeel().getComboBoxFont(box),
		EditorGuiText::Wave3D::styleCyclesFrequency.get()) + 30);

	for (int id = 1; id <= wave3DStyleCount; ++id)
	{
		box.setSelectedId(id, juce::sendNotificationSync);

		CHECK(host.stageDrawStyle == id - 1);

		juce::Image image(juce::Image::ARGB, stage.getWidth(), stage.getHeight(), true);

		// 描く時間 (1 回目は全部の枠の絵を作る。2 回目からは段が送られた枠だけ)
		double firstMs = 0.0;
		double laterMs = 0.0;
		constexpr int repeats = 30;

		for (int r = 0; r <= repeats; ++r)
		{
			const double t0 = juce::Time::getMillisecondCounterHiRes();

			{
				juce::Graphics g(image);
				stage.paintEntireComponent(g, true);
			}

			const double ms = juce::Time::getMillisecondCounterHiRes() - t0;

			if (r == 0) firstMs = ms;
			else laterMs += ms / repeats;
		}

		MESSAGE("style " << id - 1 << ": first " << firstMs << " ms, later " << laterMs << " ms");

		writeSnapshot(image, names[id - 1]);
	}

	// 線の上にカーソルを置くと値の札が出る。周波数の描き方は周波数とレベル、ほかは振幅 (4.5.0)。
	// 第 1 段の左から 2 枠目の真ん中を縦になぞる (FM の OP2 か、ほかの音源なら第 3 段も含めて)
	{
		// 頭のコマで止めて調べる。再生したままだと、なぞるあいだに絵が動き、混んでいるときに線を逃す
		host.stageAutoPlay = false;
		stage.finishGenerate(result);
		REQUIRE(stage.isPlayerPaused());

		const int x = GuiStageWave::margin + stage.currentViewWidth() + GuiStageWave::viewGap + stage.currentViewWidth() / 2;
		const int fromY = stage.playbackArea().getY();
		const int toY = stage.getHeight();

		box.setSelectedId(4, juce::sendNotificationSync);

		const auto frequency = hoverTexts(stage, x, fromY, toY);

		REQUIRE_FALSE(frequency.empty());
		CHECK(frequency.front().contains(EditorGuiText::Wave3D::hoverFrequency.get()));
		CHECK(frequency.front().contains("dB"));
		CHECK(frequency.front().contains("Hz"));

		box.setSelectedId((int)Wave3DStyle::flatHarmonics + 1, juce::sendNotificationSync);

		const auto flatFrequency = hoverTexts(stage, x, fromY, toY);

		REQUIRE_FALSE(flatFrequency.empty());
		CHECK(flatFrequency.front().contains("Hz"));
		CHECK(flatFrequency.front().contains(EditorGuiText::Wave3D::hoverLevel.get()));

		box.setSelectedId(1, juce::sendNotificationSync);

		const auto amplitude = hoverTexts(stage, x, fromY, toY);

		REQUIRE_FALSE(amplitude.empty());
		CHECK(amplitude.front().contains(EditorGuiText::Wave3D::hoverAmplitude.get()));
		CHECK_FALSE(amplitude.front().contains("Hz"));

		// 窓の外へ出れば消える
		stage.mouseExit(juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), {}, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
			&stage, &stage, juce::Time::getCurrentTime(), {}, juce::Time::getCurrentTime(), 0, false));

		juce::Image image(juce::Image::ARGB, stage.getWidth(), stage.getHeight(), true);
		juce::Graphics g(image);
		stage.paintEntireComponent(g, true);

		CHECK(stage.hoverText().isEmpty());

		host.stageAutoPlay = true;
		stage.finishGenerate(result);
		box.setSelectedId(4, juce::sendNotificationSync);
	}

	// 選んだものは設定ファイルへ保存する値に入り、次に開いたときに映る
	GuiStageWave reopened(context);

	auto again = drawStyleBoxes(reopened);

	REQUIRE(again.size() == 1);
	CHECK(again[0]->getText() == EditorGuiText::Wave3D::styleCyclesFrequency.get());

	editor.reset();
}

TEST_CASE("ファイルブラウザー: 作り方・見せ方の行の右端に「描画」があり、既定は 2D (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	juce::TemporaryFile tempDir;
	const auto root = tempDir.getFile();

	root.createDirectory();
	root.getChildFile("tone.param.opna.json").replaceWithText("{}");

	CHECK(host.browserDrawStyle == 0);

	GuiParamBrowser browser(context);
	GuiParamBrowser::Request request;

	request.root = root;
	host.browserAutoGenerate = false;

	browser.open(*editor, request);

	auto boxes = drawStyleBoxes(browser);

	REQUIRE(boxes.size() == 1);

	std::vector<juce::ComboBox*> fps;

	findAllInto<juce::ComboBox>(browser, [](juce::ComboBox& b) { return b.getNumItems() == 5 && b.getItemText(0) == "15" && b.getItemText(4) == "240"; }, fps);

	REQUIRE(fps.size() == 1);

	CHECK(boxes[0]->getText() == EditorGuiText::Wave3D::styleFlatAmplitude.get());
	CHECK(boxes[0]->getY() == fps[0]->getY());
	CHECK(boxes[0]->getX() > fps[0]->getRight());

	// 画面に収まり、つぶれていない
	CHECK(boxes[0]->getWidth() >= 100);
	CHECK(boxes[0]->getRight() <= browser.getWidth());

	boxes[0]->setSelectedId(2, juce::sendNotificationSync);

	CHECK(host.browserDrawStyle == 1);

	browser.close();

	root.deleteRecursively();

	editor.reset();
}

TEST_CASE("ファイルブラウザー: 行の高さを 5 つの選択肢か数値で変え、変わるのは波形の枠の高さだけ (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	juce::TemporaryFile tempDir;
	const auto root = tempDir.getFile();

	root.createDirectory();
	root.getChildFile("tone.param.opna.json").replaceWithText("{}");

	// 既定は「中」= 4.4 までの高さ (波形の枠 54)
	CHECK(host.browserRowHeight == GuiParamBrowser::rowHeightMedium);

	GuiParamBrowser browser(context);
	GuiParamBrowser::Request request;

	request.root = root;
	host.browserAutoGenerate = false;

	browser.open(*editor, request);

	CHECK(browser.rowHeight() == GuiParamBrowser::rowHeightMedium);
	CHECK(browser.previewHeight() == 54);

	std::vector<juce::ComboBox*> boxes;

	findAllInto<juce::ComboBox>(browser, [](juce::ComboBox& b) {
		return b.getNumItems() == 5 && b.getItemText(0) == EditorGuiText::ParamBrowser::rowHeightNames[0].get()
			&& b.getItemText(4) == EditorGuiText::ParamBrowser::rowHeightNames[4].get();
	}, boxes);

	REQUIRE(boxes.size() == 1);

	auto& box = *boxes[0];

	std::vector<juce::Slider*> sliders;

	findAllInto<juce::Slider>(browser, [](juce::Slider& s) {
		return s.getMinimum() == GuiParamBrowser::rowHeightMin && s.getMaximum() == GuiParamBrowser::rowHeightMax;
	}, sliders);

	REQUIRE(sliders.size() == 1);

	auto& slider = *sliders[0];

	CHECK(box.getText() == EditorGuiText::ParamBrowser::rowHeightNames[2].get());
	CHECK(slider.getValue() == GuiParamBrowser::rowHeightMedium);

	// 画面に収まり、数値は選択肢の右
	CHECK(slider.getX() > box.getRight());
	CHECK(slider.getRight() <= browser.getWidth());

	// 「広+」を選ぶと数値も変わり、波形の枠だけが伸びる
	box.setSelectedId(5, juce::sendNotificationSync);

	CHECK(host.browserRowHeight == GuiParamBrowser::rowHeightChoices[4]);
	CHECK(slider.getValue() == GuiParamBrowser::rowHeightChoices[4]);
	CHECK(browser.rowHeight() - browser.previewHeight() == GuiParamBrowser::rowChrome);
	CHECK(browser.previewHeight() == 144);

	// 数値を入れると、選択肢に無い高さでは選択肢が空になる
	slider.setValue(100.0, juce::sendNotificationSync);

	CHECK(host.browserRowHeight == 100);
	CHECK(browser.previewHeight() == 100 - GuiParamBrowser::rowChrome);
	CHECK(box.getSelectedId() == 0);

	// 範囲の外は丸める
	browser.setRowHeight(1);

	CHECK(browser.rowHeight() == GuiParamBrowser::rowHeightMin);
	CHECK(box.getSelectedId() == 1);

	browser.close();

	root.deleteRecursively();

	editor.reset();
}

TEST_CASE("3D 波形表示: 絵は「表示」のコンボボックスで選び、並べる音源の無いプラグインではウェーブテーブルを選べない (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	GuiWave3D view(context);

	view.setSize(GuiWave3D::contentWidth, GuiWave3D::contentHeight);

	std::vector<juce::ComboBox*> boxes;

	findAllInto<juce::ComboBox>(view, [](juce::ComboBox& b) {
		return b.getNumItems() == 3 && b.getItemText(1) == EditorGuiText::Wave3D::modeWaterfall.get()
			&& b.getItemText(2) == EditorGuiText::Wave3D::modeCycles.get();
	}, boxes);

	REQUIRE(boxes.size() == 1);

	auto& box = *boxes[0];

	// 3 つのボタンは無くなった
	std::vector<juce::TextButton*> modeButtons;

	findAllInto<juce::TextButton>(view, [](juce::TextButton& b) { return b.getButtonText() == EditorGuiText::Wave3D::modeWaterfall.get(); }, modeButtons);

	CHECK(modeButtons.empty());

	// 既定はウォーターフォール。選ぶと絵が変わる
	CHECK(box.getSelectedId() == (int)GuiWave3D::Mode::waterfall + 1);

	box.setSelectedId((int)GuiWave3D::Mode::cycles + 1, juce::sendNotificationSync);

	CHECK(view.mode() == GuiWave3D::Mode::cycles);

	// ウェーブテーブルは、並べる音源 (WT+・WT / WT2 の変調波形・ADPCM+) を 1 つでも持つプラグインだけ選べる
	GuiWave3DTable table(context);

	const bool hasWt = table.anyAvailable();

	CHECK(box.isItemEnabled((int)GuiWave3D::Mode::wavetable + 1) == hasWt);
	CHECK(view.hasWavetable() == hasWt);

	// 持つかどうかは、その音源を持つかどうかで決まる
	CHECK(table.available(Wave3DTable::Source::wtPlus) == (host.wtPlusWaveSlotsForView() != nullptr));
	CHECK(table.available(Wave3DTable::Source::wtPitchMod) == (host.apvts.getParameter(WtPrKey::prefix + CPK::WtMod::waveSlot) != nullptr));

	double rate = 0.0;

	CHECK(table.available(Wave3DTable::Source::adpcmPlus) == (host.adpcmPlusSampleForView(0, rate) != nullptr));

	view.setMode(GuiWave3D::Mode::waterfall);

	CHECK(box.getSelectedId() == (int)GuiWave3D::Mode::waterfall + 1);

	// ウェーブテーブルを選んでいるあいだだけ、右に「対象」を出す。無い音源は選べない
	std::vector<juce::ComboBox*> sources;

	findAllInto<juce::ComboBox>(view, [](juce::ComboBox& b) {
		return b.getNumItems() == Wave3DTable::sourceCount && b.getItemText(0) == "WT+";
	}, sources);

	REQUIRE(sources.size() == 1);

	auto& sourceBox = *sources[0];

	CHECK_FALSE(sourceBox.isVisible());
	CHECK(sourceBox.getX() >= box.getRight());

	for (int i = 0; i < Wave3DTable::sourceCount; ++i)
	{
		CAPTURE(i);
		CHECK(sourceBox.isItemEnabled(i + 1) == table.available((Wave3DTable::Source)i));
	}

	if (hasWt)
	{
		view.setMode(GuiWave3D::Mode::wavetable);

		CHECK(sourceBox.isVisible());

		// 最初は選べるうちの先頭
		CHECK(view.source() == table.firstAvailable());
		CHECK(sourceBox.getSelectedId() == (int)table.firstAvailable() + 1);

		view.setMode(GuiWave3D::Mode::cycles);

		CHECK_FALSE(sourceBox.isVisible());
	}

	editor.reset();
}

TEST_CASE("3D 波形表示: ウェーブテーブルは WT の変調波形のスロットを並べ、鳴らしているスロットを示す (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);
	GuiWave3DTable table(context);

	for (auto source : { Wave3DTable::Source::wtPitchMod, Wave3DTable::Source::wtAmpMod })
	{
		if (!table.available(source)) continue;

		const bool amp = source == Wave3DTable::Source::wtAmpMod;
		const juce::String key = WtPrKey::prefix + (amp ? CPK::WtAmpMod::waveStoreSuffix : juce::String());
		const juce::String slotParam = WtPrKey::prefix + (amp ? CPK::WtAmpMod::waveSlot : CPK::WtMod::waveSlot);

		// 3 番目のスロットに 1 周期の正弦を入れ、それを鳴らすことにする
		auto& slot = host.modWaveSlots[key][2];

		for (int i = 0; i < Global::WtMod::waveSize; ++i)
			slot.data[(size_t)i] = (float)std::sin(juce::MathConstants<double>::twoPi * i / Global::WtMod::waveSize);

		slot.hasData = true;

		auto* param = host.apvts.getParameter(slotParam);

		REQUIRE(param != nullptr);

		param->setValueNotifyingHost(param->convertTo0to1(2.0f));

		const auto& slots = table.collect(source, GuiWave3D::cyclePoints);

		CAPTURE(Wave3DTable::name(source));
		REQUIRE((int)slots.rows.size() == Global::WtMod::slots);
		CHECK(slots.current == 2);
		CHECK(slots.rows[0].empty());
		REQUIRE((int)slots.rows[2].size() == GuiWave3D::cyclePoints);

		// 1/4 周期で山
		CHECK(slots.rows[2][(size_t)GuiWave3D::cyclePoints / 4] == doctest::Approx(1.0f).epsilon(0.05));
	}

	editor.reset();
}

TEST_CASE("3D 波形表示: ウェーブテーブルは ADPCM+ のスロットを、音色モードの表か区間を間引いた 1 周期で並べる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);
	GuiWave3DTable table(context);

	if (!table.available(Wave3DTable::Source::adpcmPlus)) return;

	// 1 番目のスロットに 440Hz の正弦波 (1 秒)
	const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Wave3DTableTest");

	dir.createDirectory();

	const auto file = dir.getChildFile("sine440.wav");

	{
		constexpr int rate = 44100;
		const auto wave = sine(440.0, rate, rate, 0.5f, 0.0);

		juce::AudioBuffer<float> buffer(1, rate);

		for (int i = 0; i < rate; ++i) buffer.setSample(0, i, wave[(size_t)i]);

		file.deleteFile();

		juce::WavAudioFormat format;
		auto stream = file.createOutputStream();

		REQUIRE(stream != nullptr);

		std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.get(), rate, 1, 16, {}, 0));

		REQUIRE(writer != nullptr);

		stream.release();
		writer->writeFromAudioSampleBuffer(buffer, 0, rate);
	}

	// テンプレートの中でないと、使わない側も解決しようとして ADPCM+ の無いプラグインで通らない
	[](auto& h, const juce::File& f) {
		if constexpr (requires { h.loadAdpcmPlusFile(0, f); }) h.loadAdpcmPlusFile(0, f);
	}(host, file);

	const auto set = [&](const juce::String& id, float value) {
		auto* param = host.apvts.getParameter(id);

		REQUIRE(param != nullptr);

		param->setValueNotifyingHost(param->convertTo0to1(value));
	};

	const juce::String prefix = AdpcmPlusPrKey::prefix + CPK::AdpcmPlus::slot + juce::String(0);

	// 上がりのゼロ交差の数
	const auto crossings = [](const std::vector<float>& row) {
		int count = 0;

		for (size_t i = 1; i < row.size(); ++i)
			if (row[i - 1] < 0.0f && row[i] >= 0.0f) ++count;

		return count;
	};

	// 音色モードが切なら、区間全体 (1 秒 = 440 周期) を 1 周期へ間引く。形は保たない
	{
		const auto& slots = table.collect(Wave3DTable::Source::adpcmPlus, GuiWave3D::cyclePoints);

		REQUIRE((int)slots.rows.size() == Global::AdpcmPlus::slots);
		REQUIRE((int)slots.rows[0].size() == GuiWave3D::cyclePoints);
		CHECK(slots.rows[1].empty());
		CHECK(crossings(slots.rows[0]) > 3);
	}

	// 音色モードで周期平均なら、鳴らすときの表 = 正弦 1 周期
	set(prefix + CPK::pcmTone, 1.0f);
	set(prefix + CPK::pcmToneFit, (float)CPV::Pcm::ToneFit::periodAverage);

	{
		const auto& slots = table.collect(Wave3DTable::Source::adpcmPlus, GuiWave3D::cyclePoints);

		REQUIRE((int)slots.rows[0].size() == GuiWave3D::cyclePoints);
		CHECK(crossings(slots.rows[0]) <= 1);

		float peak = 0.0f;

		for (float v : slots.rows[0]) peak = std::max(peak, std::abs(v));

		CHECK(peak == doctest::Approx(0.5f).epsilon(0.1));
	}

	// 端折り方が表を作らないもの (間引き) なら、音色モードでも区間を間引く
	set(prefix + CPK::pcmToneFit, (float)CPV::Pcm::ToneFit::decimate);

	CHECK(crossings(table.collect(Wave3DTable::Source::adpcmPlus, GuiWave3D::cyclePoints).rows[0]) > 3);

	file.deleteFile();

	editor.reset();
}

TEST_CASE("エディタ: MIDI ランプの右に、3D 波形表示 (3DV) と生成過程プレビュー (過程) を開くボタンを並べる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	editor->resized();

	juce::TextButton* wave3dShort = nullptr;
	juce::TextButton* stageShort = nullptr;

	for (auto* child : editor->getChildren())
	{
		if (auto* button = dynamic_cast<juce::TextButton*>(child))
		{
			if (button->getButtonText() == "3DV") wave3dShort = button;
			if (button->getButtonText() == EditorGuiText::StageWave::openShort.get()) stageShort = button;
		}
	}

	REQUIRE(wave3dShort != nullptr);
	REQUIRE(stageShort != nullptr);

	const int lampRight = EditorGuiValue::StateBtns::paddingLeft + EditorGuiValue::StateBtns::width;
	const int lampY = EditorGuiValue::Window::height - EditorGuiValue::StateBtns::paddingBottom - EditorGuiValue::StateBtns::height;

	CHECK(wave3dShort->getX() == lampRight + GuiGenWave::shortcutGap);
	CHECK(wave3dShort->getY() == lampY);
	CHECK(stageShort->getX() > wave3dShort->getRight());
	CHECK(stageShort->getY() == lampY);
	CHECK(wave3dShort->isVisible());
	CHECK(stageShort->isVisible());

	// 押せる (タブのページの下に隠れていない)。画面の上で押した場所にあるのがボタンそのもの。
	// ページはあとから作られて重なるので、全部作ってから確かめる
	EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));
	editor->resized();
	editor->setVisible(true);

	for (auto* button : { wave3dShort, stageShort })
	{
		auto* hit = editor->getComponentAt(button->getBounds().getCentre());

		CAPTURE(button->getButtonText());
		CAPTURE(hit != nullptr ? hit->getName() + " / " + juce::String(typeid(*hit).name()) : juce::String("null"));
		CHECK(hit == button);
	}

	editor.reset();
}

TEST_CASE("3D 波形表示: SETTINGS で選んだ壁紙を窓に敷く (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	CHECK(host.wave3dWallpaperPath.isEmpty());
	CHECK(host.wave3dWallpaperMode == 0);

	// SETTINGS: 生成過程プレビューの壁紙の 2 行の下に、3D 表示の壁紙の行、並べ方の行の順に並ぶ
	// 「壁紙ファイル:」「表示スケール:」は大区分ごとに同じ文字なので、見出しの下で探す (4.5.0)
	std::vector<GuiCategoryLabel*> cats;

	findAllInto<GuiCategoryLabel>(*editor, [](GuiCategoryLabel& c) { return c.getCaption() == SettingsGuiText::Major::wave3d.get(); }, cats);

	REQUIRE(cats.size() == 1);

	auto* page = &EditorTestAccess::openSettings(*cats[0]);
	auto* stageCat = EditorTestAccess::majorCategory(*page, SettingsGuiText::Major::stage);

	REQUIRE(stageCat != nullptr);

	auto* label = EditorTestAccess::firstBelow<GuiLabel>(*page, *cats[0], [](GuiLabel& l) { return l.getText() == SettingsGuiText::wave3dWallpaper.get(); });
	auto* mode = EditorTestAccess::firstBelow<GuiComboBox>(*page, *cats[0], [](GuiComboBox& b) { return b.label.getText() == SettingsGuiText::wave3dWallpaperMode.get(); });
	auto* stageMode = EditorTestAccess::firstBelow<GuiComboBox>(*page, *stageCat, [](GuiComboBox& b) { return b.label.getText() == SettingsGuiText::stageWallpaperMode.get(); });

	REQUIRE(label != nullptr);
	REQUIRE(mode != nullptr);
	REQUIRE(stageMode != nullptr);

	std::vector<GuiLabel*> labels{ label };
	std::vector<GuiComboBox*> modes{ mode };
	std::vector<GuiComboBox*> stageModes{ stageMode };

	REQUIRE(modes.size() == 1);
	REQUIRE(stageModes.size() == 1);
	CHECK(modes[0]->getNumItems() == 4);
	CHECK(stageModes[0]->getBottom() <= labels[0]->getY());
	CHECK(labels[0]->getBottom() <= modes[0]->getY());
	CHECK(modes[0]->getBottom() <= page->getHeight());

	modes[0]->setSelectedId(1, juce::sendNotificationSync);

	CHECK(host.wave3dWallpaperMode == 0);

	// 赤一色の壁紙を敷くと、窓の隅 (操作の段の外) が赤みを帯びる (壁紙の上には暗い膜が掛かる)
	const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("wave3d_wallpaper", ".png");

	{
		juce::Image red(juce::Image::RGB, 32, 16, true);
		juce::Graphics(red).fillAll(juce::Colours::red);

		juce::FileOutputStream out(file);
		REQUIRE(out.openedOk());
		juce::PNGImageFormat().writeImageToStream(red, out);
	}

	GuiWave3D view(context);

	view.setSize(GuiWave3D::contentWidth, GuiWave3D::contentHeight);

	const auto corner = [&] {
		juce::Image image(juce::Image::ARGB, view.getWidth(), view.getHeight(), true);

		{
			juce::Graphics g(image);
			view.paintEntireComponent(g, true);
		}

		return image.getPixelAt(view.getWidth() - 2, view.getHeight() - 2);
	};

	CHECK(corner() == GuiColor::Wave3D::PlotBg.get());

	host.wave3dWallpaperPath = file.getFullPathName();

	const auto withWallpaper = corner();

	CHECK(withWallpaper.getRed() > withWallpaper.getGreen() + 40);
	CHECK(withWallpaper.getRed() > withWallpaper.getBlue() + 40);

	host.wave3dWallpaperPath = {};
	file.deleteFile();

	editor.reset();
}

TEST_CASE("3D 波形表示: 枠の中の 3D は専用の色 (Wave3D.PreviewLine / PreviewAxis / PreviewText) で描く (4.5.0)")
{
	auto& entries = GuiColor::registry();

	for (const auto* id : { "Wave3D.PreviewLine", "Wave3D.PreviewAxis", "Wave3D.PreviewText" })
	{
		CAPTURE(id);
		CHECK(entries.count(id) == 1);
	}

	// 線の色を変えると、作り置きの絵も作り直して新しい色で描く
	const auto wave = madeSine(440.0, 2.0, 440.0);
	Wave3DRowMaker maker;
	Wave3DRows rows;

	rows.update(maker, wave, Wave3DStyle::cycles, wave.size(), 1, 96);

	const auto countPixels = [&](juce::Colour line) {
		juce::Image image(juce::Image::ARGB, 200, 120, true);

		{
			juce::Graphics g(image);
			rows.paint(g, image.getBounds(), 0, Wave3DStyle::cycles, 1.0f, line, GuiColor::Wave3D::PreviewAxis, GuiColor::Wave3D::PreviewText);
		}

		int count = 0;

		for (int y = 0; y < image.getHeight(); ++y)
			for (int x = 0; x < image.getWidth(); ++x)
				if (image.getPixelAt(x, y) == line) ++count;

		return count;
	};

	CHECK(countPixels(GuiColor::Wave3D::PreviewLine) > 50);
	CHECK(countPixels(juce::Colours::magenta) > 50);
}

