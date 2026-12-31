// ============================================================================
// GPU が途中で使えなくなったとき (4.5.0)
// ============================================================================
// ドライバーの再起動などで GPU への頼みが断られたら、CPU で鳴らす道へ戻る。
// 以前は断られたことを見ておらず、前に出来た音を繰り返して鳴り止まなかった。
// 頼む口を断るものに差し替えて確かめる。GPU が使えない PC では何もしない。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <memory>

#include "Core/Processor/PluginProcessor.h"
#include "Shared/Core/Gpu/GpuOpenCl.h"

namespace
{
    constexpr double kGpuRate = 48000.0;
    constexpr int kGpuBlock = 512;

    // GPU の口を、テストのあいだだけ差し替える
    struct ApiGuard
    {
        GpuCl::Api& api = const_cast<GpuCl::Api&>(GpuCl::api());
        GpuCl::Api saved = api;

        ~ApiGuard() { api = saved; }
    };

    struct GpuRig
    {
        std::unique_ptr<AudioPlugin2686V> plugin = std::make_unique<AudioPlugin2686V>();
        juce::AudioBuffer<float> buffer{ 2, kGpuBlock };

        GpuRig()
        {
            plugin->opzx7Load.gpu = true;
            plugin->setRateAndBufferSizeDetails(kGpuRate, kGpuBlock);
            plugin->prepareToPlay(kGpuRate, kGpuBlock);
        }

        float run(int blocks, juce::MidiBuffer midi = {})
        {
            float peak = 0.0f;

            for (int i = 0; i < blocks; ++i) {
                buffer.clear();
                plugin->processBlock(buffer, midi);
                midi.clear();
                peak = buffer.getMagnitude(0, kGpuBlock);
            }

            return peak;
        }

        static juce::MidiBuffer note(bool on)
        {
            juce::MidiBuffer midi;
            midi.addEvent(on ? juce::MidiMessage::noteOn(1, 60, (juce::uint8)100) : juce::MidiMessage::noteOff(1, 60), 0);
            return midi;
        }
    };

    void checkFallback(void (*breakApi)(GpuCl::Api&))
    {
        GpuRig rig;

        REQUIRE(rig.run(20, GpuRig::note(true)) > 1.0e-3f);
        REQUIRE(rig.plugin->getLatencySamples() > 0);

        {
            ApiGuard guard;
            breakApi(guard.api);

            // 鳴っていた音は止まり、遅れも無くなる
            CHECK(rig.run(10) < 1.0e-4f);
            CHECK(rig.plugin->getLatencySamples() == 0);

            // 押し直せば CPU で鳴り、離せば止まる
            rig.run(1, GpuRig::note(false));
            CHECK(rig.run(20, GpuRig::note(true)) > 1.0e-3f);
            rig.run(1, GpuRig::note(false));
            CHECK(rig.run(400) < 1.0e-4f);
        }

        // 用意し直せば、また GPU で鳴る
        rig.plugin->prepareToPlay(kGpuRate, kGpuBlock);
        CHECK(rig.run(20, GpuRig::note(true)) > 1.0e-3f);
        CHECK(rig.plugin->getLatencySamples() > 0);
    }
}

TEST_CASE("GPU への頼みが断られたら、鳴り続けずに CPU で鳴らす")
{
    if (!GpuCl::status().available) return;

    checkFallback([](GpuCl::Api& api) {
        api.enqueueNDRangeKernel = [](auto...) -> GpuCl::Int { return -5; };
    });
}

TEST_CASE("頼んだあとで GPU が失敗しても、鳴り続けずに CPU で鳴らす")
{
    if (!GpuCl::status().available) return;

    checkFallback([](GpuCl::Api& api) {
        api.waitForEvents = [](auto...) -> GpuCl::Int { return -14; };
    });
}

TEST_CASE("長さ 0 のブロックが来ても、GPU で鳴らし続ける")
{
    if (!GpuCl::status().available) return;

    GpuRig rig;

    REQUIRE(rig.run(20, GpuRig::note(true)) > 1.0e-3f);

    juce::AudioBuffer<float> empty(2, 0);
    juce::MidiBuffer midi;

    for (int i = 0; i < 3; ++i) rig.plugin->processBlock(empty, midi);

    CHECK(rig.run(10) > 1.0e-3f);
    CHECK(rig.plugin->getLatencySamples() > 0);
}
