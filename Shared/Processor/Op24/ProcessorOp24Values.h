#pragma once

#include <JuceHeader.h>

namespace Op24PrValue
{
	// オペレーターの数 (4.5.0 で 8 から 24 へ)。決まったアルゴリズムは持たず、マトリックスだけで組む
	inline constexpr int ops = 24;

	// CURVE が持つオペレーターのカーブは OP1〜8 の 8 か所。OP9〜24 は、8 列 × 3 段に並べたときに
	// 同じ列の OP のカーブを使う (OP9・OP17 → OP1、…、OP16・OP24 → OP8)。4.5.0
	inline constexpr int curveOps = 8;

	// オペレーター (0 始まり) が使う CURVE の位置 (CurveParams::Position。Common = 0、OP1 = 1)
	inline constexpr int curvePosition(int opIndex) { return opIndex % curveOps + 1; }
	inline constexpr int waveShapes = 74;
	inline constexpr int pcmIndex = 31;
	inline constexpr int wtIndex = 15;
	inline constexpr int wt2Index = 23;

	// PSG/SSG (4.5.0)。SSG チャンネルと同じ作り方の波形
	inline constexpr int ssgIndex = 73;
}
