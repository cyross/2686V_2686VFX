#pragma once

#include "Shared/Effect/Envelope/Step/EnvStep.h"

#include "../../Core/Fm/FmCore.h"
#include "Shared/Generator/Noise/Lfsr/GenNoiseLfsr.h"
#include "Shared/Effect/Lfo/N88/LfoN88.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "../../Processor/Opna/ProcessorOpnaValues.h"
#include "Shared/Generator/WtMod/GenWtModulator.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Effect/Envelope/Amp/Adsr/EnvAmpAdsr.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.h"

#include "./Operator/SynthOpnaOp.h"
#include "../../Core/Synth/SynthInterp.h"

// ==========================================================
// OPNA (YM2608) Core
// Features: 4 Operators, 8 Algorithms, SSG-EG, Hardware LFO
// ==========================================================
class OpnaCore : public FmCore
{
public:
    OpnaCore() : FmCore(OpnaPrValue::ops) {}

    void prepare(double sampleRate) override;
    void setSampleRate(double sampleRate) override;
    void setParameters(const SynthCoreParams& params) override;
    void noteOn(float freq, float velocity, int midiNote, bool isLegato = false) override;
    void noteOff() override;
    bool isPlaying() const override;
    void setPitchBend(int pitchWheelValue) override;
    void setModulationWheel(int wheelValue) override;
    float getSample() override;

    // 生成中の波形の窓 (4.4.0)
    StageProbe::Kind stageKind() const override { return StageProbe::Kind::fm; }
    int stageOpCount() const override { return OpnaPrValue::ops; }
    StageSwitch::Mask stageModules() const override { return StageSwitch::present<OpnaParams>(); }
    void renderNextBlock(float* outR, float* outL, int startSample, int sampleIdx, bool& isActive) override;

    void renderRange(float* outR, float* outL, int startSample, int count, bool& isActive) override
    {
        synthRenderRange(*this, outR, outL, startSample, count, isActive);
    }
    void setCurveCore(CurveCore* p_curveCore);

    // ユニゾン・ハーモニー用
    // ユニゾン・ハーモニーは SynthCore::m_unison に集約

    struct AlgRouting {
        std::array<float, OpnaPrValue::ops> out;                // 最終出力へのミックス割合
        std::array<std::array<float, OpnaPrValue::ops>, OpnaPrValue::ops> mod; // mod[dest][src]: srcからdestへの通常の変調割合
        std::array<std::array<float, OpnaPrValue::ops>, OpnaPrValue::ops> fbMod; // fbMod[dest][src]: srcからdestへのフィードバック変調割合
    };

    struct ModConnection {
        int srcOp;
        float amount;
        bool isForward;
    };

    struct OpRoutingConfig {
        std::array<ModConnection, OpnaPrValue::ops> mods;
        int modCount = 0;

        std::array<ModConnection, OpnaPrValue::ops> fbMods;
        int fbModCount = 0;

        float outLevel = 0.0f;
    }; 

    // =========================================================================
    // テンプレートによる強制ループ展開 (Loop Unrolling)
    // =========================================================================
    template<size_t I>
    inline void processSingleOperator(float* currentOut, float& finalOut);

    template<size_t... Is>
    inline void processAllOperators(std::index_sequence<Is...>, float* currentOut, float& finalOut) {
        // Fold Expression を用いて関数呼び出しをベタ書き展開する
        (processSingleOperator<Is>(currentOut, finalOut), ...);
    }

    static const std::array<AlgRouting, OpnaPrValue::algorithms> routings;
    std::array<OpRoutingConfig, OpnaPrValue::ops> m_activeRoutings;
private:
    std::array<OpnaOperator, OpnaPrValue::ops> m_operators;
    std::array<bool, OpnaPrValue::ops> m_opMask{ false, false };
    std::array<float, OpnaPrValue::ops> m_history1 = { 0.0f };

    LfsrNoiseGen m_noiseGen;
    N88LfoCore m_n88Lfo;

    // チップ全体へ掛かる AMP ENV。オペレータごとのエンベロープとは別に、
    // 出力段でもう一段掛ける。level は次のサンプルへ持ち越す。
    AmpAdsrEnv m_ampEnvG;
    float m_ampEnvGLevel = 0.0f;

    SsgHwEnv m_ssgHwEnv;

    // 音量側と同じ形をピッチへ当てるもの。チップ全体のピッチ倍率へ掛ける。
    SsgHwPEnv m_ssgHwPEnv;
    SsgSwEnv256 m_ssgSwEnv256g;

    // チップ全体へ掛かるピッチ側。オペレータは m_globalPitchRatio を
    // 参照しているので、ここを毎サンプル更新すれば全オペレータへ届く。
    SsgSwPEnv256 m_ssgSwPEnv256g;
    float m_globalPitchRatio = 1.0f;

    // チップ全体へ掛かる MODULATION。変調速度は搬送波との比なので、
    // 発音中のノートの位相増分を渡す。
    WtModulator m_wtMod;

    // WT PITCH MOD と同じ変調波形を、チップ全体の音量へ当てるもの。
    WtAmpModulator m_wtAmpMod;
    float m_noteFreq = 440.0f;

    // チップ全体のピッチ倍率を 1 サンプルぶん進める
    inline void updateGlobalPitchRatio(float notePhaseDelta) {
        float ratio = m_wtMod.process(notePhaseDelta) * m_ssgHwPEnv.process(1.0f);

        if (!m_ssgSwPEnv256g.isBypass()) {
            ratio *= m_ssgSwPEnv256g.process(1.0f);
        }
        else {
            if (m_ssgSwPEnv256g.isRelease()) m_ssgSwPEnv256g.bypassedReleasedProcess();
        }

        m_globalPitchRatio = ratio;
    }

    int m_cachedAlgorithm = -1;
    void updateRoutingCache();

    float m_level = 1.0f;

    double m_hostSampleRate = 44100.0;
    int m_algorithm = 0;

    // ALG ENV。入っているあいだは ALG (m_algorithmParam) の代わりに段の ALG を使う
    int m_algorithmParam = 0;
    bool m_algEnvEnable = false;
    StepEnv m_algEnv;
    int algEnvAlgorithm() const;

    // Rate & Quality
    int m_rateIndex = 1;

    // 目標レートは 1 サンプルごとに要るので、変わったときだけ求めて持っておく
    double m_targetRate = 96000.0; // m_rateIndex = 1 (96kHz) に合わせた初期値
    double m_rateAccumulator = 0.0;
    float m_lastSample = 0.0f;

    // INTERP。目標レートで作った点の間を、どう埋めてホストのレートへ戻すか。
    // 既定は3.6.0 より前と同じ線形補間。
    SynthInterp::History m_interp;
    int m_interpMode = SynthInterp::modeLinear;
    float m_prevSample = 0.0f;
    float m_quantizeSteps = 0.0f;
    // LFO State
    double m_lfoPhase = 0.0;
    float m_lfoFreq = 5.0f;
    int m_pms = 0;
    int m_ams = 0;
    int m_pmd = 0;
    int m_amd = 0;
    bool m_pm = false;
    bool m_am = false;

    int m_lfoWave = 0; // 0:Sine, 1:Saw, 2:Square, 3:Tri, 4:Noise
    float m_amSmooth = 0.0f;
    float m_amSmoothRate = 0.005f;

    float m_modWheel = 0.0f;

    // LFO Sync Delay とカウンター
    float m_lfoSyncDelay = 0.0f;
    float m_lfoDelayCounter = 0.0f;
    uint32_t m_lfoCycleCount = 0;
    double m_lfoTimerAcc = 0.0;
    float m_steppedPmLfoVal = 0.0f;
    float m_steppedAmLfoVal = 0.0f;

    int m_pan = 0;
    float m_pan_l_rate = 1.0f;
    float m_pan_r_rate = 1.0f;

    // ユニゾン・ハーモニー用
    bool m_isMonoMode = false;

private:
    // PARAM ENV / TAP PARAM SEQUENCER で置き換えた値の置き場 (setParameters で使う)
    OpnaParams m_modParams;
};
