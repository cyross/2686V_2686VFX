// 音を作る処理の重さを測る (4.5.0)。
//
// 出荷されるプラグインの processBlock をそのまま回し、1 ブロックにかかった時間を
// 「そのブロックの長さに対して何 % か」で出す。100% を超えると 1 コアでは間に合わない。
//
// テストではないので AllTests へは入れない。測るときだけ Release で組んで走らせる。
//
//   SynthBench                 決めてある場面をすべて測る
//   SynthBench --only <語>     名前に <語> を含む場面だけ測る
//   SynthBench --list <語>     ID に <語> を含むパラメーターを並べる (場面を書くとき用)
//   SynthBench --save <dir>    場面ごとの出力 (鍵を押してから warmBlocks ブロック) を <dir> へ書く
//   SynthBench --compare <dir> --save で書いた出力と比べ、いちばん大きな差を出す。
//                              軽量化で鳴りが変わっていないかを確かめるのに使う
//   SynthBench --quick         時間を 1 回だけ測る (--save・--compare と合わせて速く回す)
//   SynthBench --profile       測っているあいだの重い関数・行を並べる。記号が要るので、
//                              /Zi・/DEBUG を付けて組んだもの (out/p) で使う
//   SynthBench --paced         実時間どおりに 1 ブロックずつ間を置いて回し、そのスレッドが
//                              CPU を使った時間を出す (GPU と比べるときの物差し)
//   SynthBench --gpu           SETTINGS の GPU を入れて測る。--paced も付く。GPU が使えない
//                              マシンでは CPU のまま測る
//   SynthBench --gpu-check     CPU と GPU で鳴らした出力を、GPU の遅れをずらして比べる
#include <JuceHeader.h>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <thread>
#include <cmath>
#include <cstdio>
#include <vector>

#include "./BenchProfiler.h"
#include "./BenchScenarios.h"
#include "Shared/Core/Gpu/GpuOpenCl.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#include <windows.h>
#endif

namespace
{
	constexpr double sampleRate = 48000.0;
	constexpr int blockSize = 512;
	constexpr int warmBlocks = 80;
	constexpr int measureBlocks = 200;

	struct Options
	{
		juce::String only;
		juce::File saveDir;
		juce::File compareDir;
		int repeats = 3;
		bool profile = false;
		bool paced = false;
		bool gpu = false;
		bool gpuCheck = false;
		bool releaseNotes = false;
	};

	// このスレッドが使った CPU の時間 (ms)。実時間で間を置いて回すときに使う
	double threadCpuMs()
	{
#if defined(_WIN32)
		static const double cyclesPerMs = [] {
			ULONG64 c0 = 0, c1 = 0;
			LARGE_INTEGER f, q0, q1;

			QueryPerformanceFrequency(&f);
			QueryThreadCycleTime(GetCurrentThread(), &c0);
			QueryPerformanceCounter(&q0);

			do QueryPerformanceCounter(&q1);
			while ((double)(q1.QuadPart - q0.QuadPart) / (double)f.QuadPart < 0.2);

			QueryThreadCycleTime(GetCurrentThread(), &c1);

			return (double)(c1 - c0) / (1000.0 * (double)(q1.QuadPart - q0.QuadPart) / (double)f.QuadPart);
		}();

		ULONG64 c = 0;
		QueryThreadCycleTime(GetCurrentThread(), &c);

		return (double)c / cyclesPerMs;
#else
		return 1000.0 * (double)std::clock() / CLOCKS_PER_SEC;
#endif
	}

	bool setValue(AudioPlugin2686V& p, const juce::String& id, float value)
	{
		auto* param = p.apvts.getParameter(id);

		if (param == nullptr)
		{
			std::printf("  !! パラメーターが無い: %s\n", id.toRawUTF8());
			return false;
		}

		param->setValueNotifyingHost(param->convertTo0to1(value));

		return true;
	}

	struct Result
	{
		double msPerBlock = 0.0;
		float peak = 0.0f;
		bool ok = true;

		// ホストへ知らせた遅れ (GPU で鳴らすとき)
		int latency = 0;

		// 鍵を押してから warmBlocks ブロックぶんの出力 (L・R を交互)
		std::vector<float> rendered;
	};

	Result measure(const Bench::Scenario& s, const Options& opt)
	{
		const int repeats = opt.repeats;
		const bool profile = opt.profile;

		Result r;

		auto plugin = std::make_unique<AudioPlugin2686V>();

		plugin->opzx7Load.gpu = opt.gpu;
		plugin->prepareToPlay(sampleRate, blockSize);

		// 既定はモノなので、和音を測れるようポリにする。場面の設定がこれを上書きできる
		r.ok = setValue(*plugin, "MONO_MODE", 0);

		for (const auto& v : s.settings) r.ok = setValue(*plugin, v.id, v.value) && r.ok;

		if (s.setup) s.setup(*plugin);

		juce::AudioBuffer<float> buffer(std::max(2, plugin->getTotalNumOutputChannels()), blockSize);
		juce::MidiBuffer midi;

		// 値を行き渡らせてから鍵を押す
		plugin->processBlock(buffer, midi);

		for (int i = 0; i < s.notes; ++i) midi.addEvent(juce::MidiMessage::noteOn(1, 48 + i * 3, (juce::uint8)100), 0);

		plugin->processBlock(buffer, midi);
		midi.clear();

		r.rendered.reserve((size_t)warmBlocks * blockSize * 2);

		for (int i = 0; i < warmBlocks; ++i)
		{
			// --gpu-check のときは途中で鍵を離し、リリースも比べる
			if (opt.releaseNotes && i == warmBlocks / 2)
				for (int n = 0; n < s.notes; ++n) midi.addEvent(juce::MidiMessage::noteOff(1, 48 + n * 3), 0);

			plugin->processBlock(buffer, midi);
			midi.clear();

			for (int n = 0; n < blockSize; ++n)
			{
				r.rendered.push_back(buffer.getSample(0, n));
				r.rendered.push_back(buffer.getSample(1, n));
			}
		}

		std::vector<double> runs;

		BenchProfiler::Session profiler;

		if (profile) profiler.start();

		for (int k = 0; k < repeats; ++k)
		{
			if (opt.paced)
			{
				// 実時間どおりに間を置き、処理に使った CPU の時間だけを足す。
				// GPU は前のブロックの仕事を待たずに済むので、間を置かないと待ちまで数えてしまう
				const auto period = std::chrono::duration<double, std::milli>(1000.0 * blockSize / sampleRate);
				auto next = std::chrono::steady_clock::now();
				double cpu = 0.0;

				for (int i = 0; i < measureBlocks; ++i)
				{
					const double c0 = threadCpuMs();

					plugin->processBlock(buffer, midi);

					cpu += threadCpuMs() - c0;

					next += std::chrono::duration_cast<std::chrono::steady_clock::duration>(period);
					std::this_thread::sleep_until(next);
				}

				runs.push_back(cpu / measureBlocks);
				continue;
			}

			const auto t0 = std::chrono::steady_clock::now();

			for (int i = 0; i < measureBlocks; ++i) plugin->processBlock(buffer, midi);

			const auto t1 = std::chrono::steady_clock::now();

			runs.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count() / measureBlocks);
		}

		if (profile)
		{
			profiler.stop();
			profiler.report(40);
		}

		std::sort(runs.begin(), runs.end());

		r.msPerBlock = runs[runs.size() / 2];
		r.peak = buffer.getMagnitude(0, blockSize);
		r.latency = plugin->getLatencySamples();

		plugin->releaseResources();

		return r;
	}

	// CPU で鳴らした出力と GPU で鳴らした出力を、GPU の遅れぶんずらして比べる。
	// GPU の sin などは丸めが違うので 0 にはならない。いちばん大きな差と、CPU の出力の大きさに対する比を返す
	juce::String compareGpu(const Result& cpu, const Result& gpu)
	{
		const size_t shift = (size_t)gpu.latency * 2;

		if (gpu.rendered.size() <= shift) return juce::String::fromUTF8("比べられない");

		float maxDiff = 0.0f, maxAbs = 0.0f;
		double diff2 = 0.0, sig2 = 0.0;

		for (size_t n = 0; n + shift < gpu.rendered.size(); ++n)
		{
			const float a = cpu.rendered[n];
			const float d = gpu.rendered[n + shift] - a;

			maxDiff = std::max(maxDiff, std::abs(d));
			maxAbs = std::max(maxAbs, std::abs(a));
			diff2 += (double)d * d;
			sig2 += (double)a * a;
		}

		const double snr = diff2 > 0.0 ? 10.0 * std::log10(sig2 / diff2) : 999.0;

		char text[256] = {};

		std::snprintf(text, sizeof(text), "遅れ %d、差の最大 %.6f (出力の最大 %.3f)、SN 比 %.1f dB", gpu.latency, maxDiff, maxAbs, snr);

		return juce::String::fromUTF8(text);
	}

	// --save で書いた出力と比べる。空なら比べるものが無い
	juce::String compare(const juce::File& file, const std::vector<float>& now, bool& differs)
	{
		juce::MemoryBlock before;

		if (!file.loadFileAsData(before) || before.getSize() != now.size() * sizeof(float))
		{
			differs = true;
			return "  比べる出力が無い";
		}

		const auto* b = static_cast<const float*>(before.getData());
		float maxDiff = 0.0f;

		for (size_t n = 0; n < now.size(); ++n) maxDiff = std::max(maxDiff, std::abs(now[n] - b[n]));

		differs = maxDiff != 0.0f;

		return differs ? "  差 " + juce::String(maxDiff, 9) : juce::String("  同じ");
	}

	void list(const juce::String& filter)
	{
		AudioPlugin2686V plugin;

		for (auto* p : plugin.getParameters())
		{
			auto* r = dynamic_cast<juce::RangedAudioParameter*>(p);

			if (r == nullptr || !r->getParameterID().containsIgnoreCase(filter)) continue;

			const auto range = r->getNormalisableRange();

			std::printf("%-40s %g..%g 既定 %g\n", r->getParameterID().toRawUTF8(), range.start, range.end, r->convertFrom0to1(r->getDefaultValue()));
		}
	}
}

int main(int argc, char** argv)
{
	juce::ScopedJuceInitialiser_GUI juce;

	Options opt;

	const auto cwd = juce::File::getCurrentWorkingDirectory();

	for (int i = 1; i < argc; ++i)
	{
		const juce::String a(argv[i]);

		if (a == "--list")
		{
			list(i + 1 < argc ? juce::String(argv[i + 1]) : juce::String());
			return 0;
		}

		if (a == "--only" && i + 1 < argc) opt.only = argv[++i];
		if (a == "--save" && i + 1 < argc) opt.saveDir = cwd.getChildFile(argv[++i]);
		if (a == "--compare" && i + 1 < argc) opt.compareDir = cwd.getChildFile(argv[++i]);
		if (a == "--quick") opt.repeats = 1;
		if (a == "--profile") opt.profile = true;
		if (a == "--paced") opt.paced = true;
		if (a == "--gpu") opt.gpu = opt.paced = true;
		if (a == "--gpu-check") opt.gpuCheck = true;
	}

	if (opt.gpu)
	{
		const auto& gpu = GpuCl::status();

		std::printf("GPU: %s\n", gpu.available ? gpu.deviceName.toRawUTF8() : ("使えない (" + gpu.reason + ")").toRawUTF8());
	}

	if (opt.saveDir != juce::File()) opt.saveDir.createDirectory();

	const double blockMs = 1000.0 * blockSize / sampleRate;

	std::printf("%d Hz / %d サンプル (1 ブロック %.2f ms)。値は 1 ブロックの処理時間の中央値\n\n", (int)sampleRate, blockSize, blockMs);
	std::printf("%-44s %10s %8s %8s\n", "場面", "ms/block", "負荷%", "ピーク");

	const auto all = Bench::scenarios();

	int differing = 0;

	for (size_t index = 0; index < all.size(); ++index)
	{
		const auto& s = all[index];

		if (opt.only.isNotEmpty() && !s.name.containsIgnoreCase(opt.only)) continue;

		if (opt.gpuCheck)
		{
			Options o = opt;
			o.repeats = 1;
			o.releaseNotes = true;
			o.paced = false;

			o.gpu = false;
			const auto cpu = measure(s, o);

			o.gpu = true;
			const auto gpu = measure(s, o);

			std::printf("%-44s %s\n", s.name.toRawUTF8(), compareGpu(cpu, gpu).toRawUTF8());
			std::fflush(stdout);
			continue;
		}

		const auto r = measure(s, opt);
		const auto fileName = juce::String((int)index).paddedLeft('0', 2) + ".raw";

		if (opt.saveDir != juce::File()) opt.saveDir.getChildFile(fileName).replaceWithData(r.rendered.data(), r.rendered.size() * sizeof(float));

		juce::String note;

		if (opt.compareDir != juce::File())
		{
			bool differs = false;

			note = compare(opt.compareDir.getChildFile(fileName), r.rendered, differs);

			if (differs) ++differing;
		}

		std::printf("%-44s %10.3f %7.1f%% %8.3f%s%s\n", s.name.toRawUTF8(), r.msPerBlock, 100.0 * r.msPerBlock / blockMs, r.peak, r.ok ? "" : "  (設定に失敗あり)", note.toRawUTF8());
		std::fflush(stdout);
	}

	if (opt.compareDir != juce::File()) std::printf("\n出力が違った場面: %d\n", differing);

	return differing == 0 ? 0 : 1;
}
