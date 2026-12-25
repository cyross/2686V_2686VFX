#pragma once

#include <JuceHeader.h> // 数学定数(MathConstants)を使うため必要
#include <array>
#include <cmath>

#include "../Synth/SynthCore.h"

class FmCore : public SynthCore
{
public:
    explicit FmCore(int ops) : SynthCore(ops) {}
};
