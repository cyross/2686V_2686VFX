#pragma once

#include <algorithm>
#include <cstdint>

#include "./EnvSsgHwParams.h"

class SsgHwEnv {
public:
	SsgHwEnv();

	// スムース処理の時定数(秒)。
	// 波形の段差を鈍らせてブツブツ音を抑えるのが目的なので、
	// 音色そのものが変わらない程度に短くしてある。
	static inline constexpr float smoothTimeSec = 0.002f;

	// HW Env Params
	bool m_useHwEnv = false;
	int m_envShape = 0;
	float m_envFreq = 1.0f;
	double m_hwEnvPhase = 0.0;
	WaveHold m_hold;

	float m_min = 0.0f;
	float m_max = 1.0f;

	// スムース処理
	bool m_smooth = false;
	float m_smoothedGain = 1.0f;
	float m_smoothCoeff = 1.0f;

	float m_currentRate = 0.0f;
	double sampleRate = 44100.0; // DAW Host Sample Rate
	float currentLevel = 0.0f;

	void prepare(double sampleRate);
	void updateSampleRate(double newSampleRate);
	void updateTargetSampleRate(double newSampleRate);
	void setParameters(const SsgHwEnvParams& params);
	void noteOn();
	void noteOff();

	// 1 サンプルぶん進めて、出力へ掛ける倍率を返す。
	// 切っているときは形を引かず、最大値を返す (4.5.0。以前と同じ値を、形を引かずに出す)
	float process()
	{
		advancePhase();

		if (m_useHwEnv) return shape();

		const float hi = std::max(this->m_min, this->m_max);

		if (!m_smooth) {
			m_smoothedGain = hi;
			return hi;
		}

		m_smoothedGain += (hi - m_smoothedGain) * m_smoothCoeff;

		return m_smoothedGain;
	}

private:
	// サンプリングレートが変わったら 1 次ローパスの係数を計算し直す
	void updateSmoothCoeff();

	// Sample & Hold / Random 用の乱数。
	// ノイズ用の LFSR は 1 サンプルにつき 1 ビットしか進まず、
	// 周期単位で拾うと値がかたよるので独立した xorshift を持たせる。
	float nextRandom();

	float shape();

	// 周期を数え直す値 (4.5.0)。m_envFreq / sampleRate を、値が変わったときだけ解き直す
	float m_delta = 0.0f;
	float m_deltaFreq = -1.0f;
	double m_deltaRate = -1.0;

	void refreshDelta();
	void wrapPhase();
	void onCycle(int cycle);

	// 1 サンプルぶん位相を進め、周期の変わり目を数える。
	// 切っているあいだも進める (途中で入れたとき、形がそこから続くように)
	void advancePhase()
	{
		if (m_envFreq != m_deltaFreq || sampleRate != m_deltaRate) refreshDelta();

		m_hwEnvPhase += m_delta;

		if (m_hwEnvPhase >= 2.0) wrapPhase();

		const int cycle = (int)m_hwEnvPhase;

		if (cycle != m_prevCycle) onCycle(cycle);
	}

	uint32_t m_rngState = 0x2686FDu;

	// 前に見た、パターンの始め直しの数 (4.5.0)
	uint32_t m_lastRestart = 0;

	// Sample & Hold 用のサイクル管理
	int m_prevCycle = 0;
	uint32_t m_cycleCount = 0;
	float m_holdLevel = 1.0f;
};
