#pragma once

#include <array>
#include <functional>

#include "./EnvAmpAdsrParams.h"
#include "Shared/Core/Synth/LivePosition.h"
#include "../../../../Advanced/Curve/AdvancedCurve.h"

class AmpAdsrEnv {
	enum class State { Idle, Attack, Decay, Sustain, Release, Size };
	State state = State::Idle;

	float stl = 0.0f;
	float ar = 0.01f;
	float dr = 0.0f;
	float sl = 1.0f;
	float rr = 0.2f;
	bool kor = false;

	// リリースを走り終えたあとに保つレベル。
	// 0.0 のままなら、これまでどおり 0.0 で終わる。
	float endl = 0.0f;

	// ENDL を使うかどうか。切のあいだは、これまでどおり 0.0 で終わる。
	bool endlEnable = false;

	// リリースを走り終えたあとに保つレベル
	float endLevel() const { return this->endlEnable ? this->endl : 0.0f; }

	// アタックが登り着くレベル (AL。4.5.0)。USE AL が切のあいだは 1.0
	float al = 1.0f;
	bool alEnable = false;

	float peakLevel() const { return this->alEnable ? this->al : 1.0f; }

	bool bypass = false;

	double sampleRate = 44100.0; // DAW Host Sample Rate

	float attackInc = 0.0f;
	float decayDec = 0.0f;
	float releaseDec = 0.0f;
	float m_attackStartLevel = 0.0f; // アタック開始時のレベル

	// カーブモード用の「純粋な時間進行(0.0~1.0)」のインクリメント量
	float attackTimeInc = 0.0f;
	float decayTimeInc = 0.0f;
	float releaseTimeInc = 0.0f;

	// カーブモード用の変数
	CurveCore* m_curveCore = nullptr;

	// カーブモード用の時間管理変数
	float m_phaseProgress = 0.0f; // 現在のフェーズの進行度 (0.0f 〜 1.0f)
	float m_releaseStartLevel = 0.0f; // リリース開始時のレベル(Releaseの始点Y)

	void updateIncrements();

	// 鳴っている位置 (グラフの縦線。4.3.0)
	LivePosition* m_livePos = nullptr;
	LiveLevelWriter m_live;

	float advance(float currentLevel);

	int livePhase() const
	{
		switch (this->state) {
		case State::Attack: return LivePosition::attack;
		case State::Decay: return LivePosition::decay;
		case State::Sustain: return LivePosition::sustain;
		case State::Release: return LivePosition::release;
		default: return LivePosition::idle;
		}
	}

	// 区間の行き先の音量
	float liveTarget() const
	{
		switch (this->state) {
		case State::Attack: return this->peakLevel();
		case State::Decay: return this->sl;
		default: return 0.0f;
		}
	}
public:
	AmpAdsrEnv();
	void prepare(double sampleRate);
	void updateSampleRate(double newSampleRate);
	void updateTargetSampleRate(double newSampleRate);
	bool isBypass() const { return bypass; }
	bool isPlaying() const { return state != State::Idle; }
	bool isIdle() const { return state == State::Idle; }
	bool isRelease() const { return state == State::Release; }
	void setParameters(const AmpAdsrParams& params);
	void setCurveCore(CurveCore* core) { m_curveCore = core; }
	float noteOn();
	void noteOff();
	float process(float currentLevel);
	float bypassedReleasedProcess();
	float bypassedProcess();
};
