#pragma once

#include <functional>

#include "./EnvPirchAdsrParams.h"
#include "Shared/Core/Synth/LivePosition.h"
#include "../../../../Advanced/Curve/AdvancedCurve.h"

namespace Opzx7Gpu { class Engine; }
namespace Op24Gpu { class Engine; }

class PitchAdsrEnv {
	// GPU で鳴らすとき、押したときの状態と値を写す (4.5.0)
	friend class Opzx7Gpu::Engine;
	friend class Op24Gpu::Engine;

	enum class State { Idle, Attack, Decay, Sustain, Release };
	State state = State::Idle;

	float ar = 0.0f;
	float dr = 0.0f;
	float sl = 1.0f;
	float rr = 0.0f;
	int stl = 0;
	int atl = 0;
	int ssl = 0;
	int rll = 0;

	// リリースを走り終えたあとに保つセント。
	// 0 のままなら、これまでどおり rll を保つ。
	int endl = 0;

	// ENDL を使うかどうか。切のあいだは、これまでどおり rll を保つ。
	bool endlEnable = false;

	// 段ごとのレベルを斜めに繋がず、その段のあいだ保ち続ける。
	bool keep = false;

	bool bypass = false;

	// リリースを走り終えたあとのセント
	float endCents() const { return (float)(this->endlEnable ? this->endl : this->rll); }

	double sampleRate = 44100.0; // DAW Host Sample Rate

	float phaseProgress = 0.0f;     // 現在のフェーズの進行度 (0.0f 〜 1.0f)
	float currentCents = 0.0f;      // 現在出力されているピッチ補正値 (セント)
	float releaseStartCents = 0.0f; // ノートオフされた瞬間のピッチ補正値
	float attackDelta = 0.0f;
	float decayDelta = 0.0f;
	float releaseDelta = 0.0f;

	void updateIncrements();

	// カーブモード用の変数
	int targetIndex = 0; // 0,1,2,3,4
	CurveCore* m_curveCore = nullptr;

	// カーブモード用の時間管理変数
	float m_phaseProgress = 0.0f; // 現在のフェーズの進行度 (0.0f 〜 1.0f)
	float m_releaseStartLevel = 0.0f; // リリース開始時のレベル(Releaseの始点Y)

	// 鳴っている位置 (グラフの縦線。4.3.0)。区間の中の進みは時間 (phaseProgress)
	LivePosition* m_livePos = nullptr;
	LiveWriter m_live;

	float advance(float phaseDelta);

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
public:
	PitchAdsrEnv();
	void prepare(int targetIndex, double sampleRate);
	void updateSampleRate(double newSampleRate);
	void updateTargetSampleRate(double newSampleRate);
	bool isPlaying() const { return state != State::Idle; }
	bool isIdle() const { return state == State::Idle; }
	bool isRelease() const { return state == State::Release; }
	bool isBypass() const { return bypass; }
	void setParameters(const PitchAdsrParams& params);
	void setCurveCore(CurveCore* core) { m_curveCore = core; }
	void noteOn();
	void noteOff();
	float process(float phaseDelta);
	float bypassedReleasedProcess();
	float bypassedProcess();
};
