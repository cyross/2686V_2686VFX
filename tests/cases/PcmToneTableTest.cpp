#include "doctest/doctest.h"

#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

#include "Shared/Core/Synth/PcmToneTable.h"

// ============================================================================
// PCM の音色モードで、区間を 1 周期の表へ作り直す (4.5.0)
// ============================================================================
namespace
{
    namespace F = CPV::Pcm::ToneFit;

    constexpr double kPi = 3.14159265358979323846;
    constexpr int N = PcmToneTable::size;

    std::vector<float> build(int fit, const std::vector<float>& region)
    {
        std::vector<float> out;

        PcmToneTable::build(fit, region, out);

        return out;
    }

    // 表の中の第 h 倍音の強さ
    double harmonic(const std::vector<float>& table, int h)
    {
        std::complex<double> sum;

        for (int k = 0; k < N; ++k) sum += (double)table[(size_t)k] * std::polar(1.0, -2.0 * kPi * h * k / N);

        return std::abs(sum) * 2.0 / N;
    }

    double maxError(const std::vector<float>& table, const std::vector<float>& expected)
    {
        double e = 0.0;

        for (int k = 0; k < N; ++k) e = std::max(e, (double)std::abs(table[(size_t)k] - expected[(size_t)k]));

        return e;
    }

    // 周期 period 標本の波 (基音と、強さ second の 2 倍音) を len 標本ぶん
    std::vector<float> periodic(double period, int len, double second = 0.5, double third = 0.0)
    {
        std::vector<float> v((size_t)len);

        for (int i = 0; i < len; ++i) {
            const double t = 2.0 * kPi * i / period;

            v[(size_t)i] = (float)(0.6 * std::sin(t) + 0.6 * second * std::sin(2.0 * t) + 0.6 * third * std::sin(3.0 * t));
        }

        return v;
    }

    std::vector<float> noise(int len)
    {
        std::vector<float> v((size_t)len);
        uint32_t x = 12345u;

        for (auto& s : v) {
            x = x * 1664525u + 1013904223u;
            s = (float)((double)(x >> 8) / (double)(1u << 24) * 2.0 - 1.0) * 0.5f;
        }

        return v;
    }
}

TEST_CASE("PcmToneTable: 表へ作り直すのは平均値・中央値・ピーク・周期平均・倍音抽出だけ")
{
    CHECK_FALSE(PcmToneTable::usesTable(F::decimate));
    CHECK_FALSE(PcmToneTable::usesTable(F::slice));
    CHECK(PcmToneTable::usesTable(F::mean));
    CHECK(PcmToneTable::usesTable(F::median));
    CHECK(PcmToneTable::usesTable(F::peak));
    CHECK(PcmToneTable::usesTable(F::periodAverage));
    CHECK(PcmToneTable::usesTable(F::harmonics));
    CHECK(F::max == F::harmonics);
}

TEST_CASE("PcmToneTable: 平均値・中央値・ピークは 1 点ぶんの標本をそれぞれのやり方でまとめる")
{
    // 1 点ぶん = 3 標本 { x, 0, 0 }。x は 1 周期の正弦
    std::vector<float> region((size_t)N * 3, 0.0f);
    std::vector<float> sine((size_t)N);

    for (int k = 0; k < N; ++k) {
        sine[(size_t)k] = (float)(0.9 * std::sin(2.0 * kPi * k / N));
        region[(size_t)k * 3] = sine[(size_t)k];
    }

    std::vector<float> third(sine);

    for (auto& v : third) v /= 3.0f;

    CHECK(maxError(build(F::peak, region), sine) < 0.01);
    CHECK(maxError(build(F::mean, region), third) < 0.01);
    CHECK(maxError(build(F::median, region), std::vector<float>((size_t)N, 0.0f)) < 0.01);
}

TEST_CASE("PcmToneTable: 区間が表より短ければ、区間全体を引き伸ばす")
{
    // 512 標本で 1 周期の正弦は、表の上でも 1 周期の正弦になる
    std::vector<float> region(512);

    for (int i = 0; i < 512; ++i) region[(size_t)i] = (float)(0.8 * std::sin(2.0 * kPi * i / 512.0));

    std::vector<float> expected((size_t)N);

    for (int k = 0; k < N; ++k) expected[(size_t)k] = (float)(0.8 * std::sin(2.0 * kPi * k / N));

    for (int fit : { F::mean, F::median, F::peak })
        CHECK(maxError(build(fit, region), expected) < 0.01);
}

TEST_CASE("PcmToneTable: 周期平均は素材の 1 周期の形を取り出す")
{
    // 周期 100.5 標本 (小数) の波を 1 秒ぶん。表は頭から 1 周期ぶんの形になる
    const auto region = periodic(100.5, 44100);
    const auto table = build(F::periodAverage, region);

    std::vector<float> expected((size_t)N);

    for (int k = 0; k < N; ++k) {
        const double t = 2.0 * kPi * k / N;

        expected[(size_t)k] = (float)(0.6 * std::sin(t) + 0.3 * std::sin(2.0 * t));
    }

    CHECK(maxError(table, expected) < 0.05);
}

TEST_CASE("PcmToneTable: 周期平均は周期の無い素材では平均値で作る")
{
    const auto region = noise(20000);

    CHECK(build(F::periodAverage, region) == build(F::mean, region));
}

TEST_CASE("PcmToneTable: 倍音抽出は素材の倍音の強さの比を写す")
{
    // 基音と 3 倍音 (半分の強さ)。2 倍音は無い
    const auto region = periodic(100.0, 44100, 0.0, 0.5);
    const auto table = build(F::harmonics, region);

    const double h1 = harmonic(table, 1);

    REQUIRE(h1 > 0.0);
    CHECK(harmonic(table, 3) / h1 == doctest::Approx(0.5).epsilon(0.1));
    CHECK(harmonic(table, 2) / h1 < 0.05);

    // 大きさは素材の実効値にそろう
    double srcPower = 0.0;
    double outPower = 0.0;

    for (float v : region) srcPower += (double)v * v;
    for (float v : table) outPower += (double)v * v;

    CHECK(std::sqrt(outPower / N) == doctest::Approx(std::sqrt(srcPower / (double)region.size())).epsilon(0.02));
}

TEST_CASE("PcmToneTable: 倍音抽出は周期の無い素材でも音になる")
{
    const auto table = build(F::harmonics, noise(20000));

    double power = 0.0;

    for (float v : table) power += (double)v * v;

    CHECK(power > 0.0);
}

TEST_CASE("PcmToneTable: 作ったあとは継ぎ目に段差が無く、直流分も無い")
{
    // 0 から 1 へ上がるだけの区間。そのまま縮めると終わりと頭に 1 の段差がつく
    std::vector<float> region((size_t)N * 2);

    for (size_t i = 0; i < region.size(); ++i) region[i] = (float)i / (float)region.size();

    for (int fit : { F::mean, F::median, F::peak, F::periodAverage }) {
        const auto table = build(fit, region);

        double mean = 0.0;

        for (float v : table) mean += v;

        mean /= N;

        const float predicted = table[(size_t)N - 1] + (table[(size_t)N - 1] - table[(size_t)N - 2]);

        CAPTURE(fit);
        CHECK(std::abs(predicted - table[0]) < 1.0e-4f);
        CHECK(std::abs(mean) < 1.0e-4);
    }
}

TEST_CASE("PcmToneTable: 表は区間・素材・端折り方が同じなら使い回し、どれかが変われば作り直す")
{
    auto region = periodic(64.0, 8192);
    const auto same = [](float v) { return v; };

    const auto first = PcmToneTable::acquire(F::mean, region.data(), region.size(), 0, region.size(), same);
    const auto again = PcmToneTable::acquire(F::mean, region.data(), region.size(), 0, region.size(), same);

    CHECK(first == again);
    CHECK(*first == build(F::mean, region));

    // 端折り方・区間・素材の中身のどれが変わっても作り直す
    CHECK(*PcmToneTable::acquire(F::peak, region.data(), region.size(), 0, region.size(), same) != *first);
    CHECK(*PcmToneTable::acquire(F::mean, region.data(), region.size(), 100, 4000, same) != *first);

    for (auto& v : region) v *= 0.5f;

    const auto changed = PcmToneTable::acquire(F::mean, region.data(), region.size(), 0, region.size(), same);

    CHECK(changed != first);
    CHECK(*changed == build(F::mean, region));

    // 受け取った表は、あとで作り直されても変わらない (鳴らしている音はそのまま)
    CHECK(*first != *changed);

    // 16 ビットの素材も -1〜1 に直して読む
    std::vector<int16_t> encoded(8192);

    for (size_t i = 0; i < encoded.size(); ++i) encoded[i] = (int16_t)(region[i] * 32767.0f);

    const auto fromEncoded = PcmToneTable::acquire(F::mean, encoded.data(), encoded.size(), 0, encoded.size(), [](int16_t v) { return v / 32768.0f; });

    CHECK(maxError(*fromEncoded, build(F::mean, region)) < 0.001);

    // 素材が無ければ無音の表
    const auto empty = PcmToneTable::acquire(F::mean, (const float*)nullptr, 0, 0, 0, same);

    CHECK(*empty == std::vector<float>((size_t)N, 0.0f));
}

TEST_CASE("PcmToneTable: OP24 の 24 個ぶんの素材を使っても、次の音では作り直さない")
{
    const auto same = [](float v) { return v; };

    std::vector<std::vector<float>> sources;

    for (int i = 0; i < 24; ++i) sources.push_back(periodic(40.0 + i, 8192));

    auto takeAll = [&] {
        std::vector<PcmToneTable::TablePtr> tables;

        for (const auto& src : sources) tables.push_back(PcmToneTable::acquire(F::mean, src.data(), src.size(), 0, src.size(), same));

        return tables;
    };

    const auto first = takeAll();

    CHECK(takeAll() == first);
}

TEST_CASE("PcmToneTable: 先に作って置き場へ入れた表があれば、押したときに作らずに受け取る")
{
    const auto source = periodic(50.0, 8192);
    const auto same = [](float v) { return v; };

    PcmToneTable::Region<float, decltype(same)> region{ source.data(), source.size(), 0, source.size(), same };
    region.clamp();

    const auto table = region.build(F::harmonics);

    PcmToneTable::Detail::store().put(region.key(F::harmonics), table);

    CHECK(PcmToneTable::acquire(F::harmonics, region) == table);
}
