#pragma once

#include <array>

#include "./SynthOplOpParams.h"
#include "Shared/Effect/Lfo/Opl/LfoOpl.h"
#include "Shared/Effect/Envelope/Amp/OplAdsr/EnvOplAdsr.h"
#include "Shared/Effect/Envelope/Pitch/Adsr/EnvPirchAdsr.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHw.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Generator/WtMod/GenWtModulator.h"
#include "Shared/Effect/Detune/Opl/DetuneOpl.h"
#include "Shared/Effect/Feedback/Feedback.h"
#include "../../../Core/Fm/FmOperator.h"

class OplOperator : public FmOperator
{
public:
	OplOperator() : FmOperator(), m_detune() {
		Feedback::setFeedbackVector(fVector);
	}

	OplOpParams m_params;

	void prepare(int opIndex, double sampleRate);
	void setParameters(const OplOpParams& params, int feedback);

	// SETTINGS の「FM のレートと DT を実機の値にする」(4.5.0)。レートを実機の値にする
	void setHardwareValues(bool on) { m_ampAdsr.setHardwareRates(on); }
	void setSampleRate(double sampleRate) override;
	void noteOn(float frequency, float velocity, int noteNumber, bool isLegato = false) override;
	void updateFrequency() override;
	void noteOff() override;
	void getSample(float& output, float modulator, float feedbackModulator);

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
	float calcWaveform(double phase, int wave) override;
	void setModWheel(float modWheel){ this->m_lfo.setModWheel(modWheel); };
	void setCurveCore(CurveCore* p_curveCore);

	float getFeedbackAverage() const {
		return (m_fb1 + m_fb2) * 0.5f;
	}

	// ユニゾン・ハーモニー用
	// ユニゾン時の位相オフセットを受け取る関数
	void setUnisonPhaseOffset(float offset) { m_unisonPhaseOffset = offset; }
	void setMonoMode(bool isMono) { m_isMonoMode = isMono; }
private:
	OplLfoCore m_lfo;
	OplAdsr m_ampAdsr;
	OplDetune m_detune;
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

	std::array<float, 8> fVector = { 0.0f };

	bool m_zeroDecay = false;
	float m_sustain = 1.0f;  // SL (Sustain Level)

	// ユニゾン・ハーモニー用
	bool m_isMonoMode = false;
	float m_unisonPhaseOffset = 0.0f;
};
