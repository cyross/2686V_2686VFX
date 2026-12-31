#include "./ProcessorOpzx7.h"

#include "./ProcessorOpzx7Keys.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7Values.h"
#include "./ProcessorOpzx7Names.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "../../Core/Processor/ProcessorNames.h"
#include "../../Core/Processor/ProcessorHelper.h"

void Opzx7Processor::createLayout(juce::AudioProcessorValueTreeState::ParameterLayout& layout)
{
    const juce::String prefix = Opzx7PrKey::prefix;
    const juce::String prefixName = Opzx7PrName::prefix;

    // TAP AMP / PITCH SEQUENCER
    TapSeq::addParameters(layout, prefix, prefixName, TapSeq::amp());
    TapSeq::addParameters(layout, prefix, prefixName, TapSeq::pitch());

    // TAP PARAM SEQUENCER / PARAM ENV[256] (チャンネル) (4.3.0)
    TapParam::addParameters(layout, prefix, prefixName);
    ParamEnv::addParameters(layout, prefix, prefixName, ParamModCatalog::channelTargetCount(ParamModCatalog::opzx7(), Opzx7PrValue::ops), 0);

    PrHelper::addLevelParameters(layout, prefix, prefixName);
    PrHelper::addOpzx7AlgFbParameters(layout, prefix, prefixName, Opzx7PrValue::Alg::max, Opzx7PrValue::Alg::initial);
    PrHelper::addQualityParameters(layout, prefix, prefixName);
    PrHelper::addOpzx7PanpotParameters(layout, prefix, prefixName);
    PrHelper::addOpStereoEnableParameter(layout, prefix, prefixName);
    PrHelper::addUnisonParameters(layout, prefix, prefixName);
    PrHelper::addOpzx7LfoParameters(layout, prefix, prefixName);
    PrHelper::addSsgHwEnvParameters(layout, prefix, prefixName);
    PrHelper::addSsgHwPEnvParameters(layout, prefix, prefixName);
    // チップ全体へ掛かる AMP ENV。既定はバイパス。
    PrHelper::addEnvParameters(layout, prefix, prefixName);
    PrHelper::addAttackLevelParameters(layout, prefix, prefixName);
    PrHelper::addAdsrBypassParameter(layout, prefix, prefixName, true);
    // チップ全体へ掛かる MODULATION
    PrHelper::addWtModParameters(layout, prefix, prefixName);
    PrHelper::addWtAmpModParameters(layout, prefix, prefixName);
    PrHelper::addSsgSwEnv256Parameters(layout, prefix, prefixName);
    // チップ全体へ掛かる SSG SW PITCH ENV[256]。既定はバイパス。
    PrHelper::addSsgSwPEnv256Parameters(layout, prefix, prefixName);
    PrHelper::addSsgSwPEnv256BypassParameter(layout, prefix, prefixName, true);
    PrHelper::addSsgSwEnv256BypassParameters(layout, prefix, prefixName);
    ValueEnv::addParameters(layout, prefix, prefixName, ValueEnv::alg(Opzx7PrValue::algorithms));

    for (int op = 0; op < Opzx7PrValue::ops; ++op)
    {
        juce::String opPrefix = prefix + CPK::op + juce::String(op);
        juce::String opPrefixName = prefixName + CPN::op + juce::String(op + 1);

        PrHelper::addOpzx7DetuneParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpOpnaSeParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpOpzx7WsParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpPcmParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpLPParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpOpzx7AmpEnvParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpFixParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpEnvEnableParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpPitchEnvParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpSsgSwEnv256Parameters(layout, opPrefix, opPrefixName);
        // PARAM ENV[256] (オペレーター)。4.0.0 の TL ENV の代わり。TARGET の初期値は TL
        ParamEnv::addParameters(layout, opPrefix, opPrefixName, (int)ParamModCatalog::opzx7().op.size(), ParamModCatalog::opzx7().tlIndex);
        // TAP PARAM SEQUENCER (オペレーター)。指し先はそのオペレーターのパラメータ
        TapParam::addParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpSsgSwPEnv256Parameters(layout, opPrefix, opPrefixName);
        PrHelper::addSsgHwPEnvParameters(layout, opPrefix, opPrefixName);
        PrHelper::addWtAmpModParameters(layout, opPrefix, opPrefixName);
        PrHelper::addSsgHwEnvParameters(layout, opPrefix, opPrefixName);
        PrHelper::addWtModParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpOpzx7LfoParameters(layout, opPrefix, opPrefixName);
        PrHelper::addDelayParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpMaskParameters(layout, opPrefix, opPrefixName);
        PrHelper::addOpStereoParameters(layout, opPrefix, opPrefixName);

        // WS が PSG/SSG のときの鳴り方 (4.5.0)
        PrHelper::addOpSsgWaveParameters(layout, opPrefix, opPrefixName);
        ValueEnv::addParameters(layout, opPrefix, opPrefixName, ValueEnv::duty());
        ValueEnv::addParameters(layout, opPrefix, opPrefixName, ValueEnv::peak());
    }
}

void Opzx7Processor::init(juce::AudioProcessorValueTreeState& apvts, WtModWaveStore& modWaves, StepTableStore& stepTables) {
    const juce::String prefix = Opzx7PrKey::prefix;

    TapSeq::setupPtrs(apvts, prefix, TapSeq::amp(), pTapAmp, stepTables);
    TapSeq::setupPtrs(apvts, prefix, TapSeq::pitch(), pTapPitch, stepTables);
    TapParam::setupPtrs(apvts, prefix, pTapParam, stepTables);
    ParamEnv::setupPtrs(apvts, prefix, pParamEnv, stepTables, ParamModCatalog::defaultsOf(apvts, ParamModCatalog::channelTargetIds(prefix, ParamModCatalog::opzx7(), Opzx7PrValue::ops)));
    modResolver.init(apvts, prefix, ParamModCatalog::opzx7(), Opzx7PrValue::ops);

    PrHelper::setupOpzx7BasicPtrs(apvts, prefix, pBasic);
    PrHelper::setupQualityPtrs(apvts, prefix, pQuality);
    PrHelper::setupOpzx7AlgFbPtrs(apvts, prefix, pAlgFb);
    PrHelper::setupPanpot(apvts, prefix, pPanpot);
    pOpStereo = apvts.getRawParameterValue(prefix + CPK::Fm::opStereo);
    PrHelper::setupOpzx7LfoPtrs(apvts, prefix, pOpzx7Lfo);
    PrHelper::setupSsgHwEnv(apvts, prefix, pSsgHwEnv);
    PrHelper::setupSsgHwPEnv(apvts, prefix, pSsgHwPEnv);
    PrHelper::setupAdsrAmpEnvPtrs(apvts, prefix, pAmpEnvG);
    pAmpEnvG.live = &stepTables.position(prefix + LiveKey::ampEnv);
    PrHelper::setupWtMod(apvts, prefix, pWtMod, modWaves);
    PrHelper::setupWtAmpMod(apvts, prefix, pWtAmpMod, modWaves);
    PrHelper::setupSsgSwEnv256Ptrs(apvts, prefix, pSsgSwEnv256g, stepTables);
    ValueEnv::setupPtrs(apvts, prefix, ValueEnv::alg(Opzx7PrValue::algorithms), pAlgEnv, stepTables);
    PrHelper::setupSsgSwPEnv256Ptrs(apvts, prefix, pSsgSwPEnv256g, stepTables);
    PrHelper::setupUnisonPtrs(apvts, prefix, pUnison);

    for (int op = 0; op < Opzx7PrValue::ops; ++op)
    {
        juce::String p = prefix + CPK::op + juce::String(op);

        PrHelper::setupOpzx7DetunePtrs(apvts, p, pOpzx7Detune[op]);
        PrHelper::setupOpzx7AdsrPtrs(apvts, p, pOpAdsr[op]);
        pOpAdsr[op].live = &stepTables.position(p + LiveKey::eg);
        PrHelper::setupSsgEgPtrs(apvts, p, pOpSsgEg[op]);
        PrHelper::setupWsPtrs(apvts, p, pOpWs[op]);
        PrHelper::setupFixPtrs(apvts, p, pFix[op]);
        PrHelper::setupOpzx7LfoPtrs(apvts, p, pOpOpzx7Lfo[op]);
        PrHelper::setupPcm(apvts, p, pPcm[op]);
        PrHelper::setupLp(apvts, p, pLp[op]);
        PrHelper::setupPitchEnvPtrsOp(apvts, p, pOpPitchEnv[op]);
        pOpPitchEnv[op].live = &stepTables.position(p + LiveKey::pitchEnv);
        PrHelper::setupSsgSwEnv256PtrsOp(apvts, p, pOpSsgSwEnv256[op], stepTables);
        ParamEnv::setupPtrs(apvts, p, pOpParamEnv[op], stepTables, ParamModCatalog::defaultsOf(apvts, ParamModCatalog::opTargetIds(p, ParamModCatalog::opzx7())));
        TapParam::setupPtrs(apvts, p, pOpTapParam[op], stepTables);
        PrHelper::setupSsgSwPEnv256PtrsOp(apvts, p, pOpSsgSwPEnv256[op], stepTables);
        PrHelper::setupSsgHwPEnv(apvts, p, pOpSsgHwPEnv[op]);
        PrHelper::setupWtAmpMod(apvts, p, pOpWtAmpMod[op], modWaves);
        PrHelper::setupSsgHwEnv(apvts, p, pOpSsgHwEnv[op]);
        PrHelper::setupWtMod(apvts, p, pOpWtMod[op], modWaves);

        pOpMask[op] = PrHelper::setupOpMaskPtr(apvts, p);
        pOpStereoPan[op] = apvts.getRawParameterValue(p + CPK::Fm::stereoPan);
        pOpStereoDepth[op] = apvts.getRawParameterValue(p + CPK::Fm::stereoDepth);
        pOpStereoUseWidth[op] = apvts.getRawParameterValue(p + CPK::Fm::stereoUseWidth);
        pOpStereoWidth[op] = apvts.getRawParameterValue(p + CPK::Fm::stereoWidth);

        PrHelper::setupOpSsgWavePtrs(apvts, p, pOpSsgWave[op]);
        ValueEnv::setupPtrs(apvts, p, ValueEnv::duty(), pOpSsgDutyEnv[op], stepTables);
        ValueEnv::setupPtrs(apvts, p, ValueEnv::peak(), pOpSsgPeakEnv[op], stepTables);
        pOpDelay[op] = apvts.getRawParameterValue(p + CPK::delay);
    }
}

void Opzx7Processor::processBlock(SynthCoreParams& params, juce::AudioProcessorValueTreeState& apvts)
{
    // TAP AMP / PITCH SEQUENCER。札を見て段を動かし、ボイスへ渡す
    TapSeq::apply(pTapAmp, params.tapAmp);
    TapSeq::apply(pTapPitch, params.tapPitch);

    // TAP PARAM SEQUENCER (チャンネルと、オペレーターごと)
    TapSeq::apply(pTapParam, params.tapParam);

    params.tapParamOpCount = std::min(Opzx7PrValue::ops, ParamMod::maxOps);

    for (int op = 0; op < params.tapParamOpCount; ++op) TapSeq::apply(pOpTapParam[(size_t)op], params.tapParamOps[(size_t)op]);

    applyChannel(params.opzx7);

    for (int op = 0; op < Opzx7PrValue::ops; ++op) applyOp(params.opzx7, op);

    // SETTINGS でシーケンサーを切っているときは、パッチの値にかかわらず鳴らさない (4.5.0)
    if (m_load != nullptr && !m_load->useSequencers())
    {
        params.tapAmp.enable = false;
        params.tapPitch.enable = false;
        params.tapParam.enable = false;

        for (auto& t : params.tapParamOps) t.enable = false;
    }
}

// チャンネルの値。ボイスが PARAM ENV / TAP PARAM SEQUENCER で置き換えて読み直すときにも使う
void Opzx7Processor::applyChannel(Opzx7Params& p)
{
    PrHelper::applyOpzx7Basic(pBasic, p);
    PrHelper::applyQuality(pQuality, p.quality);
    PrHelper::applyOpzx7AlgFb(pAlgFb, p.algFb);
    PrHelper::applyOpzx7Lfo(pOpzx7Lfo, p.glLfo);
    PrHelper::applyPanpot(pPanpot, p.panpot);
    p.opStereo = PrHelper::getBool(pOpStereo);
    PrHelper::applyUnison(pUnison, p.unison);
    PrHelper::applySsgHwEnv(pSsgHwEnv, p.ssgHwEnv);
    PrHelper::applySsgHwPEnv(pSsgHwPEnv, p.ssgHwPEnv);
    PrHelper::applyAdsrAmpEnv(pAmpEnvG, p.ampEnvG);
    PrHelper::applyWtMod(pWtMod, p.wtMod);
    PrHelper::applyWtAmpMod(pWtAmpMod, p.wtAmpMod);
    PrHelper::applySsgSwEnv256(pSsgSwEnv256g, p.ssgSwEnv256g);
    ValueEnv::apply(pAlgEnv, p.algEnv, p.algEnvEnable);
    PrHelper::applySsgSwPEnv256(pSsgSwPEnv256g, p.ssgSwPEnv256g);

    // PARAM ENV[256] (チャンネル)
    modResolver.applyChannelEnv(pParamEnv, p.paramMod.envs[0]);
    p.paramMod.envCount = 1 + Opzx7PrValue::ops;
    p.paramMod.applier = this;
    modResolver.fillArp(p.paramMod);

    limitChannel(p);
}

// オペレーター 1 つぶんの値
void Opzx7Processor::applyOp(Opzx7Params& p, int op)
{
    PrHelper::applyOpzx7Detune(pOpzx7Detune[op], p.op[op].detune);
    PrHelper::applyOpzx7Adsr(pOpAdsr[op], p.op[op].m_adsrParams);
    PrHelper::applySsgEg(pOpSsgEg[op], p.op[op].se);
    PrHelper::applyFix(pFix[op], p.op[op].fix);
    PrHelper::applyOpzx7Lfo(pOpOpzx7Lfo[op], p.op[op].lfo);
    PrHelper::applyPcm(pPcm[op], p.op[op].pcm);
    PrHelper::applyLp(pLp[op], p.op[op].lp);
    PrHelper::applySsgSwEnv256Op(pOpSsgSwEnv256[op], p.op[op].ssgSwEnv256, p.op[op].ssgEnv256Enable);
    // PARAM ENV[256] (オペレーター)。TL を指しているときはオペレーターの TL ENV の道へ渡す
    modResolver.applyOpEnv(pOpParamEnv[op], op, p.paramMod.envs[(size_t)op + 1], p.op[op].tlEnvEnable, p.op[op].tlEnv, p.op[op].tlEnvMax);
    PrHelper::applyPitchEnvOp(pOpPitchEnv[op], p.op[op].pitchAdsr, p.op[op].pitchEnvEnable);
    PrHelper::applySsgSwPEnv256Op(pOpSsgSwPEnv256[op], p.op[op].ssgSwPEnv256, p.op[op].ssgPEnv256Enable);
    PrHelper::applySsgHwPEnv(pOpSsgHwPEnv[op], p.op[op].ssgHwPEnv);
    PrHelper::applyWtAmpMod(pOpWtAmpMod[op], p.op[op].wtAmpMod);
    PrHelper::applySsgHwEnv(pOpSsgHwEnv[op], p.op[op].ssgHwEnv);
    PrHelper::applyWtMod(pOpWtMod[op], p.op[op].wtMod);
    PrHelper::applyOpSsgWave(pOpSsgWave[op], p.op[op].ssg);
    ValueEnv::apply(pOpSsgDutyEnv[op], p.op[op].ssg.dutyEnv, p.op[op].ssg.dutyEnvEnable);
    ValueEnv::apply(pOpSsgPeakEnv[op], p.op[op].ssg.peakEnv, p.op[op].ssg.peakEnvEnable);

    p.op[op].waveSelect = PrHelper::getInt(pOpWs[op].waveSelect);
    p.op[op].mask = PrHelper::getBool(pOpMask[op]);
    p.op[op].stereo.pan = PrHelper::getFloat(pOpStereoPan[op]);
    p.op[op].stereo.depth = PrHelper::getFloat(pOpStereoDepth[op]);
    p.op[op].stereo.useWidth = PrHelper::getBool(pOpStereoUseWidth[op]);
    p.op[op].stereo.width = PrHelper::getFloat(pOpStereoWidth[op]);
    p.op[op].delay = PrHelper::getFloat(pOpDelay[op]);

    limitOp(p, op);
}

// SETTINGS で切った機能を、チャンネルの値から倒す (4.5.0)。
// どの道筋 (パラメーター・PARAM ENV・TAP PARAM SEQ) で値を入れ直しても、ここを通る
void Opzx7Processor::limitChannel(Opzx7Params& p) const
{
    if (m_load == nullptr) return;

    const auto& load = *m_load;

    if (!load.useEnvelopes())
    {
        p.algEnvEnable = false;
        p.ssgHwEnv.enable = false;
        p.ssgHwPEnv.enable = false;
        p.ssgSwEnv256g.bypass = true;
        p.ssgSwPEnv256g.bypass = true;
        p.paramMod.envs[0].enable = false;
    }

    if (!load.useModulators())
    {
        p.wtMod.enable = false;
        p.wtAmpMod.enable = false;
    }

    if (!load.useLfo())
    {
        p.glLfo.pmEnable = false;
        p.glLfo.amEnable = false;
    }

    p.unison.voices = std::min(p.unison.voices, load.unisonMax());

    if (p.quality.rate < load.rateIndexMin()) p.quality.rate = load.rateIndexMin();
}

// SETTINGS で切った機能を、オペレーターの値から倒す (4.5.0)
void Opzx7Processor::limitOp(Opzx7Params& p, int op) const
{
    if (m_load == nullptr) return;

    const auto& load = *m_load;
    auto& o = p.op[op];

    if (!load.useEnvelopes())
    {
        o.pitchEnvEnable = false;
        o.ssgEnv256Enable = false;
        o.ssgPEnv256Enable = false;
        o.ssgHwEnv.enable = false;
        o.ssgHwPEnv.enable = false;
        o.tlEnvEnable = false;
        o.ssg.dutyEnvEnable = false;
        o.ssg.peakEnvEnable = false;
        p.paramMod.envs[op + 1].enable = false;
    }

    if (!load.useModulators())
    {
        o.wtMod.enable = false;
        o.wtAmpMod.enable = false;
    }

    if (!load.useLfo())
    {
        o.lfo.pmEnable = false;
        o.lfo.amEnable = false;
    }
}

// ボイスから。置き換えた値で、変わる区分だけ読み直す
void Opzx7Processor::apply(void* chip, const ParamMod::Override* list, int count)
{
    auto& p = *static_cast<Opzx7Params*>(chip);

    std::array<PrOverride::Entry, ParamMod::maxOverrides> entries;
    ParamModResolver::Dirty dirty;

    const int n = modResolver.resolve(list, count, entries, dirty);

    if (n == 0) return;

    PrOverride::Scope scope(entries.data(), n);

    if (dirty.channel) applyChannel(p);

    for (int op = 0; op < Opzx7PrValue::ops && op < ParamMod::maxEnvs; ++op) {
        if (dirty.ops[(size_t)op]) applyOp(p, op);
    }
}
