#pragma once

#include "./SynthOpzx7OpParams.h"
#include "../../../Core/Fm/FmOperator.h"
#include "Shared/Effect/Envelope/Pitch/Adsr/EnvPirchAdsr.h"
#include "Shared/Generator/Noise/Lfsr/GenNoiseLfsr.h"
#include "Shared/Generator/Fm/Fix/FmFix.h"
#include "Shared/Core/Synth/PcmToneSource.h"
#include "Shared/Effect/Detune/Opzx7/DetuneOpzx7.h"
#include "Shared/Effect/Lfo/Opzx7/LfoOpzx7.h"
#include "Shared/Effect/Envelope/Amp/Opzx7Adddr/EnvOpzx7Adddr.h"
#include "Shared/Effect/Feedback/Feedback.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHw.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Generator/WtMod/GenWtModulator.h"
#include "../../../Core/Fm/FmSsgWave.h"

// グローバル LFO の倍率 (4.5.0)。8 つのオペレーターが同じ pow をそれぞれ解いていたのを、
// コアがサンプルごとに 1 回だけ解いて渡す。式は以前オペレーターが解いていたものと同じ
namespace Opzx7Gpu { class Engine; }

struct Opzx7GlobalLfoMod {
	// グローバル AM の倍率
	float amGain = 1.0f;

	// オペレーターの LFO の PM が切のときの音程の倍率 (グローバル PM とモジュレーションホイール)
	float pitchRatio = 1.0f;
};

class Opzx7Operator : public FmOperator
{
public:
	Opzx7Operator() : FmOperator(), m_detune() {
	}

	Opzx7OpParams m_params;

	void prepare(int opIndex, double sampleRate);
	void setSampleRate(double sampleRate) override;
	void setParameters(const Opzx7OpParams& params, float feedback);

	// 波形「PSG/SSG」(4.5.0) の設定だけを入れる。波形のプレビューで使う
	void setSsgWaveParameters(const FmSsgWaveParams& params);

	// SETTINGS の「FM のレートと DT を実機の値にする」(4.5.0)。レートを実機の値にする
	void setHardwareValues(bool on) { m_ampAdsr.setHardwareRates(on); }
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

	void getSample(float& output, float modulator, float feedbackModulator, Opzx7LfoCore &glLfo, const Opzx7GlobalLfoMod& glMod, float modWheel = 0.0f);
	float calcWaveform(double phase, int wave) override;
	void setCurveCore(CurveCore* p_curveCore);
	// PCMデータ用
	void setPcmBuffer(std::vector<float>* pcmData) { m_pcmBuffer = pcmData; }
	void clearPcmBuffer() { m_pcmBuffer = nullptr; }
	// 波形メモリ用
	void setWtBuffer(std::vector<float>* wtData) { m_wtBuffer = wtData; }
	void setWt2Buffer(std::vector<float>* wtData) { m_wt2Buffer = wtData; }
	void clearWtBuffer() { m_wtBuffer = nullptr; }
	void clearWt2Buffer() { m_wt2Buffer = nullptr; }

	float getFeedbackAverage() const {
		return (m_fb1 + m_fb2) * 0.5f;
	}

	// ユニゾン・ハーモニー用
	// ユニゾン時の位相オフセットを受け取る関数
	void setUnisonPhaseOffset(float offset) { m_unisonPhaseOffset = offset; }
	void setMonoMode(bool isMono) { m_isMonoMode = isMono; }
private:
	// GPU で鳴らすとき (4.5.0)。位相・エンベロープの値を写す
	friend class Opzx7Gpu::Engine;

	Opzx7Detune m_detune;
	LfsrNoiseGen m_noiseGen;
	FixMode m_fixMode;
	PitchAdsrEnv m_pitchAdsr;
	Opzx7LfoCore m_lfo;
	Opzx7Adddr m_ampAdsr;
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

	// WS が PSG/SSG のときの波形 (4.5.0)。SSG チャンネルと同じ作り方をオペレーターごとに持つ
	FmSsgWave m_ssgWave;

	// OPZX7 の外部 PCM データ用
	std::vector<float>* m_pcmBuffer = nullptr;

	// 音色モードのスライスで、1 周期に使う長さの再生区間に対する割合 (4.5.0)
	double m_toneCycleFrac = 1.0;

	// 音色モードで表へ作り直す端折り方 (平均値・中央値・ピーク・周期平均・倍音抽出) の表 (4.5.0)。
	// 押したときに受け取る
	PcmToneTable::TablePtr m_toneTable;
	void acquireToneTable();

	// 1 秒モード (4.5.0) か。音色モードが優先
	bool isOneSec() const { return m_params.pcm.oneSec && !m_params.pcm.tone; }
	// OPZX7 の波形データ用
	std::vector<float>* m_wtBuffer = nullptr;
	std::vector<float>* m_wt2Buffer = nullptr;

	bool m_zeroDecay = false;
	float m_sustain = 1.0f;  // SL (Sustain Level)
	bool m_loopPointEnable = false;
	float m_loopPointStart = 0.0f; // 0.0 to 1.0

    // --- ループカウンター ---
    //
    // ループポイントのあいだを回った回数を数え、決めた回数に届いたら
    // 折り返すのをやめる。0 のときは数えず、回り続ける。
    int m_lpCount = 0;
    int m_lpCounter = 0;
    bool m_lpDone = false;
	float m_loopPointEnd = 1.0f;   // 0.0 to 1.0
	bool m_isReleased = false;

	float m_fbx = 0.0f;
	float m_fbScale = 0.0f;

	// ユニゾン・ハーモニー用
	bool m_isMonoMode = false;
	float m_unisonPhaseOffset = 0.0f;
};
