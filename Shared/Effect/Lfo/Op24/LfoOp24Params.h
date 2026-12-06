#pragma once

#include "../../../Core/Processor/ProcessorValues.h"
#include "Shared/Core/Synth/WaveHold.h"

struct LfoOp24Params {
	bool pmEnable = CPV::Op24Lfo::Pm::initial;
	float pmFreq = CPV::Op24Lfo::PmFreq::initial;
	int pgIndex = CPV::Op24Lfo::PmShape::initial;
	int pmSyncDelay = CPV::Op24Lfo::SyncDelay::initial;
	float pms = CPV::Op24Lfo::Pms::initial;
	float pmd = CPV::Op24Lfo::Pmd::initial;

	// ホールドと部分再生。保つのは深さを掛ける前の形 (-1.0〜1.0)。
	WaveHoldParams pmHold;

	bool amEnable = CPV::Op24Lfo::Am::initial;
	float amFreq = CPV::Op24Lfo::AmFreq::initial;
	int egIndex = CPV::Op24Lfo::AmShape::initial;
	int amSyncDelay = CPV::Op24Lfo::SyncDelay::initial;
	float amSmoothRate = CPV::Op24Lfo::AmSmRt::initial;
	float ams = CPV::Op24Lfo::Ams::initial;
	float amd = CPV::Op24Lfo::Amd::initial;

	WaveHoldParams amHold;
};