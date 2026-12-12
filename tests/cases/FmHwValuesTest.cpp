#include "doctest/doctest.h"

#include <cmath>

#include "Shared/Effect/Envelope/Amp/FmRgAdssr/EnvFmRgAdssr.h"
#include "Shared/Effect/Envelope/Amp/FmRgAdddr/EnvFmRgAdddr.h"
#include "Shared/Effect/Envelope/Amp/OplAdsr/EnvOplAdsr.h"
#include "Shared/Effect/Envelope/Amp/Opzx7Adddr/EnvOpzx7Adddr.h"
#include "Shared/Effect/Detune/DetuneHw.h"
#include "Shared/Effect/Detune/Opn/DetuneOpn.h"
#include "Shared/Effect/Detune/Opm/DetuneOpm.h"

// ============================================================================
// SETTINGS の「FM のレートと DT を実機の値にする」(4.5.0)
// ============================================================================
// 切っていれば 4.4.1 までと同じ値、入れていれば
// - RR 0・1 を 5 秒に決め打ちせず式どおりにする
// - 実効レート 60 以上も同じ式で短くする
// - OPNA・OPN の DT / OPM の DT1 を実機の向きと、キーコードで決まる Hz で足す

namespace
{
    constexpr double kRate = 48000.0;

    // AR 31 で立ち上げ、DR 0 で 1.0 に留めてから離し、鳴り止むまでのサンプル数
    int opnReleaseSamples(int rr, bool hw)
    {
        FmRgAdssr env;
        env.prepare(0, kRate);
        env.setParamMax(31, 31, 31, 15, 15, 127);
        env.setHardwareRates(hw);

        FmRgAdssrParams p;
        p.ar = 31;
        p.dr = 0;
        p.sl = 0;
        p.rr = rr;

        env.setParameters(p);

        float level = 0.0f;

        env.noteOn(1.0f, 0);
        env.updateIncrementsWithKeyScale(0); // KS で足されるぶんを 0 にする (ノート 0)

        for (int i = 0; i < 1000; ++i) level = env.updateEnvelopeState(level);

        REQUIRE(level == doctest::Approx(1.0f));

        env.noteOff();

        int n = 0;

        while (env.isPlaying() && n < 2000000) { level = env.updateEnvelopeState(level); ++n; }

        return n;
    }

    // AR 31 で立ち上げ、DR (SL 15 で 0 まで) で落ち切るまでのサンプル数
    int opnDecaySamples(int dr, bool hw)
    {
        FmRgAdssr env;
        env.prepare(0, kRate);
        env.setParamMax(31, 31, 31, 15, 15, 127);
        env.setHardwareRates(hw);

        FmRgAdssrParams p;
        p.ar = 31;
        p.dr = dr;
        p.sl = 15;
        p.rr = 15;

        env.setParameters(p);

        float level = 0.0f;

        env.noteOn(1.0f, 0);
        env.updateIncrementsWithKeyScale(0); // KS で足されるぶんを 0 にする (ノート 0)

        while (level < 1.0f) level = env.updateEnvelopeState(level);

        int n = 0;

        while (level > 0.0f && n < 100000) { level = env.updateEnvelopeState(level); ++n; }

        return n;
    }
}

TEST_CASE("実機の値: 切っているあいだは RR 0・1 が 5 秒、入れると式どおりの長さになる (4.5.0)")
{
    // 切: 0 と 1 は 5 秒、2 は式どおり (最大 15 では 3.686 秒)
    CHECK(opnReleaseSamples(0, false) == doctest::Approx(5.0 * kRate).epsilon(0.01));
    CHECK(opnReleaseSamples(1, false) == doctest::Approx(5.0 * kRate).epsilon(0.01));

    // 入: 実効レート 0 は 0.0003 × 2^15 × 1.5 = 14.75 秒、1 (実効 4) は 7.373 秒
    const int r0 = opnReleaseSamples(0, true);
    const int r1 = opnReleaseSamples(1, true);
    const int r2 = opnReleaseSamples(2, true);

    CHECK(r0 == doctest::Approx(14.7456 * kRate).epsilon(0.01));
    CHECK(r1 == doctest::Approx(7.3728 * kRate).epsilon(0.01));

    // 値が大きいほど短い
    CHECK(r0 > r1);
    CHECK(r1 > r2);
}

TEST_CASE("実機の値: 入れると実効レート 60 以上も同じ式で短くなる (4.5.0)")
{
    // 切: DR 30・31 (実効 60・63) は 0.001 秒で、DR 29 (実効 58) より遅い
    CHECK(opnDecaySamples(31, false) > opnDecaySamples(29, false));

    // 入: 値が大きいほど速い
    const int d28 = opnDecaySamples(28, true);
    const int d29 = opnDecaySamples(29, true);
    const int d30 = opnDecaySamples(30, true);
    const int d31 = opnDecaySamples(31, true);

    CHECK(d28 >= d29);
    CHECK(d29 >= d30);
    CHECK(d30 >= d31);
    CHECK(d31 < opnDecaySamples(31, false));
}

TEST_CASE("実機の値: OPM・OPL のエンベロープも切り替わる (4.5.0)")
{
    auto opmRelease = [](bool hw) {
        FmRgAdddr env;
        env.prepare(0, kRate);
        env.setParamMax(31, 31, 31, 15, 15, 127);
        env.setHardwareRates(hw);

        FmRgAdddrParams p;
        p.ar = 31;
        p.d1r = 0;
        p.rr = 1;
        env.setParameters(p);

        float level = 0.0f;
        env.noteOn(1.0f, 0);
        env.updateIncrementsWithKeyScale(0); // KS で足されるぶんを 0 にする (ノート 0)
        for (int i = 0; i < 1000; ++i) level = env.updateEnvelopeState(level);
        env.noteOff();

        int n = 0;
        while (env.isPlaying() && n < 2000000) { level = env.updateEnvelopeState(level); ++n; }
        return n;
    };

    CHECK(opmRelease(false) == doctest::Approx(5.0 * kRate).epsilon(0.01));
    CHECK(opmRelease(true) == doctest::Approx(7.3728 * kRate).epsilon(0.01));

    auto oplRelease = [](bool hw) {
        OplAdsr env;
        env.prepare(0, kRate);
        env.setParamMax(15, 15, 15, 15, 63);
        env.setHardwareRates(hw);

        OplAdsrParams p;
        p.ar = 15;
        p.dr = 0;
        p.sl = 0;
        p.rr = 1;
        env.setParameters(p);

        float level = 0.0f;
        env.noteOn(1.0f, 0);
        env.updateIncrementsWithKeyScale(0); // KS で足されるぶんを 0 にする (ノート 0)
        for (int i = 0; i < 1000; ++i) level = env.updateEnvelopeState(level);
        env.noteOff();

        int n = 0;
        while (env.isPlaying() && n < 2000000) { level = env.updateEnvelopeState(level); ++n; }
        return n;
    };

    CHECK(oplRelease(false) == doctest::Approx(5.0 * kRate).epsilon(0.01));
    CHECK(oplRelease(true) == doctest::Approx(7.3728 * kRate).epsilon(0.01));
}

TEST_CASE("実機の値: DT1 のキーコードと足す Hz (4.5.0)")
{
    // A4 (440Hz) は OPN 系・OPM ともキーコード 4 × 4 + 2
    CHECK(DetuneHw::opnKeyCode(440.0f) == 18);
    CHECK(DetuneHw::opmKeyCode(440.0f) == 18);

    // OPN 系は C から、OPM は C# からオクターブが上がる。C5 (523.25Hz) は OPN で 20、OPM で 19
    CHECK(DetuneHw::opnKeyCode(523.25f) == 20);
    CHECK(DetuneHw::opmKeyCode(523.25f) == 19);

    // OPN 系: G・G# は 1、B は 3
    CHECK(DetuneHw::opnKeyCode(392.0f) == 17);
    CHECK(DetuneHw::opnKeyCode(493.88f) == 19);

    // 下限と上限 (オクターブは 0〜7 に収める。12kHz はノート 126 で、OPM ではオクターブ 7 の E〜F#)
    CHECK(DetuneHw::opnKeyCode(8.0f) == 0);
    CHECK(DetuneHw::opmKeyCode(12000.0f) == 29);

    // 1〜3 で上げ、5〜7 で同じだけ下げる。0 と 4 はずらさない
    CHECK(DetuneHw::offsetHz(0, 31, DetuneHw::opnUnitHz) == 0.0f);
    CHECK(DetuneHw::offsetHz(4, 31, DetuneHw::opnUnitHz) == 0.0f);
    CHECK(DetuneHw::offsetHz(3, 31, DetuneHw::opnUnitHz) == doctest::Approx(22.0 * DetuneHw::opnUnitHz));
    CHECK(DetuneHw::offsetHz(7, 31, DetuneHw::opnUnitHz) == doctest::Approx(-22.0 * DetuneHw::opnUnitHz));
    CHECK(DetuneHw::offsetHz(1, 18, DetuneHw::opmUnitHz) == doctest::Approx(3.0 * DetuneHw::opmUnitHz));
}

TEST_CASE("実機の値: OPN 系の DT と OPM の DT1 は、入れると実機の向きでずれる (4.5.0)")
{
    OpnDetune opn;
    OpnDetuneParams np;
    np.detune = 3;
    np.multiple = 1;
    opn.setParameters(np);

    // 切: 1〜3 は下げる向き (4.4.1 まで)
    CHECK(opn.noteOn(440.0f) < 440.0f);

    // 入: 1〜3 は上げる向き。A4 はキーコード 18 で 9
    opn.setHardwareDt(true);
    CHECK(opn.noteOn(440.0f) == doctest::Approx(440.0 + 9.0 * DetuneHw::opnUnitHz));

    np.detune = 7;
    opn.setParameters(np);
    CHECK(opn.noteOn(440.0f) == doctest::Approx(440.0 - 9.0 * DetuneHw::opnUnitHz));

    OpmDetune opm;
    OpmDetuneParams mp;
    mp.detune = 2;
    mp.multiple = 1;
    opm.setParameters(mp);

    CHECK(opm.noteOn(440.0f) < 440.0f);

    opm.setHardwareDt(true);
    CHECK(opm.noteOn(440.0f) == doctest::Approx(440.0 + 6.0 * DetuneHw::opmUnitHz));
}
