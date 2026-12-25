// ============================================================================
// PCM の音色モードの端折り方 (4.5.0): 1 周期の表へ作り直すもの
// ============================================================================
// 平均値・中央値・ピーク・周期平均・倍音抽出は、区間を 1 周期の表へ作り直し、
// それをキーの周波数で回す。ADPCM・ADPCM+ で実際に鳴らして確かめる。
//
//   ・どれも音が出る
//   ・周期平均と倍音抽出は、440Hz の正弦波の素材から 1 周期の正弦を取り出すので、
//     押したキーの高さ (220Hz) の正弦になる
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <cmath>

#include "Core/Processor/PluginProcessor.h"
#include "Shared/Core/Processor/PcmTonePrebuild.h"
#include "Shared/Core/Const/ConstGlobal.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"

#include "./GuiTestChips.h"

namespace
{
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 480; // 0.01 秒

    // 440Hz の正弦波 (3 秒)
    juce::File sineWav()
    {
        auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("PcmToneFitVoiceTest");
        dir.createDirectory();

        auto file = dir.getChildFile("sine440.wav");

        if (file.existsAsFile()) return file;

        constexpr int rate = 44100;
        constexpr int length = rate * 3;

        juce::AudioBuffer<float> sine(1, length);

        for (int i = 0; i < length; ++i) sine.setSample(0, i, 0.5f * (float)std::sin(juce::MathConstants<double>::twoPi * 440.0 * i / rate));

        juce::WavAudioFormat format;
        auto stream = file.createOutputStream();

        REQUIRE(stream != nullptr);

        std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.get(), rate, 1, 16, {}, 0));

        REQUIRE(writer != nullptr);

        stream.release();
        writer->writeFromAudioSampleBuffer(sine, 0, length);

        return file;
    }

    template <typename P>
    void finishEncoding(P& p)
    {
        if constexpr (requires { p.handleUpdateNowIfNeeded(); }) p.handleUpdateNowIfNeeded();
    }

    // 持っているチャンネルがプラグインごとに違うので、読み込みの口があるときだけ呼ぶ
    template <typename P>
    bool load(P& p, const juce::String& name, const juce::File& file)
    {
        if (name == "ADPCM") {
            if constexpr (requires { p.loadAdpcmFile(file); }) { p.loadAdpcmFile(file); return true; }
        }

        if (name == "ADPCM+") {
            if constexpr (requires { p.loadAdpcmPlusFile(0, file); }) { p.loadAdpcmPlusFile(0, file); return true; }
        }

        return false;
    }

    struct Rig
    {
        std::unique_ptr<AudioPlugin2686V> plugin{ std::make_unique<AudioPlugin2686V>() };
        juce::AudioBuffer<float> buffer{ 2, kBlock };

        Rig()
        {
            plugin->setRateAndBufferSizeDetails(kRate, kBlock);
            plugin->prepareToPlay(kRate, kBlock);
        }

        bool set(const juce::String& id, float value)
        {
            auto* param = plugin->apvts.getParameter(id);

            if (param == nullptr) return false;

            param->setValueNotifyingHost(param->convertTo0to1(value));

            return true;
        }

        void run(juce::MidiBuffer midi = {})
        {
            buffer.clear();
            plugin->processBlock(buffer, midi);
            finishEncoding(*plugin);
        }

        // 鳴らして、0.1〜0.4 秒の間に L が負から正へ横切った回数を数える。無音なら -1
        int crossings(int note)
        {
            for (int i = 0; i < 3; ++i) run();

            juce::MidiBuffer on;
            on.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8)100), 0);

            run(on);

            for (int b = 1; b < 10; ++b) run();

            int count = 0;
            float prev = 0.0f;
            float peak = 0.0f;

            for (int b = 0; b < 30; ++b) {
                run();

                for (int i = 0; i < kBlock; ++i) {
                    const float s = buffer.getSample(0, i);

                    peak = std::max(peak, std::abs(s));

                    if (prev < 0.0f && s >= 0.0f) ++count;

                    prev = s;
                }
            }

            return peak < 1.0e-4f ? -1 : count;
        }
    };
}

TEST_CASE("PCM 音色モード: 表へ作り直す端折り方で鳴り、周期平均・倍音抽出はキーの高さの正弦になる (4.5.0)")
{
    namespace Fit = CPV::Pcm::ToneFit;

    const auto wav = sineWav();
    int checked = 0;

    for (int m = 0; m < (int)OscMode::Count; ++m) {
        const auto* chip = GuiTestChips::byModeName(getModeName((OscMode)m));

        if (chip == nullptr) continue;

        const juce::String name(chip->modeName);

        if (name != "ADPCM" && name != "ADPCM+") continue;

        // 端折り方・音色モードは、ADPCM+ ではスロットごと
        const juce::String prefix(chip->prefix);
        const juce::String slot = name == "ADPCM+" ? prefix + CPK::AdpcmPlus::slot + juce::String(0) : prefix;

        for (int fit = Fit::mean; fit <= Fit::max; ++fit) {
            Rig rig;

            REQUIRE(rig.set("MODE", (float)m));

            if (!load(*rig.plugin, name, wav)) break;

            // 素材をそのままの細かさで持たせる (1 番が Raw)
            REQUIRE(rig.set(prefix + CPK::QualityPcm::mode, 1.0f));
            REQUIRE(rig.set(slot + CPK::pcmTone, 1.0f));
            REQUIRE(rig.set(slot + CPK::pcmToneFit, (float)fit));

            INFO(name.toStdString() << " / fit " << fit);

            // A3 (220Hz) を 0.3 秒
            const int count = rig.crossings(57);

            CHECK(count > 0);

            if (fit == Fit::periodAverage || fit == Fit::harmonics)
                CHECK(count == doctest::Approx(220.0 * 0.3).epsilon(0.05));

            ++checked;
        }
    }

    // PCM を持たない本 (OPNV など) では、見るものが無いまま終わる
    MESSAGE("checked " << checked);
}

TEST_CASE("PCM 音色モード: 素材や設定が変わると、押す前に表を作っておく (4.5.0)")
{
    std::vector<float> source(20000);

    for (size_t i = 0; i < source.size(); ++i) source[i] = (float)std::sin((double)i * 0.05);

    constexpr double rate = 48000.0;

    std::atomic<float> offset{ 0.0f };
    std::atomic<float> ratio{ 1.0f };
    std::atomic<float> speed{ 1.0f };
    std::atomic<float> tone{ 1.0f };
    std::atomic<float> fit{ (float)CPV::Pcm::ToneFit::median };

    PrPtrsPcm ptrs;
    ptrs.offset = &offset;
    ptrs.ratio = &ratio;
    ptrs.speed = &speed;
    ptrs.tone = &tone;
    ptrs.toneFit = &fit;

    // 鳴らす側と同じ区間の表が、置き場にあるか
    auto stored = [&] {
        return PcmToneSource::withOperator(&source, offset.load(), ratio.load(), rate, [&](auto region) {
            region.clamp();
            return PcmToneTable::Detail::store().find(region.key((int)fit.load())) != nullptr;
        });
    };

    PcmTonePrebuild prebuild;
    prebuild.add([&](PcmTonePrebuild& t) { t.addOperator(ptrs, source, rate); });

    CHECK_FALSE(stored());
    prebuild.run(15.0);
    CHECK(stored());

    offset = 50.0f;
    CHECK_FALSE(stored());
    prebuild.run(15.0);
    CHECK(stored());

    // 切っていれば作らない
    tone = 0.0f;
    offset = 80.0f;
    prebuild.run(15.0);
    CHECK_FALSE(stored());

    // ADPCM の素材は枠を回すので、写しどうしを番号で見分ける
    PcmSharedStore shared;
    shared.setSource(source, rate);

    tone = 1.0f;

    PcmTonePrebuild sharedPrebuild;
    sharedPrebuild.add([&](PcmTonePrebuild& t) { t.addShared(ptrs, false, shared); });
    sharedPrebuild.run(15.0);

    shared.acquireForAudio();

    CHECK(PcmToneSource::withShared(shared.forAudio(), false, offset.load(), ratio.load(), [&](auto region) {
        region.clamp();
        return PcmToneTable::Detail::store().find(region.key((int)fit.load())) != nullptr;
    }));
}
