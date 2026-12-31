#pragma once

#include "Shared/Effect/Envelope/Step/EnvStep.h"

#include <array>

#include "Shared/Core/Synth/ParamMod.h"

#include "./Operator/SynthOp24OpParams.h"
#include "../../Processor/Op24/ProcessorOp24Values.h"
#include "Shared/Effect/Lfo/Op24/LfoOp24Params.h"
#include "../../Core/Synth/UnisonParams.h"
#include "Shared/Core/Synth/CommonParams.h"
#include "Shared/Effect/Envelope/Amp/Adsr/EnvAmpAdsrParams.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHwParams.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHwParams.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256Params.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256Params.h"

static_assert(Op24AlgFbParams::ops == Op24PrValue::ops, "OP24 のフィードバックとマトリックスの大きさは、オペレーターの数と同じ");

struct Op24Params
{
    float level = 1.0f;

    // 押してから鳴り始めるまでの間 (秒)
    float delay = 0.0f;

    Op24AlgFbParams algFb;

    LfoOp24Params glLfo;
    QualityParams quality;
    UnisonParams unison;
    PanpotParams panpot;

    // オペレーター単位のステレオ化 (4.5.0)
    bool opStereo = false;
    AmpAdsrParams ampEnvG;
    WtModParams wtMod;
    WtAmpModParams wtAmpMod;
    SsgHwEnvParams ssgHwEnv;
    SsgHwPEnvParams ssgHwPEnv;
    SsgSwEnv256Params ssgSwEnv256g;
    SsgSwPEnv256Params ssgSwPEnv256g;

    std::array<Op24OpParams, Op24PrValue::ops> op;

    // PARAM ENV[256] / TAP PARAM SEQUENCER (4.3.0)。ボイスごとに値を置き換える
    ParamMod::ChipParams paramMod;
};
