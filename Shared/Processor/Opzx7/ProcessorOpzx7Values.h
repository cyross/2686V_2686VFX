#pragma once

#include <JuceHeader.h>

namespace Opzx7PrValue
{
	inline constexpr int ops = 8;
	inline constexpr int algorithms = 130;
	inline constexpr int waveShapes = 74;
	inline constexpr int pcmIndex = 31;
	inline constexpr int wtIndex = 15;
	inline constexpr int wt2Index = 23;

	// PSG/SSG (4.5.0)。SSG チャンネルと同じ作り方の波形
	inline constexpr int ssgIndex = 73;

	namespace Alg {
		inline constexpr int max = 129;
		inline constexpr int initial = 15;
	}
}
