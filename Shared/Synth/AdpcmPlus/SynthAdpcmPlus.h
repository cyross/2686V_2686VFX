#pragma once

#include "Shared/Generator/Pcm/Helper/GenPcmNoiseReducer.h"
#include <JuceHeader.h>

#include "../../Core/Synth/SynthCoreParams.h"
#include "../../Core/Synth/SynthCore.h"
#include "Shared/Generator/Pcm/Helper/GenPcmShared.h"
#include "Shared/Core/Synth/PcmToneSource.h"
#include "Shared/Core/Synth/SynthInterp.h"
#include "Shared/Effect/Envelope/Amp/Adsr/EnvAmpAdsr.h"
#include "Shared/Effect/Envelope/Pitch/Adsr/EnvPirchAdsr.h"
#include "Shared/Effect/Envelope/Amp/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Envelope/Pitch/SsgSw256/EnvSsgSw256.h"
#include "Shared/Effect/Detune/Opzx7/DetuneOpzx7.h"
#include "Shared/Effect/Lfo/Opzx7/LfoOpzx7.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "Shared/Generator/Fm/Fix/FmFix.h"
#include "Shared/Generator/Noise/Ssg/GenNoiseSsg.h"
#include "Shared/Generator/WtMod/GenWtModulator.h"
#include "Shared/Generator/WtMod/GenWtAmpModulator.h"
#include "Shared/Effect/Envelope/Amp/SsgHw/EnvSsgHw.h"
#include "Shared/Effect/Envelope/Pitch/SsgHw/EnvSsgHw.h"

// --- Core Class ---

class AdpcmPlusCore : public SynthCore
{
public:
    AdpcmPlusCore(): SynthCore(0) {}

    void prepare(double sampleRate) override;
	void setSampleRate(double sampleRate) override;
    void setParameters(const SynthCoreParams& params) override;
    // プロセッサが毎ブロック渡してくる。差すだけで、中身は触らない。
    void setPcmSource(const PcmSharedData* pcm) noexcept { m_pcm = pcm; }
    void noteOn(float freq, float velocity, int midiNote, bool isLegato = false) override;
    void noteOff() override;
    bool isPlaying() const override;
    void setPitchBend(int pitchWheelValue) override;
    void setModulationWheel(int wheelValue) override;
    float getCurrentPan() const;
    void setPitchBendRatio(float ratio) override;
    float getSample() override;

    // 生成中の波形の窓 (4.4.0)
    StageSwitch::Mask stageModules() const override { return StageSwitch::present<AdpcmPlusParams>(); }
    void renderNextBlock(float* outR, float* outL, int startSample, int sampleIdx, bool& isActive) override;

    void renderRange(float* outR, float* outL, int startSample, int count, bool& isActive) override
    {
        synthRenderRange(*this, outR, outL, startSample, count, isActive);
    }
    void setCurveCore(CurveCore* p_curveCore);

    // ユニゾン・ハーモニー用
    // ユニゾン・ハーモニーは SynthCore::m_unison に集約
private:
    double m_sampleRate = 44100.0; // DAW Host Sample Rate

    // Processed ADPCM Data (stored as int16 for playback)
    // 素材と符号化したものはプロセッサが 1 つだけ持ち、ここは指すだけ。
    // 以前はボイスごとに丸ごと複製し、量子化やレートを動かすたびに
    // 全ボイスがオーディオスレッドの上で符号化し直していた。
    const PcmSharedData* m_pcm = nullptr;

    // エンベロープを整えたときの標本化周波数。変わったときだけ整え直す。
    double m_preparedRate = 0.0;
    int m_qualityMode = 6;
    int m_rateIndex = 3;
    int m_interpolationMode = 1;

    // QUALITY のノイズリダクション (再生側)。素材づくり側 (きれいな間引き)
    // はプロセッサが受け持つ。どれも切れていれば素通しになる。
    bool m_nrGate = false;
    float m_nrGateDb = -60.0f;
    int m_nrLpf = 1;
    PcmNoiseReducer m_noiseReducer;
    double m_targetRate = 44100.0;
    float m_currentFrequency = 440.0f;

    double m_position = 0.0;
    float m_pitchRatio = 1.0f;

    // m_position と m_pitchRatio を数えている素材の標本化周波数。鳴らしている
    // 最中に QUALITY で素材が差し替わったら、これとの比で数え直す。
    double m_playRate = 0.0;
    void followBufferRate(double rate);
    int m_rootNote = 60; // Middle C

    // Params
    float m_level = 1.0f;

    // 再生速度。ノートによる速さの変化へ掛ける。
    float m_speed = 1.0f;
    float m_pan = 0.5f;
	float m_panL = 1.0f;
	float m_panR = 1.0f;

    float m_pcmOffset = 0.0f;
    float m_pcmRatio = 1.0f;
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

    AmpAdsrEnv m_adsr;
    PitchAdsrEnv m_pitchAdsr;
    Opzx7Detune m_detune;

    // 押したときに受け取った周波数 (MUL/DET・FIX を掛ける前)。
    // 鳴らしている最中に MUL/DET・FIX を反映するときは、ここから数え直す。
    float m_keyFreq = 0.0f;
    void updateFrequency();
    float m_keyRootFreq = 261.625565f; // 押したときの ROOT の周波数

    // 音色モード (4.5.0)
    bool m_toneMode = false;
    int m_toneFit = 0;

    // 1 周期に使う長さの、再生区間に対する割合 (スライスで 1 未満になる)
    double m_toneCycleFrac = 1.0;

    // 平均値・中央値・ピーク・周期平均・倍音抽出では、区間を 1 周期の表へ作り直して回す。
    // そのあいだ m_position は表の上の位置 (0 〜 PcmToneTable::size) になる。
    // 表は押したときに受け取る
    PcmToneTable::TablePtr m_toneTable;
    bool usesToneTable() const noexcept { return m_toneMode && PcmToneTable::usesTable(m_toneFit); }
    void acquireToneTable(bool isEncodedMode);
    float readToneTable(bool isEncodedMode);

    // 1 秒モード (4.5.0)
    bool m_oneSec = false;
    int m_oneSecLong = 0;
    int m_oneSecShort = 0;

    // 1 秒の素材の上を 1 標本進むあいだに、元の素材を何標本進むか (間引き・拡張で 1 以外)
    double m_oneSecScale = 1.0;
    FixMode m_fixMode;
    Opzx7LfoCore m_lfo;
    SsgNoiseGen m_noiseGen;
    SsgSwEnv256 m_ssgSwEnv256;
    SsgSwPEnv256 m_ssgSwPenv256;
    SsgHwEnv m_ssgHwEnv;

    // 音量側と同じ形をピッチへ当てるもの。両方を同時に掛けられる。
    SsgHwPEnv m_ssgHwPEnv;

    float m_tone = 1.0f;

    // 鍵盤の周波数へ掛ける倍率 (FORM の TONE の VALUE。切っていれば 1)
    float m_toneRatio = 1.0f;
    float m_noiseLevel = 0.0f; // Noise
    float m_noiseFreq = 12000.0f; // Noise Frequency (Hz)
    float m_mix = 0.0f;

    float m_currentLevel = 0.0f;
    float m_baseLevel = 0.0f;

    bool m_isLooping = false;
    bool m_hasFinished = false;
    bool m_isReleased = false;

    float m_phase = 0.0f;
    float m_phaseDelta = 0.0f;
    float m_pitchBendRatio = 1.0f;
    // MODULATION (FDS / WS / PCE)
    WtModulator m_wtMod;

    // WT PITCH MOD と同じ変調波形を音量へ当てるもの。
    // 速さは搬送波との比なので、ノートの位相増分を覚えておいて渡す。
    WtAmpModulator m_wtAmpMod;
    float m_ampModDelta = 0.0f;

    float m_modWheel = 0.0f;


    // ユニゾン・ハーモニー用
    bool m_isMonoMode = false;

private:
    // PARAM ENV / TAP PARAM SEQUENCER で置き換えた値の置き場 (setParameters で使う)
    AdpcmPlusParams m_modParams;
};
