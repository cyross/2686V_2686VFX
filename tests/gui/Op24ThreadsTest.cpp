// ============================================================================
// OP24 の声を CPU スレッドで分けて鳴らす (SETTINGS の「CPUスレッド数」, 4.5.0)
// ============================================================================
// 分けて鳴らしても、声を足す順が変わるだけなので、1 スレッドのときとほぼ同じ音になる。
// 和音を 1 スレッドと 4 スレッドで鳴らし比べ、どちらも鳴っていて、差が丸めの範囲に
// 収まることを見る。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "Core/Processor/PluginProcessor.h"

namespace
{
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 480;

    // threads スレッドで和音を鳴らし、L・R を並べて返す
    std::vector<float> renderChord(int threads)
    {
        auto plugin = std::make_unique<AudioPlugin2686V>();

        plugin->opzx7Load.threads = threads;
        plugin->setRateAndBufferSizeDetails(kRate, kBlock);
        plugin->prepareToPlay(kRate, kBlock);

        // OP24V の既定はポリ (4.5.0)。ほかの値から来ても和音が鳴るよう、ポリを選んでおく
        if (auto* mono = plugin->apvts.getParameter("MONO_MODE")) mono->setValueNotifyingHost(0.0f);

        juce::AudioBuffer<float> buffer(2, kBlock);
        std::vector<float> out;

        for (int b = 0; b < 40; ++b)
        {
            juce::MidiBuffer midi;

            if (b == 1)
                for (int note : { 48, 52, 55, 60, 64, 67, 72 }) midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8)100), 0);

            buffer.clear();
            plugin->processBlock(buffer, midi);

            for (int ch = 0; ch < 2; ++ch)
                out.insert(out.end(), buffer.getReadPointer(ch), buffer.getReadPointer(ch) + kBlock);
        }

        return out;
    }
}

TEST_CASE("OP24: 声を CPU スレッドで分けて鳴らしても、1 スレッドのときと同じに鳴る")
{
    // このマシンで 2 スレッド以上を使えないときは、分けて鳴らす道が通らない
    if (Op24VoiceThreads::hardwareThreads() < 2) return;

    const auto single = renderChord(1);
    const auto multi = renderChord(std::min(4, Op24VoiceThreads::hardwareThreads()));

    REQUIRE(single.size() == multi.size());

    float peak = 0.0f;
    float diff = 0.0f;

    for (size_t i = 0; i < single.size(); ++i)
    {
        peak = std::max(peak, std::abs(single[i]));
        diff = std::max(diff, std::abs(single[i] - multi[i]));
    }

    CHECK(peak > 1.0e-3f);
    CHECK(diff < 1.0e-4f);
}

TEST_CASE("OP24: CPU スレッド数は、この PC の論理プロセッサーの数までに抑える")
{
    Op24CpuLoad load;

    load.threads = 999;
    load.clamp(4);
    CHECK(load.threads == 4);

    load.threads = 0;
    load.clamp(4);
    CHECK(load.threads == 1);

    // 既定はこれまでと同じ 1
    CHECK(Op24CpuLoad{}.threads == 1);
}

TEST_CASE("OP24: 既定はポリ (モノは 1 声なので、CPU スレッドにも GPU にも分けられない)")
{
    auto plugin = std::make_unique<AudioPlugin2686V>();

    auto* mono = plugin->apvts.getParameter("MONO_MODE");

    REQUIRE(mono != nullptr);
    CHECK(mono->getDefaultValue() == 0.0f);
    CHECK(mono->getValue() == 0.0f);
}
