#pragma once

#include "./FmSsgWaveParams.h"
#include "Shared/Core/Synth/WaveHold.h"
#include "Shared/Effect/Envelope/Step/EnvStep.h"
#include "Shared/Generator/Noise/Ssg/GenNoiseSsg.h"
#include "Shared/Generator/Pulse/GenPulse2A03.h"
#include "Shared/Generator/Pulse/GenTnd2A03.h"

// ============================================================================
// FM のオペレーターの波形「PSG/SSG」 (4.5.0)
// ============================================================================
// SSG チャンネル (SsgCore) の波形の作り方を、FM のオペレーター 1 つぶんへ移したもの。
// 位相はオペレーターが持ち、ここは「その位相でどんな値を出すか」と、そのために
// 要る状態 (ノイズ・DUTY / PEAK RATIO ENV・ホールド・2A03 のフィルタ・直流カット) を持つ。
//
// SSG チャンネルとの違い:
//   - サンプリングレートの真似 (QUALITY) は無い。ホストのレートで作る
//   - More Real SSG の直流カットは、音量を掛ける前の波形へ掛ける
//     (オペレーターの出力はほかのオペレーターの変調にも使われるため)
//
// 1 サンプルごとに advance → sample の順で 1 回ずつ呼ぶ。
class FmSsgWave
{
public:
	void prepare(double sampleRate);
	void setSampleRate(double sampleRate);
	void setParameters(const FmSsgWaveParams& params);

	// isLegato のときは包絡を頭から流し直さない (ホールドの数は数え直す)
	void noteOn(bool isLegato);
	void noteOff();

	// ノイズの N.FREQ を鍵盤に合わせるとき (Noise On Note) の周波数
	void updateFrequency(float frequency);

	// TONE の VALUE から決まる、鍵盤の周波数へ掛ける倍率
	float toneRatio() const { return m_params.tn.toneRatio; }

	// 三角波で Key Track を切っているときは FREQ で鳴らす
	bool usesManualFreq() const { return m_params.waveform == 1 && !m_params.tri.keyTrack; }
	float manualFreq() const { return m_params.tri.freq; }

	// 1 サンプルぶん進める。phaseInc は 1 サンプルの位相の進み (サイクル、SPEED を掛ける前)、
	// speed はオペレーターの SPEED。2A03 の鳴り方では周波数をタイマーの刻みへ寄せた進みを返す
	float advance(float phaseInc, float speed);

	// いまの位相 (サイクル) の値。advance のあとに 1 回だけ呼ぶ
	float sample(double phase);

	// 位相が 1 周したとき (ホールドの数を数える)
	void countCycle() { m_hold.countCycle(); }

	// 音量の曲がり。2A03 の鳴り方は 4bit、More Real SSG は SSG の対数の表を通す
	float volume(float level) const;

	// 波形の形だけ (プレビュー用)。状態を持つもの (ノイズ・包絡・フィルタ) は使わない
	float shape(double phase) const;

private:
	FmSsgWaveParams m_params;
	double m_sampleRate = 44100.0;

	WaveHold m_hold;
	SsgNoiseGen m_noiseGen;
	StepEnv m_dutyEnv;
	StepEnv m_peakEnv;

	Pulse2A03::OutputFilter m_2a03Filter;
	Pulse2A03::OutputFilter m_triFcFilter;
	Pulse2A03::OutputFilter m_noiseFcFilter;
	SsgReal::DcBlocker m_ssgDcCut;

	// advance で決めたもの
	float m_phaseInc = 0.0f;
	float m_pulseDuty = 0.5f;
	float m_triPeak = 0.5f;
	bool m_silent2A03 = false;

	// いま 2A03 の鳴り方で出すか (矩形波で、FC が切れていて、どちらかが入っている)
	bool is2A03() const { return m_params.waveform == 0 && !m_params.duty.fc && (m_params.duty.moreFc || m_params.duty.moreNes); }

	// More Real SSG。FC / More Real FC / More Real NES とは排他 (重なったときはそちらを使う)
	bool isSsgReal() const { return m_params.waveform == 0 && !m_params.duty.fc && !m_params.duty.moreFc && !m_params.duty.moreNes && m_params.duty.moreSsg; }

	// 三角波の More Real FC
	bool isTri2A03() const { return m_params.waveform == 1 && m_params.tri.moreFc; }

	// DUTY の設定から決まるデューティ比 (DUTY RATIO ENV を除く)
	float baseDuty() const;
};
