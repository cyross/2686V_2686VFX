#pragma once

#include "Shared/Core/Synth/SsgRegister.h"
#include "Shared/Generator/Fds/GenFdsModTable.h"
#include <JuceHeader.h>
#include <array>

#include "./ProcessorStructs.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "./ProcessorNames.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "./ProcessorFloat.h"
#include "./ProcessorOverride.h"
#include "./ProcessorPattern.h"

#include "Shared/Core/Synth/CommonParams.h"
#include "Shared/Core/Fm/FmSsgWaveParams.h"
#include "Shared/Effect/Envelope/Amp/OplAdsr/EnvOplAdsrParams.h"
#include "Shared/Effect/Envelope/Amp/FmRgAdddr/EnvFmRgAdddrParams.h"
#include "Shared/Effect/Envelope/Amp/FmRgAdssr/EnvFmRgAdssrParams.h"
#include "Shared/Effect/Envelope/Amp/Opzx7Adddr/EnvOpzx7AdddrParams.h"
#include "Shared/Effect/Envelope/Amp/Op24Adddr/EnvOp24AdddrParams.h"
#include "Shared/Effect/Envelope/Amp/Adsr/EnvAmpAdsr.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256Params.h"
#include "Shared/Effect/Envelope/Pitch/Adsr/EnvPirchAdsr.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256Params.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHwParams.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHwParams.h"
#include "Shared/Effect/Detune/Opl/DetuneOplParams.h"
#include "Shared/Effect/Detune/Opm/DetuneOpmParams.h"
#include "Shared/Effect/Detune/Opn/DetuneOpnParams.h"
#include "Shared/Effect/Detune/Opzx7/DetuneOpzx7Params.h"
#include "Shared/Effect/Detune/Op24/DetuneOp24Params.h"
#include "Shared/Effect/Lfo/Opl/LfoOplParams.h"
#include "Shared/Effect/Lfo/Opm/LfoOpmParams.h"
#include "Shared/Effect/Lfo/N88/LfoN88Params.h"
#include "Shared/Effect/Lfo/Opna/LfoOpnaParams.h"
#include "Shared/Effect/Lfo/Opzx7/LfoOpzx7Params.h"
#include "Shared/Effect/Lfo/Op24/LfoOp24Params.h"
#include "Shared/Core/Synth/UnisonParams.h"
#include "Shared/Generator/Fm/Fix/FmFixParams.h"
#include "Shared/Synth/Adpcm/SynthAdpcmParams.h"
#include "Shared/Synth/AdpcmPlus/SynthAdpcmPlusParams.h"
#include "Shared/Synth/Beep/SynthBeepParams.h"
#include "Shared/Synth/Opl/SynthOplParams.h"
#include "Shared/Synth/Opl3/SynthOpl3Params.h"
#include "Shared/Synth/Opm/SynthOpmParams.h"
#include "Shared/Synth/Opn/SynthOpnParams.h"
#include "Shared/Synth/Opna/SynthOpnaParams.h"
#include "Shared/Synth/Opzx7/SynthOpzx7Params.h"
#include "Shared/Synth/Op24/SynthOp24Params.h"
#include "Shared/Synth/Rhythm/SynthRhythmParams.h"
#include "Shared/Synth/Ssg/SynthSsgParams.h"
#include "Shared/Synth/Wavetable/SynthWtParams.h"
#include "Shared/Synth/Wt2/SynthWt2Params.h"
#include "Shared/Synth/WtPlus/SynthWtPlusParams.h"

namespace PrHelper {
	// 値は PrOverride を通して読む (PARAM ENV / TAP PARAM SEQUENCER が置き換えるため)
	static inline bool getBool(std::atomic<float>* ptr){
		return PrOverride::load(ptr) > CPV::boolThread;
	}

	static inline int getInt(std::atomic<float>* ptr){
		return (int)(PrOverride::load(ptr));
	}

	static inline float getFloat(std::atomic<float>* ptr){
		return PrOverride::load(ptr);
	}

	// ------------------------------------------------------------------
	// ホールドと部分再生
	// ------------------------------------------------------------------
	// 付ける先ごとに違うのは頭に付く印だけ。鍵の尻尾は CPK::WaveHold、
	// 名前の尻尾は CPN::WaveHold が持っている。
	static inline void setupWaveHoldPtrs(juce::AudioProcessorValueTreeState& apvts,
		const juce::String& prefix, PrPtrsWaveHold& ptPtrs)
	{
		ptPtrs.holdEnable = PatternStore::raw(apvts, prefix + CPK::WaveHold::holdEnable);
		ptPtrs.holdCount = PatternStore::raw(apvts, prefix + CPK::WaveHold::holdCount);
		ptPtrs.holdTarget = PatternStore::raw(apvts, prefix + CPK::WaveHold::holdTarget);
		ptPtrs.holdMin = PatternStore::raw(apvts, prefix + CPK::WaveHold::holdMin);
		ptPtrs.holdMax = PatternStore::raw(apvts, prefix + CPK::WaveHold::holdMax);
		ptPtrs.keepEnable = PatternStore::raw(apvts, prefix + CPK::WaveHold::keepEnable);
		ptPtrs.waveStart = PatternStore::raw(apvts, prefix + CPK::WaveHold::waveStart);
		ptPtrs.keepStart = PatternStore::raw(apvts, prefix + CPK::WaveHold::keepStart);
		ptPtrs.waveEnd = PatternStore::raw(apvts, prefix + CPK::WaveHold::waveEnd);
		ptPtrs.keepEnd = PatternStore::raw(apvts, prefix + CPK::WaveHold::keepEnd);
	}

	static inline void applyWaveHold(const PrPtrsWaveHold& ptPtrs, WaveHoldParams& params)
	{
		params.holdEnable = getBool(ptPtrs.holdEnable);
		params.holdCount = getInt(ptPtrs.holdCount);
		params.holdTarget = getInt(ptPtrs.holdTarget);
		params.holdMin = getFloat(ptPtrs.holdMin);
		params.holdMax = getFloat(ptPtrs.holdMax);
		params.keepEnable = getBool(ptPtrs.keepEnable);
		params.waveStart = getFloat(ptPtrs.waveStart);
		params.keepStart = getBool(ptPtrs.keepStart);
		params.waveEnd = getFloat(ptPtrs.waveEnd);
		params.keepEnd = getBool(ptPtrs.keepEnd);
	}

	static inline bool floatToBool(float value){
		return value > CPV::boolThread;
	}

	static inline int floatToBoolToInt(float value){
		return (value > CPV::boolThread) ? 1 : 0;
	}

	static inline std::atomic<float>* setupLevelPtr(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix){
		return apvts.getRawParameterValue(prefix + CPK::level);
	}

	static inline std::atomic<float>* setupOpMaskPtr(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix){
		return apvts.getRawParameterValue(prefix + CPK::Fm::mask);
	}

	static inline std::atomic<float>* setupOpOpmAmsEnPtr(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix){
		return apvts.getRawParameterValue(prefix + CPK::OpmLfo::amsEn);
	}

	static inline std::atomic<float>* setupOpN88AmsPtr(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix){
		return apvts.getRawParameterValue(prefix + CPK::N88Lfo::ams);
	}

	static inline void setupWtCustom32(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, std::array<std::atomic<float>*, 32>& pCustom){
		juce::String p = prefix + CPK::custom32;

		for (int i = 0; i < 32; ++i)
		{
			pCustom[i] = apvts.getRawParameterValue(p + juce::String(i));
		}
	}

	static inline void setupWtCustom64(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, std::array<std::atomic<float>*, 64>& pCustom){
		juce::String p = prefix + CPK::custom64;

		for (int i = 0; i < 64; ++i)
		{
			pCustom[i] = apvts.getRawParameterValue(p + juce::String(i));
		}
	}

	static inline void setupWtCustom128(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, std::array<std::atomic<float>*, 128>& pCustom){
		juce::String p = prefix + CPK::custom128;

		for (int i = 0; i < 128; ++i)
		{
			pCustom[i] = apvts.getRawParameterValue(p + juce::String(i));
		}
	}

	static inline void setupWtCustom256(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, std::array<std::atomic<float>*, 256>& pCustom){
		juce::String p = prefix + CPK::custom256;

		for (int i = 0; i < 256; ++i)
		{
			pCustom[i] = apvts.getRawParameterValue(p + juce::String(i));
		}
	}

	static inline void setupQualityPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsQuality& ptPtrs){
		ptPtrs.depth = apvts.getRawParameterValue(prefix + CPK::Quality::bit);
		ptPtrs.rate = apvts.getRawParameterValue(prefix + CPK::Quality::rate);
		ptPtrs.interp = apvts.getRawParameterValue(prefix + CPK::Quality::interp);

		// CHIP DAC を登録していない音源では空が返る
		ptPtrs.chipDac = apvts.getRawParameterValue(prefix + CPK::Quality::chipDac);
	}

	static inline void setupQualityPcmPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsQualityPcm& ptPtrs){
		ptPtrs.mode = apvts.getRawParameterValue(prefix + CPK::QualityPcm::mode);
		ptPtrs.rate = apvts.getRawParameterValue(prefix + CPK::QualityPcm::rate);
		ptPtrs.interp = apvts.getRawParameterValue(prefix + CPK::QualityPcm::interp);
		ptPtrs.nrResample = apvts.getRawParameterValue(prefix + CPK::QualityPcm::nrResample);
		ptPtrs.nrGate = apvts.getRawParameterValue(prefix + CPK::QualityPcm::nrGate);
		ptPtrs.nrGateLevel = apvts.getRawParameterValue(prefix + CPK::QualityPcm::nrGateLevel);
		ptPtrs.nrLpf = apvts.getRawParameterValue(prefix + CPK::QualityPcm::nrLpf);
	}

	static inline void setupAlgFbPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsAlgFb& ptPtrs){
		ptPtrs.alg = apvts.getRawParameterValue(prefix + CPK::Fm::alg);
		ptPtrs.fb = apvts.getRawParameterValue(prefix + CPK::Fm::fb);
	}

	static inline void setupOpzx7AlgFbPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpzx7AlgFb& ptPtrs) {
		ptPtrs.alg = apvts.getRawParameterValue(prefix + CPK::Fm::alg);
		ptPtrs.fb1 = apvts.getRawParameterValue(prefix + CPK::Fm::fb1);
		ptPtrs.fb2 = apvts.getRawParameterValue(prefix + CPK::Fm::fb2);
		ptPtrs.fb3 = apvts.getRawParameterValue(prefix + CPK::Fm::fb3);
		ptPtrs.fb4 = apvts.getRawParameterValue(prefix + CPK::Fm::fb4);
		ptPtrs.fb5 = apvts.getRawParameterValue(prefix + CPK::Fm::fb5);
		ptPtrs.fb6 = apvts.getRawParameterValue(prefix + CPK::Fm::fb6);
		ptPtrs.fb7 = apvts.getRawParameterValue(prefix + CPK::Fm::fb7);
		ptPtrs.fb8 = apvts.getRawParameterValue(prefix + CPK::Fm::fb8);
	}

	static inline void setupOp24AlgFbPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOp24AlgFb& ptPtrs) {
		for (size_t i = 0; i < ptPtrs.fb.size(); ++i)
			ptPtrs.fb[i] = apvts.getRawParameterValue(prefix + CPK::Fm::fbPrefix + juce::String((int)i + 1));
	}

	static inline void setupAdsrAmpEnvPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsAdsrAmpEnv& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::adsr + CPK::bypass);
		ptPtrs.stl = apvts.getRawParameterValue(prefix + CPK::Adsr::stl);
		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::Adsr::ar);
		ptPtrs.dr = apvts.getRawParameterValue(prefix + CPK::Adsr::dr);
		ptPtrs.sl = apvts.getRawParameterValue(prefix + CPK::Adsr::sl);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::Adsr::rr);
		ptPtrs.kor = apvts.getRawParameterValue(prefix + CPK::Adsr::kor);
		ptPtrs.endl = apvts.getRawParameterValue(prefix + CPK::Adsr::endl);
		ptPtrs.endlEnable = apvts.getRawParameterValue(prefix + CPK::Adsr::endlEnable);
		ptPtrs.al = apvts.getRawParameterValue(prefix + CPK::Adsr::al);
		ptPtrs.alEnable = apvts.getRawParameterValue(prefix + CPK::Adsr::alEnable);
	}

	static inline void setupSsgSwEnv256Ptrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgSwEnv256& ptPtrs, StepTableStore& tables){
		ptPtrs.bypass = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::bypass);
		ptPtrs.steps = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::steps);
		ptPtrs.loop = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loop);
		ptPtrs.loopTo = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loopTo);
		ptPtrs.loopCount = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loopCount);
		ptPtrs.loopMode = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loopMode);
		ptPtrs.stl = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::stl);
		ptPtrs.lr = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::lr);
		ptPtrs.rr = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::rr);
		ptPtrs.endl = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::endl);
		ptPtrs.endlEnable = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::endlEnable);
		ptPtrs.keep = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::keep);
		ptPtrs.strictRate = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::strictRate);
		ptPtrs.startNow = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::startNow);
		ptPtrs.tickSync = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::tickSync);

		// 段の R / L はプロセッサが持つ表から引く
		ptPtrs.table = PatternStore::bindTable(apvts, tables, prefix + CPK::ssgSwEnv256, (float)CPV::SsgSwEnv256::R::initial, (float)CPV::SsgSwEnv256::L::initial, &ptPtrs.table);
		ptPtrs.restart = PatternStore::restartOf(apvts, prefix + EnvPattern::ssgSwEnv256);
	}

	static inline void setupSsgSwEnv256PtrsOp(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgSwEnv256Op& ptPtrs, StepTableStore& tables){
		ptPtrs.enable = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::enable);
		ptPtrs.steps = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::steps);
		ptPtrs.loop = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loop);
		ptPtrs.loopTo = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loopTo);
		ptPtrs.loopCount = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loopCount);
		ptPtrs.loopMode = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::loopMode);
		ptPtrs.stl = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::stl);
		ptPtrs.lr = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::lr);
		ptPtrs.rr = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::rr);
		ptPtrs.endl = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::endl);
		ptPtrs.endlEnable = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::endlEnable);
		ptPtrs.keep = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::keep);
		ptPtrs.strictRate = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::strictRate);
		ptPtrs.startNow = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::startNow);
		ptPtrs.tickSync = PatternStore::raw(apvts, prefix + CPK::SsgSwEnv256::tickSync);

		// 段の R / L はプロセッサが持つ表から引く
		ptPtrs.table = PatternStore::bindTable(apvts, tables, prefix + CPK::ssgSwEnv256, (float)CPV::SsgSwEnv256::R::initial, (float)CPV::SsgSwEnv256::L::initial, &ptPtrs.table);
		ptPtrs.restart = PatternStore::restartOf(apvts, prefix + EnvPattern::ssgSwEnv256);
	}

	static inline void setupPitchEnvPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsPitchEnv& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::pitchAdsr + CPK::bypass);
		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::ar);
		ptPtrs.dr = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::dr);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::rr);
		ptPtrs.stl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::stl);
		ptPtrs.atl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::atl);
		ptPtrs.ssl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::ssl);
		ptPtrs.rll = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::rll);
		ptPtrs.endl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::endl);
		ptPtrs.endlEnable = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::endlEnable);
		ptPtrs.keep = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::keep);
	}

	static inline void setupPitchEnvPtrsOp(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsPitchEnvOp& ptPtrs){
		ptPtrs.enable = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::enable);
		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::ar);
		ptPtrs.dr = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::dr);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::rr);
		ptPtrs.stl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::stl);
		ptPtrs.atl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::atl);
		ptPtrs.ssl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::ssl);
		ptPtrs.rll = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::rll);
		ptPtrs.endl = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::endl);
		ptPtrs.endlEnable = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::endlEnable);
		ptPtrs.keep = apvts.getRawParameterValue(prefix + CPK::PitchAdsr::keep);
	}

	static inline void setupSsgSwPEnv256Ptrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgSwPEnv256& ptPtrs, StepTableStore& tables){
		ptPtrs.bypass = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::bypass);
		ptPtrs.steps = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::steps);
		ptPtrs.loop = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loop);
		ptPtrs.loopTo = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loopTo);
		ptPtrs.loopCount = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loopCount);
		ptPtrs.loopMode = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loopMode);
		ptPtrs.stl = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::stl);
		ptPtrs.lr = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::lr);
		ptPtrs.rr = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::rr);
		ptPtrs.endl = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::endl);
		ptPtrs.endlEnable = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::endlEnable);
		ptPtrs.keep = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::keep);
		ptPtrs.strictRate = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::strictRate);
		ptPtrs.startNow = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::startNow);
		ptPtrs.tickSync = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::tickSync);

		// 段の R / L はプロセッサが持つ表から引く
		ptPtrs.table = PatternStore::bindTable(apvts, tables, prefix + CPK::ssgSwPEnv256, (float)CPV::SsgSwPEnv256::R::initial, (float)CPV::SsgSwPEnv256::L::initial, &ptPtrs.table);
		ptPtrs.restart = PatternStore::restartOf(apvts, prefix + EnvPattern::ssgSwPEnv256);
	}

	static inline void setupSsgSwPEnv256PtrsOp(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgSwPEnv256Op& ptPtrs, StepTableStore& tables){
		ptPtrs.enable = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::enable);
		ptPtrs.steps = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::steps);
		ptPtrs.loop = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loop);
		ptPtrs.loopTo = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loopTo);
		ptPtrs.loopCount = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loopCount);
		ptPtrs.loopMode = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::loopMode);
		ptPtrs.stl = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::stl);
		ptPtrs.lr = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::lr);
		ptPtrs.rr = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::rr);
		ptPtrs.endl = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::endl);
		ptPtrs.endlEnable = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::endlEnable);
		ptPtrs.keep = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::keep);
		ptPtrs.strictRate = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::strictRate);
		ptPtrs.startNow = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::startNow);
		ptPtrs.tickSync = PatternStore::raw(apvts, prefix + CPK::SsgSwPEnv256::tickSync);

		// 段の R / L はプロセッサが持つ表から引く
		ptPtrs.table = PatternStore::bindTable(apvts, tables, prefix + CPK::ssgSwPEnv256, (float)CPV::SsgSwPEnv256::R::initial, (float)CPV::SsgSwPEnv256::L::initial, &ptPtrs.table);
		ptPtrs.restart = PatternStore::restartOf(apvts, prefix + EnvPattern::ssgSwPEnv256);
	}

	static inline void setupOplDetunePtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOplDetune& ptPtrs){
		ptPtrs.mutiple = apvts.getRawParameterValue(prefix + CPK::mul);
	}

	static inline void setupOpmDetunePtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpmDetune& ptPtrs){
		ptPtrs.multiple = apvts.getRawParameterValue(prefix + CPK::mul);
		ptPtrs.mulRatio = apvts.getRawParameterValue(prefix + CPK::mulRatio);
		ptPtrs.detune = apvts.getRawParameterValue(prefix + CPK::dt);
		ptPtrs.detune2 = apvts.getRawParameterValue(prefix + CPK::dt2);
	}

	static inline void setupOpnDetunePtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpnDetune& ptPtrs){
		ptPtrs.multiple = apvts.getRawParameterValue(prefix + CPK::mul);
		ptPtrs.detune = apvts.getRawParameterValue(prefix + CPK::dt);
	}

	static inline void setupOpzx7DetunePtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpzx7Detune& ptPtrs){
		ptPtrs.multiple = apvts.getRawParameterValue(prefix + CPK::mul);
		ptPtrs.mulRatio = apvts.getRawParameterValue(prefix + CPK::mulRatio);
		ptPtrs.detune = apvts.getRawParameterValue(prefix + CPK::dt);
		ptPtrs.detune2 = apvts.getRawParameterValue(prefix + CPK::dt2);
		ptPtrs.detune3 = apvts.getRawParameterValue(prefix + CPK::dt3);
	}

	static inline void setupOp24DetunePtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOp24Detune& ptPtrs){
		ptPtrs.multiple = apvts.getRawParameterValue(prefix + CPK::mul);
		ptPtrs.mulRatio = apvts.getRawParameterValue(prefix + CPK::mulRatio);
		ptPtrs.detune = apvts.getRawParameterValue(prefix + CPK::dt);
		ptPtrs.detune2 = apvts.getRawParameterValue(prefix + CPK::dt2);
		ptPtrs.detune3 = apvts.getRawParameterValue(prefix + CPK::dt3);
	}

	static inline void setupOplLfoPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOplLfo& ptPtrs){
		ptPtrs.pmEnable = apvts.getRawParameterValue(prefix + CPK::OplLfo::vib);
		ptPtrs.pms = apvts.getRawParameterValue(prefix + CPK::OplLfo::pms);
		ptPtrs.pmd = apvts.getRawParameterValue(prefix + CPK::OplLfo::pmd);
		ptPtrs.amEnable = apvts.getRawParameterValue(prefix + CPK::OplLfo::am);
		ptPtrs.ams = apvts.getRawParameterValue(prefix + CPK::OplLfo::ams);
		ptPtrs.amd = apvts.getRawParameterValue(prefix + CPK::OplLfo::amd);
	}

	static inline void setupOpmLfoPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpmLfo& ptPtrs){
		ptPtrs.freq = apvts.getRawParameterValue(prefix + CPK::OpmLfo::freq);
		ptPtrs.syncDelay = apvts.getRawParameterValue(prefix + CPK::OpmLfo::syncDelay);
		ptPtrs.pmWave = apvts.getRawParameterValue(prefix + CPK::OpmLfo::pgShape);
		ptPtrs.amWave = apvts.getRawParameterValue(prefix + CPK::OpmLfo::egShape);
		ptPtrs.amSmRt = apvts.getRawParameterValue(prefix + CPK::OpmLfo::amSmoothRatio);
		ptPtrs.amEnable = apvts.getRawParameterValue(prefix + CPK::OpmLfo::am);
		ptPtrs.pms = apvts.getRawParameterValue(prefix + CPK::OpmLfo::pms);
		ptPtrs.pmd = apvts.getRawParameterValue(prefix + CPK::OpmLfo::pmd);
		ptPtrs.pmEnable = apvts.getRawParameterValue(prefix + CPK::OpmLfo::pm);
		ptPtrs.ams = apvts.getRawParameterValue(prefix + CPK::OpmLfo::ams);
		ptPtrs.amd = apvts.getRawParameterValue(prefix + CPK::OpmLfo::amd);
	}

	static inline void setupOpnaLfoPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpnaLfo& ptPtrs){
		ptPtrs.freqs = apvts.getRawParameterValue(prefix + CPK::OpnaLfo::freqs);
		ptPtrs.syncDelay = apvts.getRawParameterValue(prefix + CPK::OpnaLfo::syncDelay);
		ptPtrs.pmEnable = apvts.getRawParameterValue(prefix + CPK::OpnaLfo::vib);
		ptPtrs.pms = apvts.getRawParameterValue(prefix + CPK::OpnaLfo::pms);
		ptPtrs.amEnable = apvts.getRawParameterValue(prefix + CPK::OpnaLfo::am);
		ptPtrs.ams = apvts.getRawParameterValue(prefix + CPK::OpnaLfo::ams);
	}

	static inline void setupOpzx7LfoPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpzx7Lfo& ptPtrs){
		ptPtrs.pmSyncDelay = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::pmSyncDelay);
		ptPtrs.amSyncDelay = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::amSyncDelay);
		ptPtrs.amSmoothRatio = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::amSmoothRatio);
		ptPtrs.pmFreq = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::pmFreq);
		ptPtrs.amFreq = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::amFreq);
		ptPtrs.pmShape = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::pgShape);
		ptPtrs.amShape = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::egShape);
		ptPtrs.pm = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::pm);
		ptPtrs.am = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::am);
		ptPtrs.pmd = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::pmd);
		ptPtrs.pms = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::pms);
		ptPtrs.amd = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::amd);
		ptPtrs.ams = apvts.getRawParameterValue(prefix + CPK::Opzx7Lfo::ams);
		setupWaveHoldPtrs(apvts, prefix + CPK::Opzx7Lfo::pmHoldPrefix, ptPtrs.pmHold);
		setupWaveHoldPtrs(apvts, prefix + CPK::Opzx7Lfo::amHoldPrefix, ptPtrs.amHold);
	}

	static inline void setupOp24LfoPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOp24Lfo& ptPtrs){
		ptPtrs.pmSyncDelay = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::pmSyncDelay);
		ptPtrs.amSyncDelay = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::amSyncDelay);
		ptPtrs.amSmoothRatio = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::amSmoothRatio);
		ptPtrs.pmFreq = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::pmFreq);
		ptPtrs.amFreq = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::amFreq);
		ptPtrs.pmShape = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::pgShape);
		ptPtrs.amShape = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::egShape);
		ptPtrs.pm = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::pm);
		ptPtrs.am = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::am);
		ptPtrs.pmd = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::pmd);
		ptPtrs.pms = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::pms);
		ptPtrs.amd = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::amd);
		ptPtrs.ams = apvts.getRawParameterValue(prefix + CPK::Op24Lfo::ams);
		setupWaveHoldPtrs(apvts, prefix + CPK::Op24Lfo::pmHoldPrefix, ptPtrs.pmHold);
		setupWaveHoldPtrs(apvts, prefix + CPK::Op24Lfo::amHoldPrefix, ptPtrs.amHold);
	}

	static inline void setupN88LfoPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsN88Lfo& ptPtrs){
		ptPtrs.freq = apvts.getRawParameterValue(prefix + CPK::N88Lfo::freq);
		ptPtrs.syncDelay = apvts.getRawParameterValue(prefix + CPK::N88Lfo::syncDelay);
		ptPtrs.shape = apvts.getRawParameterValue(prefix + CPK::N88Lfo::shape);
		ptPtrs.pmEnable = apvts.getRawParameterValue(prefix + CPK::N88Lfo::pm);
		ptPtrs.pmd = apvts.getRawParameterValue(prefix + CPK::N88Lfo::pmd);
		ptPtrs.pms = apvts.getRawParameterValue(prefix + CPK::N88Lfo::pms);
		ptPtrs.amEnable = apvts.getRawParameterValue(prefix + CPK::N88Lfo::am);
		ptPtrs.amSmRt = apvts.getRawParameterValue(prefix + CPK::N88Lfo::amSmoothRatio);
		ptPtrs.amd = apvts.getRawParameterValue(prefix + CPK::N88Lfo::amd);
	}

	static inline void setupFixPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsFix& ptPtrs){
		ptPtrs.enable = apvts.getRawParameterValue(prefix + CPK::fix);
		ptPtrs.freq = apvts.getRawParameterValue(prefix + CPK::fixFreq);
	}

	static inline void setupUnisonPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsUnison& ptPtrs){
		ptPtrs.voices = PatternStore::raw(apvts, prefix + CPK::Unison::voices);
		ptPtrs.detuneCents = PatternStore::raw(apvts, prefix + CPK::Unison::detune);
		ptPtrs.spread = PatternStore::raw(apvts, prefix + CPK::Unison::spread);
		ptPtrs.arpEnable = PatternStore::raw(apvts, prefix + CPK::Unison::arpEnable);
		ptPtrs.arpFreq = PatternStore::raw(apvts, prefix + CPK::Unison::arpFreq);
		ptPtrs.arpSmooth = PatternStore::raw(apvts, prefix + CPK::Unison::arpSmooth);

		// ボイス単位の設定 (キー末尾は 0〜7 のボイス番号)
		for (int i = 0; i < Global::unisonVoices; ++i) {
			const juce::String no = juce::String(i);
			ptPtrs.paraDistance[i] = PatternStore::raw(apvts, prefix + CPK::Unison::paraDistance + no);
			ptPtrs.paraDetune[i] = PatternStore::raw(apvts, prefix + CPK::Unison::paraDetune + no);
		}

		ptPtrs.restart = PatternStore::restartOf(apvts, prefix + EnvPattern::unison);
	}

	static inline void setupToneNoise(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsToneNoise& ptPtrs){
		ptPtrs.tone = apvts.getRawParameterValue(prefix + CPK::Tn::tone);
		ptPtrs.noise = apvts.getRawParameterValue(prefix + CPK::Tn::noise);
		ptPtrs.noiseFreq = apvts.getRawParameterValue(prefix + CPK::Tn::freq);
		ptPtrs.noiseOnNote = apvts.getRawParameterValue(prefix + CPK::Tn::nON);
		ptPtrs.mix = apvts.getRawParameterValue(prefix + CPK::Tn::mix);
		ptPtrs.toneValueOn = apvts.getRawParameterValue(prefix + CPK::Tn::toneValueOn);
		ptPtrs.toneValue = apvts.getRawParameterValue(prefix + CPK::Tn::toneValue);
		ptPtrs.noiseValueOn = apvts.getRawParameterValue(prefix + CPK::Tn::noiseValueOn);
		ptPtrs.noiseValue = apvts.getRawParameterValue(prefix + CPK::Tn::noiseValue);
	}

	static inline void setupPcm(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsPcm& ptPtrs){
		ptPtrs.offset = apvts.getRawParameterValue(prefix + CPK::pcmOffset);
		ptPtrs.ratio = apvts.getRawParameterValue(prefix + CPK::pcmRatio);
		ptPtrs.speed = apvts.getRawParameterValue(prefix + CPK::speed);

		// 登録していなければ nullptr が返り、切っている扱いになる (4.5.0)
		ptPtrs.fixedSpeed = apvts.getRawParameterValue(prefix + CPK::pcmFixedSpeed);
		ptPtrs.tone = apvts.getRawParameterValue(prefix + CPK::pcmTone);
		ptPtrs.toneFit = apvts.getRawParameterValue(prefix + CPK::pcmToneFit);
		ptPtrs.oneSec = apvts.getRawParameterValue(prefix + CPK::pcmOneSec);
		ptPtrs.oneSecLong = apvts.getRawParameterValue(prefix + CPK::pcmOneSecLong);
		ptPtrs.oneSecShort = apvts.getRawParameterValue(prefix + CPK::pcmOneSecShort);
	}

	static inline void setupLp(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsLp& ptPtrs){
		ptPtrs.enable = apvts.getRawParameterValue(prefix + CPK::lpEnable);
		ptPtrs.start = apvts.getRawParameterValue(prefix + CPK::lpStart);
		ptPtrs.end = apvts.getRawParameterValue(prefix + CPK::lpEnd);
		ptPtrs.count = apvts.getRawParameterValue(prefix + CPK::lpCount);
	}

	static inline void setupWtMod(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsWtMod& ptPtrs, WtModWaveStore& store){
		ptPtrs.enable = apvts.getRawParameterValue(prefix + CPK::WtMod::enable);
		ptPtrs.depth = apvts.getRawParameterValue(prefix + CPK::WtMod::depth);
		ptPtrs.speed = apvts.getRawParameterValue(prefix + CPK::WtMod::speed);
		ptPtrs.shape = apvts.getRawParameterValue(prefix + CPK::WtMod::shape);
		ptPtrs.waveSlot = apvts.getRawParameterValue(prefix + CPK::WtMod::waveSlot);
		setupWaveHoldPtrs(apvts, prefix + CPK::WtMod::holdPrefix, ptPtrs.hold);

		// このチャンネルの持ち分を押さえる。無ければここで作られる。
		ptPtrs.slots = &store[prefix];

		for (int i = 0; i < CPV::WtMod::FdsTable::size; ++i) {
			ptPtrs.fdsTable[i] = apvts.getRawParameterValue(prefix + CPK::WtMod::fdsTable + juce::String(i));
		}
	}

	// 変調波形はピッチ版と別に持てるよう、置き場所の鍵に尻尾を付ける。
	static inline void setupWtAmpMod(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsWtAmpMod& ptPtrs, WtModWaveStore& store){
		ptPtrs.enable = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::enable);
		ptPtrs.depth = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::depth);
		ptPtrs.speed = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::speed);
		ptPtrs.shape = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::shape);
		ptPtrs.waveSlot = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::waveSlot);
		ptPtrs.min = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::min);
		ptPtrs.max = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::max);
		setupWaveHoldPtrs(apvts, prefix + CPK::WtAmpMod::holdPrefix, ptPtrs.hold);

		ptPtrs.slots = &store[prefix + CPK::WtAmpMod::waveStoreSuffix];

		for (int i = 0; i < CPV::WtAmpMod::FdsTable::size; ++i) {
			ptPtrs.fdsTable[i] = apvts.getRawParameterValue(prefix + CPK::WtAmpMod::fdsTable + juce::String(i));
		}
	}

	static inline void setupSsgDuty(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgDuty& ptPtrs){
		ptPtrs.mode = apvts.getRawParameterValue(prefix + CPK::SsgDuty::mode);
		ptPtrs.preset = apvts.getRawParameterValue(prefix + CPK::SsgDuty::preset);
		ptPtrs.var = apvts.getRawParameterValue(prefix + CPK::SsgDuty::var);
		ptPtrs.invert = apvts.getRawParameterValue(prefix + CPK::SsgDuty::inv);
		ptPtrs.fc = apvts.getRawParameterValue(prefix + CPK::SsgDuty::fc);
		ptPtrs.fcFluc = apvts.getRawParameterValue(prefix + CPK::SsgDuty::fcFluc);
		ptPtrs.moreFc = apvts.getRawParameterValue(prefix + CPK::SsgDuty::moreFc);
		ptPtrs.moreNes = apvts.getRawParameterValue(prefix + CPK::SsgDuty::moreNes);
		ptPtrs.moreSsg = apvts.getRawParameterValue(prefix + CPK::SsgDuty::moreSsg);
	}

	static inline void setupSsgTri(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgTri& ptPtrs){
		ptPtrs.keyTrk = apvts.getRawParameterValue(prefix + CPK::SsgTri::keyTrk);
		ptPtrs.peak = apvts.getRawParameterValue(prefix + CPK::SsgTri::peak);
		ptPtrs.freq = apvts.getRawParameterValue(prefix + CPK::SsgTri::freq);
		ptPtrs.moreFc = apvts.getRawParameterValue(prefix + CPK::SsgTri::moreFc);
	}

	static inline void setupSsgNoise(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgNoise& ptPtrs){
		ptPtrs.moreFc = apvts.getRawParameterValue(prefix + CPK::SsgNoise::moreFc);
	}

	static inline void setupSsgHwEnv(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgHwEnv& ptPtrs) {
		ptPtrs.enable = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::enable);
		ptPtrs.shape = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::shape);
		ptPtrs.period = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::period);
		ptPtrs.min = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::min);
		ptPtrs.max = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::max);
		ptPtrs.smooth = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::smooth);
		ptPtrs.valueOn = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::valueOn);
		ptPtrs.value = PatternStore::raw(apvts, prefix + CPK::SsgHwEnv::value);
		setupWaveHoldPtrs(apvts, prefix + CPK::SsgHwEnv::holdPrefix, ptPtrs.hold);
		ptPtrs.restart = PatternStore::restartOf(apvts, prefix + EnvPattern::ssgHwEnv);
	}

	static inline void setupSsgHwPEnv(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgHwPEnv& ptPtrs) {
		ptPtrs.enable = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::enable);
		ptPtrs.shape = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::shape);
		ptPtrs.period = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::period);
		ptPtrs.min = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::min);
		ptPtrs.max = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::max);
		ptPtrs.smooth = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::smooth);
		ptPtrs.valueOn = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::valueOn);
		ptPtrs.value = PatternStore::raw(apvts, prefix + CPK::SsgHwPEnv::value);
		setupWaveHoldPtrs(apvts, prefix + CPK::SsgHwPEnv::holdPrefix, ptPtrs.hold);
		ptPtrs.restart = PatternStore::restartOf(apvts, prefix + EnvPattern::ssgHwPEnv);
	}

	static inline void setupPanpot(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsPanpot& ptPtrs){
		ptPtrs.enable = apvts.getRawParameterValue(prefix + CPK::panpot_en);
		ptPtrs.panpot = apvts.getRawParameterValue(prefix + CPK::panpot);
	}

	static inline void setupWtCustom(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsWtCustomWave& ptPtrs){
		PrHelper::setupWtCustom32(apvts, prefix, ptPtrs.c32);
		PrHelper::setupWtCustom64(apvts, prefix, ptPtrs.c64);
		PrHelper::setupWtCustom128(apvts, prefix, ptPtrs.c128);
		PrHelper::setupWtCustom256(apvts, prefix, ptPtrs.c256);
	}

	static inline void setupAdpcmBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsAdpcmBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.pan = apvts.getRawParameterValue(prefix + CPK::pan);
		ptPtrs.loop = apvts.getRawParameterValue(prefix + CPK::loop);
	}

	// ADPCM+。FORM・OPTIONAL・PAN はスロットごとに持つ。
	static inline void setupAdpcmPlusPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsAdpcmPlusBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.slot = apvts.getRawParameterValue(prefix + CPK::AdpcmPlus::slot);

		for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
			const juce::String slotPrefix = prefix + CPK::AdpcmPlus::slot + juce::String(i);
			auto& s = ptPtrs.slots[(size_t)i];

			PrHelper::setupToneNoise(apvts, slotPrefix, s.tn);
			PrHelper::setupPcm(apvts, slotPrefix, s.pcm);
			PrHelper::setupLp(apvts, slotPrefix, s.lp);

			s.pan = apvts.getRawParameterValue(slotPrefix + CPK::pan);
			s.loop = apvts.getRawParameterValue(slotPrefix + CPK::loop);
		}
	}

	static inline void setupBeepBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsBeepBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
	}

	static inline void setupOplBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOplBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
	}

	static inline void setupOpl3BasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpl3Basic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
	}

	static inline void setupOpmBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpmBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.pan = apvts.getRawParameterValue(prefix + CPK::pan);
	}

	static inline void setupOpnBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpnBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
	}

	static inline void setupOpnaBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpnaBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.pan = apvts.getRawParameterValue(prefix + CPK::pan);
	}

	static inline void setupOpzx7BasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpzx7Basic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
	}

	static inline void setupOp24BasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOp24Basic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
	}

	static inline void setupRhythmBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsRhythmBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
	}

	static inline void setupRhythmPadBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsRhythmPadBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::vol);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.pan = apvts.getRawParameterValue(prefix + CPK::pan);
		ptPtrs.noteNumber = apvts.getRawParameterValue(prefix + CPK::note);
		ptPtrs.isOneShot = apvts.getRawParameterValue(prefix + CPK::oneShot);
	}

	// FM のオペレーターの波形「PSG/SSG」 (4.5.0)。DUTY / PEAK RATIO ENV は ValueEnv で別に組む
	static inline void setupOpSsgWavePtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsFmSsgWave& ptPtrs){
		ptPtrs.waveform = apvts.getRawParameterValue(prefix + CPK::ssgWaveform);
		setupWaveHoldPtrs(apvts, prefix, ptPtrs.hold);
		setupToneNoise(apvts, prefix, ptPtrs.tn);
		setupSsgDuty(apvts, prefix, ptPtrs.duty);
		setupSsgTri(apvts, prefix, ptPtrs.tri);
		setupSsgNoise(apvts, prefix, ptPtrs.noise);
	}

	static inline void setupSsgBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgBasic& ptPtrs){
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.speed = apvts.getRawParameterValue(prefix + CPK::speed);
		setupWaveHoldPtrs(apvts, prefix, ptPtrs.hold);
		ptPtrs.waveform = apvts.getRawParameterValue(prefix + CPK::ssgWaveform);
	}

	static inline void setupWtBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsWtBasic& ptPtrs) {
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.speed = apvts.getRawParameterValue(prefix + CPK::speed);
		setupWaveHoldPtrs(apvts, prefix, ptPtrs.hold);
		ptPtrs.wave = apvts.getRawParameterValue(prefix + CPK::Wt::wave);
		ptPtrs.sampleSize = apvts.getRawParameterValue(prefix + CPK::Wt::sampleSize);
		ptPtrs.step = apvts.getRawParameterValue(prefix + CPK::Wt::steps);
		ptPtrs.interpolate = apvts.getRawParameterValue(prefix + CPK::Wt::interpolate);
	}

	static inline void setupWtPlusBasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsWtPlusBasic& ptPtrs) {
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.slot = apvts.getRawParameterValue(prefix + CPK::Wt::slot);

		// 再生速度とホールド・部分再生はスロットごと
		for (int i = 0; i < Global::WtPlus::slots; ++i) {
			const juce::String slotPrefix = prefix + CPK::Wt::slot + juce::String(i);

			ptPtrs.slotSpeed[i] = apvts.getRawParameterValue(slotPrefix + CPK::speed);
			setupWaveHoldPtrs(apvts, slotPrefix, ptPtrs.slotHold[i]);
		}
		ptPtrs.steps = apvts.getRawParameterValue(prefix + CPK::Wt::steps);
		ptPtrs.interpolate = apvts.getRawParameterValue(prefix + CPK::Wt::interpolate);
	}

	static inline void setupWt2BasicPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsWt2Basic& ptPtrs) {
		ptPtrs.level = apvts.getRawParameterValue(prefix + CPK::level);
		ptPtrs.delay = apvts.getRawParameterValue(prefix + CPK::delay);
		ptPtrs.speed = apvts.getRawParameterValue(prefix + CPK::speed);
		setupWaveHoldPtrs(apvts, prefix, ptPtrs.hold);
		ptPtrs.wave = apvts.getRawParameterValue(prefix + CPK::Wt2::wave);
		ptPtrs.sampleSize = apvts.getRawParameterValue(prefix + CPK::Wt2::sampleSize);
		ptPtrs.resolution = apvts.getRawParameterValue(prefix + CPK::Wt2::resolution);
		ptPtrs.interpolate = apvts.getRawParameterValue(prefix + CPK::Wt::interpolate);
	}

	static inline void setupOplAdsrPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOplAdsr& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::Fm::bypass);
		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::Fm::rgAr);
		ptPtrs.dr = apvts.getRawParameterValue(prefix + CPK::Fm::rgDr);
		ptPtrs.sl = apvts.getRawParameterValue(prefix + CPK::Fm::rgSl);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::Fm::rgRr);
		ptPtrs.tl = apvts.getRawParameterValue(prefix + CPK::Fm::rgTl);

		ptPtrs.ksr = apvts.getRawParameterValue(prefix + CPK::Fm::ksr);
		ptPtrs.ksl = apvts.getRawParameterValue(prefix + CPK::Fm::ksl);

		ptPtrs.egType = apvts.getRawParameterValue(prefix + CPK::Fm::egType);
		ptPtrs.sus = apvts.getRawParameterValue(prefix + CPK::Fm::sus);
		ptPtrs.xof = apvts.getRawParameterValue(prefix + CPK::Fm::xof);
		ptPtrs.kor = apvts.getRawParameterValue(prefix + CPK::Fm::kor);
	}

	static inline void setupOpl3AdsrPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpl3Adsr& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::Fm::bypass);
		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::Fm::rgAr);
		ptPtrs.dr = apvts.getRawParameterValue(prefix + CPK::Fm::rgDr);
		ptPtrs.sl = apvts.getRawParameterValue(prefix + CPK::Fm::rgSl);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::Fm::rgRr);
		ptPtrs.tl = apvts.getRawParameterValue(prefix + CPK::Fm::rgTl);

		ptPtrs.ksr = apvts.getRawParameterValue(prefix + CPK::Fm::ksr);
		ptPtrs.ksl = apvts.getRawParameterValue(prefix + CPK::Fm::ksl);

		ptPtrs.egType = apvts.getRawParameterValue(prefix + CPK::Fm::egType);
		ptPtrs.xof = apvts.getRawParameterValue(prefix + CPK::Fm::xof);
		ptPtrs.kor = apvts.getRawParameterValue(prefix + CPK::Fm::kor);
	}

	static inline void setupOpmAdsrPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpmAdsr& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::Fm::bypass);
		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::Fm::rgAr);
		ptPtrs.d1r = apvts.getRawParameterValue(prefix + CPK::Fm::rgD1r);
		ptPtrs.d1l = apvts.getRawParameterValue(prefix + CPK::Fm::rgD1l);
		ptPtrs.d2r = apvts.getRawParameterValue(prefix + CPK::Fm::rgD2r);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::Fm::rgRr);
		ptPtrs.tl = apvts.getRawParameterValue(prefix + CPK::Fm::rgTl);

		ptPtrs.ksMode = apvts.getRawParameterValue(prefix + CPK::Fm::ksMode);
		ptPtrs.ks = apvts.getRawParameterValue(prefix + CPK::Fm::ks);
		ptPtrs.ksrOPP = apvts.getRawParameterValue(prefix + CPK::Fm::ksrOPP);
		ptPtrs.kslOPP = apvts.getRawParameterValue(prefix + CPK::Fm::kslOPP);

		ptPtrs.xof = apvts.getRawParameterValue(prefix + CPK::Fm::xof);
		ptPtrs.kor = apvts.getRawParameterValue(prefix + CPK::Fm::kor);
	}

	static inline void setupOpnAdsrPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpnAdsr& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::Fm::bypass);
		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::Fm::rgAr);
		ptPtrs.dr = apvts.getRawParameterValue(prefix + CPK::Fm::rgDr);
		ptPtrs.sl = apvts.getRawParameterValue(prefix + CPK::Fm::rgSl);
		ptPtrs.sr = apvts.getRawParameterValue(prefix + CPK::Fm::rgSr);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::Fm::rgRr);
		ptPtrs.tl = apvts.getRawParameterValue(prefix + CPK::Fm::rgTl);

		ptPtrs.ks = apvts.getRawParameterValue(prefix + CPK::Fm::ks);

		ptPtrs.xof = apvts.getRawParameterValue(prefix + CPK::Fm::xof);
		ptPtrs.kor = apvts.getRawParameterValue(prefix + CPK::Fm::kor);
	}

	static inline void setupOpzx7AdsrPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOpzx7Adsr& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::Fm::bypass);
		ptPtrs.rgEnable = apvts.getRawParameterValue(prefix + CPK::Fm::rgEn);

		ptPtrs.realAr = apvts.getRawParameterValue(prefix + CPK::Fm::ar);
		ptPtrs.realD1r = apvts.getRawParameterValue(prefix + CPK::Fm::d1r);
		ptPtrs.realD1l = apvts.getRawParameterValue(prefix + CPK::Fm::d1l);
		ptPtrs.realD2r = apvts.getRawParameterValue(prefix + CPK::Fm::d2r);
		ptPtrs.realRr = apvts.getRawParameterValue(prefix + CPK::Fm::rr);
		ptPtrs.realTl = apvts.getRawParameterValue(prefix + CPK::Fm::tl);

		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::Fm::rgAr);
		ptPtrs.d1r = apvts.getRawParameterValue(prefix + CPK::Fm::rgD1r);
		ptPtrs.d1l = apvts.getRawParameterValue(prefix + CPK::Fm::rgD1l);
		ptPtrs.d2r = apvts.getRawParameterValue(prefix + CPK::Fm::rgD2r);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::Fm::rgRr);
		ptPtrs.tl = apvts.getRawParameterValue(prefix + CPK::Fm::rgTl);

		ptPtrs.ksEn = apvts.getRawParameterValue(prefix + CPK::Fm::ksEn);
		ptPtrs.ksMode = apvts.getRawParameterValue(prefix + CPK::Fm::ksMode);
		ptPtrs.ksrMA7 = apvts.getRawParameterValue(prefix + CPK::Fm::ksrMA7);
		ptPtrs.kslMA7 = apvts.getRawParameterValue(prefix + CPK::Fm::kslMA7);
		ptPtrs.ksrOPZ = apvts.getRawParameterValue(prefix + CPK::Fm::ksrOPZ);
		ptPtrs.kslOPZ = apvts.getRawParameterValue(prefix + CPK::Fm::kslOPZ);
		ptPtrs.ksBp = apvts.getRawParameterValue(prefix + CPK::Fm::ksBp);
		ptPtrs.ksLc = apvts.getRawParameterValue(prefix + CPK::Fm::ksLc);
		ptPtrs.ksRc = apvts.getRawParameterValue(prefix + CPK::Fm::ksRc);
		ptPtrs.ksLd = apvts.getRawParameterValue(prefix + CPK::Fm::ksLd);
		ptPtrs.ksRd = apvts.getRawParameterValue(prefix + CPK::Fm::ksRd);
		ptPtrs.ksRs = apvts.getRawParameterValue(prefix + CPK::Fm::ksRs);

		ptPtrs.sus = apvts.getRawParameterValue(prefix + CPK::Fm::sus);
		ptPtrs.xof = apvts.getRawParameterValue(prefix + CPK::Fm::xof);
		ptPtrs.kor = apvts.getRawParameterValue(prefix + CPK::Fm::kor);
		ptPtrs.al = apvts.getRawParameterValue(prefix + CPK::Fm::al);
		ptPtrs.alEnable = apvts.getRawParameterValue(prefix + CPK::Fm::alEnable);
	}

	static inline void setupOp24AdsrPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOp24Adsr& ptPtrs){
		ptPtrs.bypass = apvts.getRawParameterValue(prefix + CPK::Fm::bypass);
		ptPtrs.rgEnable = apvts.getRawParameterValue(prefix + CPK::Fm::rgEn);

		ptPtrs.realAr = apvts.getRawParameterValue(prefix + CPK::Fm::ar);
		ptPtrs.realD1r = apvts.getRawParameterValue(prefix + CPK::Fm::d1r);
		ptPtrs.realD1l = apvts.getRawParameterValue(prefix + CPK::Fm::d1l);
		ptPtrs.realD2r = apvts.getRawParameterValue(prefix + CPK::Fm::d2r);
		ptPtrs.realRr = apvts.getRawParameterValue(prefix + CPK::Fm::rr);
		ptPtrs.realTl = apvts.getRawParameterValue(prefix + CPK::Fm::tl);

		ptPtrs.ar = apvts.getRawParameterValue(prefix + CPK::Fm::rgAr);
		ptPtrs.d1r = apvts.getRawParameterValue(prefix + CPK::Fm::rgD1r);
		ptPtrs.d1l = apvts.getRawParameterValue(prefix + CPK::Fm::rgD1l);
		ptPtrs.d2r = apvts.getRawParameterValue(prefix + CPK::Fm::rgD2r);
		ptPtrs.rr = apvts.getRawParameterValue(prefix + CPK::Fm::rgRr);
		ptPtrs.tl = apvts.getRawParameterValue(prefix + CPK::Fm::rgTl);

		ptPtrs.ksEn = apvts.getRawParameterValue(prefix + CPK::Fm::ksEn);
		ptPtrs.ksMode = apvts.getRawParameterValue(prefix + CPK::Fm::ksMode);
		ptPtrs.ksrMA7 = apvts.getRawParameterValue(prefix + CPK::Fm::ksrMA7);
		ptPtrs.kslMA7 = apvts.getRawParameterValue(prefix + CPK::Fm::kslMA7);
		ptPtrs.ksrOPZ = apvts.getRawParameterValue(prefix + CPK::Fm::ksrOPZ);
		ptPtrs.kslOPZ = apvts.getRawParameterValue(prefix + CPK::Fm::kslOPZ);
		ptPtrs.ksBp = apvts.getRawParameterValue(prefix + CPK::Fm::ksBp);
		ptPtrs.ksLc = apvts.getRawParameterValue(prefix + CPK::Fm::ksLc);
		ptPtrs.ksRc = apvts.getRawParameterValue(prefix + CPK::Fm::ksRc);
		ptPtrs.ksLd = apvts.getRawParameterValue(prefix + CPK::Fm::ksLd);
		ptPtrs.ksRd = apvts.getRawParameterValue(prefix + CPK::Fm::ksRd);
		ptPtrs.ksRs = apvts.getRawParameterValue(prefix + CPK::Fm::ksRs);

		ptPtrs.sus = apvts.getRawParameterValue(prefix + CPK::Fm::sus);
		ptPtrs.xof = apvts.getRawParameterValue(prefix + CPK::Fm::xof);
		ptPtrs.kor = apvts.getRawParameterValue(prefix + CPK::Fm::kor);
		ptPtrs.al = apvts.getRawParameterValue(prefix + CPK::Fm::al);
		ptPtrs.alEnable = apvts.getRawParameterValue(prefix + CPK::Fm::alEnable);
	}

	static inline void setupOplEgPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsOplEg& ptPtrs){
		ptPtrs.eg = apvts.getRawParameterValue(prefix + CPK::Fm::eg);
	}

	static inline void setupSsgEgPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsSsgEg& ptPtrs){
		ptPtrs.ssgEg = apvts.getRawParameterValue(prefix + CPK::Fm::se);
		ptPtrs.ssgEgFreq = apvts.getRawParameterValue(prefix + CPK::Fm::seFreq);
	}

	static inline void setupWsPtrs(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix, PrPtrsWs& ptPtrs){
		ptPtrs.waveSelect = apvts.getRawParameterValue(prefix + CPK::Fm::ws);
	}

	static inline void applyQuality(PrPtrsQuality& ptPtrs, QualityParams& params){
		params.bit = getInt(ptPtrs.depth);
		params.rate = getInt(ptPtrs.rate);
		params.interp = getInt(ptPtrs.interp);
		params.chipDac = ptPtrs.chipDac != nullptr && getBool(ptPtrs.chipDac);
	}

	static inline void applyQualityPcm(PrPtrsQualityPcm& ptPtrs, QualityPcmParams& params){
		params.mode = getInt(ptPtrs.mode);
		params.rate = getInt(ptPtrs.rate);
		params.interp = getInt(ptPtrs.interp);
		params.nrResample = getBool(ptPtrs.nrResample);
		params.nrGate = getBool(ptPtrs.nrGate);
		params.nrGateDb = getFloat(ptPtrs.nrGateLevel);
		params.nrLpf = getInt(ptPtrs.nrLpf);
	}

	static inline void applyAlgFb(PrPtrsAlgFb& ptPtrs, AlgFbParams& params){
		params.algorithm = getInt(ptPtrs.alg);
		params.feedback = getInt(ptPtrs.fb);
	}

	static inline void applyOpzx7AlgFb(PrPtrsOpzx7AlgFb& ptPtrs, Opzx7AlgFbParams& params) {
		params.algorithm = getInt(ptPtrs.alg);
		params.feedback1 = getInt(ptPtrs.fb1);
		params.feedback2 = getInt(ptPtrs.fb2);
		params.feedback3 = getInt(ptPtrs.fb3);
		params.feedback4 = getInt(ptPtrs.fb4);
		params.feedback5 = getInt(ptPtrs.fb5);
		params.feedback6 = getInt(ptPtrs.fb6);
		params.feedback7 = getInt(ptPtrs.fb7);
		params.feedback8 = getInt(ptPtrs.fb8);
	}

	static inline void applyOp24AlgFb(PrPtrsOp24AlgFb& ptPtrs, Op24AlgFbParams& params) {
		for (size_t i = 0; i < ptPtrs.fb.size(); ++i) params.feedback[i] = (float)getInt(ptPtrs.fb[i]);
	}

	static inline void applyAdsrAmpEnv(PrPtrsAdsrAmpEnv& ptPtrs, AmpAdsrParams& params){
		params.live = ptPtrs.live;
		params.bypass = getBool(ptPtrs.bypass);
		params.stl = getFloat(ptPtrs.stl);
		params.ar = getFloat(ptPtrs.ar);
		params.dr = getFloat(ptPtrs.dr);
		params.sl = getFloat(ptPtrs.sl);
		params.rr = getFloat(ptPtrs.rr);
		params.kor = getFloat(ptPtrs.kor);
		params.endl = getFloat(ptPtrs.endl);
		params.endlEnable = getBool(ptPtrs.endlEnable);

		// AL (4.5.0)。パラメータが無ければ使わない
		params.alEnable = ptPtrs.alEnable != nullptr && getBool(ptPtrs.alEnable);
		params.al = ptPtrs.al != nullptr ? getFloat(ptPtrs.al) : 1.0f;
	}

	static inline void applySsgSwEnv256(PrPtrsSsgSwEnv256& ptPtrs, SsgSwEnv256Params& params){
		params.bypass = getBool(ptPtrs.bypass);
		params.steps = getInt(ptPtrs.steps);
		params.loop = getBool(ptPtrs.loop);
		params.loopTo = getInt(ptPtrs.loopTo);
		params.loopCount = getInt(ptPtrs.loopCount);
		params.loopMode = getInt(ptPtrs.loopMode);
		params.stl = getFloat(ptPtrs.stl);
		params.lr = getFloat(ptPtrs.lr);
		params.rr = getFloat(ptPtrs.rr);
		params.endl = getFloat(ptPtrs.endl);
		params.endlEnable = getBool(ptPtrs.endlEnable);
		params.keep = getBool(ptPtrs.keep);
		params.strictRate = getBool(ptPtrs.strictRate);
		params.startNow = getBool(ptPtrs.startNow);
		params.tickSync = getBool(ptPtrs.tickSync);
		params.table = ptPtrs.table;
		params.restart = (ptPtrs.restart != nullptr ? ptPtrs.restart->load(std::memory_order_acquire) : 0u);
	}

	static inline void applySsgSwEnv256Op(PrPtrsSsgSwEnv256Op& ptPtrs, SsgSwEnv256Params& params, bool& enable){
		enable = getBool(ptPtrs.enable);
		params.bypass = false;
		params.steps = getInt(ptPtrs.steps);
		params.loop = getBool(ptPtrs.loop);
		params.loopTo = getInt(ptPtrs.loopTo);
		params.loopCount = getInt(ptPtrs.loopCount);
		params.loopMode = getInt(ptPtrs.loopMode);
		params.stl = getFloat(ptPtrs.stl);
		params.lr = getFloat(ptPtrs.lr);
		params.rr = getFloat(ptPtrs.rr);
		params.endl = getFloat(ptPtrs.endl);
		params.endlEnable = getBool(ptPtrs.endlEnable);
		params.keep = getBool(ptPtrs.keep);
		params.strictRate = getBool(ptPtrs.strictRate);
		params.startNow = getBool(ptPtrs.startNow);
		params.tickSync = getBool(ptPtrs.tickSync);
		params.table = ptPtrs.table;
		params.restart = (ptPtrs.restart != nullptr ? ptPtrs.restart->load(std::memory_order_acquire) : 0u);
	}

	static inline void applyPitchEnv(PrPtrsPitchEnv& ptPtrs, PitchAdsrParams& params){
		params.live = ptPtrs.live;
		params.bypass = getBool(ptPtrs.bypass);
		params.ar = getFloat(ptPtrs.ar);
		params.dr = getFloat(ptPtrs.dr);
		params.rr = getFloat(ptPtrs.rr);
		params.stl = getInt(ptPtrs.stl);
		params.atl = getInt(ptPtrs.atl);
		params.ssl = getInt(ptPtrs.ssl);
		params.rll = getInt(ptPtrs.rll);
		params.endl = getInt(ptPtrs.endl);
		params.endlEnable = getBool(ptPtrs.endlEnable);
		params.keep = getBool(ptPtrs.keep);
	}

	static inline void applyPitchEnvOp(PrPtrsPitchEnvOp& ptPtrs, PitchAdsrParams& params, bool& enable){
		params.live = ptPtrs.live;
		enable = getBool(ptPtrs.enable);
		params.bypass = false;
		params.ar = getFloat(ptPtrs.ar);
		params.dr = getFloat(ptPtrs.dr);
		params.rr = getFloat(ptPtrs.rr);
		params.stl = getInt(ptPtrs.stl);
		params.atl = getInt(ptPtrs.atl);
		params.ssl = getInt(ptPtrs.ssl);
		params.rll = getInt(ptPtrs.rll);
		params.endl = getInt(ptPtrs.endl);
		params.endlEnable = getBool(ptPtrs.endlEnable);
		params.keep = getBool(ptPtrs.keep);
	}

	static inline void applySsgSwPEnv256(PrPtrsSsgSwPEnv256& ptPtrs, SsgSwPEnv256Params& params){
		params.bypass = getBool(ptPtrs.bypass);
		params.steps = getInt(ptPtrs.steps);
		params.loop = getBool(ptPtrs.loop);
		params.loopTo = getInt(ptPtrs.loopTo);
		params.loopCount = getInt(ptPtrs.loopCount);
		params.loopMode = getInt(ptPtrs.loopMode);
		params.stl = getFloat(ptPtrs.stl);
		params.lr = getFloat(ptPtrs.lr);
		params.rr = getFloat(ptPtrs.rr);
		params.endl = getFloat(ptPtrs.endl);
		params.endlEnable = getBool(ptPtrs.endlEnable);
		params.keep = getBool(ptPtrs.keep);
		params.strictRate = getBool(ptPtrs.strictRate);
		params.startNow = getBool(ptPtrs.startNow);
		params.tickSync = getBool(ptPtrs.tickSync);
		params.table = ptPtrs.table;
		params.restart = (ptPtrs.restart != nullptr ? ptPtrs.restart->load(std::memory_order_acquire) : 0u);
	}

	static inline void applySsgSwPEnv256Op(PrPtrsSsgSwPEnv256Op& ptPtrs, SsgSwPEnv256Params& params, bool& enable){
		enable = getBool(ptPtrs.enable);
		params.bypass = false;
		params.steps = getInt(ptPtrs.steps);
		params.loop = getBool(ptPtrs.loop);
		params.loopTo = getInt(ptPtrs.loopTo);
		params.loopCount = getInt(ptPtrs.loopCount);
		params.loopMode = getInt(ptPtrs.loopMode);
		params.stl = getFloat(ptPtrs.stl);
		params.lr = getFloat(ptPtrs.lr);
		params.rr = getFloat(ptPtrs.rr);
		params.endl = getFloat(ptPtrs.endl);
		params.endlEnable = getBool(ptPtrs.endlEnable);
		params.keep = getBool(ptPtrs.keep);
		params.strictRate = getBool(ptPtrs.strictRate);
		params.startNow = getBool(ptPtrs.startNow);
		params.tickSync = getBool(ptPtrs.tickSync);
		params.table = ptPtrs.table;
		params.restart = (ptPtrs.restart != nullptr ? ptPtrs.restart->load(std::memory_order_acquire) : 0u);
	}

	static inline void applyOplDetune(PrPtrsOplDetune& ptPtrs, OplDetuneParams& params){
		params.multiple = getInt(ptPtrs.mutiple);
	}

	static inline void applyOpmDetune(PrPtrsOpmDetune& ptPtrs, OpmDetuneParams& params){
		params.multiple = getInt(ptPtrs.multiple);
		params.mulRatio = getFloat(ptPtrs.mulRatio);
		params.detune = getInt(ptPtrs.detune);
		params.detune2 = getInt(ptPtrs.detune2);
	}

	static inline void applyOpnDetune(PrPtrsOpnDetune& ptPtrs, OpnDetuneParams& params){
		params.multiple = getInt(ptPtrs.multiple);
		params.detune = getInt(ptPtrs.detune);
	}

	static inline void applyOpzx7Detune(PrPtrsOpzx7Detune& ptPtrs, Opzx7DetuneParams& params){
		params.multiple = getInt(ptPtrs.multiple);
		params.mulRatio = getFloat(ptPtrs.mulRatio);
		params.detune = getInt(ptPtrs.detune);
		params.detune2 = getInt(ptPtrs.detune2);
		params.detune3 = getInt(ptPtrs.detune3);
	}

	static inline void applyOp24Detune(PrPtrsOp24Detune& ptPtrs, Op24DetuneParams& params){
		params.multiple = getInt(ptPtrs.multiple);
		params.mulRatio = getFloat(ptPtrs.mulRatio);
		params.detune = getInt(ptPtrs.detune);
		params.detune2 = getInt(ptPtrs.detune2);
		params.detune3 = getInt(ptPtrs.detune3);
	}

	static inline void applyOplLfo(PrPtrsOplLfo& ptPtrs, LfoOplParams& params){
		params.pm = getBool(ptPtrs.pmEnable);
		params.am = getBool(ptPtrs.amEnable);
		params.ams = getFloat(ptPtrs.ams);
		params.amd = getFloat(ptPtrs.amd);
		params.pms = getFloat(ptPtrs.pms);
		params.pmd = getFloat(ptPtrs.pmd);
	}

	static inline void applyOpmLfo(PrPtrsOpmLfo& ptPtrs, LfoOpmParams& params){
		params.syncDelay = getFloat(ptPtrs.syncDelay);
		params.pm = getBool(ptPtrs.pmEnable);
		params.pmFreq = getFloat(ptPtrs.freq);
		params.pgIndex = getInt(ptPtrs.pmWave);
		params.pmsIndex = getInt(ptPtrs.pms);
		params.pmd = getInt(ptPtrs.pmd);
		params.am = getBool(ptPtrs.amEnable);
		params.amFreq = params.pmFreq;
		params.amSmoothRate = getFloat(ptPtrs.amSmRt);
		params.egIndex = getInt(ptPtrs.amWave);
		params.amsIndex = getInt(ptPtrs.ams);
		params.amd = getInt(ptPtrs.amd);
	}

	static inline void applyOpnaLfo(PrPtrsOpnaLfo& ptPtrs, LfoOpnaParams& params){
		params.syncDelay = getInt(ptPtrs.syncDelay);
		params.pmFreqIndex = getInt(ptPtrs.freqs);
		params.pm = getBool(ptPtrs.pmEnable);
		params.pms = getInt(ptPtrs.pms);
		params.amFreqIndex = params.pmFreqIndex;
		params.am = getBool(ptPtrs.amEnable);
		params.ams = getInt(ptPtrs.ams);
	}

	static inline void applyOpzx7Lfo(PrPtrsOpzx7Lfo& ptPtrs, LfoOpzx7Params& params){
		params.pmFreq = getFloat(ptPtrs.pmFreq);
		params.amFreq = getFloat(ptPtrs.amFreq);
		params.pgIndex = getInt(ptPtrs.pmShape);
		params.egIndex = getInt(ptPtrs.amShape);
		params.amSmoothRate = getFloat(ptPtrs.amSmoothRatio);
		params.amEnable = getBool(ptPtrs.am);
		params.pmEnable = getBool(ptPtrs.pm);
		params.pms = getFloat(ptPtrs.pms);
		params.ams = getFloat(ptPtrs.ams);
		params.pmd = getFloat(ptPtrs.pmd);
		params.amd = getFloat(ptPtrs.amd);
		params.pmSyncDelay = getFloat(ptPtrs.pmSyncDelay);
		params.amSyncDelay = getFloat(ptPtrs.amSyncDelay);
		applyWaveHold(ptPtrs.pmHold, params.pmHold);
		applyWaveHold(ptPtrs.amHold, params.amHold);
	}

	static inline void applyOp24Lfo(PrPtrsOp24Lfo& ptPtrs, LfoOp24Params& params){
		params.pmFreq = getFloat(ptPtrs.pmFreq);
		params.amFreq = getFloat(ptPtrs.amFreq);
		params.pgIndex = getInt(ptPtrs.pmShape);
		params.egIndex = getInt(ptPtrs.amShape);
		params.amSmoothRate = getFloat(ptPtrs.amSmoothRatio);
		params.amEnable = getBool(ptPtrs.am);
		params.pmEnable = getBool(ptPtrs.pm);
		params.pms = getFloat(ptPtrs.pms);
		params.ams = getFloat(ptPtrs.ams);
		params.pmd = getFloat(ptPtrs.pmd);
		params.amd = getFloat(ptPtrs.amd);
		params.pmSyncDelay = getFloat(ptPtrs.pmSyncDelay);
		params.amSyncDelay = getFloat(ptPtrs.amSyncDelay);
		applyWaveHold(ptPtrs.pmHold, params.pmHold);
		applyWaveHold(ptPtrs.amHold, params.amHold);
	}

	static inline void applyN88Lfo(PrPtrsN88Lfo& ptPtrs, LfoN88Params& params){
		// Int(0〜16383) として読み込み、Hzに変換する
		float n88Speed = getFloat(ptPtrs.freq);
		// ソフトウェアLFOの周波数変換公式 (60Hz割り込み、16bitカウンター)
		// f = (Speed * 60Hz) / 65536
		params.syncDelay = getInt(ptPtrs.syncDelay);
		params.pm = getBool(ptPtrs.pmEnable);
		params.pmIndex = getInt(ptPtrs.shape);
		params.pmFreq = (n88Speed * 60.0f) / 65536.0f;
		params.pms = getInt(ptPtrs.pms);
		params.pmd = getInt(ptPtrs.pmd);
		params.am = getBool(ptPtrs.amEnable);
		params.amIndex = params.pmIndex;
		params.amFreq = params.pmFreq;
		params.amSmoothRate = getFloat(ptPtrs.amSmRt);
		params.amd = getInt(ptPtrs.amd);
	}

	static inline void applyFix(PrPtrsFix& ptPtrs, FixModeParams& params){
		params.enable = getBool(ptPtrs.enable);
		params.freq = getFloat(ptPtrs.freq);
	}

	static inline void applyUnison(PrPtrsUnison& ptPtrs, UnisonParams& params){
		params.voices = getInt(ptPtrs.voices);
		params.detuneCents = getInt(ptPtrs.detuneCents);
		params.spread = getFloat(ptPtrs.spread);
		params.arpEnable = getBool(ptPtrs.arpEnable);
		params.arpFreq = getInt(ptPtrs.arpFreq);
		params.arpSmooth = getBool(ptPtrs.arpSmooth);

		for (int i = 0; i < Global::unisonVoices; ++i) {
			params.paraDistance[i] = getFloat(ptPtrs.paraDistance[i]);
			params.paraDetune[i] = getInt(ptPtrs.paraDetune[i]);
		}

		params.restart = (ptPtrs.restart != nullptr ? ptPtrs.restart->load(std::memory_order_acquire) : 0u);
	}

	static inline void applyToneNoise(PrPtrsToneNoise& ptPtrs, ToneNoiseParams& params){
		params.tone = getFloat(ptPtrs.tone);
		params.noiseLevel = getFloat(ptPtrs.noise);
		params.noiseFreq = getFloat(ptPtrs.noiseFreq);
		params.noiseOnNote = getBool(ptPtrs.noiseOnNote);
		params.mix = getFloat(ptPtrs.mix);

		// 実機の設定値で決める。TONE は To から倍率を、NOISE は Tn を Hz へ
		// 直して N.FREQ の代わりにする
		params.toneRatio = getBool(ptPtrs.toneValueOn) ? SsgRegister::toneRatio(getInt(ptPtrs.toneValue)) : 1.0f;

		if (getBool(ptPtrs.noiseValueOn)) params.noiseFreq = SsgRegister::noiseHz(getInt(ptPtrs.noiseValue));
	}

	static inline void applyPcm(PrPtrsPcm& ptPtrs, PcmParams& params){
		params.offset = getFloat(ptPtrs.offset);
		params.ratio = getFloat(ptPtrs.ratio);
		params.speed = getFloat(ptPtrs.speed);
		params.fixedSpeed = ptPtrs.fixedSpeed != nullptr && getBool(ptPtrs.fixedSpeed);
		params.tone = ptPtrs.tone != nullptr && getBool(ptPtrs.tone);
		params.toneFit = ptPtrs.toneFit != nullptr ? getInt(ptPtrs.toneFit) : CPV::Pcm::ToneFit::initial;
		params.oneSec = ptPtrs.oneSec != nullptr && getBool(ptPtrs.oneSec);
		params.oneSecLong = ptPtrs.oneSecLong != nullptr ? getInt(ptPtrs.oneSecLong) : CPV::Pcm::OneSecLong::initial;
		params.oneSecShort = ptPtrs.oneSecShort != nullptr ? getInt(ptPtrs.oneSecShort) : CPV::Pcm::OneSecShort::initial;
	}

	static inline void applyLp(PrPtrsLp& ptPtrs, LoopPointParams& params){
		params.enable = getBool(ptPtrs.enable);
		params.start = getFloat(ptPtrs.start);
		params.end = getFloat(ptPtrs.end);
		params.count = getInt(ptPtrs.count);
	}

	static inline void applyWtMod(PrPtrsWtMod& ptPtrs, WtModParams& params){
		params.enable = getBool(ptPtrs.enable);
		params.depth = getFloat(ptPtrs.depth);
		params.speed = getFloat(ptPtrs.speed);
		params.shape = getInt(ptPtrs.shape);

		// 選ばれているスロットの波形を渡す。読み込んでいなければ
		// 中身は 0 のままで、音源側では変調が掛からない。
		if (ptPtrs.slots != nullptr) {
			int slot = std::clamp(getInt(ptPtrs.waveSlot), 0, Global::WtMod::slots - 1);

			params.wave = (*ptPtrs.slots)[slot].data;
		}

		applyWaveHold(ptPtrs.hold, params.hold);

		for (int i = 0; i < CPV::WtMod::FdsTable::size; ++i) {
			params.fdsTable[i] = getInt(ptPtrs.fdsTable[i]);
		}
	}

	static inline void applyWtAmpMod(PrPtrsWtAmpMod& ptPtrs, WtAmpModParams& params){
		params.enable = getBool(ptPtrs.enable);
		params.depth = getFloat(ptPtrs.depth);
		params.speed = getFloat(ptPtrs.speed);
		params.shape = getInt(ptPtrs.shape);
		params.min = getFloat(ptPtrs.min);
		params.max = getFloat(ptPtrs.max);

		if (ptPtrs.slots != nullptr) {
			int slot = std::clamp(getInt(ptPtrs.waveSlot), 0, Global::WtMod::slots - 1);

			params.wave = (*ptPtrs.slots)[slot].data;
		}

		applyWaveHold(ptPtrs.hold, params.hold);

		for (int i = 0; i < CPV::WtAmpMod::FdsTable::size; ++i) {
			params.fdsTable[i] = getInt(ptPtrs.fdsTable[i]);
		}
	}

	static inline void applySsgDuty(PrPtrsSsgDuty& ptPtrs, SsgDutyParams& params){
		params.mode = getInt(ptPtrs.mode);
		params.preset = getInt(ptPtrs.preset);
		params.var = getFloat(ptPtrs.var);
		params.invert = getBool(ptPtrs.invert);
		params.fc = getBool(ptPtrs.fc);
		params.fcFluc = getFloat(ptPtrs.fcFluc);
		params.moreFc = getBool(ptPtrs.moreFc);
		params.moreNes = getBool(ptPtrs.moreNes);
		params.moreSsg = getBool(ptPtrs.moreSsg);
	}

	static inline void applySsgTri(PrPtrsSsgTri& ptPtrs, SsgTriParams& params){
		params.keyTrack = getBool(ptPtrs.keyTrk);
		params.peak = getFloat(ptPtrs.peak);
		params.freq = getFloat(ptPtrs.freq);
		params.moreFc = getBool(ptPtrs.moreFc);
	}

	static inline void applySsgNoise(PrPtrsSsgNoise& ptPtrs, SsgNoiseParams& params){
		params.moreFc = getBool(ptPtrs.moreFc);
	}

	static inline void applySsgHwEnv(PrPtrsSsgHwEnv& ptPtrs, SsgHwEnvParams& params) {
		params.enable = getBool(ptPtrs.enable);
		params.shape = getInt(ptPtrs.shape);
		params.period = getFloat(ptPtrs.period);

		// PERIOD の代わりに実機の設定値 Te で決める (Hz へ直す)
		if (getBool(ptPtrs.valueOn)) params.period = SsgRegister::envHz(getInt(ptPtrs.value));
		params.min = getFloat(ptPtrs.min);
		params.max = getFloat(ptPtrs.max);
		params.smooth = getBool(ptPtrs.smooth);
		applyWaveHold(ptPtrs.hold, params.hold);
		params.restart = (ptPtrs.restart != nullptr ? ptPtrs.restart->load(std::memory_order_acquire) : 0u);
	}

	static inline void applySsgHwPEnv(PrPtrsSsgHwPEnv& ptPtrs, SsgHwPEnvParams& params) {
		params.enable = getBool(ptPtrs.enable);
		params.shape = getInt(ptPtrs.shape);
		params.period = getFloat(ptPtrs.period);

		// PERIOD の代わりに実機の設定値 Te で決める (Hz へ直す)
		if (getBool(ptPtrs.valueOn)) params.period = SsgRegister::envHz(getInt(ptPtrs.value));
		params.min = getInt(ptPtrs.min);
		params.max = getInt(ptPtrs.max);
		params.smooth = getBool(ptPtrs.smooth);
		applyWaveHold(ptPtrs.hold, params.hold);
		params.restart = (ptPtrs.restart != nullptr ? ptPtrs.restart->load(std::memory_order_acquire) : 0u);
	}

	static inline void applyPanpot(PrPtrsPanpot& ptPtrs, PanpotParams& params){
		params.enable = getBool(ptPtrs.enable);
		params.pan = getInt(ptPtrs.panpot);
	}

	// ADPCM と ADPCM+ で同じ中身を使う。入れ物の型は別だが、
	// 名前がそろっているのでそのまま通る。
	template <typename Params>
	static inline void applyAdpcmBasic(PrPtrsAdpcmBasic& ptPtrs, Params& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.loop = PrHelper::getBool(ptPtrs.loop);
		params.pan = PrHelper::getFloat(ptPtrs.pan);
	}

	// ADPCM+。鳴らすスロットの組だけを使う。
	static inline void applyAdpcmPlusBasic(PrPtrsAdpcmPlusBasic& ptPtrs, AdpcmPlusParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.slot = PrHelper::getInt(ptPtrs.slot);

		const int slotIndex = std::clamp(params.slot, 0, Global::AdpcmPlus::slots - 1);
		auto& s = ptPtrs.slots[(size_t)slotIndex];

		PrHelper::applyToneNoise(s.tn, params.tn);
		PrHelper::applyPcm(s.pcm, params.pcm);
		PrHelper::applyLp(s.lp, params.lp);

		params.pan = PrHelper::getFloat(s.pan);
		params.loop = PrHelper::getBool(s.loop);
	}

	static inline void applyBeepBasic(PrPtrsBeepBasic& ptPtrs, BeepParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.antiAlias = PrHelper::getBool(ptPtrs.antiAlias);
		params.timerClock = PrHelper::getInt(ptPtrs.timerClock);
	}

	static inline void applyOplBasic(PrPtrsOplBasic& ptPtrs, OplParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
	}

	static inline void applyOpl3Basic(PrPtrsOpl3Basic& ptPtrs,Opl3Params& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
	}

	static inline void applyOpmBasic(PrPtrsOpmBasic& ptPtrs, OpmParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.pan = PrHelper::getInt(ptPtrs.pan);
	}

	static inline void applyOpnBasic(PrPtrsOpnBasic& ptPtrs, OpnParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
	}

	static inline void applyOpnaBasic(PrPtrsOpnaBasic& ptPtrs, OpnaParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.pan = PrHelper::getInt(ptPtrs.pan);
	}

	static inline void applyOpzx7Basic(PrPtrsOpzx7Basic& ptPtrs, Opzx7Params& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
	}

	static inline void applyOp24Basic(PrPtrsOp24Basic& ptPtrs, Op24Params& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
	}

	static inline void applyRhythmBasic(PrPtrsRhythmBasic& ptPtrs, RhythmParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
	}

	static inline void applyRhythmPadBasic(PrPtrsRhythmPadBasic& ptPtrs, RhythmPadParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.pan = PrHelper::getFloat(ptPtrs.pan);
		params.noteNumber = PrHelper::getInt(ptPtrs.noteNumber);
		params.isOneShot = PrHelper::getBool(ptPtrs.isOneShot);
	}

	// FM のオペレーターの波形「PSG/SSG」 (4.5.0)
	static inline void applyOpSsgWave(PrPtrsFmSsgWave& ptPtrs, FmSsgWaveParams& params){
		params.waveform = PrHelper::getInt(ptPtrs.waveform);
		applyWaveHold(ptPtrs.hold, params.hold);
		applyToneNoise(ptPtrs.tn, params.tn);
		applySsgDuty(ptPtrs.duty, params.duty);
		applySsgTri(ptPtrs.tri, params.tri);
		applySsgNoise(ptPtrs.noise, params.noise);
	}

	static inline void applySsgBasic(PrPtrsSsgBasic& ptPtrs, SsgParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.speed = PrHelper::getFloat(ptPtrs.speed);
		applyWaveHold(ptPtrs.hold, params.hold);
		params.waveform = PrHelper::getInt(ptPtrs.waveform);
	}

	static inline void applyWtBasic(PrPtrsWtBasic& ptPtrs, WtParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.speed = PrHelper::getFloat(ptPtrs.speed);
		applyWaveHold(ptPtrs.hold, params.hold);
		params.waveform = PrHelper::getInt(ptPtrs.wave);
		params.tableSize = PrHelper::getInt(ptPtrs.sampleSize);
		params.steps = PrHelper::getInt(ptPtrs.step);
		params.interpolate = PrHelper::getBool(ptPtrs.interpolate);
	}

	static inline void applyWtPlusBasic(PrPtrsWtPlusBasic& ptPtrs, WtPlusParams& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.slot = PrHelper::getInt(ptPtrs.slot);

		// 鳴らすスロットの組を使う
		const int slotIndex = std::clamp(params.slot, 0, Global::WtPlus::slots - 1);

		params.speed = PrHelper::getFloat(ptPtrs.slotSpeed[(size_t)slotIndex]);
		applyWaveHold(ptPtrs.slotHold[(size_t)slotIndex], params.hold);
		params.steps = PrHelper::getInt(ptPtrs.steps);
		params.interpolate = PrHelper::getBool(ptPtrs.interpolate);
	}

	static inline void applyWt2Basic(PrPtrsWt2Basic& ptPtrs, Wt2Params& params){
		params.level = PrHelper::getFloat(ptPtrs.level);
		params.delay = PrHelper::getFloat(ptPtrs.delay);
		params.speed = PrHelper::getFloat(ptPtrs.speed);
		applyWaveHold(ptPtrs.hold, params.hold);
		params.waveform = PrHelper::getInt(ptPtrs.wave);
		params.tableSize = PrHelper::getInt(ptPtrs.sampleSize);
		params.customWaveResolution = PrHelper::getInt(ptPtrs.resolution);
		params.interpolate = PrHelper::getBool(ptPtrs.interpolate);
	}

	static inline void applyOplAdsr(PrPtrsOplAdsr& ptPtrs, OplAdsrParams& params){
		params.live = ptPtrs.live;
		params.bypass = PrHelper::getBool(ptPtrs.bypass);

		params.ar = PrHelper::getInt(ptPtrs.ar);
		params.dr = PrHelper::getInt(ptPtrs.dr);
		params.sl = PrHelper::getInt(ptPtrs.sl);
		params.rr = PrHelper::getInt(ptPtrs.rr);
		params.tl = PrHelper::getInt(ptPtrs.tl);
		params.egType = PrHelper::getBool(ptPtrs.egType);

		params.ksOPL.ksr = PrHelper::getBool(ptPtrs.ksr);
		params.ksOPL.ksl = PrHelper::getInt(ptPtrs.ksl);

		params.sus = PrHelper::getBool(ptPtrs.sus);
		params.xof = PrHelper::getBool(ptPtrs.xof);
		params.kor = PrHelper::getBool(ptPtrs.kor);
	}

	static inline void applyOpl3Adsr(PrPtrsOpl3Adsr& ptPtrs, OplAdsrParams& params){
		params.live = ptPtrs.live;
		params.bypass = PrHelper::getBool(ptPtrs.bypass);

		params.ar = PrHelper::getInt(ptPtrs.ar);
		params.dr = PrHelper::getInt(ptPtrs.dr);
		params.sl = PrHelper::getInt(ptPtrs.sl);
		params.rr = PrHelper::getInt(ptPtrs.rr);
		params.tl = PrHelper::getInt(ptPtrs.tl);
		params.egType = PrHelper::getBool(ptPtrs.egType);

		params.ksOPL.ksr = PrHelper::getBool(ptPtrs.ksr);
		params.ksOPL.ksl = PrHelper::getInt(ptPtrs.ksl);

		params.xof = PrHelper::getBool(ptPtrs.xof);
		params.kor = PrHelper::getBool(ptPtrs.kor);
	}

	static inline void applyOpmAdsr(PrPtrsOpmAdsr& ptPtrs, FmRgAdddrParams& params){
		params.live = ptPtrs.live;
		params.bypass = PrHelper::getBool(ptPtrs.bypass);

		params.ar = PrHelper::getInt(ptPtrs.ar);
		params.d1r = PrHelper::getInt(ptPtrs.d1r);
		params.d1l = PrHelper::getInt(ptPtrs.d1l);
		params.d2r = PrHelper::getInt(ptPtrs.d2r);
		params.rr = PrHelper::getInt(ptPtrs.rr);
		params.tl = PrHelper::getInt(ptPtrs.tl);

		params.ksMode = (FmRgAdddrKeyScaleMode)PrHelper::getInt(ptPtrs.ksMode);
		params.ksOPM.ks = PrHelper::getInt(ptPtrs.ks);
		params.ksOPP.ksr = PrHelper::getInt(ptPtrs.ksrOPP);
		params.ksOPP.ksl = PrHelper::getInt(ptPtrs.kslOPP);

		params.xof = PrHelper::getBool(ptPtrs.xof);
		params.kor = PrHelper::getBool(ptPtrs.kor);
	}

	static inline void applyOpnAdsr(PrPtrsOpnAdsr& ptPtrs, FmRgAdssrParams& params){
		params.live = ptPtrs.live;
		params.bypass = PrHelper::getBool(ptPtrs.bypass);

		params.ar = PrHelper::getInt(ptPtrs.ar);
		params.dr = PrHelper::getInt(ptPtrs.dr);
		params.sl = PrHelper::getInt(ptPtrs.sl);
		params.sr = PrHelper::getInt(ptPtrs.sr);
		params.rr = PrHelper::getInt(ptPtrs.rr);
		params.tl = PrHelper::getInt(ptPtrs.tl);

		params.ksOPN.ks = PrHelper::getInt(ptPtrs.ks);

		params.xof = PrHelper::getBool(ptPtrs.xof);
		params.kor = PrHelper::getBool(ptPtrs.kor);
	}

	static inline void applyOpzx7Adsr(PrPtrsOpzx7Adsr& ptPtrs, Opzx7AdddrParams& params){
		params.live = ptPtrs.live;
		params.bypass = PrHelper::getBool(ptPtrs.bypass);
		params.rgEnable = PrHelper::getBool(ptPtrs.rgEnable);

		params.real.ar = PrHelper::getFloat(ptPtrs.realAr);
		params.real.d1r = PrHelper::getFloat(ptPtrs.realD1r);
		params.real.d1l = PrHelper::getFloat(ptPtrs.realD1l);
		params.real.d2r = PrHelper::getFloat(ptPtrs.realD2r);
		params.real.rr = PrHelper::getFloat(ptPtrs.realRr);
		params.real.tl = PrHelper::getFloat(ptPtrs.realTl);

		params.rg.ar = PrHelper::getInt(ptPtrs.ar);
		params.rg.d1r = PrHelper::getInt(ptPtrs.d1r);
		params.rg.d1l = PrHelper::getInt(ptPtrs.d1l);
		params.rg.d2r = PrHelper::getInt(ptPtrs.d2r);
		params.rg.rr = PrHelper::getInt(ptPtrs.rr);
		params.rg.tl = PrHelper::getInt(ptPtrs.tl);

		params.ksEn = PrHelper::getBool(ptPtrs.ksEn);
		params.ksMode = (Opzx7AdddrKeyScaleMode)PrHelper::getInt(ptPtrs.ksMode);
		params.ksMA7.ksr = PrHelper::getBool(ptPtrs.ksrMA7);
		params.ksMA7.ksl = PrHelper::getInt(ptPtrs.kslMA7);
		params.ksOPZ.ksr = PrHelper::getInt(ptPtrs.ksrOPZ);
		params.ksOPZ.ksl = PrHelper::getInt(ptPtrs.kslOPZ);
		params.ksOPS.ksBp = PrHelper::getInt(ptPtrs.ksBp);
		params.ksOPS.ksLc = PrHelper::getInt(ptPtrs.ksLc);
		params.ksOPS.ksRc = PrHelper::getInt(ptPtrs.ksRc);
		params.ksOPS.ksLd = PrHelper::getFloat(ptPtrs.ksLd);
		params.ksOPS.ksRd = PrHelper::getFloat(ptPtrs.ksRd);
		params.ksOPS.ksRs = PrHelper::getInt(ptPtrs.ksRs);

		params.sus = PrHelper::getBool(ptPtrs.sus);
		params.xof = PrHelper::getBool(ptPtrs.xof);
		params.kor = PrHelper::getBool(ptPtrs.kor);

		// AL (4.5.0)
		params.alEnable = ptPtrs.alEnable != nullptr && PrHelper::getBool(ptPtrs.alEnable);
		params.al = ptPtrs.al != nullptr ? PrHelper::getFloat(ptPtrs.al) : 1.0f;
	}

	static inline void applyOp24Adsr(PrPtrsOp24Adsr& ptPtrs, Op24AdddrParams& params){
		params.live = ptPtrs.live;
		params.bypass = PrHelper::getBool(ptPtrs.bypass);
		params.rgEnable = PrHelper::getBool(ptPtrs.rgEnable);

		params.real.ar = PrHelper::getFloat(ptPtrs.realAr);
		params.real.d1r = PrHelper::getFloat(ptPtrs.realD1r);
		params.real.d1l = PrHelper::getFloat(ptPtrs.realD1l);
		params.real.d2r = PrHelper::getFloat(ptPtrs.realD2r);
		params.real.rr = PrHelper::getFloat(ptPtrs.realRr);
		params.real.tl = PrHelper::getFloat(ptPtrs.realTl);

		params.rg.ar = PrHelper::getInt(ptPtrs.ar);
		params.rg.d1r = PrHelper::getInt(ptPtrs.d1r);
		params.rg.d1l = PrHelper::getInt(ptPtrs.d1l);
		params.rg.d2r = PrHelper::getInt(ptPtrs.d2r);
		params.rg.rr = PrHelper::getInt(ptPtrs.rr);
		params.rg.tl = PrHelper::getInt(ptPtrs.tl);

		params.ksEn = PrHelper::getBool(ptPtrs.ksEn);
		params.ksMode = (Op24AdddrKeyScaleMode)PrHelper::getInt(ptPtrs.ksMode);
		params.ksMA7.ksr = PrHelper::getBool(ptPtrs.ksrMA7);
		params.ksMA7.ksl = PrHelper::getInt(ptPtrs.kslMA7);
		params.ksOPZ.ksr = PrHelper::getInt(ptPtrs.ksrOPZ);
		params.ksOPZ.ksl = PrHelper::getInt(ptPtrs.kslOPZ);
		params.ksOPS.ksBp = PrHelper::getInt(ptPtrs.ksBp);
		params.ksOPS.ksLc = PrHelper::getInt(ptPtrs.ksLc);
		params.ksOPS.ksRc = PrHelper::getInt(ptPtrs.ksRc);
		params.ksOPS.ksLd = PrHelper::getFloat(ptPtrs.ksLd);
		params.ksOPS.ksRd = PrHelper::getFloat(ptPtrs.ksRd);
		params.ksOPS.ksRs = PrHelper::getInt(ptPtrs.ksRs);

		params.sus = PrHelper::getBool(ptPtrs.sus);
		params.xof = PrHelper::getBool(ptPtrs.xof);
		params.kor = PrHelper::getBool(ptPtrs.kor);

		// AL (4.5.0)
		params.alEnable = ptPtrs.alEnable != nullptr && PrHelper::getBool(ptPtrs.alEnable);
		params.al = ptPtrs.al != nullptr ? PrHelper::getFloat(ptPtrs.al) : 1.0f;
	}

	static inline void applySsgEg(PrPtrsSsgEg& ptPtrs, SsgEgParams& params){
		params.eg = PrHelper::getInt(ptPtrs.ssgEg);
		params.freq = PrHelper::getFloat(ptPtrs.ssgEgFreq);
	}

	static inline void applyWtCustomWave(PrPtrsWtCustomWave& ptPtrs, WtParams& params){
		for (int i = 0; i < 32; ++i)
		{
			params.customWave32[i] = PrHelper::getFloat(ptPtrs.c32[i]);
		}

		for (int i = 0; i < 64; ++i)
		{
			params.customWave64[i] = PrHelper::getFloat(ptPtrs.c64[i]);
		}

		for (int i = 0; i < 128; ++i)
		{
			params.customWave128[i] = PrHelper::getFloat(ptPtrs.c128[i]);
		}

		for (int i = 0; i < 256; ++i)
		{
			params.customWave256[i] = PrHelper::getFloat(ptPtrs.c256[i]);
		}
	}

	static inline void applyWt2CustomWave(PrPtrsWtCustomWave& ptPtrs, Wt2Params& params){
		for (int i = 0; i < 32; ++i)
		{
			params.customWave32[i] = PrHelper::getInt(ptPtrs.c32[i]);
		}

		for (int i = 0; i < 64; ++i)
		{
			params.customWave64[i] = PrHelper::getInt(ptPtrs.c64[i]);
		}

		for (int i = 0; i < 128; ++i)
		{
			params.customWave128[i] = PrHelper::getInt(ptPtrs.c128[i]);
		}

		for (int i = 0; i < 256; ++i)
		{
			params.customWave256[i] = PrHelper::getInt(ptPtrs.c256[i]);
		}
	}

	static inline void addFloat(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& code, const juce::String& name, float min, float max, float ini) {
		layout.add(CPV::makeFloat(code, name, min, max, ini));
	}

	static inline void addInt(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& code, const juce::String& name, int min, int max, int ini) {
		layout.add(std::make_unique<juce::AudioParameterInt>(code, name, min, max, ini));
	}

	static inline void addBool(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& code, const juce::String& name, bool ini) {
		layout.add(std::make_unique<juce::AudioParameterBool>(code, name, ini));
	}

	// ホールドと部分再生のパラメータを登録する。
	// 保つ値の範囲は unit で変わる (倍率 / セント / 両振り)。
	static inline void addWaveHoldParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout,
		const juce::String& prefix, const juce::String& prefixName, WaveHoldUnit unit)
	{
		PrHelper::addBool(
			layout,
			prefix + CPK::WaveHold::holdEnable,
			prefixName + CPN::WaveHold::holdEnable,
			CPV::WaveHold::Hold::Enable::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::WaveHold::holdCount,
			prefixName + CPN::WaveHold::holdCount,
			CPV::WaveHold::Hold::Count::min, CPV::WaveHold::Hold::Count::max,
			CPV::WaveHold::Hold::Count::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::WaveHold::holdTarget,
			prefixName + CPN::WaveHold::holdTarget,
			CPV::WaveHold::Hold::Target::min, CPV::WaveHold::Hold::Target::max,
			CPV::WaveHold::Hold::Target::initial
		);

		if (unit == WaveHoldUnit::Cent)
		{
			PrHelper::addInt(
				layout,
				prefix + CPK::WaveHold::holdMin,
				prefixName + CPN::WaveHold::holdMin,
				CPV::WaveHold::Hold::Cent::Min::min, CPV::WaveHold::Hold::Cent::Min::max,
				CPV::WaveHold::Hold::Cent::Min::initial
			);
			PrHelper::addInt(
				layout,
				prefix + CPK::WaveHold::holdMax,
				prefixName + CPN::WaveHold::holdMax,
				CPV::WaveHold::Hold::Cent::Max::min, CPV::WaveHold::Hold::Cent::Max::max,
				CPV::WaveHold::Hold::Cent::Max::initial
			);
		}
		else if (unit == WaveHoldUnit::Bipolar)
		{
			PrHelper::addFloat(
				layout,
				prefix + CPK::WaveHold::holdMin,
				prefixName + CPN::WaveHold::holdMin,
				CPV::WaveHold::Hold::Bipolar::Min::min, CPV::WaveHold::Hold::Bipolar::Min::max,
				CPV::WaveHold::Hold::Bipolar::Min::initial
			);
			PrHelper::addFloat(
				layout,
				prefix + CPK::WaveHold::holdMax,
				prefixName + CPN::WaveHold::holdMax,
				CPV::WaveHold::Hold::Bipolar::Max::min, CPV::WaveHold::Hold::Bipolar::Max::max,
				CPV::WaveHold::Hold::Bipolar::Max::initial
			);
		}
		else
		{
			PrHelper::addFloat(
				layout,
				prefix + CPK::WaveHold::holdMin,
				prefixName + CPN::WaveHold::holdMin,
				CPV::WaveHold::Hold::Level::Min::min, CPV::WaveHold::Hold::Level::Min::max,
				CPV::WaveHold::Hold::Level::Min::initial
			);
			PrHelper::addFloat(
				layout,
				prefix + CPK::WaveHold::holdMax,
				prefixName + CPN::WaveHold::holdMax,
				CPV::WaveHold::Hold::Level::Max::min, CPV::WaveHold::Hold::Level::Max::max,
				CPV::WaveHold::Hold::Level::Max::initial
			);
		}

		PrHelper::addBool(
			layout,
			prefix + CPK::WaveHold::keepEnable,
			prefixName + CPN::WaveHold::keepEnable,
			CPV::WaveHold::Keep::Enable::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::WaveHold::waveStart,
			prefixName + CPN::WaveHold::waveStart,
			CPV::WaveHold::Keep::Start::min, CPV::WaveHold::Keep::Start::max,
			CPV::WaveHold::Keep::Start::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::WaveHold::keepStart,
			prefixName + CPN::WaveHold::keepStart,
			CPV::WaveHold::Keep::KeepStart::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::WaveHold::waveEnd,
			prefixName + CPN::WaveHold::waveEnd,
			CPV::WaveHold::Keep::End::min, CPV::WaveHold::Keep::End::max,
			CPV::WaveHold::Keep::End::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::WaveHold::keepEnd,
			prefixName + CPN::WaveHold::keepEnd,
			CPV::WaveHold::Keep::KeepEnd::initial
		);
	}

	static inline void addPitchEnvRate(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& code, const juce::String& name)
	{
		PrHelper::addFloat(layout, code, name, CPV::PitchAdsr::R::min, CPV::PitchAdsr::R::max, CPV::PitchAdsr::R::initial);
	}

	static inline void addPitchEnvLevel(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& code, const juce::String& name)
	{
		PrHelper::addInt(layout, code, name, CPV::PitchAdsr::L::min, CPV::PitchAdsr::L::max, CPV::PitchAdsr::L::initial);
	}

	static inline void addDelayParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout,
			prefix + CPK::delay,
			prefixName + CPN::delay,
			CPV::Delay::min, CPV::Delay::max, CPV::Delay::initial
		);
	}

	static inline void addSpeedParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout,
			prefix + CPK::speed,
			prefixName + CPN::speed,
			CPV::Speed::min, CPV::Speed::max, CPV::Speed::initial
		);
	}

	static inline void addLevelParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout,
			prefix + CPK::level,
			prefixName + CPN::level,
			CPV::Level::min, CPV::Level::max, CPV::Level::initial
		);
		PrHelper::addDelayParameters(layout, prefix, prefixName);
	}

	static inline void addRhythmLevelParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout,
			prefix + CPK::level, 
			prefixName + CPN::vol,
			CPV::Level::min, CPV::Level::max, CPV::Level::initial
		);
		PrHelper::addDelayParameters(layout, prefix, prefixName);
	}

	static inline void addRhythmPadVolParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout, 
			prefix + CPK::vol, 
			prefixName + CPN::vol, 
			CPV::Vol::min, CPV::Vol::max, CPV::Vol::initial
		);
		PrHelper::addDelayParameters(layout, prefix, prefixName);
	}

	static inline void addOpOplAmpEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgAr, 
			namePrefix + CPN::Fm::rgAr, 
			CPV::OplRg::Ar::min, CPV::OplRg::Ar::max, CPV::OplRg::Ar::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::Fm::rgDr, 
			namePrefix + CPN::Fm::rgDr, 
			CPV::OplRg::Dr::min, CPV::OplRg::Dr::max, CPV::OplRg::Dr::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::Fm::rgSl,
			namePrefix + CPN::Fm::rgSl, 
			CPV::OplRg::Sl::min, CPV::OplRg::Sl::max, CPV::OplRg::Sl::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgRr, 
			namePrefix + CPN::Fm::rgRr, 
			CPV::OplRg::Rr::min, CPV::OplRg::Rr::max, CPV::OplRg::Rr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgTl, 
			namePrefix + CPN::Fm::rgTl, 
			CPV::OplRg::Tl::min, CPV::OplRg::Tl::max, CPV::OplRg::Tl::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::ksr, 
			namePrefix + CPN::Fm::ksr, 
			CPV::OplKs::Ksr::initial
		); // 0=Low, 1=High
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksl, 
			namePrefix + CPN::Fm::ksl, 
			CPV::OplKs::Ksl::min, CPV::OplKs::Ksl::max, CPV::OplKs::Ksl::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::egType, 
			namePrefix + CPN::Fm::egType, 
			CPV::OplRg::EgType::initial
		); // 1=Sustain, 0=Decay
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::sus, 
			namePrefix + CPN::Fm::sus,
			CPV::OplRg::Sus::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::xof, 
			namePrefix + CPN::Fm::xof,
			CPV::OplRg::Xof::initial
		); // Xof (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::kor, 
			namePrefix + CPN::Fm::kor, 
			CPV::OplRg::Kor::initial
		); // Kor (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::bypass, 
			namePrefix + CPN::Fm::bypass, 
			CPV::OplRg::Bypass::initial
		); // Bypass (Switch)
	}

	static inline void addOpOpl3AmpEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgAr,
			namePrefix + CPN::Fm::rgAr, 
			CPV::OplRg::Ar::min, CPV::OplRg::Ar::max, CPV::OplRg::Ar::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgDr,
			namePrefix + CPN::Fm::rgDr, 
			CPV::OplRg::Dr::min, CPV::OplRg::Dr::max, CPV::OplRg::Dr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgSl, 
			namePrefix + CPN::Fm::rgSl, 
			CPV::OplRg::Sl::min, CPV::OplRg::Sl::max, CPV::OplRg::Sl::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgRr, 
			namePrefix + CPN::Fm::rgRr, 
			CPV::OplRg::Rr::min, CPV::OplRg::Rr::max, CPV::OplRg::Rr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgTl, 
			namePrefix + CPN::Fm::rgTl, 
			CPV::OplRg::Tl::min, CPV::OplRg::Tl::max, CPV::OplRg::Tl::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::ksr, 
			namePrefix + CPN::Fm::ksr, 
			CPV::OplKs::Ksr::initial
		); // 0=Low, 1=High
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksl, 
			namePrefix + CPN::Fm::ksl, 
			CPV::OplKs::Ksl::min, CPV::OplKs::Ksl::max, CPV::OplKs::Ksl::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::egType, 
			namePrefix + CPN::Fm::egType, 
			CPV::OplRg::EgType::initial
		); // 1=Sustain, 0=Decay
		PrHelper::addBool(
			layout,
			prefix + CPK::Fm::xof, 
			namePrefix + CPN::Fm::xof, 
			CPV::OplRg::Xof::initial
		); // Xof (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::kor,
			namePrefix + CPN::Fm::kor,
			CPV::OplRg::Kor::initial
		); // Kor (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::bypass, 
			namePrefix + CPN::Fm::bypass, 
			CPV::OplRg::Bypass::initial
		); // Bypass (Switch)
	}

	static inline void addOpOpmAmpEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout,
			prefix + CPK::Fm::rgAr, 
			namePrefix + CPN::Fm::rgAr, 
			CPV::OpmRg::Ar::min, CPV::OpmRg::Ar::max, CPV::OpmRg::Ar::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD1r, 
			namePrefix + CPN::Fm::rgD1r, 
			CPV::OpmRg::D1r::min, CPV::OpmRg::D1r::max, CPV::OpmRg::D1r::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD1l, 
			namePrefix + CPN::Fm::rgD1l, 
			CPV::OpmRg::D1l::min, CPV::OpmRg::D1l::max, CPV::OpmRg::D1l::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD2r, 
			namePrefix + CPN::Fm::rgD2r, 
			CPV::OpmRg::D2r::min, CPV::OpmRg::D2r::max, CPV::OpmRg::D2r::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgRr, 
			namePrefix + CPN::Fm::rgRr, 
			CPV::OpmRg::Rr::min, CPV::OpmRg::Rr::max, CPV::OpmRg::Rr::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::Fm::rgTl,
			namePrefix + CPN::Fm::rgTl, 
			CPV::OpmRg::Tl::min, CPV::OpmRg::Tl::max, CPV::OpmRg::Tl::initial
		);

		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksMode, 
			namePrefix + CPN::Fm::ksMode, 
			CPV::OpmKs::KsMode::min, CPV::OpmKs::KsMode::max, CPV::OpmKs::KsMode::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ks, 
			namePrefix + CPN::Fm::ks, 
			CPV::OpmKs::Ks::min, CPV::OpmKs::Ks::max, CPV::OpmKs::Ks::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksrOPP, 
			namePrefix + CPN::Fm::ksrOPP, 
			CPV::OpmKs::KsrOPP::min, CPV::OpmKs::KsrOPP::max, CPV::OpmKs::KsrOPP::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::kslOPP, 
			namePrefix + CPN::Fm::kslOPP, 
			CPV::OpmKs::KslOPP::min, CPV::OpmKs::KslOPP::max, CPV::OpmKs::KslOPP::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::xof, 
			namePrefix + CPN::Fm::xof, 
			CPV::OpmRg::Xof::initial
		); // Xof (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::kor, 
			namePrefix + CPN::Fm::kor, 
			CPV::OpmRg::Kor::initial
		); // Kor (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::bypass, 
			namePrefix + CPN::Fm::bypass, 
			CPV::OpmRg::Bypass::initial
		); // Bypass (Switch)
	}

	static inline void addOpOpnAmpEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgAr, 
			namePrefix + CPN::Fm::rgAr, 
			CPV::OpnRg::Ar::min, CPV::OpnRg::Ar::max, CPV::OpnRg::Ar::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgDr, 
			namePrefix + CPN::Fm::rgDr, 
			CPV::OpnRg::Dr::min, CPV::OpnRg::Dr::max, CPV::OpnRg::Dr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgSl, 
			namePrefix + CPN::Fm::rgSl, 
			CPV::OpnRg::Sl::min, CPV::OpnRg::Sl::max, CPV::OpnRg::Sl::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgSr, 
			namePrefix + CPN::Fm::rgSr, 
			CPV::OpnRg::Sr::min, CPV::OpnRg::Sr::max, CPV::OpnRg::Sr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgRr, 
			namePrefix + CPN::Fm::rgRr, 
			CPV::OpnRg::Rr::min, CPV::OpnRg::Rr::max, CPV::OpnRg::Rr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgTl, 
			namePrefix + CPN::Fm::rgTl, 
			CPV::OpnRg::Tl::min, CPV::OpnRg::Tl::max, CPV::OpnRg::Tl::initial
		);

		PrHelper::addInt(
			layout,
			prefix + CPK::Fm::ks,
			namePrefix + CPN::Fm::ks,
			CPV::OpnKs::Ks::min, CPV::OpnKs::Ks::max, CPV::OpnKs::Ks::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::xof, 
			namePrefix + CPN::Fm::xof, 
			CPV::OpnRg::Xof::initial
		); // Xof (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::kor, 
			namePrefix + CPN::Fm::kor, 
			CPV::OpnRg::Kor::initial
		); // Kor (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::bypass, 
			namePrefix + CPN::Fm::bypass, 
			CPV::OpnRg::Bypass::initial
		); // Bypass (Switch)
	}

	static inline void addOpOpzx7AmpEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addBool(
			layout,
			prefix + CPK::Fm::rgEn, 
			namePrefix + CPN::Fm::rgEn, 
			CPV::Opzx7Rg::Enable::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgAr, 
			namePrefix + CPN::Fm::rgAr, 
			CPV::Opzx7Rg::Ar::min, CPV::Opzx7Rg::Ar::max, CPV::Opzx7Rg::Ar::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD1r, 
			namePrefix + CPN::Fm::rgD1r, 
			CPV::Opzx7Rg::D1r::min, CPV::Opzx7Rg::D1r::max, CPV::Opzx7Rg::D1r::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD1l, 
			namePrefix + CPN::Fm::rgD1l, 
			CPV::Opzx7Rg::D1l::min, CPV::Opzx7Rg::D1l::max, CPV::Opzx7Rg::D1l::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD2r, 
			namePrefix + CPN::Fm::rgD2r, 
			CPV::Opzx7Rg::D2r::min, CPV::Opzx7Rg::D2r::max, CPV::Opzx7Rg::D2r::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgRr, 
			namePrefix + CPN::Fm::rgRr, 
			CPV::Opzx7Rg::Rr::min, CPV::Opzx7Rg::Rr::max, CPV::Opzx7Rg::Rr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgTl, 
			namePrefix + CPN::Fm::rgTl, 
			CPV::Opzx7Rg::Tl::min, CPV::Opzx7Rg::Tl::max, CPV::Opzx7Rg::Tl::initial
		);

		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::ar, 
			namePrefix + CPN::Fm::ar, 
			CPV::Opzx7Real::Ar::min, CPV::Opzx7Real::Ar::max, CPV::Opzx7Real::Ar::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::d1r, 
			namePrefix + CPN::Fm::d1r, 
			CPV::Opzx7Real::D1r::min, CPV::Opzx7Real::D1r::max, CPV::Opzx7Real::D1r::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::d1l, 
			namePrefix + CPN::Fm::d1l, 
			CPV::Opzx7Real::D1l::min, CPV::Opzx7Real::D1l::max, CPV::Opzx7Real::D1l::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::d2r, 
			namePrefix + CPN::Fm::d2r, 
			CPV::Opzx7Real::D2r::min, CPV::Opzx7Real::D2r::max, CPV::Opzx7Real::D2r::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::rr, 
			namePrefix + CPN::Fm::rr, 
			CPV::Opzx7Real::Rr::min, CPV::Opzx7Real::Rr::max, CPV::Opzx7Real::Rr::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::tl, 
			namePrefix + CPN::Fm::tl, 
			CPV::Opzx7Real::Tl::min, CPV::Opzx7Real::Tl::max, CPV::Opzx7Real::Tl::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::ksEn, 
			namePrefix + CPN::Fm::ksEn, 
			CPV::Opzx7Ks::KsEn::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksMode, 
			namePrefix + CPN::Fm::ksMode, 
			CPV::Opzx7Ks::KsMode::min, CPV::Opzx7Ks::KsMode::max, CPV::Opzx7Ks::KsMode::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::ksrMA7, 
			namePrefix + CPN::Fm::ksrMA7, 
			CPV::Opzx7Ks::KsMA7::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::kslMA7, 
			namePrefix + CPN::Fm::kslMA7, 
			CPV::Opzx7Ks::KslMA7::min, CPV::Opzx7Ks::KslMA7::max, CPV::Opzx7Ks::KslMA7::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksrOPZ, 
			namePrefix + CPN::Fm::ksrOPZ, 
			CPV::Opzx7Ks::KsrOPZ::min, CPV::Opzx7Ks::KsrOPZ::max, CPV::Opzx7Ks::KsrOPZ::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::kslOPZ, 
			namePrefix + CPN::Fm::kslOPZ, 
			CPV::Opzx7Ks::KslOPZ::min, CPV::Opzx7Ks::KslOPZ::max, CPV::Opzx7Ks::KslOPZ::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksBp, 
			namePrefix + CPN::Fm::ksBp, 
			CPV::Opzx7Ks::KsBp::min, CPV::Opzx7Ks::KsBp::max, CPV::Opzx7Ks::KsBp::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksLc, 
			namePrefix + CPN::Fm::ksLc, 
			CPV::Opzx7Ks::KsLc::min, CPV::Opzx7Ks::KsLc::max, CPV::Opzx7Ks::KsLc::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksRc, 
			namePrefix + CPN::Fm::ksRc, 
			CPV::Opzx7Ks::KsRc::min, CPV::Opzx7Ks::KsRc::max, CPV::Opzx7Ks::KsRc::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::ksLd, 
			namePrefix + CPN::Fm::ksLd, 
			CPV::Opzx7Ks::KsLd::min, CPV::Opzx7Ks::KsLd::max, CPV::Opzx7Ks::KsLd::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::ksRd, 
			namePrefix + CPN::Fm::ksRd, 
			CPV::Opzx7Ks::KsRd::min, CPV::Opzx7Ks::KsRd::max, CPV::Opzx7Ks::KsRd::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksRs, 
			namePrefix + CPN::Fm::ksRs, 
			CPV::Opzx7Ks::KsRs::min, CPV::Opzx7Ks::KsRs::max, CPV::Opzx7Ks::KsRs::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::sus, 
			namePrefix + CPN::Fm::sus, 
			CPV::Opzx7Rg::Sus::initial
		); // Sus (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::xof, 
			namePrefix + CPN::Fm::xof, 
			CPV::Opzx7Rg::Xof::initial
		); // Xof (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::kor, 
			namePrefix + CPN::Fm::kor, 
			CPV::Opzx7Rg::Kor::initial
		); // Kor (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::bypass, 
			namePrefix + CPN::Fm::bypass, 
			CPV::Opzx7Rg::Bypass::initial
		); // Bypass (Switch)

		// AL (4.5.0)
		PrHelper::addBool(layout, prefix + CPK::Fm::alEnable, namePrefix + CPN::Fm::alEnable, CPV::AttackLevel::Enable::initial);
		PrHelper::addFloat(layout, prefix + CPK::Fm::al, namePrefix + CPN::Fm::al,
			CPV::AttackLevel::min, CPV::AttackLevel::max, CPV::AttackLevel::initial);
	}

	static inline void addOpOp24AmpEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addBool(
			layout,
			prefix + CPK::Fm::rgEn, 
			namePrefix + CPN::Fm::rgEn, 
			CPV::Op24Rg::Enable::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgAr, 
			namePrefix + CPN::Fm::rgAr, 
			CPV::Op24Rg::Ar::min, CPV::Op24Rg::Ar::max, CPV::Op24Rg::Ar::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD1r, 
			namePrefix + CPN::Fm::rgD1r, 
			CPV::Op24Rg::D1r::min, CPV::Op24Rg::D1r::max, CPV::Op24Rg::D1r::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD1l, 
			namePrefix + CPN::Fm::rgD1l, 
			CPV::Op24Rg::D1l::min, CPV::Op24Rg::D1l::max, CPV::Op24Rg::D1l::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgD2r, 
			namePrefix + CPN::Fm::rgD2r, 
			CPV::Op24Rg::D2r::min, CPV::Op24Rg::D2r::max, CPV::Op24Rg::D2r::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgRr, 
			namePrefix + CPN::Fm::rgRr, 
			CPV::Op24Rg::Rr::min, CPV::Op24Rg::Rr::max, CPV::Op24Rg::Rr::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::rgTl, 
			namePrefix + CPN::Fm::rgTl, 
			CPV::Op24Rg::Tl::min, CPV::Op24Rg::Tl::max, CPV::Op24Rg::Tl::initial
		);

		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::ar, 
			namePrefix + CPN::Fm::ar, 
			CPV::Op24Real::Ar::min, CPV::Op24Real::Ar::max, CPV::Op24Real::Ar::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::d1r, 
			namePrefix + CPN::Fm::d1r, 
			CPV::Op24Real::D1r::min, CPV::Op24Real::D1r::max, CPV::Op24Real::D1r::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::d1l, 
			namePrefix + CPN::Fm::d1l, 
			CPV::Op24Real::D1l::min, CPV::Op24Real::D1l::max, CPV::Op24Real::D1l::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::d2r, 
			namePrefix + CPN::Fm::d2r, 
			CPV::Op24Real::D2r::min, CPV::Op24Real::D2r::max, CPV::Op24Real::D2r::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::rr, 
			namePrefix + CPN::Fm::rr, 
			CPV::Op24Real::Rr::min, CPV::Op24Real::Rr::max, CPV::Op24Real::Rr::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::tl, 
			namePrefix + CPN::Fm::tl, 
			CPV::Op24Real::Tl::min, CPV::Op24Real::Tl::max, CPV::Op24Real::Tl::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::ksEn, 
			namePrefix + CPN::Fm::ksEn, 
			CPV::Op24Ks::KsEn::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksMode, 
			namePrefix + CPN::Fm::ksMode, 
			CPV::Op24Ks::KsMode::min, CPV::Op24Ks::KsMode::max, CPV::Op24Ks::KsMode::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::ksrMA7, 
			namePrefix + CPN::Fm::ksrMA7, 
			CPV::Op24Ks::KsMA7::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::kslMA7, 
			namePrefix + CPN::Fm::kslMA7, 
			CPV::Op24Ks::KslMA7::min, CPV::Op24Ks::KslMA7::max, CPV::Op24Ks::KslMA7::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksrOPZ, 
			namePrefix + CPN::Fm::ksrOPZ, 
			CPV::Op24Ks::KsrOPZ::min, CPV::Op24Ks::KsrOPZ::max, CPV::Op24Ks::KsrOPZ::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::kslOPZ, 
			namePrefix + CPN::Fm::kslOPZ, 
			CPV::Op24Ks::KslOPZ::min, CPV::Op24Ks::KslOPZ::max, CPV::Op24Ks::KslOPZ::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksBp, 
			namePrefix + CPN::Fm::ksBp, 
			CPV::Op24Ks::KsBp::min, CPV::Op24Ks::KsBp::max, CPV::Op24Ks::KsBp::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksLc, 
			namePrefix + CPN::Fm::ksLc, 
			CPV::Op24Ks::KsLc::min, CPV::Op24Ks::KsLc::max, CPV::Op24Ks::KsLc::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksRc, 
			namePrefix + CPN::Fm::ksRc, 
			CPV::Op24Ks::KsRc::min, CPV::Op24Ks::KsRc::max, CPV::Op24Ks::KsRc::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::ksLd, 
			namePrefix + CPN::Fm::ksLd, 
			CPV::Op24Ks::KsLd::min, CPV::Op24Ks::KsLd::max, CPV::Op24Ks::KsLd::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::ksRd, 
			namePrefix + CPN::Fm::ksRd, 
			CPV::Op24Ks::KsRd::min, CPV::Op24Ks::KsRd::max, CPV::Op24Ks::KsRd::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ksRs, 
			namePrefix + CPN::Fm::ksRs, 
			CPV::Op24Ks::KsRs::min, CPV::Op24Ks::KsRs::max, CPV::Op24Ks::KsRs::initial
		);

		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::sus, 
			namePrefix + CPN::Fm::sus, 
			CPV::Op24Rg::Sus::initial
		); // Sus (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::xof, 
			namePrefix + CPN::Fm::xof, 
			CPV::Op24Rg::Xof::initial
		); // Xof (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::kor, 
			namePrefix + CPN::Fm::kor, 
			CPV::Op24Rg::Kor::initial
		); // Kor (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::bypass, 
			namePrefix + CPN::Fm::bypass, 
			CPV::Op24Rg::Bypass::initial
		); // Bypass (Switch)

		// AL (4.5.0)
		PrHelper::addBool(layout, prefix + CPK::Fm::alEnable, namePrefix + CPN::Fm::alEnable, CPV::AttackLevel::Enable::initial);
		PrHelper::addFloat(layout, prefix + CPK::Fm::al, namePrefix + CPN::Fm::al,
			CPV::AttackLevel::min, CPV::AttackLevel::max, CPV::AttackLevel::initial);
	}

	// チャンネル全体の AMP ENV (RHYTHM はパッドごと) の AL (4.5.0)。
	// 2686VFX の MOD の AMP ENV には持たせないので、addEnvParameters とは分けてある
	static inline void addAttackLevelParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName)
	{
		PrHelper::addBool(layout, prefix + CPK::Adsr::alEnable, prefixName + CPN::Adsr::alEnable, CPV::AttackLevel::Enable::initial);
		PrHelper::addFloat(layout, prefix + CPK::Adsr::al, prefixName + CPN::Adsr::al,
			CPV::AttackLevel::min, CPV::AttackLevel::max, CPV::AttackLevel::initial);
	}

	static inline void addEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName)
	{
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::ar, 
			prefixName + CPN::Adsr::ar, 
			CPV::Adsr::Ar::min, CPV::Adsr::Ar::max, CPV::Adsr::Ar::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::dr, 
			prefixName + CPN::Adsr::dr, 
			CPV::Adsr::Dr::min, CPV::Adsr::Dr::max, CPV::Adsr::Dr::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::sl, 
			prefixName + CPN::Adsr::sl, 
			CPV::Adsr::Sl::min, CPV::Adsr::Sl::max, CPV::Adsr::Sl::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::rr, 
			prefixName + CPN::Adsr::rr, 
			CPV::Adsr::Rr::min, CPV::Adsr::Rr::max, CPV::Adsr::Rr::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::stl, 
			prefixName + CPN::Adsr::stl, 
			CPV::Adsr::Stl::min, CPV::Adsr::Stl::max, CPV::Adsr::Stl::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Adsr::kor, 
			prefixName + CPN::Adsr::kor, 
			CPV::Adsr::Kor::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Adsr::endl,
			prefixName + CPN::Adsr::endl,
			CPV::Adsr::EndL::min, CPV::Adsr::EndL::max, CPV::Adsr::EndL::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::Adsr::endlEnable,
			prefixName + CPN::Adsr::endlEnable,
			CPV::Adsr::EndLEnable::initial
		);
	}

	static inline void addOpEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix)
	{
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::ar, 
			namePrefix + CPN::Adsr::ar, 
			CPV::Adsr::Ar::min, CPV::Adsr::Ar::max, CPV::Adsr::Ar::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::dr, 
			namePrefix + CPN::Adsr::dr, 
			CPV::Adsr::Dr::min, CPV::Adsr::Dr::max, CPV::Adsr::Dr::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::sl, 
			namePrefix + CPN::Adsr::sl, 
			CPV::Adsr::Sl::min, CPV::Adsr::Sl::max, CPV::Adsr::Sl::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::rr, 
			namePrefix + CPN::Adsr::rr, 
			CPV::Adsr::Rr::min, CPV::Adsr::Rr::max, CPV::Adsr::Rr::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Adsr::stl, 
			namePrefix + CPN::Adsr::stl, 
			CPV::Adsr::Stl::min, CPV::Adsr::Stl::max, CPV::Adsr::Stl::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Adsr::kor, 
			namePrefix + CPN::Adsr::kor, 
			CPV::Adsr::Kor::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Adsr::endl,
			namePrefix + CPN::Adsr::endl,
			CPV::Adsr::EndL::min, CPV::Adsr::EndL::max, CPV::Adsr::EndL::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::Adsr::endlEnable,
			namePrefix + CPN::Adsr::endlEnable,
			CPV::Adsr::EndLEnable::initial
		);
	}

	static inline void addPitchEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName)
	{
		PrHelper::addPitchEnvRate(layout, prefix + CPK::PitchAdsr::ar, prefixName + CPN::PitchAdsr::ar);
		PrHelper::addPitchEnvRate(layout, prefix + CPK::PitchAdsr::dr, prefixName + CPN::PitchAdsr::dr);
		PrHelper::addPitchEnvRate(layout, prefix + CPK::PitchAdsr::rr, prefixName + CPN::PitchAdsr::rr);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::stl, prefixName + CPN::PitchAdsr::stl);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::atl, prefixName + CPN::PitchAdsr::atl);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::ssl, prefixName + CPN::PitchAdsr::ssl);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::rll, prefixName + CPN::PitchAdsr::rll);
		PrHelper::addInt(
			layout,
			prefix + CPK::PitchAdsr::endl,
			prefixName + CPN::PitchAdsr::endl,
			CPV::PitchAdsr::EndL::min, CPV::PitchAdsr::EndL::max, CPV::PitchAdsr::EndL::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::PitchAdsr::endlEnable,
			prefixName + CPN::PitchAdsr::endlEnable,
			CPV::PitchAdsr::EndLEnable::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::PitchAdsr::keep,
			prefixName + CPN::PitchAdsr::keep,
			CPV::PitchAdsr::Keep::initial
		);
	}

	static inline void addOpPitchEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix)
	{
		PrHelper::addPitchEnvRate(layout, prefix + CPK::PitchAdsr::ar, namePrefix + CPN::PitchAdsr::ar);
		PrHelper::addPitchEnvRate(layout, prefix + CPK::PitchAdsr::dr, namePrefix + CPN::PitchAdsr::dr);
		PrHelper::addPitchEnvRate(layout, prefix + CPK::PitchAdsr::rr, namePrefix + CPN::PitchAdsr::rr);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::stl, namePrefix + CPN::PitchAdsr::stl);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::atl, namePrefix + CPN::PitchAdsr::atl);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::ssl, namePrefix + CPN::PitchAdsr::ssl);
		PrHelper::addPitchEnvLevel(layout, prefix + CPK::PitchAdsr::rll, namePrefix + CPN::PitchAdsr::rll);
		PrHelper::addInt(
			layout,
			prefix + CPK::PitchAdsr::endl,
			namePrefix + CPN::PitchAdsr::endl,
			CPV::PitchAdsr::EndL::min, CPV::PitchAdsr::EndL::max, CPV::PitchAdsr::EndL::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::PitchAdsr::endlEnable,
			namePrefix + CPN::PitchAdsr::endlEnable,
			CPV::PitchAdsr::EndLEnable::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::PitchAdsr::keep,
			namePrefix + CPN::PitchAdsr::keep,
			CPV::PitchAdsr::Keep::initial
		);
	}

	static inline void addSsgSwEnv256Parameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName)
	{
		// 段の R / L はパラメータにしない (表で持つ)。ここで登録するのは頭だけ。
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::steps, prefixName + CPN::SsgSwEnv256::steps,
			CPV::SsgSwEnv256::Steps::min, CPV::SsgSwEnv256::Steps::max, CPV::SsgSwEnv256::Steps::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::loop, prefixName + CPN::SsgSwEnv256::loop, CPV::SsgSwEnv256::Loop::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::loopTo, prefixName + CPN::SsgSwEnv256::loopTo,
			CPV::SsgSwEnv256::LoopTo::min, CPV::SsgSwEnv256::LoopTo::max, CPV::SsgSwEnv256::LoopTo::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::loopCount, prefixName + CPN::SsgSwEnv256::loopCount,
			CPV::SsgSwEnv256::LoopCount::min, CPV::SsgSwEnv256::LoopCount::max, CPV::SsgSwEnv256::LoopCount::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::loopMode, prefixName + CPN::SsgSwEnv256::loopMode,
			StepLoop::modeMin, StepLoop::modeMax, StepLoop::modeInitial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::stl, prefixName + CPN::SsgSwEnv256::stl, CPV::SsgSwEnv256::SRL::min, CPV::SsgSwEnv256::SRL::max, CPV::SsgSwEnv256::SRL::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::lr, prefixName + CPN::SsgSwEnv256::lr,
			CPV::SsgSwEnv256::LR::min, CPV::SsgSwEnv256::LR::max, CPV::SsgSwEnv256::LR::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::rr, prefixName + CPN::SsgSwEnv256::rr,
			CPV::SsgSwEnv256::RR::min, CPV::SsgSwEnv256::RR::max, CPV::SsgSwEnv256::RR::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::endl, prefixName + CPN::SsgSwEnv256::endl,
			CPV::SsgSwEnv256::EndL::min, CPV::SsgSwEnv256::EndL::max, CPV::SsgSwEnv256::EndL::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::endlEnable, prefixName + CPN::SsgSwEnv256::endlEnable, CPV::SsgSwEnv256::EndLEnable::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::keep, prefixName + CPN::SsgSwEnv256::keep, CPV::SsgSwEnv256::Keep::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::strictRate, prefixName + CPN::SsgSwEnv256::strictRate, CPV::SsgSwEnv256::StrictRate::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::startNow, prefixName + CPN::SsgSwEnv256::startNow, CPV::SsgSwEnv256::StartNow::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::tickSync, prefixName + CPN::SsgSwEnv256::tickSync, CPV::SsgSwEnv256::TickSync::initial);

		// パターン (4.5.0)
		EnvPattern::addParameters(layout, prefix + EnvPattern::ssgSwEnv256, prefixName + " SSG SW ENV[256]");
	}

	static inline void addOpSsgSwEnv256Parameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix)
	{
		// 段の R / L はパラメータにしない (表で持つ)。ここで登録するのは頭だけ。
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::steps, namePrefix + CPN::SsgSwEnv256::steps,
			CPV::SsgSwEnv256::Steps::min, CPV::SsgSwEnv256::Steps::max, CPV::SsgSwEnv256::Steps::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::loop, namePrefix + CPN::SsgSwEnv256::loop, CPV::SsgSwEnv256::Loop::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::loopTo, namePrefix + CPN::SsgSwEnv256::loopTo,
			CPV::SsgSwEnv256::LoopTo::min, CPV::SsgSwEnv256::LoopTo::max, CPV::SsgSwEnv256::LoopTo::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::loopCount, namePrefix + CPN::SsgSwEnv256::loopCount,
			CPV::SsgSwEnv256::LoopCount::min, CPV::SsgSwEnv256::LoopCount::max, CPV::SsgSwEnv256::LoopCount::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwEnv256::loopMode, namePrefix + CPN::SsgSwEnv256::loopMode,
			StepLoop::modeMin, StepLoop::modeMax, StepLoop::modeInitial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::stl, namePrefix + CPN::SsgSwEnv256::stl, CPV::SsgSwEnv256::SRL::min, CPV::SsgSwEnv256::SRL::max, CPV::SsgSwEnv256::SRL::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::lr, namePrefix + CPN::SsgSwEnv256::lr,
			CPV::SsgSwEnv256::LR::min, CPV::SsgSwEnv256::LR::max, CPV::SsgSwEnv256::LR::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::rr, namePrefix + CPN::SsgSwEnv256::rr,
			CPV::SsgSwEnv256::RR::min, CPV::SsgSwEnv256::RR::max, CPV::SsgSwEnv256::RR::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwEnv256::endl, namePrefix + CPN::SsgSwEnv256::endl,
			CPV::SsgSwEnv256::EndL::min, CPV::SsgSwEnv256::EndL::max, CPV::SsgSwEnv256::EndL::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::endlEnable, namePrefix + CPN::SsgSwEnv256::endlEnable, CPV::SsgSwEnv256::EndLEnable::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::keep, namePrefix + CPN::SsgSwEnv256::keep, CPV::SsgSwEnv256::Keep::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::strictRate, namePrefix + CPN::SsgSwEnv256::strictRate, CPV::SsgSwEnv256::StrictRate::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::startNow, namePrefix + CPN::SsgSwEnv256::startNow, CPV::SsgSwEnv256::StartNow::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwEnv256::tickSync, namePrefix + CPN::SsgSwEnv256::tickSync, CPV::SsgSwEnv256::TickSync::initial);

		// パターン (4.5.0)
		EnvPattern::addParameters(layout, prefix + EnvPattern::ssgSwEnv256, namePrefix + " SSG SW ENV[256]");
	}

	static inline void addSsgSwPEnv256Parameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName)
	{
		// 段の R / L はパラメータにしない (表で持つ)。ここで登録するのは頭だけ。
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::steps, prefixName + CPN::SsgSwPEnv256::steps,
			CPV::SsgSwPEnv256::Steps::min, CPV::SsgSwPEnv256::Steps::max, CPV::SsgSwPEnv256::Steps::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::loop, prefixName + CPN::SsgSwPEnv256::loop, CPV::SsgSwPEnv256::Loop::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::loopTo, prefixName + CPN::SsgSwPEnv256::loopTo,
			CPV::SsgSwPEnv256::LoopTo::min, CPV::SsgSwPEnv256::LoopTo::max, CPV::SsgSwPEnv256::LoopTo::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::loopCount, prefixName + CPN::SsgSwPEnv256::loopCount,
			CPV::SsgSwPEnv256::LoopCount::min, CPV::SsgSwPEnv256::LoopCount::max, CPV::SsgSwPEnv256::LoopCount::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::loopMode, prefixName + CPN::SsgSwPEnv256::loopMode,
			StepLoop::modeMin, StepLoop::modeMax, StepLoop::modeInitial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::stl, prefixName + CPN::SsgSwPEnv256::stl, CPV::SsgSwPEnv256::L::min, CPV::SsgSwPEnv256::L::max, CPV::SsgSwPEnv256::L::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::lr, prefixName + CPN::SsgSwPEnv256::lr,
			CPV::SsgSwPEnv256::LR::min, CPV::SsgSwPEnv256::LR::max, CPV::SsgSwPEnv256::LR::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwPEnv256::rr, prefixName + CPN::SsgSwPEnv256::rr,
			CPV::SsgSwPEnv256::RR::min, CPV::SsgSwPEnv256::RR::max, CPV::SsgSwPEnv256::RR::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::endl, prefixName + CPN::SsgSwPEnv256::endl,
			CPV::SsgSwPEnv256::EndL::min, CPV::SsgSwPEnv256::EndL::max, CPV::SsgSwPEnv256::EndL::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::endlEnable, prefixName + CPN::SsgSwPEnv256::endlEnable, CPV::SsgSwPEnv256::EndLEnable::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::keep, prefixName + CPN::SsgSwPEnv256::keep, CPV::SsgSwPEnv256::Keep::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::strictRate, prefixName + CPN::SsgSwPEnv256::strictRate, CPV::SsgSwPEnv256::StrictRate::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::startNow, prefixName + CPN::SsgSwPEnv256::startNow, CPV::SsgSwPEnv256::StartNow::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::tickSync, prefixName + CPN::SsgSwPEnv256::tickSync, CPV::SsgSwPEnv256::TickSync::initial);

		// パターン (4.5.0)
		EnvPattern::addParameters(layout, prefix + EnvPattern::ssgSwPEnv256, prefixName + " SSG SW PITCH ENV[256]");
	}

	static inline void addOpSsgSwPEnv256Parameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix)
	{
		// 段の R / L はパラメータにしない (表で持つ)。ここで登録するのは頭だけ。
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::steps, namePrefix + CPN::SsgSwPEnv256::steps,
			CPV::SsgSwPEnv256::Steps::min, CPV::SsgSwPEnv256::Steps::max, CPV::SsgSwPEnv256::Steps::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::loop, namePrefix + CPN::SsgSwPEnv256::loop, CPV::SsgSwPEnv256::Loop::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::loopTo, namePrefix + CPN::SsgSwPEnv256::loopTo,
			CPV::SsgSwPEnv256::LoopTo::min, CPV::SsgSwPEnv256::LoopTo::max, CPV::SsgSwPEnv256::LoopTo::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::loopCount, namePrefix + CPN::SsgSwPEnv256::loopCount,
			CPV::SsgSwPEnv256::LoopCount::min, CPV::SsgSwPEnv256::LoopCount::max, CPV::SsgSwPEnv256::LoopCount::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::loopMode, namePrefix + CPN::SsgSwPEnv256::loopMode,
			StepLoop::modeMin, StepLoop::modeMax, StepLoop::modeInitial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::stl, namePrefix + CPN::SsgSwPEnv256::stl, CPV::SsgSwPEnv256::L::min, CPV::SsgSwPEnv256::L::max, CPV::SsgSwPEnv256::L::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::lr, namePrefix + CPN::SsgSwPEnv256::lr,
			CPV::SsgSwPEnv256::LR::min, CPV::SsgSwPEnv256::LR::max, CPV::SsgSwPEnv256::LR::initial);
		PrHelper::addFloat(layout, prefix + CPK::SsgSwPEnv256::rr, namePrefix + CPN::SsgSwPEnv256::rr,
			CPV::SsgSwPEnv256::RR::min, CPV::SsgSwPEnv256::RR::max, CPV::SsgSwPEnv256::RR::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgSwPEnv256::endl, namePrefix + CPN::SsgSwPEnv256::endl,
			CPV::SsgSwPEnv256::EndL::min, CPV::SsgSwPEnv256::EndL::max, CPV::SsgSwPEnv256::EndL::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::endlEnable, namePrefix + CPN::SsgSwPEnv256::endlEnable, CPV::SsgSwPEnv256::EndLEnable::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::keep, namePrefix + CPN::SsgSwPEnv256::keep, CPV::SsgSwPEnv256::Keep::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::strictRate, namePrefix + CPN::SsgSwPEnv256::strictRate, CPV::SsgSwPEnv256::StrictRate::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::startNow, namePrefix + CPN::SsgSwPEnv256::startNow, CPV::SsgSwPEnv256::StartNow::initial);
		PrHelper::addBool(layout, prefix + CPK::SsgSwPEnv256::tickSync, namePrefix + CPN::SsgSwPEnv256::tickSync, CPV::SsgSwPEnv256::TickSync::initial);

		// パターン (4.5.0)
		EnvPattern::addParameters(layout, prefix + EnvPattern::ssgSwPEnv256, namePrefix + " SSG SW PITCH ENV[256]");
	}

	static inline void addOpmLfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::freq,
			prefixName + CPN::OpmLfo::freq, 
			CPV::OpmLfo::Freq::min, CPV::OpmLfo::Freq::max, CPV::OpmLfo::Freq::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::OpmLfo::amSmoothRatio, 
			prefixName + CPN::OpmLfo::amSmoothRatio, 
			CPV::OpmLfo::AmSmRt::min, CPV::OpmLfo::AmSmRt::max, CPV::OpmLfo::AmSmRt::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::pgShape, 
			prefixName + CPN::OpmLfo::pgShape, 
			CPV::OpmLfo::PgShape::min, CPV::OpmLfo::PgShape::max, CPV::OpmLfo::PgShape::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::egShape, 
			prefixName + CPN::OpmLfo::egShape, 
			CPV::OpmLfo::EgShape::min, CPV::OpmLfo::EgShape::max, CPV::OpmLfo::EgShape::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::OpmLfo::am, 
			prefixName + CPN::OpmLfo::am, 
			CPV::OpmLfo::Am::initial
		); // AM Enable (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::OpmLfo::pm, 
			prefixName + CPN::OpmLfo::pm, 
			CPV::OpmLfo::Pm::initial
		); // PM Enable (Switch)
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::pms, 
			prefixName + CPN::OpmLfo::pms, 
			CPV::OpmLfo::Pms::min, CPV::OpmLfo::Pms::max, CPV::OpmLfo::Pms::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::ams, 
			prefixName + CPN::OpmLfo::ams, 
			CPV::OpmLfo::Ams::min, CPV::OpmLfo::Ams::max, CPV::OpmLfo::Ams::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::pmd, 
			prefixName + CPN::OpmLfo::pmd, 
			CPV::OpmLfo::Pmd::min, CPV::OpmLfo::Pmd::max, CPV::OpmLfo::Pmd::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::amd, 
			prefixName + CPN::OpmLfo::amd, 
			CPV::OpmLfo::Amd::min, CPV::OpmLfo::Amd::max, CPV::OpmLfo::Amd::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpmLfo::syncDelay, 
			prefixName + CPN::OpmLfo::syncDelay, 
			CPV::OpmLfo::SyncDelay::min, CPV::OpmLfo::SyncDelay::max, CPV::OpmLfo::SyncDelay::initial
		);
	}

	static inline void addOpzx7LfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName)
	{
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::pmFreq, 
			prefixName + CPN::Opzx7Lfo::pmFreq, 
			CPV::Opzx7Lfo::PmFreq::min, CPV::Opzx7Lfo::PmFreq::max, CPV::Opzx7Lfo::PmFreq::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::amFreq, 
			prefixName + CPN::Opzx7Lfo::amFreq, 
			CPV::Opzx7Lfo::AmFreq::min, CPV::Opzx7Lfo::AmFreq::max, CPV::Opzx7Lfo::AmFreq::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::pmSyncDelay, 
			prefixName + CPN::Opzx7Lfo::pmSyncDelay, 
			CPV::Opzx7Lfo::SyncDelay::min, CPV::Opzx7Lfo::SyncDelay::max, CPV::Opzx7Lfo::SyncDelay::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::amSyncDelay, 
			prefixName + CPN::Opzx7Lfo::amSyncDelay, 
			CPV::Opzx7Lfo::SyncDelay::min, CPV::Opzx7Lfo::SyncDelay::max, CPV::Opzx7Lfo::SyncDelay::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::amSmoothRatio, 
			prefixName + CPN::Opzx7Lfo::amSmoothRatio, 
			CPV::Opzx7Lfo::AmSmRt::min, CPV::Opzx7Lfo::AmSmRt::max, CPV::Opzx7Lfo::AmSmRt::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::pgShape, 
			prefixName + CPN::Opzx7Lfo::pgShape, 
			CPV::Opzx7Lfo::PmShape::min, CPV::Opzx7Lfo::PmShape::max, CPV::Opzx7Lfo::PmShape::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::egShape, 
			prefixName + CPN::Opzx7Lfo::egShape, 
			CPV::Opzx7Lfo::AmShape::min, CPV::Opzx7Lfo::AmShape::max, CPV::Opzx7Lfo::AmShape::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Opzx7Lfo::am, 
			prefixName + CPN::Opzx7Lfo::am, 
			CPV::Opzx7Lfo::Am::initial
		); // AM Enable (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Opzx7Lfo::pm, 
			prefixName + CPN::Opzx7Lfo::pm, 
			CPV::Opzx7Lfo::Pm::initial
		); // PM Enable (Switch)
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::pms, 
			prefixName + CPN::Opzx7Lfo::pms, 
			CPV::Opzx7Lfo::Pms::min, CPV::Opzx7Lfo::Pms::max, CPV::Opzx7Lfo::Pms::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::ams, 
			prefixName + CPN::Opzx7Lfo::ams, 
			CPV::Opzx7Lfo::Ams::min, CPV::Opzx7Lfo::Ams::max, CPV::Opzx7Lfo::Ams::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::pmd, 
			prefixName + CPN::Opzx7Lfo::pmd, 
			CPV::Opzx7Lfo::Pmd::min, CPV::Opzx7Lfo::Pmd::max, CPV::Opzx7Lfo::Pmd::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::amd, 
			prefixName + CPN::Opzx7Lfo::amd, 
			CPV::Opzx7Lfo::Amd::min, CPV::Opzx7Lfo::Amd::max, CPV::Opzx7Lfo::Amd::initial
		);
		// ホールドと部分再生。保つのは深さを掛ける前の形なので両振り。
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Opzx7Lfo::pmHoldPrefix,
			prefixName + CPN::Opzx7Lfo::pmHoldPrefix, WaveHoldUnit::Bipolar);
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Opzx7Lfo::amHoldPrefix,
			prefixName + CPN::Opzx7Lfo::amHoldPrefix, WaveHoldUnit::Bipolar);
	}

	static inline void addOp24LfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName)
	{
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::pmFreq, 
			prefixName + CPN::Op24Lfo::pmFreq, 
			CPV::Op24Lfo::PmFreq::min, CPV::Op24Lfo::PmFreq::max, CPV::Op24Lfo::PmFreq::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::amFreq, 
			prefixName + CPN::Op24Lfo::amFreq, 
			CPV::Op24Lfo::AmFreq::min, CPV::Op24Lfo::AmFreq::max, CPV::Op24Lfo::AmFreq::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::pmSyncDelay, 
			prefixName + CPN::Op24Lfo::pmSyncDelay, 
			CPV::Op24Lfo::SyncDelay::min, CPV::Op24Lfo::SyncDelay::max, CPV::Op24Lfo::SyncDelay::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::amSyncDelay, 
			prefixName + CPN::Op24Lfo::amSyncDelay, 
			CPV::Op24Lfo::SyncDelay::min, CPV::Op24Lfo::SyncDelay::max, CPV::Op24Lfo::SyncDelay::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::amSmoothRatio, 
			prefixName + CPN::Op24Lfo::amSmoothRatio, 
			CPV::Op24Lfo::AmSmRt::min, CPV::Op24Lfo::AmSmRt::max, CPV::Op24Lfo::AmSmRt::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::pgShape, 
			prefixName + CPN::Op24Lfo::pgShape, 
			CPV::Op24Lfo::PmShape::min, CPV::Op24Lfo::PmShape::max, CPV::Op24Lfo::PmShape::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::egShape, 
			prefixName + CPN::Op24Lfo::egShape, 
			CPV::Op24Lfo::AmShape::min, CPV::Op24Lfo::AmShape::max, CPV::Op24Lfo::AmShape::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Op24Lfo::am, 
			prefixName + CPN::Op24Lfo::am, 
			CPV::Op24Lfo::Am::initial
		); // AM Enable (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Op24Lfo::pm, 
			prefixName + CPN::Op24Lfo::pm, 
			CPV::Op24Lfo::Pm::initial
		); // PM Enable (Switch)
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::pms, 
			prefixName + CPN::Op24Lfo::pms, 
			CPV::Op24Lfo::Pms::min, CPV::Op24Lfo::Pms::max, CPV::Op24Lfo::Pms::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::ams, 
			prefixName + CPN::Op24Lfo::ams, 
			CPV::Op24Lfo::Ams::min, CPV::Op24Lfo::Ams::max, CPV::Op24Lfo::Ams::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::pmd, 
			prefixName + CPN::Op24Lfo::pmd, 
			CPV::Op24Lfo::Pmd::min, CPV::Op24Lfo::Pmd::max, CPV::Op24Lfo::Pmd::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::amd, 
			prefixName + CPN::Op24Lfo::amd, 
			CPV::Op24Lfo::Amd::min, CPV::Op24Lfo::Amd::max, CPV::Op24Lfo::Amd::initial
		);
		// ホールドと部分再生。保つのは深さを掛ける前の形なので両振り。
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Op24Lfo::pmHoldPrefix,
			prefixName + CPN::Op24Lfo::pmHoldPrefix, WaveHoldUnit::Bipolar);
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Op24Lfo::amHoldPrefix,
			prefixName + CPN::Op24Lfo::amHoldPrefix, WaveHoldUnit::Bipolar);
	}

	static inline void addN88LfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::N88Lfo::freq, 
			prefixName + CPN::N88Lfo::freq, 
			CPV::N88Lfo::Freq::min, CPV::N88Lfo::Freq::max, CPV::N88Lfo::Freq::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::N88Lfo::shape, 
			prefixName + CPN::N88Lfo::shape, 
			CPV::N88Lfo::Shape::min, CPV::N88Lfo::Shape::max, CPV::N88Lfo::Shape::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::N88Lfo::amSmoothRatio, 
			prefixName + CPN::N88Lfo::amSmoothRatio, 
			CPV::N88Lfo::AmSmRt::min, CPV::N88Lfo::AmSmRt::max, CPV::N88Lfo::AmSmRt::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::N88Lfo::am, 
			prefixName + CPN::N88Lfo::am, 
			CPV::N88Lfo::Am::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::N88Lfo::pm, 
			prefixName + CPN::N88Lfo::pm, 
			CPV::N88Lfo::Pm::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::N88Lfo::pms, 
			prefixName + CPN::N88Lfo::pms, 
			CPV::N88Lfo::Pms::min, CPV::N88Lfo::Pms::max, CPV::N88Lfo::Pms::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::N88Lfo::pmd, 
			prefixName + CPN::N88Lfo::pmd, 
			CPV::N88Lfo::Pmd::min, CPV::N88Lfo::Pmd::max, CPV::N88Lfo::Pmd::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::N88Lfo::amd, 
			prefixName + CPN::N88Lfo::amd, 
			CPV::N88Lfo::Amd::min, CPV::N88Lfo::Amd::max, CPV::N88Lfo::Amd::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::N88Lfo::syncDelay, 
			prefixName + CPN::N88Lfo::syncDelay, 
			CPV::N88Lfo::SyncDelay::min, CPV::N88Lfo::SyncDelay::max, CPV::N88Lfo::SyncDelay::initial
		);
	}

	static inline void addOpOplLfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::OplLfo::am, 
			namePrefix + CPN::OplLfo::am, 
			CPV::OplLfo::Am::initial
		); // AM Enable (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::OplLfo::vib, 
			namePrefix + CPN::OplLfo::vib, 
			CPV::OplLfo::Vib::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::OplLfo::ams, 
			namePrefix + CPN::OplLfo::ams, 
			CPV::OplLfo::Ams::min, CPV::OplLfo::Ams::max, CPV::OplLfo::Ams::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::OplLfo::amd, 
			namePrefix + CPN::OplLfo::amd, 
			CPV::OplLfo::Amd::min, CPV::OplLfo::Amd::max, CPV::OplLfo::Amd::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::OplLfo::pms, 
			namePrefix + CPN::OplLfo::pms, 
			CPV::OplLfo::Pms::min, CPV::OplLfo::Pms::max, CPV::OplLfo::Pms::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::OplLfo::pmd, 
			namePrefix + CPN::OplLfo::pmd, 
			CPV::OplLfo::Pmd::min, CPV::OplLfo::Pmd::max, CPV::OplLfo::Pmd::initial
		);
	}

	static inline void addOpOpmLfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::OpmLfo::amsEn, 
			namePrefix + CPN::OpmLfo::amsEn, 
			CPV::OpmLfo::AmsEn::initial
		);
	}

	static inline void addOpOpnaLfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpnaLfo::freqs, 
			namePrefix + CPN::OpnaLfo::freqs, 
			CPV::OpnaLfo::Freqs::min, CPV::OpnaLfo::Freqs::max, CPV::OpnaLfo::Freqs::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::OpnaLfo::am, 
			namePrefix + CPN::OpnaLfo::am, 
			CPV::OpnaLfo::Am::initial
		); // AM Enable (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::OpnaLfo::vib, 
			namePrefix + CPN::OpnaLfo::vib, 
			CPV::OpnaLfo::Vib::initial
		); // PM Enable (Switch)
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpnaLfo::pms, 
			namePrefix + CPN::OpnaLfo::pms, 
			CPV::OpnaLfo::Pms::min, CPV::OpnaLfo::Pms::max, CPV::OpnaLfo::Pms::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpnaLfo::syncDelay, 
			namePrefix + CPN::OpnaLfo::syncDelay, 
			CPV::OpnaLfo::SyncDelay::min, CPV::OpnaLfo::SyncDelay::max, CPV::OpnaLfo::SyncDelay::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::OpnaLfo::ams, 
			namePrefix + CPN::OpnaLfo::ams, 
			CPV::OpnaLfo::Ams::min, CPV::OpnaLfo::Ams::max, CPV::OpnaLfo::Ams::initial
		);
	}

	static inline void addOpOpzx7LfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix)
	{
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::pmFreq, 
			namePrefix + CPN::Opzx7Lfo::pmFreq, 
			CPV::Opzx7Lfo::PmFreq::min, CPV::Opzx7Lfo::PmFreq::max, CPV::Opzx7Lfo::PmFreq::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::amFreq, 
			namePrefix + CPN::Opzx7Lfo::amFreq, 
			CPV::Opzx7Lfo::PmFreq::min, CPV::Opzx7Lfo::PmFreq::max, CPV::Opzx7Lfo::PmFreq::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::pmSyncDelay, 
			namePrefix + CPN::Opzx7Lfo::pmSyncDelay, 
			CPV::Opzx7Lfo::SyncDelay::min, CPV::Opzx7Lfo::SyncDelay::max, CPV::Opzx7Lfo::SyncDelay::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::amSyncDelay, 
			namePrefix + CPN::Opzx7Lfo::amSyncDelay, 
			CPV::Opzx7Lfo::SyncDelay::min, CPV::Opzx7Lfo::SyncDelay::max, CPV::Opzx7Lfo::SyncDelay::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::amSmoothRatio, 
			namePrefix + CPN::Opzx7Lfo::amSmoothRatio, 
			CPV::Opzx7Lfo::AmSmRt::min, CPV::Opzx7Lfo::AmSmRt::max, CPV::Opzx7Lfo::AmSmRt::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::pgShape, 
			namePrefix + CPN::Opzx7Lfo::pgShape, 
			CPV::Opzx7Lfo::PmShape::min, CPV::Opzx7Lfo::PmShape::max, CPV::Opzx7Lfo::PmShape::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Opzx7Lfo::egShape, 
			namePrefix + CPN::Opzx7Lfo::egShape, 
			CPV::Opzx7Lfo::AmShape::min, CPV::Opzx7Lfo::AmShape::max, CPV::Opzx7Lfo::AmShape::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Opzx7Lfo::am, 
			namePrefix + CPN::Opzx7Lfo::am, 
			CPV::Opzx7Lfo::Am::initial
		); // AM Enable (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Opzx7Lfo::pm, 
			namePrefix + CPN::Opzx7Lfo::pm, 
			CPV::Opzx7Lfo::Pm::initial
		); // PM Enable (Switch)
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::pms, 
			namePrefix + CPN::Opzx7Lfo::pms, 
			CPV::Opzx7Lfo::Pms::min, CPV::Opzx7Lfo::Pms::max, CPV::Opzx7Lfo::Pms::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::ams, 
			namePrefix + CPN::Opzx7Lfo::ams, 
			CPV::Opzx7Lfo::Ams::min, CPV::Opzx7Lfo::Ams::max, CPV::Opzx7Lfo::Ams::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::pmd, 
			namePrefix + CPN::Opzx7Lfo::pmd, 
			CPV::Opzx7Lfo::Pmd::min, CPV::Opzx7Lfo::Pmd::max, CPV::Opzx7Lfo::Pmd::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Opzx7Lfo::amd, 
			namePrefix + CPN::Opzx7Lfo::amd, 
			CPV::Opzx7Lfo::Amd::min, CPV::Opzx7Lfo::Amd::max, CPV::Opzx7Lfo::Amd::initial
		);

		// ホールドと部分再生。保つのは深さを掛ける前の形なので両振り。
		//
		// チャンネル全体のぶんと同じものが要る。束ねるところ
		// (setupOpzx7LfoPtrs) は両方で共通で、ここを足しておかないと
		// 見つからないパラメータを指したまま音の側が読みに行く。
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Opzx7Lfo::pmHoldPrefix,
			namePrefix + CPN::Opzx7Lfo::pmHoldPrefix, WaveHoldUnit::Bipolar);
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Opzx7Lfo::amHoldPrefix,
			namePrefix + CPN::Opzx7Lfo::amHoldPrefix, WaveHoldUnit::Bipolar);
	}

	static inline void addOpOp24LfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix)
	{
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::pmFreq, 
			namePrefix + CPN::Op24Lfo::pmFreq, 
			CPV::Op24Lfo::PmFreq::min, CPV::Op24Lfo::PmFreq::max, CPV::Op24Lfo::PmFreq::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::amFreq, 
			namePrefix + CPN::Op24Lfo::amFreq, 
			CPV::Op24Lfo::PmFreq::min, CPV::Op24Lfo::PmFreq::max, CPV::Op24Lfo::PmFreq::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::pmSyncDelay, 
			namePrefix + CPN::Op24Lfo::pmSyncDelay, 
			CPV::Op24Lfo::SyncDelay::min, CPV::Op24Lfo::SyncDelay::max, CPV::Op24Lfo::SyncDelay::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::amSyncDelay, 
			namePrefix + CPN::Op24Lfo::amSyncDelay, 
			CPV::Op24Lfo::SyncDelay::min, CPV::Op24Lfo::SyncDelay::max, CPV::Op24Lfo::SyncDelay::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::amSmoothRatio, 
			namePrefix + CPN::Op24Lfo::amSmoothRatio, 
			CPV::Op24Lfo::AmSmRt::min, CPV::Op24Lfo::AmSmRt::max, CPV::Op24Lfo::AmSmRt::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::pgShape, 
			namePrefix + CPN::Op24Lfo::pgShape, 
			CPV::Op24Lfo::PmShape::min, CPV::Op24Lfo::PmShape::max, CPV::Op24Lfo::PmShape::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Op24Lfo::egShape, 
			namePrefix + CPN::Op24Lfo::egShape, 
			CPV::Op24Lfo::AmShape::min, CPV::Op24Lfo::AmShape::max, CPV::Op24Lfo::AmShape::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Op24Lfo::am, 
			namePrefix + CPN::Op24Lfo::am, 
			CPV::Op24Lfo::Am::initial
		); // AM Enable (Switch)
		PrHelper::addBool(
			layout, 
			prefix + CPK::Op24Lfo::pm, 
			namePrefix + CPN::Op24Lfo::pm, 
			CPV::Op24Lfo::Pm::initial
		); // PM Enable (Switch)
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::pms, 
			namePrefix + CPN::Op24Lfo::pms, 
			CPV::Op24Lfo::Pms::min, CPV::Op24Lfo::Pms::max, CPV::Op24Lfo::Pms::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::ams, 
			namePrefix + CPN::Op24Lfo::ams, 
			CPV::Op24Lfo::Ams::min, CPV::Op24Lfo::Ams::max, CPV::Op24Lfo::Ams::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::pmd, 
			namePrefix + CPN::Op24Lfo::pmd, 
			CPV::Op24Lfo::Pmd::min, CPV::Op24Lfo::Pmd::max, CPV::Op24Lfo::Pmd::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Op24Lfo::amd, 
			namePrefix + CPN::Op24Lfo::amd, 
			CPV::Op24Lfo::Amd::min, CPV::Op24Lfo::Amd::max, CPV::Op24Lfo::Amd::initial
		);

		// ホールドと部分再生。保つのは深さを掛ける前の形なので両振り。
		//
		// チャンネル全体のぶんと同じものが要る。束ねるところ
		// (setupOp24LfoPtrs) は両方で共通で、ここを足しておかないと
		// 見つからないパラメータを指したまま音の側が読みに行く。
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Op24Lfo::pmHoldPrefix,
			namePrefix + CPN::Op24Lfo::pmHoldPrefix, WaveHoldUnit::Bipolar);
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::Op24Lfo::amHoldPrefix,
			namePrefix + CPN::Op24Lfo::amHoldPrefix, WaveHoldUnit::Bipolar);
	}

	static inline void addOpN88LfoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::N88Lfo::ams, 
			namePrefix + CPN::N88Lfo::ams, 
			CPV::N88Lfo::Ams::min, CPV::N88Lfo::Ams::max, CPV::N88Lfo::Ams::initial
		);
	}

	static inline void addUnisonParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// ユニゾン・ハーモニー用
		PrHelper::addInt(
			layout, 
			prefix + CPK::Unison::voices, 
			prefixName + CPN::Unison::voices, 
			CPV::Unison::Voices::min, CPV::Unison::Voices::max, CPV::Unison::Voices::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Unison::detune, 
			prefixName + CPN::Unison::detune, 
			CPV::Unison::Detune::min, CPV::Unison::Detune::max, CPV::Unison::Detune::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Unison::spread,
			prefixName + CPN::Unison::spread,
			CPV::Unison::Spread::min, CPV::Unison::Spread::max, CPV::Unison::Spread::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::Unison::arpEnable,
			prefixName + CPN::Unison::arpEnable,
			CPV::Unison::ArpEnable::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::Unison::arpFreq,
			prefixName + CPN::Unison::arpFreq,
			CPV::Unison::ArpFreq::min, CPV::Unison::ArpFreq::max, CPV::Unison::ArpFreq::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::Unison::arpSmooth,
			prefixName + CPN::Unison::arpSmooth,
			CPV::Unison::ArpSmooth::initial
		);

		// ボイス単位の設定。キー末尾はボイスの番号。
		//
		// ボイス0 (元の音) は 3.6.3 で足した。今までのパラメータの並びを
		// 変えないよう、1〜7 の後ろに登録する。
		for (int n = 1; n <= Global::unisonVoices; ++n) {
			const int i = n % Global::unisonVoices;
			const juce::String no = juce::String(i);
			PrHelper::addFloat(
				layout,
				prefix + CPK::Unison::paraDistance + no,
				prefixName + CPN::Unison::paraDistance + no,
				CPV::Unison::ParaDistance::min, CPV::Unison::ParaDistance::max, CPV::Unison::ParaDistance::initial
			);
			PrHelper::addInt(
				layout,
				prefix + CPK::Unison::paraDetune + no,
				prefixName + CPN::Unison::paraDetune + no,
				CPV::Unison::ParaDetune::min, CPV::Unison::ParaDetune::max, CPV::Unison::ParaDetune::initial
			);
		}

		// パターン (4.5.0)
		EnvPattern::addParameters(layout, prefix + EnvPattern::unison, prefixName + " Unison");
	}

	static inline void addEnvBypassParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::adsr + CPK::bypass, 
			prefixName + CPN::Adsr::bypass, 
			CPV::Adsr::Bypass::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::pitchAdsr + CPK::bypass, 
			prefixName + CPN::PitchAdsr::bypass, 
			CPV::PitchAdsr::Bypass::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::ssgSwEnv256 + CPK::bypass, 
			prefixName + CPN::SsgSwEnv256::bypass, 
			CPV::SsgSwEnv256::Bypass::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::ssgSwPEnv256 + CPK::bypass, 
			prefixName + CPN::SsgSwPEnv256::bypass, 
			CPV::SsgSwPEnv256::Bypass::initial
		);
	}

	// AMP ENV のバイパスだけを、初期値を指定して登録する。
	// FM 音源はオペレータごとに独自のエンベロープを持っているため、
	// チップ全体へ掛ける AMP ENV は既定でバイパスにしておく。
	// そうしないと既存のプリセットの鳴りが変わってしまう。
	static inline void addAdsrBypassParameter(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName, bool initial) {
		PrHelper::addBool(
			layout,
			prefix + CPK::adsr + CPK::bypass,
			prefixName + CPN::Adsr::bypass,
			initial
		);
	}

	// SSG SW PITCH ENV[256] のバイパスだけを、初期値を指定して登録する。
	// FM 音源はオペレータごとに同じものを持っているため、チップ全体へ
	// 掛けるぶんは既定でバイパスにしておく。
	static inline void addSsgSwPEnv256BypassParameter(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName, bool initial) {
		PrHelper::addBool(
			layout,
			prefix + CPK::ssgSwPEnv256 + CPK::bypass,
			prefixName + CPN::SsgSwPEnv256::bypass,
			initial
		);
	}

	static inline void addSsgSwEnv256BypassParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout,
			prefix + CPK::ssgSwEnv256 + CPK::bypass,
			prefixName + CPN::SsgSwEnv256::bypass,
			CPV::SsgSwEnv256::Bypass::initial
		);
	}

	static inline void addOpEnvEnableParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::PitchAdsr::enable, 
			namePrefix + CPN::PitchAdsr::enable, 
			CPV::PitchAdsr::Enable::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgSwEnv256::enable, 
			namePrefix + CPN::SsgSwEnv256::enable, 
			CPV::SsgSwEnv256::Enable::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgSwPEnv256::enable, 
			namePrefix + CPN::SsgSwPEnv256::enable, 
			CPV::SsgSwPEnv256::Enable::initial
		);
	}

	static inline void addOpOplDetuneParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::mul, 
			namePrefix + CPN::mul, 
			CPV::OplDetune::Mul::min, CPV::OplDetune::Mul::max, CPV::OplDetune::Mul::initial
		);
	}

	static inline void addOpOpmDetuneParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::mul, 
			namePrefix + CPN::mul, 
			CPV::OpmDetune::Mul::min, CPV::OpmDetune::Mul::max, CPV::OpmDetune::Mul::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::mulRatio, 
			namePrefix + CPN::mulRatio, 
			CPV::OpmDetune::MulRatio::min, CPV::OpmDetune::MulRatio::max, CPV::OpmDetune::MulRatio::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt, 
			namePrefix + CPN::dt1, 
			CPV::OpmDetune::Dt1::min, CPV::OpmDetune::Dt1::max, CPV::OpmDetune::Dt1::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt2, 
			namePrefix + CPN::dt2, 
			CPV::OpmDetune::Dt2::min, CPV::OpmDetune::Dt2::max, CPV::OpmDetune::Dt2::initial
		);
	}

	static inline void addOpOpnDetuneParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::mul, 
			namePrefix + CPN::mul, 
			CPV::OpnDetune::Mul::min, CPV::OpnDetune::Mul::max, CPV::OpnDetune::Mul::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt, 
			namePrefix + CPN::dt, 
			CPV::OpnDetune::Dt::min, CPV::OpnDetune::Dt::max, CPV::OpnDetune::Dt::initial
		);
	}

	static inline void addOpzx7DetuneParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// Detune
		PrHelper::addInt(
			layout, 
			prefix + CPK::mul, 
			prefixName + CPN::mul, 
			CPV::Opzx7Detune::Mul::min, CPV::Opzx7Detune::Mul::max, CPV::Opzx7Detune::Mul::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::mulRatio, 
			prefixName + CPN::mulRatio, 
			CPV::Opzx7Detune::MulRatio::min, CPV::Opzx7Detune::MulRatio::max, CPV::Opzx7Detune::MulRatio::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt, 
			prefixName + CPN::dt1, 
			CPV::Opzx7Detune::Dt1::min, CPV::Opzx7Detune::Dt1::max, CPV::Opzx7Detune::Dt1::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt2, 
			prefixName + CPN::dt2, 
			CPV::Opzx7Detune::Dt2::min, CPV::Opzx7Detune::Dt2::max, CPV::Opzx7Detune::Dt2::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt3, 
			prefixName + CPN::dt3, 
			CPV::Opzx7Detune::Dt3::min, CPV::Opzx7Detune::Dt3::max, CPV::Opzx7Detune::Dt3::initial
		);
	}

	static inline void addOp24DetuneParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// Detune
		PrHelper::addInt(
			layout, 
			prefix + CPK::mul, 
			prefixName + CPN::mul, 
			CPV::Op24Detune::Mul::min, CPV::Op24Detune::Mul::max, CPV::Op24Detune::Mul::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::mulRatio, 
			prefixName + CPN::mulRatio, 
			CPV::Op24Detune::MulRatio::min, CPV::Op24Detune::MulRatio::max, CPV::Op24Detune::MulRatio::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt, 
			prefixName + CPN::dt1, 
			CPV::Op24Detune::Dt1::min, CPV::Op24Detune::Dt1::max, CPV::Op24Detune::Dt1::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt2, 
			prefixName + CPN::dt2, 
			CPV::Op24Detune::Dt2::min, CPV::Op24Detune::Dt2::max, CPV::Op24Detune::Dt2::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::dt3, 
			prefixName + CPN::dt3, 
			CPV::Op24Detune::Dt3::min, CPV::Op24Detune::Dt3::max, CPV::Op24Detune::Dt3::initial
		);
	}

	static inline void addOpOplEgParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::eg, 
			namePrefix + CPN::Fm::eg, 
			CPV::OplEg::min, CPV::OplEg::max, CPV::OplEg::initial
		);
	}

	static inline void addOpOpl3EgParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::eg, 
			namePrefix + CPN::Fm::eg, 
			CPV::Opl3Eg::min, CPV::Opl3Eg::max, CPV::Opl3Eg::initial
		);
	}

	static inline void addOpOpmSeParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::seFreq, 
			namePrefix + CPN::Fm::seFreq, 
			CPV::OpmSeFreq::min, CPV::OpmSeFreq::max, CPV::OpmSeFreq::initial
		);
	}

	static inline void addOpOpnaSeParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::se, 
			namePrefix + CPN::Fm::se, 
			CPV::OpnaSe::Se::min, CPV::OpnaSe::Se::max, CPV::OpnaSe::Se::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Fm::seFreq, 
			namePrefix + CPN::Fm::seFreq, 
			CPV::OpnaSe::Freq::min, CPV::OpnaSe::Freq::max, CPV::OpnaSe::Freq::initial
		);
	}

	static inline void addOpOpzx7WsParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ws, 
			namePrefix + CPN::Fm::ws, 
			CPV::Opzx7Ws::min, CPV::Opzx7Ws::max, CPV::Opzx7Ws::initial
		);
	}

	static inline void addOpOp24WsParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::ws, 
			namePrefix + CPN::Fm::ws, 
			CPV::Op24Ws::min, CPV::Op24Ws::max, CPV::Op24Ws::initial
		);
	}

	static inline void addFixParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName,
		float initialFreq = CPV::FixMode::Freq::initial)
	{
		PrHelper::addBool(
			layout, 
			prefix + CPK::fix, 
			prefixName + CPN::fix, 
			CPV::FixMode::Enable::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::fixFreq, 
			prefixName + CPN::fixFreq, 
			CPV::FixMode::Freq::min, 
			CPV::FixMode::Freq::max, 
			initialFreq
		);
	}

	static inline void addOpFixParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix)
	{
		PrHelper::addBool(
			layout, 
			prefix + CPK::fix, 
			namePrefix + CPN::fix, 
			CPV::FixMode::Enable::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::fixFreq, 
			namePrefix + CPN::fixFreq, 
			CPV::FixMode::Freq::min, CPV::FixMode::Freq::max, CPV::FixMode::Freq::initial
		);
	}

	static inline void addAlgFbParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName, int maxAlg, int initAlg) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::alg, 
			prefixName + CPN::Fm::alg, 
			CPV::Alg::min, maxAlg, initAlg
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Fm::fb, 
			prefixName + CPN::Fm::fb, 
			CPV::Fb::min, CPV::Fb::max, CPV::Fb::initial
		);
	}

	static inline void addOpzx7AlgFbParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName, int maxAlg, int initAlg) {
		PrHelper::addInt(
			layout,
			prefix + CPK::Fm::alg,
			prefixName + CPN::Fm::alg,
			CPV::Alg::min, maxAlg, initAlg
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb1,
			prefixName + CPN::Fm::fb1,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb2,
			prefixName + CPN::Fm::fb2,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb3,
			prefixName + CPN::Fm::fb3,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb4,
			prefixName + CPN::Fm::fb4,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb5,
			prefixName + CPN::Fm::fb5,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb6,
			prefixName + CPN::Fm::fb6,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb7,
			prefixName + CPN::Fm::fb7,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::fb8,
			prefixName + CPN::Fm::fb8,
			CPV::Opzx7Fb::min, CPV::Opzx7Fb::max, CPV::Opzx7Fb::initial
		);
	}

	// OP24 は ALG を持たず、マトリックスだけで組む (4.5.0)。フィードバックはオペレーターの数だけ
	static inline void addOp24AlgFbParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName, int ops) {
		for (int i = 0; i < ops; ++i) {
			PrHelper::addFloat(
				layout,
				prefix + CPK::Fm::fbPrefix + juce::String(i + 1),
				prefixName + CPN::Fm::fb + juce::String(i + 1),
				CPV::Op24Fb::min, CPV::Op24Fb::max, CPV::Op24Fb::initial
			);
		}
	}

	// interpInitial は INTERP の初期値。3.6.0 より前の音をそのまま保つため、
	// 階段のまま出していた WT 系だけ Zero-Order Hold を渡す。
	//
	// withChipDac は CHIP DAC を持つか。実機の DAC が分かっている FM 音源と
	// SSG だけが持つ。
	static inline void addQualityParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName,
		int interpInitial = CPV::Quality::Interp::initial, bool withChipDac = false) {

		PrHelper::addInt(
			layout, 
			prefix + CPK::Quality::bit, 
			prefixName + CPN::Quality::bit, 
			CPV::Quality::Bit::min, CPV::Quality::Bit::max, CPV::Quality::Bit::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Quality::rate, 
			prefixName + CPN::Quality::rate, 
			CPV::Quality::Rate::min, CPV::Quality::Rate::max, CPV::Quality::Rate::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::Quality::interp, 
			prefixName + CPN::Quality::interp, 
			CPV::Quality::Interp::min, CPV::Quality::Interp::max, interpInitial
		);

		if (withChipDac) {
			PrHelper::addBool(layout, prefix + CPK::Quality::chipDac,
				prefixName + CPN::Quality::chipDac, CPV::Quality::chipDac);
		}
	}

	// bitInitial は BIT の初期値。86V はこれまで 4-bit PCM (12) を使ってきたので、
	// そのプラグインだけ変える (変えると、新しく立ち上げたときや INIT の音が変わる)。
	static inline void addQualityPcmParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName,
		int bitInitial = CPV::QualityPcm::Bit::initial) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::QualityPcm::mode, 
			prefixName + CPN::QualityPcm::bit, 
			CPV::QualityPcm::Bit::min, CPV::QualityPcm::Bit::max, bitInitial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::QualityPcm::rate, 
			prefixName + CPN::QualityPcm::rate, 
			CPV::QualityPcm::Rate::min, CPV::QualityPcm::Rate::max, CPV::QualityPcm::Rate::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::QualityPcm::interp, 
			prefixName + CPN::QualityPcm::interp, 
			CPV::QualityPcm::Interp::min, CPV::QualityPcm::Interp::max, CPV::QualityPcm::Interp::initial
		);

		// ノイズリダクション。どれも既定は切れている。
		PrHelper::addBool(layout, prefix + CPK::QualityPcm::nrResample,
			prefixName + CPN::QualityPcm::nrResample, CPV::QualityPcm::Nr::resample);
		PrHelper::addBool(layout, prefix + CPK::QualityPcm::nrGate,
			prefixName + CPN::QualityPcm::nrGate, CPV::QualityPcm::Nr::gate);
		PrHelper::addFloat(layout, prefix + CPK::QualityPcm::nrGateLevel,
			prefixName + CPN::QualityPcm::nrGateLevel,
			CPV::QualityPcm::Nr::GateLevel::min, CPV::QualityPcm::Nr::GateLevel::max, CPV::QualityPcm::Nr::GateLevel::initial);
		PrHelper::addInt(layout, prefix + CPK::QualityPcm::nrLpf,
			prefixName + CPN::QualityPcm::nrLpf,
			CPV::QualityPcm::Nr::Lpf::min, CPV::QualityPcm::Nr::Lpf::max, CPV::QualityPcm::Nr::Lpf::initial);
	}

	static inline void addOpMaskParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::Fm::mask, 
			namePrefix + CPN::Fm::mask, 
			CPV::OpMask::initial
		); // OP Mask (Switch)
	}

	// オペレーター単位のステレオ化の入り切り (チャンネル, 4.5.0)
	static inline void addOpStereoEnableParameter(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(layout, prefix + CPK::Fm::opStereo, prefixName + CPN::Fm::opStereo, CPV::OpStereo::Enable::initial);
	}

	// オペレーターを置く位置と横幅 (メートル, 4.5.0)
	static inline void addOpStereoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::stereoPan,
			namePrefix + CPN::Fm::stereoPan,
			CPV::OpStereo::Pan::min, CPV::OpStereo::Pan::max, CPV::OpStereo::Pan::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::stereoDepth,
			namePrefix + CPN::Fm::stereoDepth,
			CPV::OpStereo::Depth::min, CPV::OpStereo::Depth::max, CPV::OpStereo::Depth::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::Fm::stereoUseWidth,
			namePrefix + CPN::Fm::stereoUseWidth,
			CPV::OpStereo::UseWidth::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::Fm::stereoWidth,
			namePrefix + CPN::Fm::stereoWidth,
			CPV::OpStereo::Width::min, CPV::OpStereo::Width::max, CPV::OpStereo::Width::initial
		);
	}

	static inline void addPcmParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout, 
			prefix + CPK::pcmOffset, 
			prefixName + CPN::pcmOffset, 
			CPV::Pcm::Offset::min, CPV::Pcm::Offset::max, CPV::Pcm::Offset::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::pcmRatio, 
			prefixName + CPN::pcmRatio, 
			CPV::Pcm::Ratio::min, CPV::Pcm::Ratio::max, CPV::Pcm::Ratio::initial
		);
		PrHelper::addSpeedParameters(layout, prefix, prefixName);
	}

	static inline void addLPParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::lpEnable, 
			prefixName + CPN::lpEnable, 
			CPV::Lp::Enable::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::lpStart, 
			prefixName + CPN::lpStart, 
			CPV::Lp::Start::min, CPV::Lp::Start::max, CPV::Lp::Start::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::lpEnd, 
			prefixName + CPN::lpEnd, 
			CPV::Lp::End::min, CPV::Lp::End::max, CPV::Lp::End::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::lpCount,
			prefixName + CPN::lpCount,
			CPV::Lp::Count::min, CPV::Lp::Count::max, CPV::Lp::Count::initial
		);
	}

	// 音色モードと端折り方・1 秒モードとまとめ方 (4.5.0)。ADPCM・ADPCM+ のスロット・OPZX7 のオペレーター
	static inline void addPcmToneParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(layout, prefix + CPK::pcmTone, prefixName + CPN::pcmTone, CPV::Pcm::Tone::initial);
		PrHelper::addInt(layout, prefix + CPK::pcmToneFit, prefixName + CPN::pcmToneFit, CPV::Pcm::ToneFit::min, CPV::Pcm::ToneFit::max, CPV::Pcm::ToneFit::initial);
		PrHelper::addBool(layout, prefix + CPK::pcmOneSec, prefixName + CPN::pcmOneSec, CPV::Pcm::OneSec::initial);
		PrHelper::addInt(layout, prefix + CPK::pcmOneSecLong, prefixName + CPN::pcmOneSecLong, CPV::Pcm::OneSecLong::min, CPV::Pcm::OneSecLong::max, CPV::Pcm::OneSecLong::initial);
		PrHelper::addInt(layout, prefix + CPK::pcmOneSecShort, prefixName + CPN::pcmOneSecShort, CPV::Pcm::OneSecShort::min, CPV::Pcm::OneSecShort::max, CPV::Pcm::OneSecShort::initial);
	}

	static inline void addOpPcmParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addFloat(
			layout, 
			prefix + CPK::pcmOffset, 
			namePrefix + CPN::pcmOffset, 
			CPV::Pcm::Offset::min, CPV::Pcm::Offset::max, CPV::Pcm::Offset::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::pcmRatio, 
			namePrefix + CPN::pcmRatio, 
			CPV::Pcm::Ratio::min, CPV::Pcm::Ratio::max, CPV::Pcm::Ratio::initial
		);
		PrHelper::addSpeedParameters(layout, prefix, namePrefix);

		// 等速・音色モード (4.5.0)。オペレーターだけが等速を持つ
		PrHelper::addBool(layout, prefix + CPK::pcmFixedSpeed, namePrefix + CPN::pcmFixedSpeed, CPV::Pcm::FixedSpeed::initial);
		PrHelper::addPcmToneParameters(layout, prefix, namePrefix);
	}

	static inline void addOpLPParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& namePrefix) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::lpEnable, 
			namePrefix + CPN::lpEnable, 
			CPV::Lp::Enable::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::lpStart, 
			namePrefix + CPN::lpStart, 
			CPV::Lp::Start::min, CPV::Lp::Start::max, CPV::Lp::Start::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::lpEnd, 
			namePrefix + CPN::lpEnd, 
			CPV::Lp::End::min, CPV::Lp::End::max, CPV::Lp::End::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::lpCount,
			namePrefix + CPN::lpCount,
			CPV::Lp::Count::min, CPV::Lp::Count::max, CPV::Lp::Count::initial
		);
	}

	static inline void addOpmPanParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::pan, 
			prefixName + CPN::pan, 
			CPV::OpmPan::min, CPV::OpmPan::max, CPV::OpmPan::initial
		);
	}

	static inline void addOpnaPanParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::pan, 
			prefixName + CPN::pan, 
			CPV::OpnaPan::min, CPV::OpnaPan::max, CPV::OpnaPan::initial
		);
	}

	static inline void addOpzx7PanpotParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::panpot_en, 
			prefixName + CPN::panpot_en, 
			CPV::Panpot::Enable::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::panpot, 
			prefixName + CPN::panpot, 
			CPV::Panpot::Panpot::min, CPV::Panpot::Panpot::max, CPV::Panpot::Panpot::initial
		);
	}

	static inline void addOp24PanpotParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::panpot_en, 
			prefixName + CPN::panpot_en, 
			CPV::Panpot::Enable::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::panpot, 
			prefixName + CPN::panpot, 
			CPV::Panpot::Panpot::min, CPV::Panpot::Panpot::max, CPV::Panpot::Panpot::initial
		);
	}

	static inline void addAdpcmPanParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout, 
			prefix + CPK::pan, 
			prefixName + CPN::pan, 
			CPV::PcmPan::min, CPV::PcmPan::max, CPV::PcmPan::initial
		);
	}

	static inline void addTnParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Tn::tone, 
			prefixName + CPN::Tn::tone, 
			CPV::Tn::Tone::min, CPV::Tn::Tone::max, CPV::Tn::Tone::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Tn::noise, 
			prefixName + CPN::Tn::noise, 
			CPV::Tn::Noise::min, CPV::Tn::Noise::max, CPV::Tn::Noise::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Tn::freq, 
			prefixName + CPN::Tn::freq, 
			CPV::Tn::Freq::min, CPV::Tn::Freq::max, CPV::Tn::Freq::initial
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::Tn::nON, 
			prefixName + CPN::Tn::nON, 
			CPV::Tn::NON::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::Tn::mix, 
			prefixName + CPN::Tn::mix, 
			CPV::Tn::Mix::min, CPV::Tn::Mix::max, CPV::Tn::Mix::initial
		);

		// 実機の設定値で決める。どれも既定は切 (これまでどおり)
		PrHelper::addBool(layout, prefix + CPK::Tn::toneValueOn, prefixName + CPN::Tn::toneValueOn, CPV::Tn::ToneValueOn::initial);
		PrHelper::addInt(layout, prefix + CPK::Tn::toneValue, prefixName + CPN::Tn::toneValue,
			CPV::Tn::ToneValue::min, CPV::Tn::ToneValue::max, CPV::Tn::ToneValue::initial);
		PrHelper::addBool(layout, prefix + CPK::Tn::noiseValueOn, prefixName + CPN::Tn::noiseValueOn, CPV::Tn::NoiseValueOn::initial);
		PrHelper::addInt(layout, prefix + CPK::Tn::noiseValue, prefixName + CPN::Tn::noiseValue,
			CPV::Tn::NoiseValue::min, CPV::Tn::NoiseValue::max, CPV::Tn::NoiseValue::initial);
	}

	static inline void addAdpcmBasicParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::loop, 
			prefixName + CPN::loop, 
			CPV::Loop::initial
		);
	}

	// ADPCM+。FORM・OPTIONAL・PAN を PCM の本数ぶん並べる。
	static inline void addAdpcmPlusParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addInt(
			layout,
			prefix + CPK::AdpcmPlus::slot,
			prefixName + CPN::AdpcmPlus::slot,
			CPV::AdpcmPlus::Slot::min, CPV::AdpcmPlus::Slot::max, CPV::AdpcmPlus::Slot::initial
		);

		for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
			const juce::String slotPrefix = prefix + CPK::AdpcmPlus::slot + juce::String(i);
			const juce::String slotName = prefixName + " Slot" + juce::String(i);

			PrHelper::addTnParameters(layout, slotPrefix, slotName);
			PrHelper::addPcmParameters(layout, slotPrefix, slotName);
			PrHelper::addPcmToneParameters(layout, slotPrefix, slotName);
			PrHelper::addLPParameters(layout, slotPrefix, slotName);
			PrHelper::addAdpcmPanParameters(layout, slotPrefix, slotName);
			PrHelper::addAdpcmBasicParameters(layout, slotPrefix, slotName);
		}
	}

	static inline void addRhythmPadBasicParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName, int note) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::note, 
			prefix + CPN::note, 
			CPV::Note::min, CPV::Note::max, note
		);
		PrHelper::addBool(
			layout, 
			prefix + CPK::oneShot, 
			prefixName + CPN::oneShot, 
			CPV::OneShot::initial
		);
	}

	static inline void addWtModParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::WtMod::enable, 
			prefixName + CPN::WtMod::enable, 
			CPV::WtMod::Enable::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::WtMod::depth, 
			prefixName + CPN::WtMod::depth, 
			CPV::WtMod::Depth::min, CPV::WtMod::Depth::max, CPV::WtMod::Depth::initial
		);
		PrHelper::addFloat(
			layout, 
			prefix + CPK::WtMod::speed, 
			prefixName + CPN::WtMod::speed, 
			CPV::WtMod::Speed::min, CPV::WtMod::Speed::max, CPV::WtMod::Speed::initial
		);
		PrHelper::addInt(
			layout, 
			prefix + CPK::WtMod::shape, 
			prefixName + CPN::WtMod::shape, 
			CPV::WtMod::Shape::min, CPV::WtMod::Shape::max, CPV::WtMod::Shape::initial
		);
		// 32 点へ落とすときの方法 (音声側では使わず、読み込み時にだけ参照する)
		PrHelper::addBool(
			layout, 
			prefix + CPK::WtMod::waveSmooth, 
			prefixName + CPN::WtMod::waveSmooth, 
			CPV::WtMod::WaveSmooth::initial
		);
		// PCE モードで使う変調波形スロットの番号。
		// 波形そのものはプロセッサが持つので、ここには出てこない。
		PrHelper::addInt(
			layout,
			prefix + CPK::WtMod::waveSlot,
			prefixName + CPN::WtMod::waveSlot,
			CPV::WtMod::WaveSlot::min, CPV::WtMod::WaveSlot::max, CPV::WtMod::WaveSlot::initial
		);
		// ホールドと部分再生
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::WtMod::holdPrefix,
			prefixName + CPN::WtMod::holdPrefix, WaveHoldUnit::Cent);
		// FdsUser モード用の変調テーブル (32 エントリ / 3bit のレジスタ値)。
		// 初期値は FdsMod の対称三角テーブル。
		for (int i = 0; i < CPV::WtMod::FdsTable::size; ++i)
		{
			PrHelper::addInt(
				layout,
				prefix + CPK::WtMod::fdsTable + juce::String(i),
				prefixName + CPN::WtMod::fdsTable + juce::String(i),
				CPV::WtMod::FdsTable::min, CPV::WtMod::FdsTable::max, FdsMod::tables[0][i]
			);
		}
	}

	// WT AMP MOD。中身はピッチ版と同じ並びで、MIN / MAX だけが増える。
	static inline void addWtAmpModParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout,
			prefix + CPK::WtAmpMod::enable,
			prefixName + CPN::WtAmpMod::enable,
			CPV::WtAmpMod::Enable::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::WtAmpMod::depth,
			prefixName + CPN::WtAmpMod::depth,
			CPV::WtAmpMod::Depth::min, CPV::WtAmpMod::Depth::max, CPV::WtAmpMod::Depth::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::WtAmpMod::speed,
			prefixName + CPN::WtAmpMod::speed,
			CPV::WtAmpMod::Speed::min, CPV::WtAmpMod::Speed::max, CPV::WtAmpMod::Speed::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::WtAmpMod::shape,
			prefixName + CPN::WtAmpMod::shape,
			CPV::WtAmpMod::Shape::min, CPV::WtAmpMod::Shape::max, CPV::WtAmpMod::Shape::initial
		);
		// 出力の下端と上端。波形スロットをまたいで 1 組だけ持つ。
		PrHelper::addFloat(
			layout,
			prefix + CPK::WtAmpMod::min,
			prefixName + CPN::WtAmpMod::min,
			CPV::WtAmpMod::Min::min, CPV::WtAmpMod::Min::max, CPV::WtAmpMod::Min::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::WtAmpMod::max,
			prefixName + CPN::WtAmpMod::max,
			CPV::WtAmpMod::Max::min, CPV::WtAmpMod::Max::max, CPV::WtAmpMod::Max::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::WtAmpMod::waveSmooth,
			prefixName + CPN::WtAmpMod::waveSmooth,
			CPV::WtAmpMod::WaveSmooth::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::WtAmpMod::waveSlot,
			prefixName + CPN::WtAmpMod::waveSlot,
			CPV::WtAmpMod::WaveSlot::min, CPV::WtAmpMod::WaveSlot::max, CPV::WtAmpMod::WaveSlot::initial
		);
		// ホールドと部分再生
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::WtAmpMod::holdPrefix,
			prefixName + CPN::WtAmpMod::holdPrefix, WaveHoldUnit::Level);
		for (int i = 0; i < CPV::WtAmpMod::FdsTable::size; ++i)
		{
			PrHelper::addInt(
				layout,
				prefix + CPK::WtAmpMod::fdsTable + juce::String(i),
				prefixName + CPN::WtAmpMod::fdsTable + juce::String(i),
				CPV::WtAmpMod::FdsTable::min, CPV::WtAmpMod::FdsTable::max, FdsMod::tables[0][i]
			);
		}
	}

	static inline void addWtBasicParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// ホールドと部分再生。止まったときの値は音量の倍率。
		PrHelper::addWaveHoldParameters(layout, prefix, prefixName, WaveHoldUnit::Level);
		// Waveform WtPreset : 0:Sine, 1:Tri, 2:SawUp, 3:SawDown, 4:Square, 5:Pulse25, 6:Pulse12, 7:Noise, 8:Custom
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt::wave, 
			prefixName + CPN::Wt::waveform, 
			CPV::Wt::WaveForm::min, CPV::Wt::WaveForm::max, CPV::Wt::WaveForm::initial
		);
		// Size: 0:32, 1:64, 2:128, 3:256
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt::sampleSize, 
			prefixName + CPN::Wt::sampleSize, 
			CPV::Wt::SammpleSize::min, CPV::Wt::SammpleSize::max, CPV::Wt::SammpleSize::initial
		);
		// Steps : 0:Free, 1:16(+), 2:32(+), 3:64(+), 4:128(+), 5:256(+), 6:16(-), 7:32(-), 8:64(-), 9:128(-), 10:256(-)
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt::steps, 
			prefixName + CPN::Wt::steps, 
			CPV::Wt::Steps::min, CPV::Wt::Steps::max, CPV::Wt::Steps::initial
		);
		// 波形テーブルの読み出しを線形補間するかどうか
		PrHelper::addBool(
			layout, 
			prefix + CPK::Wt::interpolate, 
			prefixName + CPN::Wt::interpolate, 
			CPV::Wt::Interpolate::initial
		);
	}

	static inline void addWtPlusBasicParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// 再生速度とホールド・部分再生は、波形メモリのスロットごとに持つ。
		// 画面のつまみは 1 組だけ置き、TARGET で束ねる先を差し替える。
		for (int i = 0; i < Global::WtPlus::slots; ++i) {
			const juce::String slotPrefix = prefix + CPK::Wt::slot + juce::String(i);
			const juce::String slotName = prefixName + " Slot " + juce::String(i);

			PrHelper::addFloat(
				layout,
				slotPrefix + CPK::speed,
				slotName + CPN::speed,
				CPV::Speed::min, CPV::Speed::max, CPV::Speed::initial
			);

			PrHelper::addWaveHoldParameters(layout, slotPrefix, slotName, WaveHoldUnit::Level);
		}
		// 鳴らす波形メモリのスロット。オートメーションで振れる。
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt::slot, 
			prefixName + CPN::Wt::slot, 
			CPV::Wt::Slot::min, CPV::Wt::Slot::max, CPV::Wt::Slot::initial
		);
		// Steps : 0:Free, 1:16(+), 2:32(+), 3:64(+), 4:128(+), 5:256(+), 6:16(-), 7:32(-), 8:64(-), 9:128(-), 10:256(-)
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt::steps, 
			prefixName + CPN::Wt::steps, 
			CPV::Wt::Steps::min, CPV::Wt::Steps::max, CPV::Wt::Steps::initial
		);
		// 波形テーブルの読み出しを線形補間するかどうか
		PrHelper::addBool(
			layout, 
			prefix + CPK::Wt::interpolate, 
			prefixName + CPN::Wt::interpolate, 
			CPV::Wt::Interpolate::initial
		);
	}

	static inline void addWt2BasicParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// ホールドと部分再生。止まったときの値は音量の倍率。
		PrHelper::addWaveHoldParameters(layout, prefix, prefixName, WaveHoldUnit::Level);
		// Waveform WtPreset : 0:Sine, 1:Tri, 2:SawUp, 3:SawDown, 4:Square, 5:Pulse25, 6:Pulse12, 7:Noise, 8:Custom
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt2::wave, 
			prefixName + CPN::Wt2::waveform, 
			CPV::Wt2::WaveForm::min, CPV::Wt2::WaveForm::max, CPV::Wt2::WaveForm::initial
		);
		// Size: 0:32, 1:64, 2:128, 3:256
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt2::sampleSize, 
			prefixName + CPN::Wt2::sampleSize, 
			CPV::Wt2::SammpleSize::min, CPV::Wt2::SammpleSize::max, CPV::Wt2::SammpleSize::initial
		);
		// Resolution : 0:16, 1:32, 2:64, 3:128, 4:256
		PrHelper::addInt(
			layout, 
			prefix + CPK::Wt2::resolution, 
			prefixName + CPN::Wt2::resolution, 
			CPV::Wt2::Resolution::min, CPV::Wt2::Resolution::max, CPV::Wt2::Resolution::initial
		);
		// 波形テーブルの読み出しを線形補間するかどうか
		PrHelper::addBool(
			layout, 
			prefix + CPK::Wt::interpolate, 
			prefixName + CPN::Wt::interpolate, 
			CPV::Wt::Interpolate::initial
		);
	}

	static inline void createWtCustomWaveLayout(juce::AudioProcessorValueTreeState::ParameterLayout& layout, int size, const juce::String& prefix, const juce::String& name)
	{
		for (int i = 0; i < size; ++i)
		{
			auto paramId = prefix + juce::String(i);
			auto paramName = name + juce::String(i);
			PrHelper::addFloat(
				layout,
				paramId,
				paramName,
				CPV::Wt::CustomValue::min, CPV::Wt::CustomValue::max, CPV::Wt::CustomValue::initial
			);
		}
	}

	template <size_t I>
	static inline void processWtCustomWaveBlock(std::array<float, I>& samples, juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix)
	{
		// Custom Wave params reading
		for (int i = 0; i < I; ++i)
		{
			auto paramId = prefix + juce::String(i);
			samples[i] = *apvts.getRawParameterValue(paramId);
		}

	}

	static inline void createWt2CustomWaveLayout(juce::AudioProcessorValueTreeState::ParameterLayout& layout, int size, const juce::String& prefix, const juce::String& name)
	{
		for (int i = 0; i < size; ++i)
		{
			auto paramId = prefix + juce::String(i);
			auto paramName = name + juce::String(i);
			PrHelper::addInt(
				layout,
				paramId,
				paramName,
				CPV::Wt2::CustomValue::min, CPV::Wt2::CustomValue::max, CPV::Wt2::CustomValue::initial
			);
		}
	}

	template <size_t I>
	static inline void processWt2CustomWaveBlock(std::array<float, I>& samples, juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix)
	{
		// Custom Wave params reading
		for (int i = 0; i < I; ++i)
		{
			auto paramId = prefix + juce::String(i);
			samples[i] = (int)*apvts.getRawParameterValue(paramId);
		}

	}

	static inline void addWtCustomParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::createWtCustomWaveLayout(layout, CPV::Wt::CustomSize32, prefix + CPK::custom32, prefixName + CPN::custom32);
		PrHelper::createWtCustomWaveLayout(layout, CPV::Wt::CustomSize64, prefix + CPK::custom64, prefixName + CPN::custom64);
		PrHelper::createWtCustomWaveLayout(layout, CPV::Wt::CustomSize128, prefix + CPK::custom128, prefixName + CPN::custom128);
		PrHelper::createWtCustomWaveLayout(layout, CPV::Wt::CustomSize256, prefix + CPK::custom256, prefixName + CPN::custom256);
	}

	static inline void addWt2CustomParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::createWt2CustomWaveLayout(layout, CPV::Wt::CustomSize32, prefix + CPK::custom32, prefixName + CPN::custom32);
		PrHelper::createWt2CustomWaveLayout(layout, CPV::Wt::CustomSize64, prefix + CPK::custom64, prefixName + CPN::custom64);
		PrHelper::createWt2CustomWaveLayout(layout, CPV::Wt::CustomSize128, prefix + CPK::custom128, prefixName + CPN::custom128);
		PrHelper::createWt2CustomWaveLayout(layout, CPV::Wt::CustomSize256, prefix + CPK::custom256, prefixName + CPN::custom256);
	}

	static inline void addSsgBasicParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// ホールドと部分再生。止まったときの値は音量の倍率。
		PrHelper::addWaveHoldParameters(layout, prefix, prefixName, WaveHoldUnit::Level);
		PrHelper::addInt(
			layout, 
			prefix + CPK::ssgWaveform, 
			prefixName + CPN::ssgWaveform, 
			CPV::SsgWaveForm::min, CPV::SsgWaveForm::max, CPV::SsgWaveForm::initial
		); // 0:Pulse, 1:Triangle
	}

	static inline void addSsgDutyParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addInt(
			layout, 
			prefix + CPK::SsgDuty::mode, 
			prefixName + CPN::SsgDuty::mode, 
			CPV::SsgDuty::Mode::min, CPV::SsgDuty::Mode::max, CPV::SsgDuty::Mode::initial
		); // Duty Mode: 0=Preset, 1=Variable
		PrHelper::addInt(
			layout, 
			prefix + CPK::SsgDuty::preset, 
			prefixName + CPN::SsgDuty::preset, 
			CPV::SsgDuty::Preset::min, CPV::SsgDuty::Preset::max, CPV::SsgDuty::Preset::initial
		); // Preset: 0~8
		PrHelper::addFloat(
			layout, 
			prefix + CPK::SsgDuty::var, 
			prefixName + CPN::SsgDuty::var, 
			CPV::SsgDuty::Var::min, CPV::SsgDuty::Var::max, CPV::SsgDuty::Var::initial
		); // Variable: 0.0 ~ 0.5
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgDuty::inv, 
			prefixName + CPN::SsgDuty::invert, 
			CPV::SsgDuty::Inv::initial
		); // Invert
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgDuty::fc, 
			prefixName + CPN::SsgDuty::fc, 
			CPV::SsgDuty::Fc::initial
		); // FC Mode
		PrHelper::addFloat(
			layout, 
			prefix + CPK::SsgDuty::fcFluc, 
			prefixName + CPN::SsgDuty::fcFluc, 
			CPV::SsgDuty::FcFluc::min, CPV::SsgDuty::FcFluc::max, CPV::SsgDuty::FcFluc::initial
		); // FC Mode Fluctuation: 0.0 ~ 1.0
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgDuty::moreFc, 
			prefixName + CPN::SsgDuty::moreFc, 
			CPV::SsgDuty::MoreFc::initial
		); // More Real FC
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgDuty::moreNes, 
			prefixName + CPN::SsgDuty::moreNes, 
			CPV::SsgDuty::MoreNes::initial
		); // More Real NES
		PrHelper::addBool(
			layout,
			prefix + CPK::SsgDuty::moreSsg,
			prefixName + CPN::SsgDuty::moreSsg,
			CPV::SsgDuty::MoreSsg::initial
		); // More Real SSG (4.3.0)
	}

	static inline void addSsgTriParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgTri::keyTrk, 
			prefixName + CPN::SsgTri::keyTrack, 
			CPV::SsgTri::KeyTrack::initial
		); // Key Track Switch (Default ON)
		PrHelper::addFloat(
			layout, 
			prefix + CPK::SsgTri::peak, 
			prefixName + CPN::SsgTri::peak, 
			CPV::SsgTri::Peak::min, CPV::SsgTri::Peak::max, CPV::SsgTri::Peak::initial
		); // Triangle Peak: 0.0 ~ 1.0
		// Triangle Manual Frequency
		// Range: 0.1Hz - 8000Hz, Skew: 0.3 (Log的挙動), Default: 440Hz
		PrHelper::addFloat(
			layout, 
			prefix + CPK::SsgTri::freq, 
			prefixName + CPN::SsgTri::manualFreq, 
			CPV::SsgTri::ManualFreq::min, CPV::SsgTri::ManualFreq::max, CPV::SsgTri::ManualFreq::initial
		);
		PrHelper::addBool(
			layout,
			prefix + CPK::SsgTri::moreFc,
			prefixName + CPN::SsgTri::moreFc,
			CPV::SsgTri::MoreFc::initial
		); // More Real FC (4.3.0)
	}

	// SSG の NOISE グループ (4.3.0)
	static inline void addSsgNoiseParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout,
			prefix + CPK::SsgNoise::moreFc,
			prefixName + CPN::SsgNoise::moreFc,
			CPV::SsgNoise::MoreFc::initial
		); // More Real FC
	}

	// FM のオペレーターの波形「PSG/SSG」 (4.5.0)。SSG チャンネルと同じキーをオペレーターの頭の下へ置く。
	// OPTIONAL の SPEED はオペレーターの SPEED を使い、DUTY / PEAK RATIO ENV は ValueEnv で別に足す
	static inline void addOpSsgWaveParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addSsgBasicParameters(layout, prefix, prefixName + " SSG");
		PrHelper::addTnParameters(layout, prefix, prefixName + " SSG");
		PrHelper::addSsgDutyParameters(layout, prefix, prefixName + " SSG");
		PrHelper::addSsgTriParameters(layout, prefix, prefixName + " SSG");
		PrHelper::addSsgNoiseParameters(layout, prefix, prefixName + " SSG");
	}

	static inline void addSsgHwEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		// Hardware Envelope Parameters
		PrHelper::addBool(
			layout, 
			prefix + CPK::SsgHwEnv::enable, 
			prefixName + CPN::SsgHwEnv::enable, 
			CPV::SsgHwEnv::Enable::initial
		); // HW Env Enable(Bool)
		PrHelper::addInt(
			layout, 
			prefix + CPK::SsgHwEnv::shape, 
			prefixName + CPN::SsgHwEnv::shape, 
			CPV::SsgHwEnv::Shape::min, CPV::SsgHwEnv::Shape::max, CPV::SsgHwEnv::Shape::initial
		); // Shape: 0-7
		// 実機のPeriodは値が大きいほど遅いですが、スライダーは右に行くほど速い方が直感的なためHzにします
		PrHelper::addFloat(
			layout, 
			prefix + CPK::SsgHwEnv::period, 
			prefixName + CPN::SsgHwEnv::period, 
			CPV::SsgHwEnv::Period::min, CPV::SsgHwEnv::Period::max, CPV::SsgHwEnv::Period::initial
		); // Period: ここでは周波数(Hz)として扱います (0.1Hz ~ 200Hz)

		// PERIOD の代わりに実機の設定値 Te で決める。既定は切 (これまでどおり)
		PrHelper::addBool(layout, prefix + CPK::SsgHwEnv::valueOn, prefixName + CPN::SsgHwEnv::valueOn, CPV::SsgHwEnv::ValueOn::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgHwEnv::value, prefixName + CPN::SsgHwEnv::value,
			CPV::SsgHwEnv::Value::min, CPV::SsgHwEnv::Value::max, CPV::SsgHwEnv::Value::initial);
		PrHelper::addFloat(
			layout,
			prefix + CPK::SsgHwEnv::min,
			prefixName + CPN::SsgHwEnv::min,
			CPV::SsgHwEnv::Min::min, CPV::SsgHwEnv::Min::max, CPV::SsgHwEnv::Min::initial
		);
		PrHelper::addFloat(
			layout,
			prefix + CPK::SsgHwEnv::max,
			prefixName + CPN::SsgHwEnv::max,
			CPV::SsgHwEnv::Max::min, CPV::SsgHwEnv::Max::max, CPV::SsgHwEnv::Max::initial
		);
		// Period を大きくしたときのブツブツ音を和らげるスムース処理の ON/OFF
		PrHelper::addBool(
			layout,
			prefix + CPK::SsgHwEnv::smooth,
			prefixName + CPN::SsgHwEnv::smooth,
			CPV::SsgHwEnv::Smooth::initial
		);
		// ホールドと部分再生
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::SsgHwEnv::holdPrefix,
			prefixName + CPN::SsgHwEnv::holdPrefix, WaveHoldUnit::Level);

		// パターン (4.5.0)
		EnvPattern::addParameters(layout, prefix + EnvPattern::ssgHwEnv, prefixName + " SSG HW ENV");
	}

	// SSG HW PITCH ENV。波形スロットは音量版と同じで、Min / Max だけが
	// セント値になる。音量版と同じチャンネル・オペレーターへ同時に置ける。
	static inline void addSsgHwPEnvParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, const juce::String& prefix, const juce::String& prefixName) {
		PrHelper::addBool(
			layout,
			prefix + CPK::SsgHwPEnv::enable,
			prefixName + CPN::SsgHwPEnv::enable,
			CPV::SsgHwPEnv::Enable::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::SsgHwPEnv::shape,
			prefixName + CPN::SsgHwPEnv::shape,
			CPV::SsgHwPEnv::Shape::min, CPV::SsgHwPEnv::Shape::max, CPV::SsgHwPEnv::Shape::initial
		);
		// 音量版と同じく、値が大きいほど速くなる周波数(Hz)として扱う
		PrHelper::addFloat(
			layout,
			prefix + CPK::SsgHwPEnv::period,
			prefixName + CPN::SsgHwPEnv::period,
			CPV::SsgHwPEnv::Period::min, CPV::SsgHwPEnv::Period::max, CPV::SsgHwPEnv::Period::initial
		);

		// PERIOD の代わりに実機の設定値 Te で決める。既定は切 (これまでどおり)
		PrHelper::addBool(layout, prefix + CPK::SsgHwPEnv::valueOn, prefixName + CPN::SsgHwPEnv::valueOn, CPV::SsgHwPEnv::ValueOn::initial);
		PrHelper::addInt(layout, prefix + CPK::SsgHwPEnv::value, prefixName + CPN::SsgHwPEnv::value,
			CPV::SsgHwPEnv::Value::min, CPV::SsgHwPEnv::Value::max, CPV::SsgHwPEnv::Value::initial);
		// Min / Max はセント。1200 セントが 1 オクターブ。
		PrHelper::addInt(
			layout,
			prefix + CPK::SsgHwPEnv::min,
			prefixName + CPN::SsgHwPEnv::min,
			CPV::SsgHwPEnv::Min::min, CPV::SsgHwPEnv::Min::max, CPV::SsgHwPEnv::Min::initial
		);
		PrHelper::addInt(
			layout,
			prefix + CPK::SsgHwPEnv::max,
			prefixName + CPN::SsgHwPEnv::max,
			CPV::SsgHwPEnv::Max::min, CPV::SsgHwPEnv::Max::max, CPV::SsgHwPEnv::Max::initial
		);
		// 段差がそのまま音程の飛びになるので、鈍らせるスイッチを付けておく
		PrHelper::addBool(
			layout,
			prefix + CPK::SsgHwPEnv::smooth,
			prefixName + CPN::SsgHwPEnv::smooth,
			CPV::SsgHwPEnv::Smooth::initial
		);
		// ホールドと部分再生
		PrHelper::addWaveHoldParameters(layout, prefix + CPK::SsgHwPEnv::holdPrefix,
			prefixName + CPN::SsgHwPEnv::holdPrefix, WaveHoldUnit::Cent);

		// パターン (4.5.0)
		EnvPattern::addParameters(layout, prefix + EnvPattern::ssgHwPEnv, prefixName + " SSG HW PITCH ENV");
	}
}
