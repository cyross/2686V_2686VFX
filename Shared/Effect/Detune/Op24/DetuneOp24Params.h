#pragma once

#include "../../../Core/Processor/ProcessorValues.h"

struct Op24DetuneParams
{
	int detune = CPV::Op24Detune::Dt1::initial;
	int detune2 = CPV::Op24Detune::Dt2::initial;
	int detune3 = CPV::Op24Detune::Dt3::initial;
	int multiple = CPV::Op24Detune::Mul::initial;
	float mulRatio = CPV::Op24Detune::MulRatio::initial;
};
