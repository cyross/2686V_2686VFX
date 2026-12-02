#include "doctest/doctest.h"
#include <JuceHeader.h>
#include <cmath>
#include <memory>
#include <vector>
#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Gui/Components/GenWave/GenWave.h"
#include "Shared/Gui/Components/Wave3D/Wave3D.h"
#include "Shared/Gui/Components/Wave3D/Wave3DMath.h"
#include "Shared/Core/Editor/EditorStageWaveText.h"
#include "Shared/Core/Editor/EditorWave3DText.h"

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

		// ウェーブテーブルは WT+ を持つプラグインだけ選べる。無ければウォーターフォールのまま
		view.setMode(GuiWave3D::Mode::wavetable);

		if (host.wtPlusWaveSlotsForView() != nullptr) CHECK(view.mode() == GuiWave3D::Mode::wavetable);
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

TEST_CASE("3D 波形表示: 生成過程プレビューのボタンの下に、窓を開け閉めするボタンを置く (4.5.0)")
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

	CHECK(wave3dButton->getY() >= stageButton->getBottom());
	CHECK(wave3dButton->getBottom() <= launcher.getHeight());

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
