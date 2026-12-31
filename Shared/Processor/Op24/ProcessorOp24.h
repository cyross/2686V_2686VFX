#pragma once

#include <JuceHeader.h>
#include <array>

#include "Shared/Core/Synth/SynthCoreParams.h"
#include "../../Core/Processor/ProcessorBase.h"
#include "Shared/Processor/Op24/ProcessorOp24Values.h"
#include "../../Core/Processor/PcmTonePrebuild.h"
#include "../../Core/Processor/ProcessorStructs.h"
#include "../../Core/Processor/ProcessorTapSeq.h"
#include "../../Core/Processor/ProcessorParamMod.h"
#include "../../Core/Processor/ProcessorValueEnv.h"
#include "./Op24CpuLoad.h"

class Op24Processor : public PrBase, public ParamMod::Applier
{
    PrPtrsOp24Basic pBasic;
    PrPtrsOp24AlgFb pAlgFb;
    PrPtrsQuality pQuality;
    PrPtrsOp24Lfo pOp24Lfo;
    PrPtrsSsgHwEnv pSsgHwEnv;
    PrPtrsSsgHwPEnv pSsgHwPEnv;
    PrPtrsAdsrAmpEnv pAmpEnvG;
    PrPtrsWtMod pWtMod;
    PrPtrsWtAmpMod pWtAmpMod;
    PrPtrsSsgSwEnv256 pSsgSwEnv256g;
    PrPtrsSsgSwPEnv256 pSsgSwPEnv256g;
    PrPtrsPanpot pPanpot;
    PrPtrsUnison pUnison;
    std::array<PrPtrsOp24Detune, Op24PrValue::ops> pOp24Detune;
    std::array<PrPtrsOp24Adsr, Op24PrValue::ops> pOpAdsr;
    std::array<PrPtrsSsgEg, Op24PrValue::ops> pOpSsgEg;
    std::array<PrPtrsWs, Op24PrValue::ops> pOpWs;
    std::array<PrPtrsOp24Lfo, Op24PrValue::ops> pOpOp24Lfo;
    std::array<PrPtrsFix, Op24PrValue::ops> pFix;
    std::array<PrPtrsPcm, Op24PrValue::ops> pPcm;
    std::array<PrPtrsLp, Op24PrValue::ops> pLp;
    std::array<PrPtrsPitchEnvOp, Op24PrValue::ops> pOpPitchEnv;
    std::array<PrPtrsSsgSwEnv256Op, Op24PrValue::ops> pOpSsgSwEnv256;
    // PARAM ENV[256] (オペレーター)。4.0.0 の TL ENV の代わり
    std::array<ParamEnv::Ptrs, Op24PrValue::ops> pOpParamEnv;

    std::array<PrPtrsSsgSwPEnv256Op, Op24PrValue::ops> pOpSsgSwPEnv256;
    std::array<PrPtrsSsgHwPEnv, Op24PrValue::ops> pOpSsgHwPEnv;
    std::array<PrPtrsWtAmpMod, Op24PrValue::ops> pOpWtAmpMod;
    std::array<PrPtrsSsgHwEnv, Op24PrValue::ops> pOpSsgHwEnv;
    std::array<PrPtrsWtMod, Op24PrValue::ops> pOpWtMod;

    // WS が PSG/SSG のときの鳴り方 (4.5.0)
    std::array<PrPtrsFmSsgWave, Op24PrValue::ops> pOpSsgWave;
    std::array<ValueEnv::Ptrs, Op24PrValue::ops> pOpSsgDutyEnv;
    std::array<ValueEnv::Ptrs, Op24PrValue::ops> pOpSsgPeakEnv;
    // 押してから鳴り始めるまでの間 (秒)。オペレーター 1 本ごと。
    std::array<std::atomic<float>*, Op24PrValue::ops> pOpDelay = { nullptr };

    std::array<std::atomic<float>*, Op24PrValue::ops> pOpMask = { nullptr };

    // オペレーター単位のステレオ化 (4.5.0)
    std::atomic<float>* pOpStereo = nullptr;
    std::array<std::atomic<float>*, Op24PrValue::ops> pOpStereoPan = { nullptr };
    std::array<std::atomic<float>*, Op24PrValue::ops> pOpStereoDepth = { nullptr };
    std::array<std::atomic<float>*, Op24PrValue::ops> pOpStereoUseWidth = { nullptr };
    std::array<std::atomic<float>*, Op24PrValue::ops> pOpStereoWidth = { nullptr };

    // TAP AMP / PITCH SEQUENCER
    TapSeq::Ptrs pTapAmp;
    TapSeq::Ptrs pTapPitch;

    // TAP PARAM SEQUENCER / PARAM ENV[256] (チャンネル) (4.3.0)
    TapSeq::Ptrs pTapParam;

    // TAP PARAM SEQUENCER (オペレーターごと)
    std::array<TapSeq::Ptrs, Op24PrValue::ops> pOpTapParam;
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
    void setCpuLoad(const Op24CpuLoad* load) { m_load = load; }

    // PARAM ENV / TAP PARAM SEQUENCER (4.3.0)。ボイスが置き換えた値で読み直す
    void apply(void* chip, const ParamMod::Override* list, int count) override;

    const ParamModResolver& paramMod() const { return modResolver; }

    // PCM の音色モードの表を先に作っておく。メッセージスレッドから呼ぶ (PcmTonePrebuild, 4.5.0)
    void prebuildTone(PcmTonePrebuild& tone, const std::array<std::vector<float>, Op24PrValue::ops>& buffers, double hostRate)
    {
        for (size_t op = 0; op < buffers.size(); ++op) tone.addOperator(pPcm[op], buffers[op], hostRate);
    }
private:
    void applyChannel(Op24Params& p);
    void applyOp(Op24Params& p, int op);

    // 切った機能を倒し、上限を当てる (4.5.0)。PARAM ENV などで読み直すときも通る
    const Op24CpuLoad* m_load = nullptr;
    void limitChannel(Op24Params& p) const;
    void limitOp(Op24Params& p, int op) const;
};
