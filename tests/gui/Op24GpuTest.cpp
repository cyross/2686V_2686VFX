// ============================================================================
// OP24 を GPU で鳴らす (SETTINGS の「GPU を使う」, 4.5.0)
// ============================================================================
// GPU は声 1 つを 32 本で回し、互いの出力を使わないオペレーターを同じ段でいっしょに作る。
// 段の分け方を誤ると、変調やフィードバックが 1 本で順に回したときと違う値を読む。
// 変調の連なり・自分や前へのフィードバックを入れた行列で CPU と鳴らし比べ、GPU の遅れぶんずらして
// 差が丸めの範囲に収まることを見る。GPU が使えない PC では何もしない。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <thread>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Shared/Core/Gpu/GpuOpenCl.h"
#include "Shared/Processor/Op24/ProcessorOp24Keys.h"

namespace
{
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 512;

    // 変調の連なりと、自分・前へのフィードバックを入れた行列。
    // 行列は mod[src][dest]。変調は番号の小さい OP から大きい OP へ、フィードバックは自分か番号の小さい OP へだけつなげる
    FmAlgState routedMatrix()
    {
        FmAlgState st;
        st.numOps = 24;

        for (int c : { 3, 8, 15, 23 }) st.isCarrier[c] = true;

        auto mod = [&](int src, int dest) { st.mod[src][dest] = true; };
        auto fb = [&](int src, int dest) { st.fbMod[src][dest] = true; };

        mod(0, 1); mod(1, 2); mod(2, 3);            // 4 段の連なり
        mod(5, 8); mod(6, 8);                       // 2 つから 1 つへ
        mod(4, 6); mod(10, 15); mod(12, 15); mod(7, 10); mod(0, 23);
        fb(0, 0); fb(14, 14);                       // 自分へ
        fb(5, 1);                                   // 後ろの OP の、まだ書かれていない値を読む
        fb(15, 10); fb(10, 7);                      // 連なりの中で、前の OP へ戻す

        return st;
    }

    std::unique_ptr<AudioPlugin2686V> makePlugin(bool gpu, const FmAlgState& matrix)
    {
        auto plugin = std::make_unique<AudioPlugin2686V>();

        plugin->opzx7Load.gpu = gpu;
        plugin->setRateAndBufferSizeDetails(kRate, kBlock);
        plugin->prepareToPlay(kRate, kBlock);
        plugin->setOp24AlgMatrix(matrix);

        for (int o = 1; o <= 24; ++o)
        {
            auto* p = plugin->apvts.getParameter(Op24PrKey::prefix + CPK::Fm::fbPrefix + juce::String(o));
            REQUIRE(p != nullptr);
            p->setValueNotifyingHost(0.6f);
        }

        return plugin;
    }

    // 和音を押して離し、L を並べて返す
    std::vector<float> renderChord(bool gpu, int& latency)
    {
        auto plugin = makePlugin(gpu, routedMatrix());
        const int notes[] = { 48, 51, 55, 60, 63, 67, 70, 72 };

        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        std::vector<float> out;

        for (int b = 0; b < 60; ++b)
        {
            if (b == 1) for (int n : notes) midi.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8)100), 0);
            if (b == 40) for (int n : notes) midi.addEvent(juce::MidiMessage::noteOff(1, n), 0);

            buffer.clear();
            plugin->processBlock(buffer, midi);
            midi.clear();

            out.insert(out.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + kBlock);
        }

        latency = plugin->getLatencySamples();

        return out;
    }
}

TEST_CASE("OP24: GPU で鳴らしても、変調の連なりとフィードバックが CPU と同じに鳴る")
{
    if (!GpuCl::status().available) return;

    int cpuLatency = 0;
    int gpuLatency = 0;

    const auto cpu = renderChord(false, cpuLatency);
    const auto gpu = renderChord(true, gpuLatency);

    REQUIRE(cpuLatency == 0);
    REQUIRE(gpuLatency > 0);

    float peak = 0.0f;
    float diff = 0.0f;

    for (size_t i = 0; i + (size_t)gpuLatency < gpu.size(); ++i)
    {
        peak = std::max(peak, std::abs(cpu[i]));
        diff = std::max(diff, std::abs(cpu[i] - gpu[i + (size_t)gpuLatency]));
    }

    CHECK(peak > 1.0e-2f);
    CHECK(diff < 1.0e-3f * peak);
}

TEST_CASE("OP24: 24 オペレーターを GPU で鳴らしても、1 ブロックの長さのうちに終わる")
{
    if (!GpuCl::status().available) return;

    // 24 個すべてをキャリアにして 8 音。1 本で 24 個を順に回していたころは、1 ブロックに 20ms ほど掛かり
    // (ブロックの長さは 10.7ms)、音のスレッドが GPU を待ってスパイクになった
    FmAlgState all;
    all.numOps = 24;
    for (int i = 0; i < 24; ++i) all.isCarrier[i] = true;

    auto plugin = makePlugin(true, all);

    juce::AudioBuffer<float> buffer(2, kBlock);
    juce::MidiBuffer midi;

    plugin->processBlock(buffer, midi);

    for (int n = 0; n < 8; ++n) midi.addEvent(juce::MidiMessage::noteOn(1, 48 + n * 3, (juce::uint8)100), 0);

    plugin->processBlock(buffer, midi);
    midi.clear();

    // 実時間どおりに間を置いて回し、1 ブロックの処理時間の中央値を見る
    const auto period = std::chrono::duration<double, std::milli>(1000.0 * kBlock / kRate);
    auto next = std::chrono::steady_clock::now();
    std::vector<double> times;

    for (int i = 0; i < 100; ++i)
    {
        const auto t0 = std::chrono::steady_clock::now();
        plugin->processBlock(buffer, midi);
        times.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());

        next += std::chrono::duration_cast<std::chrono::steady_clock::duration>(period);
        std::this_thread::sleep_until(next);
    }

    std::sort(times.begin(), times.end());

    CHECK(times[times.size() / 2] < period.count() * 0.5);
}
