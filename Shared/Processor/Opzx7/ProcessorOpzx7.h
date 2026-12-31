#pragma once

#include <JuceHeader.h>
#include <array>

#include "Shared/Core/Synth/SynthCoreParams.h"
#include "../../Core/Processor/ProcessorBase.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7Values.h"
#include "../../Core/Processor/PcmTonePrebuild.h"
#include "../../Core/Processor/ProcessorStructs.h"
#include "../../Core/Processor/ProcessorTapSeq.h"
#include "../../Core/Processor/ProcessorParamMod.h"
#include "../../Core/Processor/ProcessorValueEnv.h"
#include "./Opzx7CpuLoad.h"

class Opzx7Processor : public PrBase, public ParamMod::Applier
{
    PrPtrsOpzx7Basic pBasic;
    PrPtrsOpzx7AlgFb pAlgFb;
    PrPtrsQuality pQuality;
    PrPtrsOpzx7Lfo pOpzx7Lfo;
    PrPtrsSsgHwEnv pSsgHwEnv;
    PrPtrsSsgHwPEnv pSsgHwPEnv;
    PrPtrsAdsrAmpEnv pAmpEnvG;
    PrPtrsWtMod pWtMod;
    PrPtrsWtAmpMod pWtAmpMod;
    PrPtrsSsgSwEnv256 pSsgSwEnv256g;
    PrPtrsSsgSwPEnv256 pSsgSwPEnv256g;
    PrPtrsPanpot pPanpot;
    PrPtrsUnison pUnison;
    std::array<PrPtrsOpzx7Detune, Opzx7PrValue::ops> pOpzx7Detune;
    std::array<PrPtrsOpzx7Adsr, Opzx7PrValue::ops> pOpAdsr;
    std::array<PrPtrsSsgEg, Opzx7PrValue::ops> pOpSsgEg;
    std::array<PrPtrsWs, Opzx7PrValue::ops> pOpWs;
    std::array<PrPtrsOpzx7Lfo, Opzx7PrValue::ops> pOpOpzx7Lfo;
    std::array<PrPtrsFix, Opzx7PrValue::ops> pFix;
    std::array<PrPtrsPcm, Opzx7PrValue::ops> pPcm;
    std::array<PrPtrsLp, Opzx7PrValue::ops> pLp;
    std::array<PrPtrsPitchEnvOp, Opzx7PrValue::ops> pOpPitchEnv;
    std::array<PrPtrsSsgSwEnv256Op, Opzx7PrValue::ops> pOpSsgSwEnv256;
    // PARAM ENV[256] (オペレーター)。4.0.0 の TL ENV の代わり
    std::array<ParamEnv::Ptrs, Opzx7PrValue::ops> pOpParamEnv;

    // ALG ENV (チャンネル)
    ValueEnv::Ptrs pAlgEnv;
    std::array<PrPtrsSsgSwPEnv256Op, Opzx7PrValue::ops> pOpSsgSwPEnv256;
    std::array<PrPtrsSsgHwPEnv, Opzx7PrValue::ops> pOpSsgHwPEnv;
    std::array<PrPtrsWtAmpMod, Opzx7PrValue::ops> pOpWtAmpMod;
    std::array<PrPtrsSsgHwEnv, Opzx7PrValue::ops> pOpSsgHwEnv;
    std::array<PrPtrsWtMod, Opzx7PrValue::ops> pOpWtMod;

    // WS が PSG/SSG のときの鳴り方 (4.5.0)
    std::array<PrPtrsFmSsgWave, Opzx7PrValue::ops> pOpSsgWave;
    std::array<ValueEnv::Ptrs, Opzx7PrValue::ops> pOpSsgDutyEnv;
    std::array<ValueEnv::Ptrs, Opzx7PrValue::ops> pOpSsgPeakEnv;
    // 押してから鳴り始めるまでの間 (秒)。オペレーター 1 本ごと。
    std::array<std::atomic<float>*, Opzx7PrValue::ops> pOpDelay = { nullptr };

    std::array<std::atomic<float>*, Opzx7PrValue::ops> pOpMask = { nullptr };

    // オペレーター単位のステレオ化 (4.5.0)
    std::atomic<float>* pOpStereo = nullptr;
    std::array<std::atomic<float>*, Opzx7PrValue::ops> pOpStereoPan = { nullptr };
    std::array<std::atomic<float>*, Opzx7PrValue::ops> pOpStereoDepth = { nullptr };
    std::array<std::atomic<float>*, Opzx7PrValue::ops> pOpStereoUseWidth = { nullptr };
    std::array<std::atomic<float>*, Opzx7PrValue::ops> pOpStereoWidth = { nullptr };

    // TAP AMP / PITCH SEQUENCER
    TapSeq::Ptrs pTapAmp;
    TapSeq::Ptrs pTapPitch;

    // TAP PARAM SEQUENCER / PARAM ENV[256] (チャンネル) (4.3.0)
    TapSeq::Ptrs pTapParam;

    // TAP PARAM SEQUENCER (オペレーターごと)
    std::array<TapSeq::Ptrs, Opzx7PrValue::ops> pOpTapParam;
    ParamEnv::Ptrs pParamEnv;

    // PARAM ENV / TAP PARAM SEQUENCER の指し先
    ParamModResolver modResolver;
public:
    void createLayout(juce::AudioProcessorValueTreeState::ParameterLayout& layout) override;
    void processBlock(SynthCoreParams& params, juce::AudioProcessorValueTreeState& apvts) override;
    // modWaves は WT PITCH MOD の変調波形の置き場所。
    // パラメータではなくプロセッサが持つので、ここで受け取る。
    void init(juce::AudioProcessorValueTreeState& apvts, WtModWaveStore& modWaves, StepTableStore& stepTables);

    // 処理の重さを抑える設定 (SETTINGS, 4.5.0)。プラグインが持つものを指す。無ければ全部使う
    void setCpuLoad(const Opzx7CpuLoad* load) { m_load = load; }

    // PARAM ENV / TAP PARAM SEQUENCER (4.3.0)。ボイスが置き換えた値で読み直す
    void apply(void* chip, const ParamMod::Override* list, int count) override;

    const ParamModResolver& paramMod() const { return modResolver; }

    // PCM の音色モードの表を先に作っておく。メッセージスレッドから呼ぶ (PcmTonePrebuild, 4.5.0)
    void prebuildTone(PcmTonePrebuild& tone, const std::array<std::vector<float>, Opzx7PrValue::ops>& buffers, double hostRate)
    {
        for (size_t op = 0; op < buffers.size(); ++op) tone.addOperator(pPcm[op], buffers[op], hostRate);
    }
private:
    void applyChannel(Opzx7Params& p);
    void applyOp(Opzx7Params& p, int op);

    // 切った機能を倒し、上限を当てる (4.5.0)。PARAM ENV などで読み直すときも通る
    const Opzx7CpuLoad* m_load = nullptr;
    void limitChannel(Opzx7Params& p) const;
    void limitOp(Opzx7Params& p, int op) const;
};
