#include "./SynthOpzx7Op.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Core/Synth/PcmOneSec.h"

void Opzx7Operator::prepare(int opIndex, double sampleRate) {
    m_ampAdsr.prepare(opIndex, sampleRate);
    m_pitchAdsr.prepare(opIndex, sampleRate);
    m_ssgSwEnv256.prepare(opIndex, sampleRate);
    m_tlEnv.prepare(opIndex, -1, sampleRate);
    m_ssgSwPenv256.prepare(opIndex, sampleRate);
    m_ssgHwPEnv.prepare(sampleRate);
    m_ssgHwEnv.prepare(sampleRate);
    m_ssgWave.prepare(sampleRate);

    m_lfo.prepare(sampleRate);

    m_ampAdsr.setParamMax(
        CPV::Opzx7Rg::Ar::max,
        CPV::Opzx7Rg::D1r::max,
        CPV::Opzx7Rg::D2r::max,
        CPV::Opzx7Rg::D1l::max,
        CPV::Opzx7Rg::Rr::max,
        CPV::Opzx7Rg::Tl::max
    );
}

void Opzx7Operator::setCurveCore(CurveCore* p_curveCore)
{
    m_ampAdsr.setCurveCore(p_curveCore);
    m_pitchAdsr.setCurveCore(p_curveCore);
    m_ssgSwEnv256.setCurveCore(p_curveCore);
    m_ssgSwPenv256.setCurveCore(p_curveCore);
}

void Opzx7Operator::setSampleRate(double sampleRate) {
	m_sampleRate = sampleRate;
	m_ampAdsr.updateSampleRate(sampleRate);
	m_pitchAdsr.updateSampleRate(sampleRate);
    m_ssgSwEnv256.updateSampleRate(sampleRate);
    m_tlEnv.updateTargetSampleRate(sampleRate);
    m_ssgSwPenv256.updateSampleRate(sampleRate);
    m_ssgHwPEnv.updateSampleRate(sampleRate);
    m_ssgHwEnv.updateSampleRate(sampleRate);
    m_ssgWave.setSampleRate(sampleRate);
}

void Opzx7Operator::setSsgWaveParameters(const FmSsgWaveParams& params)
{
    m_params.ssg = params;
    m_ssgWave.setParameters(params);
}

void Opzx7Operator::setParameters(const Opzx7OpParams& params, float feedback)
{
    m_params = params;
    m_delaySeconds = params.delay;
    m_ssgEgFreq = params.se.freq;
    m_params.waveSelect = params.waveSelect;

    m_ampAdsr.setParameters(params.m_adsrParams);
    m_detune.setParameters(params.detune);
    m_fixMode.setParameters(params.fix);
    m_pitchAdsr.setParameters(params.pitchAdsr);
    m_ssgSwEnv256.setParameters(params.ssgSwEnv256);
    m_tlEnv.setParameters(params.tlEnv);
    m_ssgSwPenv256.setParameters(params.ssgSwPEnv256);
    m_ssgHwPEnv.setParameters(params.ssgHwPEnv);
    m_wtAmpMod.setParameters(params.wtAmpMod);
    m_ssgHwEnv.setParameters(params.ssgHwEnv);
    m_wtMod.setParameters(params.wtMod);
    m_ssgWave.setParameters(params.ssg);
    m_lfo.setParameters(params.lfo);
    m_loopPointEnable = params.lp.enable;
    m_lpCount = params.lp.count;
    m_loopPointStart = std::clamp(params.lp.start, 0.0f, 0.999999f);
    m_loopPointEnd = std::clamp(params.lp.end, m_loopPointStart + 0.000001f, 1.0f);

    m_fbx = feedback;

    // -8.0 ～ 8.0 の実数値に基づく指数的フィードバックスケール計算
    // 従来のベクタ計算 ( 2^(fb - 5.0) ) を pow() を使って直接行う
    float absFb = std::abs(m_fbx);
    float fbs = std::pow(2.0f, absFb - 5.0f);
    // マイナス値の場合は逆相（マイナス）のフィードバックにする
    float sign = (m_fbx >= 0.0f) ? 1.0f : -1.0f;

    // フィードバック量もサイクル単位
    m_fbScale = sign * fbs;
}

void Opzx7Operator::updateFrequency()
{
    const float frequency = m_keyFreq;

    // ========================================================
    // Base Frequency Calculation (PCMのサンプラー挙動対応)
    // ========================================================
    float baseFreq = frequency;

    if (m_params.waveSelect == Opzx7PrValue::pcmIndex && m_pcmBuffer != nullptr && !m_pcmBuffer->empty())
    {
        // オフセットとレシオを考慮した再生区間の計算
        size_t totalSize = m_pcmBuffer->size();
        size_t offsetSamples = (size_t)((m_params.pcm.offset / 1000.0f) * m_hostSampleRate);
        if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;

        size_t remainingSize = totalSize - offsetSamples;
        size_t playSize = (size_t)(remainingSize * m_params.pcm.ratio);
        if (playSize < 1) playSize = 1;

        float originalHz = (float)m_hostSampleRate / (float)playSize;

        // 1 秒モード (4.5.0)。区間を 1 秒の素材にまとめるので、素材の速さでは 1 秒に 1 周
        if (isOneSec()) originalHz = 1.0f;

        m_toneCycleFrac = 1.0;

        if (m_params.pcm.tone) {
            // 音色モード (4.5.0)。再生区間を 1 周期として、ほかの波形と同じく
            // キー (または FIX) の周波数で回す。スライスでは素材の速さのまま
            // 1 周期に入る長さだけを頭から使う
            baseFreq = m_fixMode.noteOn(frequency);

            if (m_params.pcm.toneFit == 1 && baseFreq > 0.0f) {
                const double cycleSize = std::clamp((double)m_hostSampleRate / (double)baseFreq, 1.0, (double)playSize);

                m_toneCycleFrac = cycleSize / (double)playSize;
            }
        }
        else if (m_params.fix.enable) {
            baseFreq = originalHz * m_params.fix.freq;
        }
        else if (m_params.pcm.fixedSpeed) {
            // 等速 (4.5.0)。どのキーでも素材の速さのまま鳴らす。FIX が優先
            baseFreq = originalHz;
        }
        else {
            float rootFreq = 261.625565f;
            float pitchRatio = frequency / rootFreq;
            baseFreq = originalHz * pitchRatio;
        }
    }
    else if (m_params.waveSelect == Opzx7PrValue::ssgIndex)
    {
        // PSG/SSG (4.5.0)。三角波で Key Track を切っているときは、FIX と同じく鍵盤によらず FREQ で鳴らす。
        // FORM の TONE の VALUE を入れていれば、To から決まる倍率を掛ける
        baseFreq = m_ssgWave.usesManualFreq() ? m_ssgWave.manualFreq() : m_fixMode.noteOn(frequency);
        baseFreq *= m_ssgWave.toneRatio();
    }
    else
    {
        baseFreq = m_fixMode.noteOn(frequency);
    }

    // 基本周波数にデチューン成分を加算
    float finalFreq = m_detune.noteOn(baseFreq);

    // PSG/SSG のノイズ (Noise On Note は鳴らす周波数に合わせる)
    m_ssgWave.updateFrequency(finalFreq);

    // 1 サンプルあたり何周進むか (サイクル単位)
    m_phaseDelta = finalFreq / m_sampleRate;
}

// 音色モードで表へ作り直す端折り方の表を受け取る (4.5.0)。区間は calcWaveform と同じく切り出す
void Opzx7Operator::acquireToneTable()
{
    if (!m_params.pcm.tone || !PcmToneTable::usesTable(m_params.pcm.toneFit)) return;

    const std::vector<float>* buffer = m_pcmBuffer;
    const size_t totalSize = buffer != nullptr ? buffer->size() : 0;

    if (totalSize == 0) {
        m_toneTable = PcmToneTable::acquire(m_params.pcm.toneFit, (const float*)nullptr, 0, 0, 0, [](float v) { return v; });
        return;
    }

    size_t offsetSamples = (size_t)((m_params.pcm.offset / 1000.0f) * m_hostSampleRate);

    if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;

    const size_t playSize = std::max<size_t>(1, (size_t)((totalSize - offsetSamples) * m_params.pcm.ratio));

    m_toneTable = PcmToneTable::acquire(m_params.pcm.toneFit, buffer->data(), totalSize, offsetSamples, playSize, [](float v) { return v; });
}

void Opzx7Operator::noteOn(float frequency, float velocity, int noteNumber, bool isLegato)
{
    m_noteNumber = noteNumber;

    // 再生遅延は 1 音ごとに数え直す。押し直せばまた最初から待つ。
    beginDelay();

    // ハードウェアエンベロープは位相を持つだけなので、
    // 押し直したときだけ頭から流し直す。
    if (!isLegato) m_ssgHwPEnv.noteOn();
    if (!isLegato) m_wtAmpMod.reset();
    if (!isLegato) m_ssgHwEnv.noteOn();
    if (!isLegato) m_wtMod.reset();

    // 音色モードの表 (4.5.0) は押したときに受け取る
    if (!isLegato) acquireToneTable();

    // PSG/SSG (4.5.0)。ホールドを数え直し、DUTY / PEAK RATIO ENV を頭から流す
    m_ssgWave.noteOn(isLegato);

    if (!isLegato)
    {
        m_ssgPhase = 0.0;
        m_isReleased = false;
        m_lpCounter = 0;
        m_lpDone = false;

        if (!m_isMonoMode) {
            // ユニゾン・ハーモニー向け対応
            // m_unisonPhaseOffset (0.0~1.0) に 2π を掛けてラジアンにしてから足す！
            m_phase = m_unisonPhaseOffset;

            // 位相が 2π を超えた場合は安全にラップアラウンド（折り返し）させる
            while (m_phase >= 1.0) {
                m_phase -= 1.0;
            }

            m_currentLevel = 0.0f;
        }

        m_lfo.noteOn();
    }

    m_keyFreq = frequency;
    updateFrequency();

    if (!isLegato) {
        if (!m_ampAdsr.isBypass()) {
            m_targetLevel = m_ampAdsr.noteOn(velocity, noteNumber);
        }
        else {
            m_targetLevel = velocity;
        }

        if (m_params.pitchEnvEnable && !m_pitchResetOnLegato) {
            m_pitchAdsr.noteOn();
        }

        if (m_params.ssgEnv256Enable && !m_pitchResetOnLegato) {
            m_ssgSwPenv256.noteOn();
        }

        if (m_params.ssgEnv256Enable) {
            m_ssgSwEnv256.noteOn();
        }

        if (m_params.tlEnvEnable) m_tlEnv.noteOn();
    }

    if (m_params.pitchEnvEnable && m_pitchResetOnLegato) {
        m_pitchAdsr.noteOn();
    }

    if (m_params.ssgPEnv256Enable && m_pitchResetOnLegato) {
        m_ssgSwPenv256.noteOn();
    }

    // KeyScale はピッチ(音程)に依存するため、レガート時も必ず更新する
    if (!m_ampAdsr.isBypass()) {
        m_ampAdsr.updateIncrements(m_noteNumber);
    }
}

void Opzx7Operator::noteOff()
{
    m_isReleased = true;

    if (!m_ampAdsr.isBypass()) {
        m_ampAdsr.noteOff();
    }

	if (m_params.pitchEnvEnable) {
        m_pitchAdsr.noteOff();
    }

    if (m_params.ssgEnv256Enable) {
        m_ssgSwEnv256.noteOff();
    }

    if (m_params.tlEnvEnable) m_tlEnv.noteOff();

    if (m_params.ssgPEnv256Enable) {
        m_ssgSwPenv256.noteOff();
    }

    m_ssgWave.noteOff();
}

void Opzx7Operator::getSample(float& output, float modulator, float feedbackModulator, Opzx7LfoCore& glLfo, const Opzx7GlobalLfoMod& glMod, float modWheel)
{
    // 待っている間は何も出さず、位相も包絡も進めない
    if (tickDelay()) {
        output = 0.0f;

        return;
    }

    bool allAmpBypassed = isAllAmpBypassed();

    if (allAmpBypassed) {
        // すべてのアンプエンベロープがバイパスの時は、完全な矩形波（Gate）動作。
        // リリース状態になったら即座にミュートして終了する。
        if (m_ampAdsr.isRelease() || (m_params.ssgEnv256Enable && m_ssgSwEnv256.isRelease())) {
            m_ampAdsr.bypassedReleasedProcess();
            if (m_params.ssgEnv256Enable) m_ssgSwEnv256.bypassedReleasedProcess();

            if (m_params.pitchEnvEnable) m_pitchAdsr.bypassedReleasedProcess();
            if (m_params.ssgPEnv256Enable) m_ssgSwPenv256.bypassedReleasedProcess();

            output = 0.0f;
            m_fb1 = 0.0f;
            m_fb2 = 0.0f;
            return;
        }
    }
    else if (!isPlaying()) {
        // 有効なエンベロープがあり、かつ全て再生終了（音が減衰しきった）時は、
        // ピッチエンベロープなども状態をクリアして安全に停止させる
        if (m_params.pitchEnvEnable) m_pitchAdsr.bypassedReleasedProcess();
        if (m_params.ssgPEnv256Enable) m_ssgSwPenv256.bypassedReleasedProcess();

        output = 0.0f;
        m_fb1 = 0.0f;
        m_fb2 = 0.0f;
        return;
    }

    float envVal = 1.0f;

    if (!allAmpBypassed) {
        // 1. ADSR処理
        if (!m_ampAdsr.isBypass()) {
            m_currentLevel = m_ampAdsr.updateEnvelopeState(m_currentLevel);
            envVal *= m_currentLevel;
        }
        else {
            if (m_ampAdsr.isRelease()) {
                m_ampAdsr.bypassedReleasedProcess();
            }
            else {
                m_currentLevel = m_ampAdsr.updateEnvelopeState(m_currentLevel);
                envVal *= m_currentLevel;
            }
        }

        // TL ENV。押したときの TL を段の TL に置き換える (AMP ENV が効いているときだけ。
        // バイパスのあいだは TL そのものが効いていない)
        if (m_params.tlEnvEnable && !m_ampAdsr.isBypass()) envVal *= tlEnvGain();

        // 3. SSG Sw Env 11 処理
        if (m_params.ssgEnv256Enable) {
            if (!m_ssgSwEnv256.isBypass()) {
                envVal *= m_ssgSwEnv256.process();
            }
            else if (m_ssgSwEnv256.isRelease()) {
                m_ssgSwEnv256.bypassedReleasedProcess();
            }
        }
    }

    if (m_params.se.eg > 0) {
        int safeWave = std::clamp(m_params.se.eg, 0, 15);

        int cycle = (int)m_ssgPhase;
        double subPos = m_ssgPhase - cycle;
        bool isEven = (cycle % 2 == 0);

        switch (safeWave) {
        case 0:
            // 00: normal
            // 変更無し
            break;
        case 1:
            // 01: 未使用
            // 変更無し
            break;
        case 2:
            // 02: Saw Down
            envVal *= 1.0f - (float)subPos;

            break;
        case 3:
            // 03 未使用
            // 変更無し
            break;
        case 4:
            // 04: Saw Down & Hold
            envVal *= (cycle == 0) ? (1.0f - (float)subPos) : 0.0f;

            break;
        case 5:
            // 05 未使用
            // 変更無し
            break;
        case 6:
            // 06: Triangle
            envVal *= isEven ? (1.0f - (float)subPos) : (float)subPos;

            break;
        case 7:
            // 07 未使用
            // 変更無し
            break;
        case 8:
            // 08: Alt Saw Down & Hold (実機 shape 11: 1回下降して最大値で保持)
            envVal *= (cycle == 0) ? (1.0f - (float)subPos) : 1.0f;

            break;
        case 9:
            // 09: Saw Up
            envVal *= (float)subPos;

            break;
        case 10:
            // 10 未使用
            // 変更無し
            break;
        case 11:
            // 11: Saw Up & Hopd
            envVal *= (cycle == 0) ? (float)subPos : 1.0f;

            break;
        case 12:
            // 12 未使用
            // 変更無し
            break;
        case 13:
            // 13: Triangle & Invert
            envVal *= isEven ? (float)subPos : (1.0f - (float)subPos);

            break;
        case 14:
            // 14 未使用
            // 変更無し
            break;
        case 15:
            // 15: Alt Saw Up & Hold (実機 shape 15: 1回上昇して最小値で保持)
            envVal *= (cycle == 0) ? (float)subPos : 0.0f;

            break;
        }

        m_ssgPhase += (double)m_ssgEgFreq / m_sampleRate;
    }

    // ========================================================
    // 0. ローカル LFO の計算 (波形独立)
    // ========================================================
    m_lfo.getSample();

    // ========================================================
    // 1. Amplitude Modulation (Tremolo) の連続計算
    // ========================================================
    // ① グローバルAM (最大 96dB の減衰)。倍率はコアがサンプルごとに 1 回だけ解いてある (4.5.0)
    float totalAmpMod = glMod.amGain;

    if (m_lfo.am.enable) {
        const float amDb = m_lfo.value.am * m_lfo.am.depthDb;
        if (amDb != 0.0f) totalAmpMod *= std::pow(10.0f, -amDb / 20.0f);
    }

    envVal *= totalAmpMod;

    // ========================================================
    // 2. Pitch Modulation (Vibrato) の連続計算
    // ========================================================
    // オペレーターの LFO の PM が切なら、グローバル PM とモジュレーションホイールだけで決まるので、
    // コアがサンプルごとに 1 回だけ解いた倍率を使う (4.5.0)
    float lfoPitchMod = glMod.pitchRatio;

    if (m_lfo.pm.enable) {
        float currentPitchCent = 0.0f;

        // ① グローバルPM (最大 ±1200 Cent の揺れ幅 = ±1オクターブ)
        if (glLfo.pm.enable) {
            currentPitchCent += glLfo.value.pm * glLfo.pm.depthCent;
        }

        currentPitchCent += m_lfo.value.pm * m_lfo.pm.depthCent;

        // ③ モジュレーションホイール (Global LFO を使用、最大200セント)
        currentPitchCent += glLfo.value.pm * (modWheel * 200.0f);

        // 蓄積した Cent を周波数倍率に変換。0 セントなら 1 倍なので pow を省く
        lfoPitchMod = (currentPitchCent != 0.0f)
            ? std::pow(2.0f, currentPitchCent / 1200.0f)
            : 1.0f;
    }

    // ========================================================
    // 3. 位相と波形の生成
    // ========================================================
    float feedbackPhaseOffset = 0.0f;
    if (m_fbx != 0.0f && feedbackModulator != 0.0f) {
        feedbackPhaseOffset = feedbackModulator * m_fbScale;
    }

	float basePhaseDelta = m_phaseDelta * m_pitchBendRatio * (*m_p_globalPitchRatio) * lfoPitchMod;
    float currentPhaseDelta = m_params.pitchEnvEnable ? m_pitchAdsr.process(basePhaseDelta) : basePhaseDelta;
    currentPhaseDelta = m_params.ssgPEnv256Enable ? m_ssgSwPenv256.process(currentPhaseDelta) : currentPhaseDelta;

    // SSG HW PITCH ENV。切ってあるときは倍率 1.0 が返るので、
    // 位相を進める意味でも毎サンプル通しておく。
    currentPhaseDelta = m_ssgHwPEnv.process(currentPhaseDelta);

    // WT PITCH MOD。速さは搬送波との比なので、素の位相増分を渡す。
    currentPhaseDelta *= m_wtMod.process(m_phaseDelta);

    // PSG/SSG (4.5.0)。2A03 の鳴り方では周波数をタイマーの刻みへ寄せる
    const bool ssgWave = m_params.waveSelect == Opzx7PrValue::ssgIndex;

    if (ssgWave) currentPhaseDelta = m_ssgWave.advance(currentPhaseDelta, m_params.pcm.speed);

    // WT AMP MOD。切ってあるときは MAX がそのまま返る。
    envVal *= m_wtAmpMod.process(m_phaseDelta);

    // SSG HW AMP ENV。切ってあるときは MAX がそのまま返る。
    envVal *= m_ssgHwEnv.process();

    // --------------------------------------------------------
    // PCM波形への過剰な位相変調を抑え、音量低下を防ぐスケーリング
    // --------------------------------------------------------
    // Modulator からの入力 (変調インデックスは実機では通常 4π ではなく 2π〜8πの範囲ですが、
    // ここは既存のシステムに合わせておきます)
    // 変調指数。従来の 4π ラジアンは 2 サイクルに相当する
    float fmModIndex = 2.0f;

    // 音色モードはほかの波形と同じく回すので、抑えない (4.5.0)
    if (m_params.waveSelect == Opzx7PrValue::pcmIndex && !m_params.pcm.tone && m_pcmBuffer != nullptr && !m_pcmBuffer->empty())
    {
        size_t totalSize = m_pcmBuffer->size();
        size_t offsetSamples = (size_t)((m_params.pcm.offset / 1000.0f) * m_hostSampleRate);
        if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;
        size_t remainingSize = totalSize - offsetSamples;
        size_t playSize = (size_t)(remainingSize * m_params.pcm.ratio);
        if (playSize < 1) playSize = 1;

        float originalHz = (float)m_hostSampleRate / (float)playSize;

        // 1 秒モード (4.5.0) では 1 秒に 1 周
        if (isOneSec()) originalHz = 1.0f;

        float scale = originalHz / 261.625565f;
        scale = std::max(scale, 0.005f);
        fmModIndex *= scale;
    }

    // 位相の変調
    double modulatedPhase = m_phase + (modulator * fmModIndex) + feedbackPhaseOffset;

    // エンベロープが「掛かる前」の生の波形を取得。PSG/SSG はノイズなどの状態を持つので別に引く
    float rawWave = ssgWave ? m_ssgWave.sample(modulatedPhase) : calcWaveform(modulatedPhase, m_params.waveSelect);

    // PSG/SSG の音量の曲がり (2A03 の 4bit・More Real SSG の対数の表)
    if (ssgWave) envVal = m_ssgWave.volume(envVal);

    // 最後にエンベロープを掛けて出力とする
    output = rawWave * envVal * m_targetLevel;

    // 実機はエンベロープ適用後の出力をフィードバックに戻すため、
    // 音が減衰するとフィードバックも弱まり、倍音が落ち着いていく
    m_fb2 = m_fb1;
    m_fb1 = output;

    // m_phase の更新とラップアラウンドもラジアンで行う
    m_phase += currentPhaseDelta * m_params.pcm.speed;

    // 音色モード・1 秒モードではループポイントを使わない (4.5.0)
    if (m_params.waveSelect == Opzx7PrValue::pcmIndex && m_loopPointEnable && !m_params.pcm.tone && !isOneSec() && !m_isReleased && !m_lpDone) {
        // ループポイントは 0.0〜1.0 なので、そのままサイクル単位で扱える
        double loopStart = m_loopPointStart;
        double loopEnd = m_loopPointEnd;
        double loopLen = loopEnd - loopStart;

        if (loopLen > 0.0) {
            // ループ終端を超えたら、超えた分をStartに足してループ内に収める
            if (m_phase >= loopEnd) {
                // 決めた回数まで回ったら、折り返さずにその先へ進む
                if (m_lpCount > 0 && ++m_lpCounter >= m_lpCount) {
                    m_lpDone = true;
                }
                else {
                    m_phase = loopStart + std::fmod(m_phase - loopEnd, loopLen);
                }
            }
        }

        while (m_phase < 0.0) m_phase += 1.0;
    }
    else {
        // 通常のオシレータのループ、またはリリース後のPCM再生
        while (m_phase >= 1.0) {
            m_phase -= 1.0;

            // PSG/SSG のホールドは位相が 1 周した回数を数える
            if (ssgWave) m_ssgWave.countCycle();
        }
        while (m_phase < 0.0) m_phase += 1.0;
    }
}

float Opzx7Operator::calcWaveform(double phase, int wave)
{
    // phase はサイクル単位 (1.0 で 1 周)。0.0 ～ 1.0 に丸めてからラジアンへ直す
    float p = (float)((phase - std::floor(phase)) * juce::MathConstants<double>::twoPi);

    // サイン波と正規化位相を計算
    float s = std::sin(p);
    float normPhase = p / (2.0f * juce::MathConstants<float>::pi);

    // =================================================================
    // PCM波形の特別処理 (メンバ変数へのアクセスが必要なため分離)
    // =================================================================
    if (wave == Opzx7PrValue::pcmIndex)
    {
        if (m_pcmBuffer != nullptr && !m_pcmBuffer->empty())
        {
            // OffsetとRatioを適用して切り出す
            size_t totalSize = m_pcmBuffer->size();
            size_t offsetSamples = (size_t)((m_params.pcm.offset / 1000.0f) * m_hostSampleRate);

            if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;

            size_t remainingSize = totalSize - offsetSamples;
            size_t playSize = (size_t)(remainingSize * m_params.pcm.ratio);

            if (playSize < 1) playSize = 1;

            // 音色モードで表へ作り直す端折り方 (4.5.0)。区間から作った 1 周期の表を位相で読む
            if (m_params.pcm.tone && PcmToneTable::usesTable(m_params.pcm.toneFit)) {
                if (m_toneTable == nullptr) acquireToneTable();

                const auto& table = *m_toneTable;
                const float pos = (normPhase - std::floor(normPhase)) * (float)PcmToneTable::size;
                const int i0 = std::min((int)pos, PcmToneTable::size - 1);
                const int i1 = (i0 + 1) % PcmToneTable::size;
                const float tableFrac = pos - (float)i0;

                return table[(size_t)i0] * (1.0f - tableFrac) + table[(size_t)i1] * tableFrac;
            }

            // 音色モード (4.5.0)。スライスでは 1 周期に入る長さだけを使い、ループポイントは使わない
            // 1 秒モード (4.5.0) でもループポイントは使わない
            const bool oneSec = isOneSec();
            const bool loopPoint = m_loopPointEnable && !m_params.pcm.tone && !oneSec;

            if (m_params.pcm.tone) playSize = std::max<size_t>(1, (size_t)((double)playSize * m_toneCycleFrac));

            // --- FM変調による「ループ外への逸脱」を安全にクランプ/ラップアラウンドする ---
            if (loopPoint && !m_isReleased) {
                float loopStartNorm = m_loopPointStart;
                float loopEndNorm = m_loopPointEnd;
                float loopLenNorm = loopEndNorm - loopStartNorm;

                if (loopLenNorm > 0.0f) {
                    if (normPhase >= loopEndNorm) {
                        normPhase = loopStartNorm + std::fmod(normPhase - loopEndNorm, loopLenNorm);
                    }
                    else if (normPhase < loopStartNorm) {
                        normPhase = loopEndNorm - std::fmod(loopStartNorm - normPhase, loopLenNorm);
                    }
                }
            }

            // normPhase (0.0 ~ 1.0) を playSize にマッピングし、offsetを足す
            float floatIndex = (float)offsetSamples + normPhase * (float)playSize;

            // 1 秒モード (4.5.0)。normPhase は 1 秒の素材の上の位置。元の素材の位置へ移す
            PcmOneSec::Fit oneSecFit;

            if (oneSec) {
                const double oneSecond = (double)m_hostSampleRate;

                oneSecFit = PcmOneSec::fit((double)playSize, oneSecond, m_params.pcm.oneSecLong, m_params.pcm.oneSecShort);

                bool silent = false;
                const double pos = PcmOneSec::map(oneSecFit, (double)normPhase * oneSecond, (double)playSize, silent);

                // 無音: 区間の終わりから 1 秒までは鳴らさない
                if (silent) return 0.0f;

                floatIndex = (float)((double)offsetSamples + pos);
            }
            int index1 = (int)floatIndex;

            if (index1 >= totalSize) index1 = totalSize - 1;

            int index2 = index1 + 1;

            // ループ境界を跨ぐ際の線形補間の安全処理
            if (loopPoint && !m_isReleased) {
                size_t loopStartSample = offsetSamples + (size_t)(playSize * m_loopPointStart);
                size_t loopEndSample = offsetSamples + (size_t)(playSize * m_loopPointEnd);

                // ループエンドを跨ぐ補間の場合は、次のサンプルをループスタートから取得する
                if (index2 >= loopEndSample && loopEndSample > loopStartSample) {
                    index2 = loopStartSample;
                }
                if (index2 >= totalSize) index2 = totalSize - 1; // 念のためのバッファ外アクセス防止
            }
            else {
                // ループの終端に達したら、offset位置（先頭）に戻す
                if (index2 >= offsetSamples + playSize || index2 >= totalSize) {
                    index2 = offsetSamples;
                }
            }

            float frac = floatIndex - (float)index1;

            return (*m_pcmBuffer)[index1] * (1.0f - frac) + (*m_pcmBuffer)[index2] * frac;
        }

        return s; // PCMバッファが無い場合はサイン波を返す
    }

    // =================================================================
    // 波形メモリの特別処理 (メンバ変数へのアクセスが必要なため分離)
    // =================================================================
    if (m_params.waveSelect == Opzx7PrValue::wtIndex)
    {
        if (m_wtBuffer != nullptr && !m_wtBuffer->empty())
        {
            size_t totalSize = m_wtBuffer->size();

            // normPhase (0.0 ~ 1.0) を totalSize にマッピング
            float floatIndex = normPhase * (float)totalSize;
            int index1 = (int)floatIndex;

            if (index1 >= totalSize) index1 = totalSize - 1;

            int index2 = index1 + 1;
            if (index2 >= totalSize) index2 = 0; // ループ

            float frac = floatIndex - (float)index1;

            // 線形補間で滑らかに読み取る
            return (*m_wtBuffer)[index1] * (1.0f - frac) + (*m_wtBuffer)[index2] * frac;
        }

        return s; // データが無い場合はサイン波を返す
    }

    // =================================================================
    // 波形メモリの特別処理 (メンバ変数へのアクセスが必要なため分離)
    // =================================================================
    if (m_params.waveSelect == Opzx7PrValue::wt2Index)
    {
        if (m_wt2Buffer != nullptr && !m_wt2Buffer->empty())
        {
            size_t totalSize = m_wt2Buffer->size();

            // normPhase (0.0 ~ 1.0) を totalSize にマッピング
            float floatIndex = normPhase * (float)totalSize;
            int index1 = (int)floatIndex;

            if (index1 >= totalSize) index1 = totalSize - 1;

            int index2 = index1 + 1;
            if (index2 >= totalSize) index2 = 0; // ループ

            float frac = floatIndex - (float)index1;

            // 浮動小数点になっているのでそのまま補間して返す
            return (*m_wt2Buffer)[index1] * (1.0f - frac) + (*m_wt2Buffer)[index2] * frac;
        }

        return s; // データが無い場合はサイン波を返す
    }

    // =================================================================
    // PSG/SSG (4.5.0)。ここでは形だけを返す (プレビュー用)。鳴らすときは getSample が
    // ノイズなどの状態ごと m_ssgWave から引く
    // =================================================================
    if (wave == Opzx7PrValue::ssgIndex) return m_ssgWave.shape(phase);

    // =================================================================
    // ストラテジーによる高速な波形計算
    // =================================================================
    int safeWave = std::clamp(wave, 0, Opzx7PrValue::waveShapes - 1);

    // =================================================================
    // 波形生成用のユーティリティ関数群
    // =================================================================
    auto isOddQuad = [](float phase) {
        return phase < 0.25f || (phase >= 0.5f && phase < 0.75f);
        };

    auto doubleSine = [](float p) {
        return std::sin(p * 2.0f);
        };

    auto halfLevelSign = [](float sine) {
        if (sine > 0.5f) return 0.5f;
        if (sine < -0.5f) return -0.5f;
        return sine;
        };

    auto triangle = [](float phase) {
        float value = phase * 4.0f;
        if (phase < 0.25f) return value;
        if (phase < 0.75f) return 2.0f - value;
        return value - 4.0f;
        };

    auto dsTriangle = [](float phase) {
        float position = phase >= 0.5f ? phase - 0.5f : phase;
        float value = position * 8.0f;
        if (position < 0.125f) return value;
        if (position < 0.375f) return 2.0f - value;
        return value - 4.0f;
        };

    auto diagram = [](float phase) {
        float value = phase * 2.0f;
        if (phase < 0.5f) return value;
        return value - 2.0f;
        };

    auto dsDiagram = [](float phase) {
        float position = phase >= 0.5f ? phase - 0.5f : phase;
        float value = position * 4.0f;
        if (position < 0.25f) return value;
        return value - 2.0f;
        };

    auto absHalfSawUp = [](float phase) {
        float value = phase * 2.0f;
        if (phase < 0.5f) return value;
        return value - 1.0f;
        };

    auto dsAbsHalfSawUp = [](float phase) {
        float position = phase >= 0.5f ? phase - 0.5f : phase;
        float value = position * 4.0f;
        if (position < 0.25f) return value;
        return value - 1.0f;
        };

    auto reverseSign = [](float phase, float nP) {
        float s2 = std::sin(phase + 0.5f * juce::MathConstants<float>::pi);
        if (nP < 0.25f) return 1.0f - s2;
        if (nP < 0.5f) return 1.0f + s2;
        if (nP < 0.75f) return -1.0f - s2;
        return s2 - 1.0f;
        };

    auto doubleReverseSine = [](float phase, float nP) {
        float s2 = std::sin((phase + 0.75f * juce::MathConstants<float>::pi) * 2.0f);
        if (nP < 0.125f) return 1.0f + s2;
        if (nP < 0.25f) return 1.0f - s2;
        if (nP < 0.375f) return s2 - 1.0f;
        return -1.0f - s2;
        };

    // =================================================================
    // 波形ストラテジー配列の定義
    // (引数: ラジアン位相 p, 正規化位相 n, サイン波 s)
    // =================================================================
    float val = 0.0f;
    float sign = 0.0f;
    uint8_t pi = 0;

    switch (safeWave) {
    case 0:
        return s;
    case 1:
        return normPhase < 0.5f ? s : 0.0f;
    case 2:
        return std::abs(s);
    case 3:
        return isOddQuad(normPhase) ? std::abs(s) : 0.0f;
    case 4:
        return normPhase < 0.5f ? doubleSine(p) : 0.0f;
    case 5:
        return normPhase < 0.5f ? std::abs(doubleSine(p)) : 0.0f;
    case 6:
        return normPhase < 0.5f ? 1.0f : -1.0f;
    case 7:
        val = 1.0f - normPhase * 2.0f;
        
        return val * val * val;
    case 8:
        return halfLevelSign(s);
    case 9:
        return normPhase < 0.5f ? halfLevelSign(s) : 0.0f;
    case 10:
        return std::abs(halfLevelSign(s));
    case 11:
        return isOddQuad(normPhase) ? std::abs(halfLevelSign(s)) : 0.0f;
    case 12:
        return normPhase < 0.5f ? std::sin(p * 2.0f) * 0.5f : 0.0f;
    case 13:
        return normPhase < 0.5f ? std::abs(std::sin(p * 2.0f)) * 0.5f : 0.0f;
    case 14:
        return normPhase < 0.5f ? 1.0f : 0.0f;
    case 15:
        return 0.0f; // WT
    case 16:
        return triangle(normPhase);
    case 17:
        return normPhase < 0.5f ? triangle(normPhase) : 0.0f;
    case 18:
        return std::abs(triangle(normPhase));
    case 19:
        return isOddQuad(normPhase) ? std::abs(triangle(normPhase)) : 0.0f;
    case 20:
        return normPhase < 0.5f ? dsTriangle(normPhase) : 0.0f;
    case 21:
        return normPhase < 0.5f ? std::abs(dsTriangle(normPhase)) : 0.0f;
    case 22:
        return isOddQuad(normPhase) ? 1.0f : 0.0f;
    case 23:
        return 0.0f; // WT2
    case 24:
        return diagram(normPhase);
    case 25:
        return normPhase < 0.5f ? diagram(normPhase) : 0.0f;
    case 26:
        return absHalfSawUp(normPhase);
    case 27:
        return isOddQuad(normPhase) ? absHalfSawUp(normPhase) : 0.0f;
    case 28:
        return normPhase < 0.5f ? dsDiagram(normPhase) : 0.0f;
    case 29:
        return normPhase < 0.5f ? dsAbsHalfSawUp(normPhase) : 0.0f;
    case 30:
        return normPhase < 0.25f ? 1.0f : 0.0f;
    case 31:
        return 0.0f; // PCM
    case 32:
        return normPhase < 0.5f ? std::abs(std::sin(p * 2.0f)) : 0.0f;
    case 33:
        sign = (normPhase < 0.5f) ? 1.0f : -1.0f;
        val = 1.0f - std::abs(s);
        val *= val;   // 2 乗
        val *= val;   // 4 乗。pow より速く、値は同じ
        return sign * (1.0f - val);
    case 34:
        return 1.0f - normPhase * 2.0f;
    case 35:
        return normPhase * 2.0f - 1.0f;
    case 36:
        return (1.0f - normPhase * 2.0f) * 0.5f + s * 0.5f;
    case 37:
        return normPhase < 0.25f ? 1.0f : -1.0f;
    case 38:
        return normPhase < 0.125f ? 1.0f : -1.0f;
    case 39:
        return normPhase < 0.0625f ? 1.0f : -1.0f;
    case 40:
        return std::tanh(s * 5.0f);
    case 41:
        val = normPhase - 0.5f;
        return std::exp(-100.0f * val * val) * 2.0f - 1.0f;
    case 42:
        return std::sin(p) + std::sin(p * 3.0f) * 0.5f + std::sin(p * 5.0f) * 0.25f;
    case 43:
        return (1.0f - normPhase * 2.0f) * std::sin(p * 4.0f);
    case 44:
        return (1.0f - normPhase * 2.0f) * std::sin(p * 8.0f);
    case 45:
        val = (normPhase < 0.5f ? (4.0f * normPhase - 1.0f) : (3.0f - 4.0f * normPhase));

        return val * std::sin(p * 3.0f);
    case 46:
        return s * s * s;
    case 47:
        return std::sin(p) * std::sin(p * 2.0f);
    case 48:
        return s + 0.5f * std::sin(p * 2.0f) + 0.25f * std::sin(p * 4.0f);
    case 49:
        return s * std::cos(p * 2.5f);
    case 50:
        return std::sin(p) * std::sin(p * 1.414f);
    case 51:
        return std::sin(p) * std::cos(p * 0.5f);
    case 52:
        return std::sin(p * 13.0f) * std::cos(p * 7.0f) * std::sin(p * 2.0f);
    case 53:
        return (1.0f - std::cos(p)) * std::sin(p * 5.0f) * 0.5f;
    case 54:
        return (1.0f - std::cos(p)) * std::sin(p * 9.0f) * 0.5f;
    case 55:
        return std::round(s * 2.0f) / 2.0f;
    case 56:
        return std::round(s * 4.0f) / 4.0f;
    case 57:
        val = s * 1.5f;

        if (val > 1.0f) return 2.0f - val;
        if (val < -1.0f) return -2.0f - val;

        return val;
    case 58:
        val = s * 2.5f;

        return std::sin(val * juce::MathConstants<float>::halfPi);
    case 59:
        pi = (uint8_t)(normPhase * 255.0f);
        pi = pi ^ (pi >> 1);
        
        return ((float)pi / 255.0f) * 2.0f - 1.0f;
    case 60:
        pi = (uint8_t)(normPhase * 255.0f);
        pi = pi & (pi << 1);

        return ((float)pi / 255.0f) * 2.0f - 1.0f;
    case 61:
        return std::sin(p + 1.0f * std::sin(p));
    case 62:
        return std::sin(p + 2.0f * std::sin(p));
    case 63:
        return reverseSign(p, normPhase);
    case 64:
        return normPhase < 0.5f ? s : 0.0f;
    case 65:
        return normPhase < 0.5f ? reverseSign(p, normPhase) : 0.0f;
    case 66:
        return normPhase < 0.5f ? doubleSine(p) : 0.0f;
    case 67:
        return normPhase < 0.5f ? doubleReverseSine(p, normPhase) : 0.0f;
    case 68:
        return normPhase < 0.5f ? std::abs(doubleSine(p)) : 0.0f;
    case 69:
        return normPhase < 0.5f ? std::abs(doubleReverseSine(p, normPhase)) : 0.0f;
    case 70:
        val = triangle(normPhase);
        
        return val * val * val;
    case 71:
        val = triangle(normPhase);
        sign = (val >= 0.0f) ? 1.0f : -1.0f;
        val = std::abs(val);

        return sign * (1.0f - std::sqrt(std::max(0.0f, 1.0f - val * val)));
    case 72:
        val = std::fmod(normPhase * 2.0f, 1.0f);
        sign = (normPhase < 0.5f) ? 1.0f : -1.0f;

        return sign * std::exp(-val * 8.0f);
    default:
        return s;
    }
}

// TL ENV の倍率。押したときに TL で下げた量 (tlDb) を、段の TL の量へ置き換える。
// 段は常に KEEP なので値は段の頭でしか変わらない。同じあいだは作り直さない。
float Opzx7Operator::tlEnvGain()
{
    // 段の値は 0〜1 (4.3.0 の PARAM ENV)。TL のレジスタ値へ戻す
    const float value = std::round(m_tlEnv.process() * m_params.tlEnvMax);
    const float baseDb = m_ampAdsr.tlDb();

    if (value != m_tlEnvValue || baseDb != m_tlEnvBaseDb) {
        m_tlEnvValue = value;
        m_tlEnvBaseDb = baseDb;
        m_tlEnvGain = std::pow(10.0f, -(value * 0.75f - baseDb) / 20.0f);
    }

    return m_tlEnvGain;
}
