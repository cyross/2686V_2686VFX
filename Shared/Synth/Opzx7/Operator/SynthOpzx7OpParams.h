#pragma once

#include "Shared/Effect/Envelope/Step/EnvStep.h"

#include "Shared/Effect/Envelope/Amp/Opzx7Adddr/EnvOpzx7AdddrParams.h"
#include "Shared/Effect/Envelope/Pitch/Adsr/EnvPirchAdsrParams.h"
#include "Shared/Effect/Lfo/Opzx7/LfoOpzx7Params.h"
#include "Shared/Effect/Detune/Opzx7/DetuneOpzx7Params.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256Params.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256Params.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHwParams.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHwParams.h"
#include "Shared/Generator/Fm/Fix/FmFixParams.h"
#include "Shared/Core/Synth/CommonParams.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Core/Fm/FmOpStereo.h"
#include "Shared/Core/Fm/FmSsgWaveParams.h"

struct Opzx7OpParams
{
    // 押してから鳴り始めるまでの間 (秒)
    float delay = 0.0f;

    Opzx7AdddrParams m_adsrParams;
    bool ssgEnv256Enable = false;
    SsgSwEnv256Params ssgSwEnv256;

    // TL ENV。段の TL を押したときの TL と置き換える
    bool tlEnvEnable = false;
    StepEnvParams tlEnv;

    // TL ENV の値は 0〜1 で持つ (4.3.0 から PARAM ENV の TL)。これを掛けて TL のレジスタ値にする
    float tlEnvMax = 127.0f;
    bool pitchEnvEnable = true;
    PitchAdsrParams pitchAdsr;
    bool ssgPEnv256Enable = true;
    SsgSwPEnv256Params ssgSwPEnv256;
    SsgHwPEnvParams ssgHwPEnv;
    WtAmpModParams wtAmpMod;
    SsgHwEnvParams ssgHwEnv;
    WtModParams wtMod;
    Opzx7DetuneParams detune;
    LfoOpzx7Params lfo;
    FixModeParams fix;
    SsgEgParams se;
    PcmParams pcm;
    LoopPointParams lp;

    // WS が PSG/SSG のときの鳴り方 (4.5.0)
    FmSsgWaveParams ssg;

    // Wave Select (0:Sine, 1:Half, 2:Abs, 3:Quarter)
    int waveSelect = 0;

    // --- Mask ---
    bool mask = false;

    // 左右と前後の位置。キャリアとして出力へ足すときだけ効く (4.5.0)
    FmOpStereoParams stereo;
};
