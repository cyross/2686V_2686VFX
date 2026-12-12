#pragma once

#include "./SynthOpnaOpParams.h"
#include "../../../Core/Fm/FmOperator.h"
#include "Shared/Effect/Detune/Opn/DetuneOpn.h"
#include "Shared/Effect/Lfo/Opna/LfoOpna.h"
#include "Shared/Generator/Fm/Fix/FmFix.h"
#include "Shared/Effect/Lfo/N88/LfoN88.h"
#include "Shared/Effect/Envelope/Amp/FmRgAdssr/EnvFmRgAdssr.h"
#include "Shared/Effect/Envelope/Pitch/Adsr/EnvPirchAdsr.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHw.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Generator/WtMod/GenWtModulator.h"
#include "Shared/Effect/Feedback/Feedback.h"
#include "../SynthOpnaParams.h"

class OpnaOperator : public FmOperator
{
public:
	OpnaOperator() : FmOperator(), m_detune() {
		Feedback::setFeedbackVector(fVector);
	}

	OpnaOpParams m_params;

	void prepare(int opIndex, double sampleRate);
	void setSampleRate(double sampleRate) override;
	void setParameters(const OpnaOpParams& params, int feedback);

	// SETTINGS の「FM のレートと DT を実機の値にする」(4.5.0)。レートと DTを実機の値にする
	void setHardwareValues(bool on) { m_ampAdsr.setHardwareRates(on); m_detune.setHardwareDt(on); }
	void noteOn(float frequency, float velocity, int noteNumber, bool isLegato = false) override;
	void updateFrequency() override;
	void noteOff() override;

	// 全アンプエンベロープがバイパスされているか
	bool isAllAmpBypassed() const {
		return m_ampAdsr.isBypass() &&
			(!m_params.ssgEnv256Enable || m_ssgSwEnv256.isBypass());
	}

	// アンプエンベロープのどれかが現在鳴っているか
	bool isPlaying() const {
		return m_ampAdsr.isPlaying() ||
			(m_params.ssgEnv256Enable && m_ssgSwEnv256.isPlaying());
	}

	void processLfo();
	void getSample(float& output, float modulator, float feedbackModulator, const N88LfoCore& n88Lfo, float modWheel = 0.0f);
	void setCurveCore(CurveCore* p_curveCore);

	float getFeedbackAverage() const {
		return (m_fb1 + m_fb2) * 0.5f;
	}

	// ユニゾン・ハーモニー用
	// ユニゾン時の位相オフセットを受け取る関数
	void setUnisonPhaseOffset(float offset) { m_unisonPhaseOffset = offset; }
	void setMonoMode(bool isMono) { m_isMonoMode = isMono; }
private:
	OpnDetune m_detune;
	FixMode m_fixMode;
	OpnaLfoCore m_hwLfo;
	FmRgAdssr m_ampAdsr;
	PitchAdsrEnv m_pitchAdsr;
	SsgSwEnv256 m_ssgSwEnv256;
	SsgSwPEnv256 m_ssgSwPenv256;

	// TL ENV。値は TL のレジスタ値。同じ値が続くあいだは倍率を作り直さない
	StepEnv m_tlEnv;
	float m_tlEnvValue = -1.0f;
	float m_tlEnvBaseDb = 0.0f;
	float m_tlEnvGain = 1.0f;
	float tlEnvGain();

	// SSG HW PITCH ENV。オペレーターごとに 1 つ持つ。
	SsgHwPEnv m_ssgHwPEnv;

	// WT AMP MOD。オペレーターごとに 1 つ持つ。
	WtAmpModulator m_wtAmpMod;

	// チップ全体の SSG HW AMP ENV / WT PITCH MOD とは別に、
	// オペレーターごとにも 1 つずつ持つ。両方を同時に掛けられる。
	SsgHwEnv m_ssgHwEnv;
	WtModulator m_wtMod;

	float maxAmDepthDb = Global::Lfo::maxAmDepthDb;
	float m_ams = 1.0f;
	bool m_zeroDecay = false;
	float m_sustain = 1.0f;  // SL (Sustain Level)

	std::array<float, 8> fVector = { 0.0f };

	using SsgWaveCalculator = float(*)(double p);
	static const std::array<SsgWaveCalculator, 16> ssgWaveStrategies;

	// ユニゾン・ハーモニー用
	bool m_isMonoMode = false;
	float m_unisonPhaseOffset = 0.0f;
};
