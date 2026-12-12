#include "doctest/doctest.h"

#include <algorithm>

#include "Shared/Effect/Envelope/Amp/Adsr/EnvAmpAdsr.h"
#include "Shared/Effect/Envelope/Amp/Opzx7Adddr/EnvOpzx7Adddr.h"
#include "Shared/Synth/Opzx7/SynthOpzx7.h"

// ============================================================================
// AMP ENV の AL (アタックが登り着くレベル。4.5.0)
// ============================================================================
// USE AL を切っていれば、AL の値にかかわらず 4.4.1 までと同じく 1.0 まで登る。
// 入れていれば AL まで登り、そこから SL (D1L) へ向かう (AL が低ければ上がる)。

namespace
{
    constexpr double kRate = 48000.0;

    struct Trace
    {
        float peak = 0.0f;       // アタックのいちばん高いところ
        float afterDecay = 0.0f; // ディケイを走り終えたあと
    };

    Trace runAdsr(bool alEnable, float al, float sl)
    {
        AmpAdsrEnv env;
        env.prepare(kRate);

        AmpAdsrParams p;
        p.stl = 0.0f;
        p.ar = 0.01f;
        p.dr = 0.05f;
        p.sl = sl;
        p.rr = 0.1f;
        p.al = al;
        p.alEnable = alEnable;

        env.setParameters(p);

        Trace t;

        float level = env.noteOn();

        // アタック (0.01 秒 = 480 サンプル) のぶんだけ見る
        for (int i = 0; i < 480 + 2; ++i) {
            level = env.process(level);
            t.peak = std::max(t.peak, level);
        }

        for (int i = 0; i < (int)(kRate * 0.2); ++i) level = env.process(level);

        t.afterDecay = level;

        return t;
    }

    Trace runOpzx7(bool alEnable, float al, float d1l)
    {
        Opzx7Adddr env;
        env.prepare(1, kRate);

        Opzx7AdddrParams p;
        p.rgEnable = false;
        p.real.ar = 0.01f;
        p.real.d1r = 0.05f;
        p.real.d1l = d1l;
        p.real.d2r = 0.0f;
        p.real.rr = 0.1f;
        p.real.tl = 1.0f;
        p.al = al;
        p.alEnable = alEnable;

        env.setParameters(p);

        Trace t;

        float level = 0.0f;

        env.noteOn(1.0f, 60);
        env.updateIncrements(60);

        for (int i = 0; i < 480 + 2; ++i) {
            level = env.updateEnvelopeState(level);
            t.peak = std::max(t.peak, level);
        }

        for (int i = 0; i < (int)(kRate * 0.2); ++i) level = env.updateEnvelopeState(level);

        t.afterDecay = level;

        return t;
    }
}

TEST_CASE("AMP ENV: USE AL を切っていれば AL の値にかかわらず 1.0 まで登る")
{
    const auto off = runAdsr(false, 0.2f, 0.5f);

    CHECK(off.peak == doctest::Approx(1.0f));
    CHECK(off.afterDecay == doctest::Approx(0.5f));
}

TEST_CASE("AMP ENV: USE AL を入れると AL まで登り、SL へ向かう")
{
    // AL が SL より高い: 下がって SL
    const auto high = runAdsr(true, 0.6f, 0.3f);

    CHECK(high.peak == doctest::Approx(0.6f).epsilon(0.01));
    CHECK(high.afterDecay == doctest::Approx(0.3f));

    // AL が SL より低い: 上がって SL
    const auto low = runAdsr(true, 0.2f, 0.8f);

    CHECK(low.peak <= 0.8f + 1.0e-4f);
    CHECK(low.afterDecay == doctest::Approx(0.8f));
}

TEST_CASE("OPZX7 のオペレーター: USE AL を切っていれば 1.0、入れると AL で登り終える")
{
    const auto off = runOpzx7(false, 0.2f, 0.5f);

    CHECK(off.peak == doctest::Approx(1.0f));
    CHECK(off.afterDecay == doctest::Approx(0.5f));

    const auto high = runOpzx7(true, 0.4f, 0.25f);

    CHECK(high.peak == doctest::Approx(0.4f));
    CHECK(high.afterDecay == doctest::Approx(0.25f));

    const auto low = runOpzx7(true, 0.3f, 0.7f);

    CHECK(low.afterDecay == doctest::Approx(0.7f));
}

// ============================================================================
// 生成過程プレビュー: アルゴリズムで出力へ届かない OP は作らない (4.5.0)
// ============================================================================
namespace
{
    using Routes = std::array<Opzx7Core::OpRoutingConfig, Opzx7PrValue::ops>;

    Routes emptyRoutes()
    {
        Routes r{};

        for (auto& c : r) {
            c.modCount = 0;
            c.fbModCount = 0;
            c.outLevel = 0.0f;
        }

        return r;
    }

    void connect(Routes& r, int src, int dest) { r[(size_t)dest].mods[(size_t)r[(size_t)dest].modCount++] = { src, 1.0f, true }; }
    void feedback(Routes& r, int src, int dest) { r[(size_t)dest].fbMods[(size_t)r[(size_t)dest].fbModCount++] = { src, 1.0f, false }; }
}

TEST_CASE("OPZX7: キャリアにもモジュレーターにもなっていない OP は窓で使わない扱い (マトリックス)")
{
    auto r = emptyRoutes();

    // OP1 がキャリア、OP2 → OP1、OP3 は OP2 へのフィードバックだけ、
    // OP5 は OP4 (どこにもつながらない) へ。OP6〜8 は何もしない
    r[0].outLevel = 1.0f;
    connect(r, 1, 0);
    feedback(r, 2, 1);
    connect(r, 4, 3);

    const auto used = Opzx7Core::reachableOps(r);

    CHECK(used[0]);
    CHECK(used[1]);
    CHECK(used[2]);
    CHECK_FALSE(used[3]);
    CHECK_FALSE(used[4]);
    CHECK_FALSE(used[5]);
    CHECK_FALSE(used[6]);
    CHECK_FALSE(used[7]);
}

TEST_CASE("OPZX7: 固定のアルゴリズム 00 (OP1→2→3→4、OP1 の自己フィードバック) は OP1〜4 だけ使う")
{
    auto r = emptyRoutes();

    r[3].outLevel = 1.0f;
    connect(r, 0, 1);
    connect(r, 1, 2);
    connect(r, 2, 3);
    feedback(r, 0, 0);

    const auto used = Opzx7Core::reachableOps(r);

    for (int i = 0; i < 4; ++i) CHECK(used[(size_t)i]);
    for (int i = 4; i < Opzx7PrValue::ops; ++i) CHECK_FALSE(used[(size_t)i]);
}
