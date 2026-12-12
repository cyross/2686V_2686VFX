#pragma once

// ============================================================================
// 音源の本体へ渡すパラメータ
// ============================================================================
// 全音源のパラメータと、発音の仕方 (モノ・ベロシティなど) を束ねる。
// 12 本で共有する。
//
// どの音源を鳴らすか (mode) はここに置かない。OscMode の番号はプラグイン
// ごとに違い、MODE パラメータとして保存されているため。mode は各プラグインの
// SynthParams (これを受け継ぐ) が持つ。音源の本体は mode を見ない。

#include "./TapSequencer.h"
#include <array>

#include "../../Synth/Opna/SynthOpnaParams.h"
#include "../../Synth/Opn/SynthOpnParams.h"
#include "../../Synth/Opl/SynthOplParams.h"
#include "../../Synth/Opl3/SynthOpl3Params.h"
#include "../../Synth/Opm/SynthOpmParams.h"
#include "../../Synth/Opzx7/SynthOpzx7Params.h"
#include "../../Synth/Op24/SynthOp24Params.h"
#include "../../Synth/Ssg/SynthSsgParams.h"
#include "../../Synth/Wavetable/SynthWtParams.h"
#include "../../Synth/Wt2/SynthWt2Params.h"
#include "../../Synth/WtPlus/SynthWtPlusParams.h"
#include "../../Synth/Rhythm/SynthRhythmParams.h"
#include "../../Synth/Adpcm/SynthAdpcmParams.h"
#include "../../Synth/AdpcmPlus/SynthAdpcmPlusParams.h"
#include "../../Synth/Beep/SynthBeepParams.h"
#include "../../Advanced/Curve/AdvancedCurveParams.h"

struct SynthCoreParams
{
    // --- Monophonic Mode ---
    bool monoMode = false;
    bool useVelocity = false;
    bool pitchResetOnLegato = false;

    // MUL/DET・FIX を、鳴らしている最中にも反映する (SETTINGS)。切っていれば
    // 押したときの値のまま鳴らす (3.6.1 までと同じ)。
    bool liveDetune = false;

    // FM のレート (RR 0・1 と実効レート 60 以上) と DT / DT1 を実機の値にする (SETTINGS, 4.5.0)。
    // 切っていれば 4.4.1 までと同じ値で鳴らす。
    bool fmHwValues = false;
    float fixedVelocity = 1.0f;

    // 同時発音数の上限 (SETTINGS の軽量モード, 4.5.0)。0 は抑えない (最大同時発音数まで)
    int polyphony = 0;

    OpnaParams opna;
    OpnParams opn;
    OplParams opl;
    Opl3Params opl3;
    OpmParams opm;
    Opzx7Params opzx7;
    Op24Params op24;
    SsgParams ssg;
    WtParams wt;
    Wt2Params wt2;
    WtPlusParams wtPlus;
    RhythmParams rhythm;
    AdpcmParams adpcm;
    AdpcmPlusParams adpcmPlus;
    BeepParams beep;

    // TAP AMP / PITCH SEQUENCER。鳴らしているチャンネルのもの (そのチャンネルの
    // プロセッサが入れる)。ボイスが押したときに読む。
    TapSeqParams tapAmp;
    TapSeqParams tapPitch;

    // TAP PARAM SEQUENCER (4.3.0)。段の組は表 (table の pairs) にある。
    // チャンネルに 1 つと、オペレーター (RHYTHM はパッド) ごとに 1 つずつ。使うのは前の tapParamOpCount 個
    TapSeqParams tapParam;
    std::array<TapSeqParams, ParamMod::maxOps> tapParamOps{};
    int tapParamOpCount = 0;
};
