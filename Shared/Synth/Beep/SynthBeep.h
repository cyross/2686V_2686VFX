#pragma once

#include <cmath>

#include "../../Core/Synth/SynthCoreParams.h"
#include "../../Core/Synth/SynthCore.h"
#include "Shared/Effect/Envelope/Amp/Adsr/EnvAmpAdsr.h"
#include "Shared/Effect/Envelope/Pitch/Adsr/EnvPirchAdsr.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Detune/Opzx7/DetuneOpzx7.h"
#include "Shared/Generator/Fm/Fix/FmFix.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "Shared/Effect/Lfo/Opzx7/LfoOpzx7.h"
#include "Shared/Generator/WtMod/GenWtModulator.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"

class BeepCore : public SynthCore
{
public:
    BeepCore() : SynthCore(0) {}

    void prepare(double sampleRate) override;
	void setSampleRate(double sampleRate) override;
    void setParameters(const SynthCoreParams& params) override;
    void noteOn(float freq, float velocity, int midiNote, bool isLegato = false) override;
    void noteOff() override;
    bool isPlaying() const override;
    void setPitchBend(int pitchWheelValue) override;
    void setModulationWheel(int wheelValue) override;
    void setPitchBendRatio(float ratio) override;
    float getSample() override;

    // 生成中の波形の窓 (4.4.0)
    StageSwitch::Mask stageModules() const override { return StageSwitch::present<BeepParams>(); }
    void renderNextBlock(float* outR, float* outL, int startSample, int sampleIdx, bool& isActive) override;

    void renderRange(float* outR, float* outL, int startSample, int count, bool& isActive) override
    {
        synthRenderRange(*this, outR, outL, startSample, count, isActive);
    }
    void setCurveCore(CurveCore* p_curveCore);

    // ユニゾン・ハーモニー用
    // ユニゾン・ハーモニーは SynthCore::m_unison に集約
private:
    double m_sampleRate = 44100.0;
    float m_phase = 0.0f;
    float m_phaseDelta = 0.0f;
    float m_baseFreq = 440.0f;
    float m_pitchBendRatio = 1.0f;
    // MODULATION (FDS / WS / PCE)
    WtModulator m_wtMod;

    // WT PITCH MOD と同じ変調波形を音量へ当てるもの。
    // 速さは搬送波との比なので、ノートの位相増分を覚えておいて渡す。
    WtAmpModulator m_wtAmpMod;
    float m_ampModDelta = 0.0f;

    float m_modWheel = 0.0f;

    float m_currentLevel = 0.0f;
    float m_baseLevel = 0.0f;
    float m_targetLevel = 0.0f;

    // Params
    float m_level = 1.0f;

    AmpAdsrEnv m_adsr;
    FixMode m_fixMode;
    PitchAdsrEnv m_pitchAdsr;
    Opzx7Detune m_detune;

    // 押したときに受け取った周波数 (MUL/DET・FIX を掛ける前)。
    // 鳴らしている最中に MUL/DET・FIX を反映するときは、ここから数え直す。
    float m_keyFreq = 0.0f;
    void updateFrequency();
    Opzx7LfoCore m_lfo;
    SsgSwEnv256 m_ssgSwEnv256;
    SsgSwPEnv256 m_ssgSwPenv256;
    SsgHwEnv m_ssgHwEnv;

    // 音量側と同じ形をピッチへ当てるもの。両方を同時に掛けられる。
    SsgHwPEnv m_ssgHwPEnv;

    bool m_antiAlias = false;

    // タイマの基準クロック(Hz)。0.0 なら分周せず連続値のまま鳴らす
    double m_timerClock = 0.0;

    // ユニゾン・ハーモニー用
    bool m_isMonoMode = false;

private:
    // PARAM ENV / TAP PARAM SEQUENCER で置き換えた値の置き場 (setParameters で使う)
    BeepParams m_modParams;
};
