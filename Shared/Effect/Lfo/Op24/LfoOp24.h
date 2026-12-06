#pragma once

#include <cmath>
#include <array>
#include <functional>

#include "./LfoOp24Params.h"
#include "Shared/Generator/Noise/Lfsr/GenNoiseLfsr.h"
#include "./LfoOp24Unit.h"

struct Op24LfoValues {
	float am = 0.0f;
	float pm = 0.0f;
};

class Op24LfoCore {
	double m_sampleRate = 44100.0; // DAW Host Sample Rate
public:
	Op24LfoCore();

	Op24LfoCoreUnit pm;
	Op24LfoCoreUnit am;

	Op24LfoValues value;

	void prepare(double sampleRate);
	void updateTargetSampleRate(double newSampleRate);
	void setParameters(const LfoOp24Params& params);
	void noteOn();
	void getSample();
	inline void updatePhaseDelta();
};
