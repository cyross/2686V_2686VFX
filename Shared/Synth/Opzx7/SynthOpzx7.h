#pragma once

#include "Shared/Effect/Envelope/Step/EnvStep.h"

#include <random>
#include <array>
#include <cmath>
#include <algorithm>

#include "../../Core/Fm/FmCore.h"
#include "Shared/Generator/Noise/Lfsr/GenNoiseLfsr.h"
#include "Shared/Effect/Lfo/Opzx7/LfoOpzx7.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "../../Processor/Opzx7/ProcessorOpzx7Values.h"
#include "Shared/Generator/WtMod/GenWtModulator.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Effect/Envelope/Amp/Adsr/EnvAmpAdsr.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.h"

#include "./Operator/SynthOpzx7Op.h"
#include "../../Core/Synth/SynthInterp.h"

namespace Opzx7Gpu { class Engine; }

// ==========================================================
// OPZX7 Core
// Base: OPZ (YM2414)
// Extension: OPX (YMF271) Algorithms & MA-7 Waveforms
// ==========================================================
class Opzx7Core : public FmCore
{
public:
    Opzx7Core() : FmCore(Opzx7PrValue::ops) {}

    using Opzx7LfoCalculator = float(*)(double phase, float noise);

    // OPM/PG-LFO波形の計算アルゴリズム配列
    static const std::array<Opzx7LfoCalculator, 8> lfoPgStrategies;

    // OPM/EG-LFO波形の計算アルゴリズム配列
    static const std::array<Opzx7LfoCalculator, 8> lfoEgStrategies;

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
    int stageOpCount() const override { return Opzx7PrValue::ops; }
    StageSwitch::Mask stageModules() const override { return StageSwitch::present<Opzx7Params>(); }

    // アルゴリズム (マトリックスを含む) で、キャリアにもモジュレーターにもなっていない OP は外す (4.5.0)
    bool stageOpUsed(int op) const override;
    void setPcmBuffer(int opIndex, std::vector<float>* pcmData);
    void setWtBuffer(int opIndex, std::vector<float>* wtData);
    void setWt2Buffer(int opIndex, std::vector<float>* wtData);
    void renderNextBlock(float* outR, float* outL, int startSample, int sampleIdx, bool& isActive) override;

    void renderRange(float* outR, float* outL, int startSample, int count, bool& isActive) override
    {
        synthRenderRange(*this, outR, outL, startSample, count, isActive);
    }
    void setCurveCore(CurveCore* p_curveCore);
    void clearPcmBuffer(int opIndex);
    void clearWtBuffer(int opIndex);
    void clearWt2Buffer(int opIndex);

    // ユニゾン・ハーモニー用
    // ユニゾン・ハーモニーは SynthCore::m_unison に集約

    struct AlgRouting {
        std::array<float, Opzx7PrValue::ops> out;                // 最終出力へのミックス割合
        std::array<std::array<float, Opzx7PrValue::ops>, Opzx7PrValue::ops> mod; // mod[dest][src]: srcからdestへの通常の変調割合
        std::array<std::array<float, Opzx7PrValue::ops>, Opzx7PrValue::ops> fbMod; // fbMod[dest][src]: srcからdestへのフィードバック変調割合
    };

    struct ModConnection {
        int srcOp;
        float amount;
        bool isForward;
    };

    struct OpRoutingConfig {
        std::array<ModConnection, Opzx7PrValue::ops> mods;
        int modCount = 0;

        std::array<ModConnection, Opzx7PrValue::ops> fbMods;
        int fbModCount = 0;

        float outLevel = 0.0f;
    };

    // =========================================================================
    // テンプレートによる強制ループ展開 (Loop Unrolling)
    // =========================================================================
    template<size_t I>
    inline void processSingleOperator(float* currentOut, float& finalOut, float& finalR);

    template<size_t... Is>
    inline void processAllOperators(std::index_sequence<Is...>, float* currentOut, float& finalOut, float& finalR) {
        // Fold Expression を用いて関数呼び出しをベタ書き展開する
        (processSingleOperator<Is>(currentOut, finalOut, finalR), ...);
    }

    static const std::array<AlgRouting, Opzx7PrValue::algorithms> routings;
    std::array<OpRoutingConfig, Opzx7PrValue::ops> m_activeRoutings;

    // 出力へ届くオペレーター (4.5.0)。キャリアから、変調 (フィードバックを含む) をさかのぼって探す
    static std::array<bool, Opzx7PrValue::ops> reachableOps(const std::array<OpRoutingConfig, Opzx7PrValue::ops>& routes)
    {
        std::array<bool, Opzx7PrValue::ops> used{};

        for (int i = 0; i < Opzx7PrValue::ops; ++i) used[(size_t)i] = routes[(size_t)i].outLevel > 0.0f;

        bool changed = true;

        while (changed) {
            changed = false;

            for (int dest = 0; dest < Opzx7PrValue::ops; ++dest) {
                if (!used[(size_t)dest]) continue;

                const auto& r = routes[(size_t)dest];

                auto mark = [&](int src) {
                    if (src >= 0 && src < Opzx7PrValue::ops && !used[(size_t)src]) {
                        used[(size_t)src] = true;
                        changed = true;
                    }
                };

                for (int m = 0; m < r.modCount; ++m) mark(r.mods[(size_t)m].srcOp);
                for (int f = 0; f < r.fbModCount; ++f) mark(r.fbMods[(size_t)f].srcOp);
            }
        }

        return used;
    }
private:
    // GPU で鳴らすとき (4.5.0)。押したときの状態と、ブロックごとの値をここから写す
    friend class Opzx7Gpu::Engine;

    std::array<Opzx7Operator, Opzx7PrValue::ops> m_operators;
    std::array<bool, Opzx7PrValue::ops> m_opMask{ false };
    std::array<float, Opzx7PrValue::ops> m_history1 = { 0.0f };

    Opzx7LfoCore m_lfo;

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
    int m_cachedAlgMode = -1;
    void updateRoutingCache();
    void applyRoutingToCache(const AlgRouting& r);

    // 回すオペレーター (4.5.0)。出力へ届かないものは回さない。
    // ALG ENV が固定のアルゴリズムを切り替えていくときは、途中で使うかもしれないので全部回す
    std::array<bool, Opzx7PrValue::ops> m_opRun = [] { std::array<bool, Opzx7PrValue::ops> all; all.fill(true); return all; }();
    void updateRunningOps();

    double m_hostSampleRate = 44100.0;
    int m_algorithm = 0;

    // ALG ENV。入っているあいだは ALG (m_algorithmParam) の代わりに段の ALG を使う
    int m_algorithmParam = 0;
    bool m_algEnvEnable = false;
    StepEnv m_algEnv;
    int algEnvAlgorithm() const;
    int m_algorithmCodeBase = 0;
    int m_algorithmCodeShift = 4; // x16
    AlgMatrixParams m_algMatrix;

    float m_level = 1.0f;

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

    // OPM LFO
    double m_lfoPhase = 0.0;
    float m_lfoFreq = 5.0f;
    bool m_pm = false;
    bool m_am = false;
    int m_lfoPgWave = 0;
    int m_lfoEgWave = 0;
    float m_pms = 0.0f;
    float m_ams = 0.0f;
    float m_pmd = 0.0f;
    float m_amd = 0.0f;

    // Noise LFSR Variables
    unsigned int m_lfsr = 0x1FFFF;
    float m_noisePhase = 0.0f;
    float m_noiseDelta = 0.0f;
    float m_currentNoiseSample = 0.0f;
    float m_targetNoiseFreq = 12000.0f;
    float m_amSmooth = 0.0f;
    float m_amSmoothRate = 0.005f;

    float m_modWheel = 0.0f;

    // グローバル LFO の倍率 (4.5.0)。サンプルごとに 1 回解いて、オペレーターへ渡す
    Opzx7GlobalLfoMod m_glMod;
    void updateGlobalLfoMod();

    // LFO Sync Delay とカウンター
    float m_lfoSyncDelay = 0.0f;
    float m_lfoDelayCounter = 0.0f;

    // オペレーター単位のステレオ化 (4.5.0)。入っているあいだだけ、右を別に作る。
    // 切のあいだは右の履歴にも左と同じ値を入れておき、鳴っている最中に入れても途切れないようにする
    FmOpStereo<Opzx7PrValue::ops> m_stereo;
    SynthInterp::History m_interpR;

    // 1 サンプルぶんを左右に作る。切のときは左右が同じ値になる
    void renderFrame(float& outL, float& outR);

    int m_panpot = 0;
    bool m_panpot_enable = false;
    float m_panpot_l_rate = 1.0f;
    float m_panpot_r_rate = 1.0f;

    // ユニゾン・ハーモニー用
    bool m_isMonoMode = false;

private:
    // PARAM ENV / TAP PARAM SEQUENCER で置き換えた値の置き場 (setParameters で使う)
    Opzx7Params m_modParams;
};
