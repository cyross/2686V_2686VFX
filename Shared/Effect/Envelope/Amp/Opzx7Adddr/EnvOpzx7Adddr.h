#pragma once

#include <functional>
#include <array>

#include "./EnvOpzx7AdddrParams.h"
#include "Shared/Core/Synth/LivePosition.h"
#include "../../../KeyScale/Ma7/KSMa7.h"
#include "../../../KeyScale/Opz/KSOpz.h"
#include "../../../KeyScale/Ops/KSOps.h"
#include "../../../../Advanced/Curve/AdvancedCurve.h"

struct Opzx7RealAdssr
{
	float ar = 0.0f;
	float d1r = 0.0f;
	float d2r = 0.0f;
	float d1l = 1.0f;
	float rr = 0.0f;
	float tl = 0.0f;
};

struct Opzx7RgAdssr
{
	int ar = 0;
	int d1r = 0;
	int d2r = 0;
	int d1l = 15;
	int rr = 0;
	int tl = 0;
};

namespace Opzx7Gpu { class Engine; }

class Opzx7Adddr
{
	// GPU で鳴らすとき (4.5.0)。増分と状態を写す。State の並び (Idle = 0 ...) を GPU の側も使う
	friend class Opzx7Gpu::Engine;

	enum class State { Idle, Attack, Decay, Sustain, Release, Size };
	State m_state = State::Idle;

	bool m_rgEnable = false;

	Opzx7RealAdssrParams m_real;
	Opzx7RgAdssrParams m_rg;
	// レジスタ幅の既定値。setParamMax() より先に setParameters() が来ても
	// 0 除算 → LUT の範囲外参照にならないよう、実機の幅を入れてある。
	// 実際の値はオペレータの prepare() が setParamMax() で上書きする。
	// 並びは ar / d1r / d2r / d1l / rr / tl。
	Opzx7RgAdssrParams m_rgMax{ 31, 31, 31, 15, 31, 63 };

	std::array<float, 64> timeInSecondsLut;
	std::array<float, 64> attcckTimeInSecondsLut;

	// SETTINGS の「FM のレートと DT を実機の値にする」を入れたときの表 (4.5.0)。
	// 実効レート 60 以上も同じ式を続ける (従来は 0.001 秒で打ち切り、56〜59 より遅くなっていた)。
	std::array<float, 64> timeInSecondsLutHw;
	std::array<float, 64> attcckTimeInSecondsLutHw;

	// 入っていれば、上の表を使い、RR 0・1 の 5 秒の決め打ちもやめて式どおりにする
	bool m_hwRates = false;

	float rateSeconds(int effectiveRate, bool isAttack) const
	{
		if (m_hwRates) return isAttack ? attcckTimeInSecondsLutHw[(size_t)effectiveRate] : timeInSecondsLutHw[(size_t)effectiveRate];

		return isAttack ? attcckTimeInSecondsLut[(size_t)effectiveRate] : timeInSecondsLut[(size_t)effectiveRate];
	}

	bool m_ksEn = false;
	Opzx7AdddrKeyScaleMode m_ksMode = Opzx7AdddrKeyScaleMode::MA7;
	KSMa7 m_ksMA7;
	KSOpz m_ksOPZ;
	KSOps m_ksOPS;

	bool m_sus = false;
	bool m_xof = false;
	bool m_kor = false;
	bool m_bypass = false;

	// アタックが登り着くレベル (AL。4.5.0)。USE AL が切のあいだは 1.0
	float m_al = 1.0f;
	bool m_alEnable = false;

	float peakLevel() const { return m_alEnable ? m_al : 1.0f; }

	double m_sampleRate = 44100.0; // DAW Host Sample Rate

	float m_totalLevel = 0.0f;

	// 押したときに TL で下げた量 (dB)
	float m_tlDb = 0.0f;

	float m_attackInc = 0.0f;
	float m_decayDec = 0.0f;
	float m_sustainRateDec = 0.0f;
	float m_susReleaseDec = 0.0f;
	float m_releaseDec = 0.0f;
	float m_currentReleaseDec = 0.0f;
	float m_attackStartLevel = 0.0f; // アタック開始時のレベル
	float m_releaseTimeInc = 0.0f;

	// rrが無限大のとき、ストッパーの役目を果たす
	int m_releaseCounter = 0;

	bool m_zeroDecay = false;
	float m_sustain = 1.0f;  // SL (Sustain Level)
	inline float getReleaseDec() const
	{
		if (m_sus) {
			return m_susReleaseDec;
		}
		else {
			return m_releaseDec;
		}
	}

	int m_noteNumber = 60; // C3

	// カーブモード用の変数
	int m_positionIndex = 1; // 1,2,3,4
	CurveCore* m_curveCore = nullptr;

	// カーブモード用の時間管理変数
	float m_phaseProgress = 0.0f; // 現在のフェーズの進行度 (0.0f 〜 1.0f)
	float m_releaseStartLevel = 0.0f; // リリース開始時のレベル(Releaseの始点Y)

	int calcRateScaling() const;
	float calcLevelScalingDb() const;
	// 鳴っている位置 (グラフの縦線。4.3.0)
	LivePosition* m_livePos = nullptr;
	LiveLevelWriter m_live;

	float advanceEnvelope(float currentLevel);

	int livePhase() const
	{
		switch (m_state) {
		case State::Attack: return LivePosition::attack;
		case State::Decay: return LivePosition::decay;
		case State::Sustain: return LivePosition::sustain;
		case State::Release: return LivePosition::release;
		default: return LivePosition::idle;
		}
	}

	// 区間の行き先の音量。サスティンは D2R で下がるなら 0 へ
	float liveTarget() const
	{
		switch (m_state) {
		case State::Attack: return peakLevel();
		case State::Decay: return m_sustain;
		default: return 0.0f;
		}
	}
public:
	// SETTINGS の「FM のレートと DT を実機の値にする」(4.5.0)。変わったら増減量を作り直す
	void setHardwareRates(bool on);


	// 押したときに TL で下げた量 (dB)。KSL は含まない。TL ENV がこれを
	// 段の TL に置き換えるのに使う。バイパスのあいだは 0。
	float tlDb() const { return m_tlDb; }
	Opzx7Adddr();
	void prepare(int posIndex, double sampleRate);
	void updateSampleRate(double newSampleRate);
	void updateTargetSampleRate(double newSampleRate);
	bool isBypass() const { return m_bypass; }
	bool isPlaying() const { return m_state != State::Idle; }
	bool isIdle() const { return m_state == State::Idle; }
	bool isRelease() const { return m_state == State::Release; }
	void setCurveCore(CurveCore* core) { m_curveCore = core; }
	void setParameters(const Opzx7AdddrParams& params);
	float noteOn(float velocity, int noteNumber);
	void noteOff();
	void updateIncrements(int noteNumber);
	// 1 サンプル進める。鳴っている位置もここで書く (グラフの縦線。4.3.0)
	float updateEnvelopeState(float currentLevel)
	{
		const float level = advanceEnvelope(currentLevel);

		if (m_live.active()) m_live.write(livePhase(), level, liveTarget());

		return level;
	}
	void setParamMax(int ar, int d1r, int d2r, int d1l, int rr, int tl);
	void bypassedReleasedProcess();
};
