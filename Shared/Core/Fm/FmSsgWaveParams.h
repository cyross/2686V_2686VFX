#pragma once

#include "Shared/Core/Synth/CommonParams.h"
#include "Shared/Core/Synth/WaveHold.h"
#include "Shared/Effect/Envelope/Step/EnvStep.h"

// ============================================================================
// FM のオペレーターの波形「PSG/SSG」 (4.5.0)
// ============================================================================
// OPZX7 / OP24 の WAVE SHAPE で「73 ★★ PSG/SSG」を選んだときの鳴り方。
// SSG チャンネルの FORM・OPTIONAL・矩形波・三角波・NOISE と同じ設定を、
// オペレーターごとに持つ。OPTIONAL の SPEED はオペレーターの SPEED (PcmParams) を使う。
struct FmSsgWaveParams
{
    // 0: Pulse, 1: Triangle / Saw
    int waveform = 0;

    ToneNoiseParams tn;

    // ホールドと部分再生。止まったときは MIN / MAX の値を出し続ける。
    WaveHoldParams hold;

    SsgDutyParams duty;
    SsgTriParams tri;
    SsgNoiseParams noise;

    // DUTY RATIO ENV (値はデューティ比の % 0〜100) / PEAK RATIO ENV (頂点 0〜1)
    bool dutyEnvEnable = false;
    StepEnvParams dutyEnv;
    bool peakEnvEnable = false;
    StepEnvParams peakEnv;
};
