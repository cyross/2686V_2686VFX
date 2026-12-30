// ============================================================================
// オペレーター単位のステレオ化 (OP STEREO, 4.5.0)
// ============================================================================
// OPZX7 / OP24 のオペレーターを左右 (PAN) と前後 (DEPTH) に置く。効くのはキャリアの
// 出力だけで、変調は変わらない。切のあいだと、入れても中央・手前のままなら前と同じに鳴る。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Core/Gpu/GpuOpenCl.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Processor/ProcessorParamMod.h"
#include "Shared/Core/Synth/StepTable.h"
#include "Shared/Gui/Components/StageWave/StageWaveRender.h"

#include "./EditorTestAccess.h"

#if __has_include("Gui/Op24/GuiOp24.h")
#include "Gui/Op24/GuiOp24.h"
using StereoGui = GuiOp24;
#else
#include "Gui/Opzx7/GuiOpzx7.h"
using StereoGui = GuiOpzx7;
#endif

namespace
{
    constexpr double kRate = 48000.0;
    constexpr int kBlock = 480;

    struct Chip
    {
        int mode = -1;
        juce::String prefix;
        int ops = 0;
    };

    // OPZX7 か OP24 を持つ本だけ
    Chip stereoChip()
    {
        for (int m = 0; m < (int)OscMode::Count; ++m) {
            const auto name = getModeName((OscMode)m);

            if (name == "OPZX7") return { m, "OPZX7", 8 };
            if (name == "OP24") return { m, "OP24", 24 };
        }

        return {};
    }

    struct Sound
    {
        std::vector<float> l, r;
        int latency = 0;
    };

    double rms(const std::vector<float>& v)
    {
        double sum = 0.0;

        for (float x : v) sum += (double)x * (double)x;

        return std::sqrt(sum / (double)std::max<size_t>(1, v.size()));
    }

    // a を offset だけ遅らせたものとの、いちばん大きな差
    float maxDiff(const std::vector<float>& a, const std::vector<float>& b, int offset = 0)
    {
        float diff = 0.0f;

        for (size_t i = 0; i < a.size() && i + (size_t)offset < b.size(); ++i) diff = std::max(diff, std::abs(a[i] - b[i + (size_t)offset]));

        return diff;
    }

    // 行列を渡す口は、持っている音源で名前が違う
    template <typename Plugin>
    void setMatrix(Plugin& p, const FmAlgState& st)
    {
        if constexpr (requires { p.setOp24AlgMatrix(st); }) {
            p.setOp24AlgMatrix(st);
        }
        else if constexpr (requires { p.setOpzx7AlgMatrix(st); }) {
            p.setOpzx7AlgMode(1);
            p.setOpzx7AlgMatrix(st);
        }
    }

    template <typename Plugin>
    void setGpu(Plugin& p, bool on)
    {
        if constexpr (requires { p.opzx7Load.gpu; }) p.opzx7Load.gpu = on;
    }

    struct Rig
    {
        Chip chip;
        std::unique_ptr<AudioPlugin2686V> plugin{ std::make_unique<AudioPlugin2686V>() };

        explicit Rig(const Chip& c, bool gpu = false) : chip(c)
        {
            setGpu(*plugin, gpu);
            plugin->setRateAndBufferSizeDetails(kRate, kBlock);
            plugin->prepareToPlay(kRate, kBlock);
            set("MODE", (float)chip.mode);
        }

        void set(const juce::String& id, float value)
        {
            auto* p = plugin->apvts.getParameter(id);

            REQUIRE_MESSAGE(p != nullptr, id.toStdString());

            p->setValueNotifyingHost(p->convertTo0to1(value));
        }

        void stereo(bool on) { set(chip.prefix + "_STEREO_EN", on ? 1.0f : 0.0f); }
        void pan(int op, float v) { set(chip.prefix + "_OP" + juce::String(op) + "_ST_PAN", v); }
        void depth(int op, float v) { set(chip.prefix + "_OP" + juce::String(op) + "_ST_DEPTH", v); }

        Sound play(int blocks = 30)
        {
            Sound s;
            juce::AudioBuffer<float> buffer(2, kBlock);

            for (int b = 0; b < blocks; ++b) {
                juce::MidiBuffer midi;

                if (b == 1) for (int n : { 48, 60, 67 }) midi.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8)100), 0);
                if (b == blocks * 2 / 3) for (int n : { 48, 60, 67 }) midi.addEvent(juce::MidiMessage::noteOff(1, n), 0);

                buffer.clear();
                plugin->processBlock(buffer, midi);

                s.l.insert(s.l.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + kBlock);
                s.r.insert(s.r.end(), buffer.getReadPointer(1), buffer.getReadPointer(1) + kBlock);
            }

            s.latency = plugin->getLatencySamples();

            return s;
        }
    };

    // OP1 -> OP2 (キャリア)、OP3 はキャリアだけ、OP4 はキャリアとモジュレーター (OP5 へ) を兼ねる
    FmAlgState matrix(int ops)
    {
        FmAlgState st;

        st.numOps = ops;
        st.isCarrier[1] = st.isCarrier[2] = st.isCarrier[3] = st.isCarrier[4] = true;
        st.mod[0][1] = true;
        st.mod[3][4] = true;
        st.fbMod[0][0] = true;

        return st;
    }

    // 設定してから鳴らす
    template <typename Setup>
    Sound render(const Chip& chip, Setup&& setup, bool gpu = false)
    {
        Rig rig(chip, gpu);

        setMatrix(*rig.plugin, matrix(chip.ops));
        setup(rig);

        return rig.play();
    }
}

TEST_CASE("OP STEREO: 切のあいだと、中央・手前のままなら、前と同じに鳴る")
{
    const auto chip = stereoChip();

    if (chip.mode < 0) return;

    const auto base = render(chip, [](Rig&) {});

    REQUIRE(rms(base.l) > 1.0e-3);

    // 切のまま PAN と DEPTH を動かしても変わらない
    const auto off = render(chip, [&](Rig& r) {
        for (int op = 0; op < chip.ops; ++op) { r.pan(op, -1.0f); r.depth(op, 1.0f); }
    });

    CHECK(maxDiff(base.l, off.l) == 0.0f);
    CHECK(maxDiff(base.r, off.r) == 0.0f);

    const auto centre = render(chip, [](Rig& r) { r.stereo(true); });

    CHECK(maxDiff(base.l, centre.l) == 0.0f);
    CHECK(maxDiff(base.r, centre.r) == 0.0f);
}

TEST_CASE("OP STEREO: PAN は反対側だけを下げ、DEPTH は奥ほど小さくする")
{
    const auto chip = stereoChip();

    if (chip.mode < 0) return;

    const auto base = render(chip, [](Rig&) {});

    auto allPan = [&](float v) {
        return render(chip, [&](Rig& r) { r.stereo(true); for (int op = 0; op < chip.ops; ++op) r.pan(op, v); });
    };

    const auto left = allPan(-1.0f);
    const auto right = allPan(1.0f);

    CHECK(maxDiff(base.l, left.l) == 0.0f);
    CHECK(rms(left.r) == 0.0);
    CHECK(maxDiff(base.r, right.r) == 0.0f);
    CHECK(rms(right.l) == 0.0);

    double last = rms(base.l);

    for (float d : { 0.25f, 0.5f, 1.0f }) {
        const auto far = render(chip, [&](Rig& r) { r.stereo(true); for (int op = 0; op < chip.ops; ++op) r.depth(op, d); });
        const double level = rms(far.l);

        CHECK(level > 0.0);
        CHECK(level < last);
        CHECK(maxDiff(far.l, far.r) == 0.0f);

        last = level;
    }
}

TEST_CASE("OP STEREO: 変調はモノラルのまま。モジュレーターの位置は音に出ない")
{
    const auto chip = stereoChip();

    if (chip.mode < 0) return;

    const auto base = render(chip, [](Rig& r) { r.stereo(true); });

    // OP1 は変調だけ
    const auto modulator = render(chip, [](Rig& r) { r.stereo(true); r.pan(0, -1.0f); r.depth(0, 1.0f); });

    CHECK(maxDiff(base.l, modulator.l) == 0.0f);
    CHECK(maxDiff(base.r, modulator.r) == 0.0f);

    // OP4 はキャリアも兼ねる。左へ振ると右からは消えるが、右に残る OP5 への変調は変わらない
    const auto only5 = render(chip, [](Rig& r) {
        r.stereo(true);
        for (int op : { 1, 2, 3 }) r.pan(op, -1.0f);
        r.pan(4, 1.0f);
    });
    const auto only5Deep = render(chip, [](Rig& r) {
        r.stereo(true);
        for (int op : { 1, 2, 3 }) { r.pan(op, -1.0f); r.depth(op, 1.0f); }
        r.pan(4, 1.0f);
    });

    CHECK(rms(only5.r) > 1.0e-4);
    CHECK(maxDiff(only5.r, only5Deep.r) == 0.0f);
}

TEST_CASE("OP STEREO: GPU で鳴らしても CPU と同じ左右になる")
{
    const auto chip = stereoChip();

    if (chip.mode < 0 || !GpuCl::status().available) return;

    auto setup = [](Rig& r) {
        r.stereo(true);
        r.pan(1, -0.7f);
        r.pan(2, 0.4f);
        r.depth(2, 0.6f);
        r.pan(3, 1.0f);
        r.depth(4, 1.0f);
    };

    const auto cpu = render(chip, setup);
    const auto gpu = render(chip, setup, true);

    REQUIRE(cpu.latency == 0);
    REQUIRE(gpu.latency > 0);

    const float peak = std::abs(*std::max_element(cpu.l.begin(), cpu.l.end()));

    // 左右がちゃんと違う音になっている
    CHECK(maxDiff(cpu.l, cpu.r) > 0.1f * peak);

    CHECK(maxDiff(cpu.l, gpu.l, gpu.latency) < 1.0e-3f * peak);
    CHECK(maxDiff(cpu.r, gpu.r, gpu.latency) < 1.0e-3f * peak);
}

TEST_CASE("OP STEREO: 生成過程プレビューは、OP ごとの枠を変えず、①② にも左右の違いを出す")
{
    const auto chip = stereoChip();

    if (chip.mode < 0) return;

    // 全キャリアを左端へ。sides は 0: 切、1: 入 (中央)、2: 入 (左端)
    auto build = [&](int sides) {
        Rig rig(chip);

        setMatrix(*rig.plugin, matrix(chip.ops));

        // プレビューは FX まで通すので、左右を変える FX は切のまま (初期値) で比べる
        rig.stereo(sides > 0);

        if (sides == 2) for (int op = 0; op < chip.ops; ++op) rig.pan(op, -1.0f);

        StageWaveRender::Options options;

        options.pattern.bars = 1;
        options.releaseTail = false;

        auto job = StageWaveRender::prepare(*rig.plugin, options);

        REQUIRE(job != nullptr);

        return StageWaveRender::run(*job);
    };

    const auto off = build(0);
    const auto centre = build(1);
    const auto left = build(2);

    const auto stage = [](const StageWaveRender::Result& r, int s) -> const GenWaveRender::Wave& { return r.stages[(size_t)s]; };

    REQUIRE(rms(stage(off, StageWaveRender::stageCore).left) > 1.0e-3);

    // 入れても中央なら、どの段も同じ
    for (int s : { (int)StageWaveRender::stageRaw, (int)StageWaveRender::stageCore, (int)StageWaveRender::stageFx }) {
        CHECK(maxDiff(stage(off, s).left, stage(centre, s).left) == 0.0f);
        CHECK(maxDiff(stage(off, s).right, stage(centre, s).right) == 0.0f);
    }

    // OP ごとの枠 (変調前・変調後) は位置を付ける前の音なので変わらない
    for (int op = 0; op < 5; ++op) {
        CHECK(maxDiff(off.row1[(size_t)op].left, left.row1[(size_t)op].left) == 0.0f);
        CHECK(maxDiff(off.row2[(size_t)op].left, left.row2[(size_t)op].left) == 0.0f);
    }

    // 切なら 1 本、入なら ①② も L / R を持つ
    CHECK_FALSE(off.isStereo(StageWaveRender::stageRaw));
    CHECK_FALSE(off.isStereo(StageWaveRender::stageCore));
    CHECK(off.isStereo(StageWaveRender::stageFx));
    CHECK(left.isStereo(StageWaveRender::stageRaw));
    CHECK(left.isStereo(StageWaveRender::stageCore));

    // 左端へ振ると、左は切のときのまま、右は消える
    for (int s : { (int)StageWaveRender::stageRaw, (int)StageWaveRender::stageCore, (int)StageWaveRender::stageFx }) {
        CAPTURE(s);
        CHECK(maxDiff(stage(left, s).left, stage(off, s).left) == 0.0f);
        CHECK(rms(stage(left, s).right) == 0.0);
    }
}

TEST_CASE("OP STEREO: PARAM ENV の TARGET は後ろに足し、前の番号をずらさない")
{
    const auto chip = stereoChip();

    if (chip.mode < 0) return;

    const auto& op = ParamModCatalog::opzx7().op;
    const int n = (int)op.size();

    REQUIRE(n > 2);
    CHECK(op[(size_t)(n - 3)].label == "SSG HW PITCH ENV PERIOD");
    CHECK(op[(size_t)(n - 2)].label == "STEREO PAN");
    CHECK(op[(size_t)(n - 1)].label == "STEREO DEPTH");

    // PAN を左端へ動かすと右から消える
    auto withEnv = [&](bool on, bool releaseLeft) {
        return render(chip, [&](Rig& r) {
            r.stereo(true);

            for (int o = 0; o < chip.ops; ++o) {
                const auto p = chip.prefix + "_OP" + juce::String(o) + "_PRMENV";
                auto* table = r.plugin->stepTables.find(p);

                REQUIRE(table != nullptr);

                table->setSetValue(n - 2, StepTable::setStl, 0.0f);
                table->setSetValue(n - 2, 1, 0.0f);
                if (releaseLeft) table->setSetValue(n - 2, StepTable::setLr, 0.0f);

                r.set(p + "_TARGET", (float)(n - 2));
                r.set(p + "_STEPS", 1.0f);
                r.set(p + "_ENABLE", on ? 1.0f : 0.0f);
            }
        });
    };

    // play() は 1 つめのブロックで押し、20 個めのブロックで離す
    const auto held = [](const std::vector<float>& v) { return rms(std::vector<float>(v.begin(), v.begin() + 20 * kBlock)); };
    const auto released = [](const std::vector<float>& v) { return rms(std::vector<float>(v.begin() + 20 * kBlock, v.end())); };

    const auto still = withEnv(false, false);
    const auto moved = withEnv(true, false);

    CHECK(held(still.r) > 1.0e-3);
    CHECK(held(moved.l) > 1.0e-3);
    CHECK(held(moved.r) == 0.0);

    // 離したあとは LR へ向かう。LR の初期値は指し先の初期値 (PAN は中央) なので、右からも鳴る
    CHECK(released(moved.r) > 1.0e-3);

    // LR も左端なら、離したあとも右は鳴らない
    const auto stay = withEnv(true, true);

    CHECK(released(stay.l) > 1.0e-3);
    CHECK(rms(stay.r) == 0.0);
}

namespace
{
    juce::Component* findById(juce::Component* root, const juce::String& id)
    {
        for (auto* c : root->getChildren()) {
            if (c->getComponentID() == id) return c;
            if (auto* hit = findById(c, id)) return hit;
        }

        return nullptr;
    }

    StereoGui* findGui(juce::Component* c)
    {
        if (auto* g = dynamic_cast<StereoGui*>(c)) return g;

        for (auto* child : c->getChildren()) {
            if (auto* g = findGui(child)) return g;
        }

        return nullptr;
    }

    // 全タブから、音源の画面と、パラメータ id の部品を探す
    void locate(AudioPlugin2686VEditor& ed, const juce::String& id, juce::Component*& part, StereoGui*& gui)
    {
        part = nullptr;
        gui = nullptr;

        auto& tabs = EditorTestAccess::tabs(ed);

        for (int i = 0; i < tabs.getNumTabs() && gui == nullptr; ++i) {
            if (auto* root = tabs.getTabContentComponent(i)) gui = findGui(root);
        }

        if (gui != nullptr) part = findById(gui, id);
    }
}

TEST_CASE("OP STEREO: つまみはキャリアのときだけ動かせ、ファイルへ書いて読み戻せる")
{
    const auto chip = stereoChip();

    if (chip.mode < 0) return;

    auto plugin = std::make_unique<AudioPlugin2686V>();

    setMatrix(*plugin, matrix(chip.ops));
    EditorTestAccess::unfoldAllGroups(plugin->apvts);

    std::unique_ptr<juce::AudioProcessorEditor> editor(plugin->createEditor());
    auto& ed = *static_cast<AudioPlugin2686VEditor*>(editor.get());

    EditorTestAccess::materializeAll(ed);

    auto& apvts = plugin->apvts;
    auto set = [&](const juce::String& id, float v) {
        auto* p = apvts.getParameter(id);

        REQUIRE_MESSAGE(p != nullptr, id.toStdString());

        p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    auto get = [&](const juce::String& id) { return apvts.getRawParameterValue(id)->load(); };

    juce::Component* pan = nullptr;
    StereoGui* gui = nullptr;

    // 開いたときの TARGET は OP1
    locate(ed, chip.prefix + "_OP0_ST_PAN", pan, gui);

    REQUIRE(pan != nullptr);

    CHECK_FALSE(pan->isEnabled());

    set(chip.prefix + "_STEREO_EN", 1.0f);
    CHECK_FALSE(pan->isEnabled()); // OP1 はキャリアではない

    auto carriers = matrix(chip.ops);

    carriers.isCarrier[0] = true;

    // キャリアにして画面を作り直すと動かせる
    editor.reset();
    setMatrix(*plugin, carriers);
    editor.reset(plugin->createEditor());

    auto& ed2 = *static_cast<AudioPlugin2686VEditor*>(editor.get());

    EditorTestAccess::materializeAll(ed2);
    locate(ed2, chip.prefix + "_OP0_ST_PAN", pan, gui);

    REQUIRE(pan != nullptr);
    REQUIRE(gui != nullptr);
    CHECK(pan->isEnabled());

    set(chip.prefix + "_STEREO_EN", 0.0f);
    CHECK_FALSE(pan->isEnabled());
    set(chip.prefix + "_STEREO_EN", 1.0f);

    // チャンネルのファイル
    const auto last = chip.prefix + "_OP" + juce::String(chip.ops - 1);

    set(last + "_ST_PAN", -0.5f);
    set(last + "_ST_DEPTH", 0.75f);

    const juce::TemporaryFile temp(".json");

    gui->writeChParamFile(temp.getFile());
    REQUIRE(temp.getFile().existsAsFile());

    set(chip.prefix + "_STEREO_EN", 0.0f);
    set(last + "_ST_PAN", 0.0f);
    set(last + "_ST_DEPTH", 0.0f);

    gui->applyChParamFile(temp.getFile());

    CHECK(get(chip.prefix + "_STEREO_EN") == 1.0f);
    CHECK(get(last + "_ST_PAN") == doctest::Approx(-0.5f).epsilon(0.01));
    CHECK(get(last + "_ST_DEPTH") == doctest::Approx(0.75f).epsilon(0.01));
}
