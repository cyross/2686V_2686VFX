#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// ============================================================================
// 実機の DT1 (4.5.0)
// ============================================================================
// SETTINGS の「FM のレートと DT を実機の値にする」を入れたときに使う。
//
// YM2203 / YM2608 / YM2151 の DT1 は、周波数に比例する割合ではなく、
// キーコードごとに決まった位相の増分を足す。1 が「チップの標本化周波数 ÷ 2^20」Hz で、
// 高い鍵ほど大きく足すが、セントで見ると低い鍵ほど大きくずれる。
// 値の 1〜3 が上げる向き、5〜7 が同じ大きさで下げる向き、0 と 4 はずらさない。
namespace DetuneHw
{
    // [DT1 の下 2 ビット][キーコード (0〜31)]
    inline constexpr std::array<std::array<uint8_t, 32>, 4> table = { {
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
          0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2,
          2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8, 8 },
        { 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5,
          5, 6, 6, 7, 8, 8, 9, 10, 11, 12, 13, 14, 16, 16, 16, 16 },
        { 2, 2, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 6, 6, 7,
          8, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 20, 22, 22, 22, 22 },
    } };

    // 1 あたりの Hz。OPNA は 7.9872MHz ÷ 144、OPN は 3.9936MHz ÷ 72 で、どちらも約 55.47kHz
    inline constexpr double opnUnitHz = 7987200.0 / 144.0 / 1048576.0;

    // OPM は 3.579545MHz ÷ 64 (約 55.93kHz)
    inline constexpr double opmUnitHz = 3579545.0 / 64.0 / 1048576.0;

    // 周波数にいちばん近い MIDI のノート番号
    inline int noteOf(float freq)
    {
        if (freq <= 0.0f) return 0;

        return (int)std::lround(69.0 + 12.0 * std::log2((double)freq / 440.0));
    }

    // OPN 系のキーコード (BLOCK × 4 + N4N3)。N4N3 は F-NUMBER の上位ビットから決まり、
    // 平均律の F-NUMBER では C〜F# が 0、G・G# が 1、A・A# が 2、B が 3 になる。
    inline int opnKeyCode(float freq)
    {
        const int note = noteOf(freq);
        const int octave = std::clamp((int)std::floor(note / 12.0) - 1, 0, 7);
        const int pc = ((note % 12) + 12) % 12;
        const int n4n3 = pc <= 6 ? 0 : (pc <= 8 ? 1 : (pc <= 10 ? 2 : 3));

        return octave * 4 + n4n3;
    }

    // OPM のキーコード (KC) の上位 5 ビット。OPM のオクターブは C# から始まり、
    // C#〜D#・E〜F#・G〜A・A#〜C の 3 半音ずつで 1 つ上がる。
    inline int opmKeyCode(float freq)
    {
        const int note = noteOf(freq) - 1;
        const int octave = std::clamp((int)std::floor(note / 12.0) - 1, 0, 7);
        const int pc = ((note % 12) + 12) % 12;

        return octave * 4 + pc / 3;
    }

    // DT1 (0〜7) とキーコードから、足す Hz
    inline float offsetHz(int dt1, int keyCode, double unitHz)
    {
        const int mag = table[(size_t)(dt1 & 3)][(size_t)std::clamp(keyCode, 0, 31)];
        const double hz = (double)mag * unitHz;

        return (float)((dt1 & 4) ? -hz : hz);
    }
}
