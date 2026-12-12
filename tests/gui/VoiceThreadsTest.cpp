// ============================================================================
// 声を CPU スレッドで分けて鳴らす (SETTINGS の「声を CPU スレッドで分けて鳴らす」, 4.5.0)
// ============================================================================
// 分けて鳴らしても、声を足す順が変わるだけなので、1 スレッドのときと丸めの差しか出ない。
// 持っているチャンネルを 1 つずつ、和音 × UNISON で 1 スレッドと複数スレッドとで鳴らし比べる。
// 声どうしで書き合うもの (全声で 1 つの乱数など) が残っていると、ここで差が出る。
//
// 速さは、UNISON 8・8 音を 48kHz / 512 で鳴らし、分けたほうが速いことを見る。
// 最適化したビルド (NDEBUG) では、1 ブロックの長さに間に合うことも見る。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Shared/Core/Const/ConstGlobal.h"
#include "Shared/Core/Processor/ProcessorKeys.h"

#include "./GuiTestChips.h"

namespace
{
    juce::File threadsWorkDir()
    {
        auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("VoiceThreadsTest");
        dir.createDirectory();
        return dir;
    }

    // 440Hz の正弦波 (3 秒)。PCM 系のチャンネルへ読ませる
    juce::File threadsSineWav()
    {
        auto file = threadsWorkDir().getChildFile("sine440.wav");

        if (file.existsAsFile()) return file;

        constexpr int rate = 44100;
        constexpr int length = rate * 3;

        juce::AudioBuffer<float> sine(1, length);

        for (int i = 0; i < length; ++i)
            sine.setSample(0, i, 0.5f * (float)std::sin(juce::MathConstants<double>::twoPi * 440.0 * i / rate));

        juce::WavAudioFormat format;
        auto stream = file.createOutputStream();

        REQUIRE(stream != nullptr);

        std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream.get(), rate, 1, 16, {}, 0));

        REQUIRE(writer != nullptr);

        stream.release();
        writer->writeFromAudioSampleBuffer(sine, 0, length);

        return file;
    }

    // 正弦波 1 周期 (32 点) の波形ファイル。WT+ へ読ませる
    juce::File threadsSineWt()
    {
        auto file = threadsWorkDir().getChildFile("sine32.wt");
        juce::String text = "32\n";

        for (int i = 0; i < 32; ++i)
            text << juce::String(std::sin(juce::MathConstants<double>::twoPi * i / 32.0), 4) << "\n";

        file.replaceWithText(text);

        return file;
    }

    // 持っているチャンネルがプラグインごとに違うので、読み込みの口も本によって無い。あるときだけ呼ぶ
    template <typename P>
    void threadsFinishEncoding(P& p)
    {
        if constexpr (requires { p.handleUpdateNowIfNeeded(); }) p.handleUpdateNowIfNeeded();
    }

    template <typename P>
    void threadsLoadPcm(P& p, const juce::String& name, const juce::File& wav, const juce::File& wt)
    {
        if (name == "RHYTHM") { if constexpr (requires { p.loadRhythmFile(wav, 0); }) p.loadRhythmFile(wav, 0); }
        if (name == "ADPCM") { if constexpr (requires { p.loadAdpcmFile(wav); }) p.loadAdpcmFile(wav); }
        if (name == "ADPCM+") { if constexpr (requires { p.loadAdpcmPlusFile(0, wav); }) p.loadAdpcmPlusFile(0, wav); }
        if (name == "WTPLUS") { if constexpr (requires { p.loadWtPlusWaveFile(0, wt); }) p.loadWtPlusWaveFile(0, wt); }
    }

    struct ThreadsRig
    {
        std::unique_ptr<AudioPlugin2686V> plugin{ std::make_unique<AudioPlugin2686V>() };
        juce::AudioBuffer<float> buffer;
        int block;

        // threads が 1 なら分けない (既定のまま)
        ThreadsRig(double rate, int blockSize, int threads) : buffer(2, blockSize), block(blockSize)
        {
            plugin->voiceThreadsSetting.use = threads > 1;
            plugin->voiceThreadsSetting.count = std::max(2, threads);
            plugin->setRateAndBufferSizeDetails(rate, block);
            plugin->prepareToPlay(rate, block);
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
            threadsFinishEncoding(*plugin);
        }

        // チャンネルを選び、音が出るように整える。鳴らす鍵盤を返す
        std::vector<int> prepare(int mode, const GuiTestChips::Entry& chip, int unison, int notes, bool mono = false)
        {
            const juce::String name(chip.modeName);
            const juce::String prefix(chip.prefix);

            REQUIRE(set("MODE", (float)mode));
            REQUIRE(set("MONO_MODE", mono ? 1.0f : 0.0f));

            threadsLoadPcm(*plugin, name, threadsSineWav(), threadsSineWt());

            // 初期の波形は自分で描くもの (空) なので、正弦波へ替える
            if (name == "WAVETABLE" || name == "WT2") set(prefix + "_WAVE", 0.0f);

            // PCM 系は 32bit Float (1 番) で鳴らす。量子化のディザは乱数なので、鳴らすたびに変わる
            if (chip.isPcm) set(prefix + CPK::QualityPcm::mode, 1.0f);

            set(prefix + "_UNI_VOICES", (float)unison);

            // 符号化を済ませてから鳴らす
            for (int i = 0; i < 3; ++i) run();

            // RHYTHM のパッドは割り当てた鍵盤で鳴る
            if (name == "RHYTHM")
                return { (int)plugin->apvts.getRawParameterValue(prefix + "_NOTE")->load() };

            static constexpr int chord[] = { 48, 52, 55, 60, 64, 67, 71, 72 };

            return std::vector<int>(chord, chord + std::min(notes, (int)std::size(chord)));
        }

        void noteOn(const std::vector<int>& keys)
        {
            juce::MidiBuffer on;

            for (int k : keys) on.addEvent(juce::MidiMessage::noteOn(1, k, (juce::uint8)100), 0);

            run(on);
        }
    };

    constexpr double kRate = 48000.0;

    // threads スレッドで鳴らし、L・R を並べて返す
    std::vector<float> renderChannel(int mode, const GuiTestChips::Entry& chip, int threads, bool mono)
    {
        constexpr int block = 480;

        ThreadsRig rig(kRate, block, threads);

        const auto keys = rig.prepare(mode, chip, 4, 4, mono);

        std::vector<float> out;

        for (int b = 0; b < 16; ++b)
        {
            if (b == 0) rig.noteOn(keys);
            else rig.run();

            for (int ch = 0; ch < 2; ++ch)
                out.insert(out.end(), rig.buffer.getReadPointer(ch), rig.buffer.getReadPointer(ch) + block);
        }

        return out;
    }

    void compareChannels(bool mono)
    {
        const int threads = std::min(4, VoiceThreads::hardwareThreads());

        for (int m = 0; m < (int)OscMode::Count; ++m)
        {
            const auto* chip = GuiTestChips::byModeName(getModeName((OscMode)m));

            if (chip == nullptr) continue;

            const std::string modeName(chip->modeName);

            CAPTURE(modeName);

            const auto single = renderChannel(m, *chip, 1, mono);
            const auto multi = renderChannel(m, *chip, threads, mono);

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
    }

    // 和音を鳴らせるいちばん前のチャンネル。RHYTHM はパッドを 1 つ鳴らすだけで、分けるほどの声が無い
    const GuiTestChips::Entry* firstChordChannel(int& mode)
    {
        for (int m = 0; m < (int)OscMode::Count; ++m)
        {
            const auto* c = GuiTestChips::byModeName(getModeName((OscMode)m));

            if (c == nullptr || juce::String(c->modeName) == "RHYTHM") continue;

            mode = m;

            return c;
        }

        return nullptr;
    }

    // UNISON 8・8 音を blocks ブロック鳴らし、1 ブロックにかかった時間 (ms) の中央値を返す
    double timeBlocks(int mode, const GuiTestChips::Entry& chip, int threads)
    {
        constexpr int block = 512;
        constexpr int blocks = 12;

        ThreadsRig rig(kRate, block, threads);

        rig.noteOn(rig.prepare(mode, chip, 8, 8));

        // 立ち上がりの 2 ブロックは数えない
        rig.run();
        rig.run();

        std::vector<double> ms;

        for (int b = 0; b < blocks; ++b)
        {
            const auto t0 = std::chrono::steady_clock::now();

            rig.run();

            ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
        }

        std::sort(ms.begin(), ms.end());

        return ms[ms.size() / 2];
    }
}

TEST_CASE("声を CPU スレッドで分けて鳴らしても、どのチャンネルも 1 スレッドのときと同じに鳴る")
{
    // このマシンで 2 スレッド以上を使えないときは、分けて鳴らす道が通らない
    if (VoiceThreads::hardwareThreads() < 2) return;

    compareChannels(false);
}

TEST_CASE("MONO でも分けて鳴らし、1 スレッドのときと同じに鳴る (UNISON の声を分ける)")
{
    if (VoiceThreads::hardwareThreads() < 2) return;

    compareChannels(true);
}

TEST_CASE("声を CPU スレッドで分けると、UNISON 8・8 音が速くなる")
{
    // 4 スレッド使えないマシンでは、速さを比べない
    if (VoiceThreads::hardwareThreads() < 4) return;

    // 和音を鳴らせるいちばん前のチャンネル (FM を持つプラグインでは FM) で測る
    int mode = -1;
    const auto* chip = firstChordChannel(mode);

    REQUIRE(chip != nullptr);
    const std::string modeName(chip->modeName);

    CAPTURE(modeName);

    const int threads = std::min(8, VoiceThreads::hardwareThreads());
    const double single = timeBlocks(mode, *chip, 1);
    const double multi = timeBlocks(mode, *chip, threads);

    MESSAGE(modeName <<": 1 スレッド " << single << " ms, " << threads << " スレッド " << multi << " ms / ブロック (512 サンプル = 10.67 ms)");

    // ほかのテストと同時に走っていても崩れないよう、余裕を見て「2/3 より速い」。
    // 1 スレッドで 1ms に満たない軽さでは、起こして待つ手間に埋もれて比べられない
    if (single >= 1.0) CHECK(multi < single * (2.0 / 3.0));

#if defined(NDEBUG)
    // 最適化したビルドでは、1 ブロックの長さ (512 / 48000 秒) に間に合う
    CHECK(multi < 512.0 / kRate * 1000.0);
#endif
}

TEST_CASE("スレッド数を変えた直後のブロックも、取りこぼさずに鳴らし終える")
{
    // 働き手が立ち上がる前にブロックが来ると、合図を取りこぼして呼んだ側が待ち続けていた。
    // 作り直した直後に鳴らすのを何度も繰り返し、止まらないことを見る
    if (VoiceThreads::hardwareThreads() < 3) return;

    int mode = -1;
    const auto* chip = firstChordChannel(mode);

    REQUIRE(chip != nullptr);

    constexpr int block = 64;

    ThreadsRig rig(kRate, block, 2);

    rig.noteOn(rig.prepare(mode, *chip, 4, 4));

    for (int i = 0; i < 200; ++i)
    {
        rig.plugin->voiceThreadsSetting.count = 2 + (i % 2);
        rig.plugin->syncVoiceThreads();
        rig.run();
    }

    CHECK(rig.plugin->voiceThreadsSetting.threads(VoiceThreads::hardwareThreads()) >= 2);
}

TEST_CASE("声を分けるスレッド数の設定は、既定で切。数はこの PC の論理プロセッサーの数までに抑える")
{
    VoiceThreadsSetting setting;

    CHECK_FALSE(setting.use);
    CHECK(setting.threads(16) == 1);

    setting.use = true;
    setting.count = 999;
    setting.clamp(4);
    CHECK(setting.count == 4);
    CHECK(setting.threads(4) == 4);

    setting.count = 0;
    setting.clamp(4);
    CHECK(setting.count == 2);

    // 1 スレッドしか無いマシンでは、入れても 1
    setting.clamp(1);
    CHECK(setting.threads(1) == 1);
}
