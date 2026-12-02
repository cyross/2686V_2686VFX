#include <vector>
#include "Shared/Core/Synth/SsgRegister.h"
#include <cmath>
#include <array>

#include "./SynthAdpcmPlus.h"

#include "Shared/Core/Synth/SynthHelpers.h"
#include "Shared/Generator/Pcm/Adpcm/GenAdpcm.h"
#include "Shared/Generator/Pcm/Dpcm/GenDpcm.h"
#include "Shared/Generator/Pcm/Helper/GenPcmHelper.h"
#include "Shared/Core/Synth/PcmOneSec.h"

void AdpcmPlusCore::prepare(double sampleRate)
{
    m_sampleRate = sampleRate;

    m_phase = 0.0;

    m_adsr.prepare(m_sampleRate);
    m_pitchAdsr.prepare(0, m_sampleRate);
    m_ssgSwEnv256.prepare(0, m_sampleRate);
    m_ssgSwPenv256.prepare(0, m_sampleRate);
    m_noiseGen.prepare(m_sampleRate);
    m_lfo.prepare(m_sampleRate);
    m_ssgHwEnv.prepare(m_sampleRate);
    m_ssgHwPEnv.prepare(m_sampleRate);

    m_phaseDelta = m_currentFrequency / m_sampleRate;

    m_targetRate = getTargetRate(m_rateIndex);
}

void AdpcmPlusCore::setCurveCore(CurveCore* p_curveCore)
{
    m_adsr.setCurveCore(p_curveCore);
    m_pitchAdsr.setCurveCore(p_curveCore);
    m_ssgSwEnv256.setCurveCore(p_curveCore);
    m_ssgSwPenv256.setCurveCore(p_curveCore);
}

void AdpcmPlusCore::setSampleRate(double sampleRate)
{
	m_sampleRate = sampleRate;
	m_adsr.updateSampleRate(m_sampleRate);
	m_pitchAdsr.updateSampleRate(m_sampleRate);
    m_ssgSwEnv256.updateSampleRate(m_sampleRate);
    m_ssgSwPenv256.updateSampleRate(m_sampleRate);
    m_noiseGen.updateTargetRate(m_sampleRate);
    m_lfo.updateTargetSampleRate(m_sampleRate);
    m_ssgHwEnv.updateSampleRate(m_sampleRate);
    m_ssgHwPEnv.updateSampleRate(m_sampleRate);

    m_phaseDelta = m_currentFrequency / m_sampleRate;
}

void AdpcmPlusCore::setParameters(const SynthCoreParams& params)
{
    // PARAM ENV / TAP PARAM SEQUENCER で置き換えた値 (置き換えが無ければ params.adpcmPlus そのもの)
    const auto& chipParams = paramModResolve(params, params.adpcmPlus, m_modParams);

    m_level = chipParams.level;
    m_delaySeconds = chipParams.delay;
    m_pan = chipParams.pan;
    m_tone = chipParams.tn.tone;
    m_toneRatio = chipParams.tn.toneRatio;
    m_mix = chipParams.tn.mix;

	if (m_pan == 0.5f) {
		m_panL = 1.0f;
		m_panR = 1.0f;
	}
	else {
		m_panL = (float)((1 - m_pan) * 2);
		m_panR = (float)((m_pan) * 2);
	}

    m_pcmOffset = chipParams.pcm.offset;
    m_pcmRatio = chipParams.pcm.ratio;
    m_speed = chipParams.pcm.speed;
    m_toneMode = chipParams.pcm.tone;
    m_toneFit = chipParams.pcm.toneFit;
    m_oneSec = chipParams.pcm.oneSec;
    m_oneSecLong = chipParams.pcm.oneSecLong;
    m_oneSecShort = chipParams.pcm.oneSecShort;
    m_loopPointEnable = chipParams.lp.enable;
    m_lpCount = chipParams.lp.count;
    m_loopPointStart = std::clamp(chipParams.lp.start, 0.0f, 0.999999f);
    m_loopPointEnd = std::clamp(chipParams.lp.end, m_loopPointStart + 0.000001f, 1.0f);

    m_fixMode.setParameters(chipParams.fix);

    bool newLoopState = chipParams.loop;
    if (m_isLooping != newLoopState) {
        m_isLooping = newLoopState;
        if (m_isLooping) m_hasFinished = false;
    }

    // ユニゾン・ハーモニー用
    m_isMonoMode = params.monoMode;

    m_pitchResetOnLegato = params.pitchResetOnLegato;

    m_adsr.setParameters(chipParams.adsr);
    m_pitchAdsr.setParameters(chipParams.pitchAdsr);
    m_ssgSwEnv256.setParameters(chipParams.ssgSwEnv256);
    m_ssgSwPenv256.setParameters(chipParams.ssgSwPEnv256);
    m_detune.setParameters(chipParams.detune);
    m_lfo.setParameters(chipParams.lfo);
    m_noiseGen.setParameters({ .level = chipParams.tn.noiseLevel, .noiseOnNote = false, .baseFreq = chipParams.tn.noiseFreq });
    m_ssgHwEnv.setParameters(chipParams.ssgHwEnv);
    m_ssgHwPEnv.setParameters(chipParams.ssgHwPEnv);
    m_wtMod.setParameters(chipParams.wtMod);
    m_wtAmpMod.setParameters(chipParams.wtAmpMod);

    m_rootNote = chipParams.rootNote;

    m_qualityMode = chipParams.quality.mode;

    if (m_rateIndex != chipParams.quality.rate) {
        m_rateIndex = chipParams.quality.rate;
        m_targetRate = getTargetRate(m_rateIndex);
    }

    m_interpolationMode = chipParams.quality.interp;

    m_nrGate = chipParams.quality.nrGate;
    m_nrGateDb = chipParams.quality.nrGateDb;
    m_nrLpf = chipParams.quality.nrLpf;

    // 符号化はプロセッサがメッセージスレッドで行い、出来たものを差してくる。
    // ここでは受け取った標本化周波数にエンベロープを合わせるだけ。
    // VOICE を置き換えていれば、そのスロットの素材を鳴らす
    const auto* slotSource = chipParams.sources[(size_t)std::clamp(chipParams.slot, 0, Global::AdpcmPlus::slots - 1)];

    m_pcm = slotSource != nullptr ? slotSource : chipParams.source;

    const double rate = (m_pcm != nullptr) ? m_pcm->encodedRate : 16000.0;

    if (rate != m_preparedRate) {
        m_preparedRate = rate;

        m_adsr.prepare(rate);
        m_pitchAdsr.prepare(0, rate);
        m_ssgSwEnv256.prepare(0, rate);
        m_ssgSwPenv256.prepare(0, rate);
        m_noiseGen.prepare(rate);
    }

    // MUL/DET・FIX を鳴らしている最中にも反映する (SETTINGS)
    if ((params.liveDetune || m_paramModLive) && m_keyFreq > 0.0f && isPlaying()) updateFrequency();
}

// Set sample data from external source

// 読む素材の標本化周波数が変わったら、再生位置と進む量をそれに合わせて
// 数え直す。どちらも素材の標本で数えているため。
void AdpcmPlusCore::followBufferRate(double rate)
{
    if (rate <= 0.0) return;

    // 音色モードの表を回しているあいだは、位置も進む量も表の上で数えるので直さない
    if (m_playRate > 0.0 && rate != m_playRate && !usesToneTable()) {
        const double scale = rate / m_playRate;

        m_position *= scale;
        m_pitchRatio = (float)(m_pitchRatio * scale);

        // 高域カットの上端も進む量で決まる
        m_noiseReducer.setup(m_sampleRate, (float)(m_pitchRatio * m_oneSecScale), m_nrGate, m_nrGateDb, m_nrLpf);
    }

    m_playRate = rate;
}

// 音色モードの表を受け取る (4.5.0)。表は P.OFFSET・P.RATIO で切り出した区間から作る
void AdpcmPlusCore::acquireToneTable(bool isEncodedMode)
{
    if (m_pcm == nullptr) return;

    const double rate = isEncodedMode ? m_pcm->encodedRate : m_pcm->sourceRate;
    const size_t total = isEncodedMode ? m_pcm->encoded.size() : m_pcm->raw.size();

    if (total == 0) return;

    const size_t start = std::min((size_t)std::max(0.0, (m_pcmOffset / 1000.0) * rate), total - 1);
    const size_t length = (size_t)std::max(1.0, (double)(total - start) * m_pcmRatio);

    m_toneTable = isEncodedMode
        ? PcmToneTable::acquire(m_toneFit, m_pcm->encoded.data(), total, start, length, [](int16_t v) { return v / 32768.0f; })
        : PcmToneTable::acquire(m_toneFit, m_pcm->raw.data(), total, start, length, [](float v) { return v; });
}

// 音色モードの表を読む (4.5.0)。補間は INTERP のとおり
float AdpcmPlusCore::readToneTable(bool isEncodedMode)
{
    // 押したときにまだ素材が無かった (レガートで音色モードに入ったなど)
    if (m_toneTable == nullptr) acquireToneTable(isEncodedMode);
    if (m_toneTable == nullptr) return 0.0f;

    const std::vector<float>& table = *m_toneTable;
    const double n = (double)PcmToneTable::size;

    m_position = std::fmod(m_position, n);

    if (m_position < 0.0) m_position += n;

    const int i0 = (int)m_position;
    const auto at = [&table](int i) { return table[(size_t)((i + PcmToneTable::size) % PcmToneTable::size)]; };

    float output = SynthInterp::process(m_interpolationMode, at(i0 - 1), at(i0), at(i0 + 1), at(i0 + 2), (float)(m_position - i0));

    // Raw/BitCrusher のビットリダクションは、素材をそのまま読むときと同じく掛ける
    if (!isEncodedMode) output = GenPcmHelper::bitReduction(output, m_qualityMode);

    return output;
}

// MUL/DET・FIX から周波数を決める
void AdpcmPlusCore::updateFrequency()
{
    m_currentFrequency = m_detune.noteOn(m_fixMode.noteOn(m_keyFreq));
    m_noiseGen.updateFrequency(m_currentFrequency);
    m_noiseGen.updateDelta();
    m_phaseDelta = m_currentFrequency / m_sampleRate;

    // 素材を読む速さ。ホストのレートとの比も掛ける (m_playRate は
    // いま読んでいる素材の標本化周波数)。
    m_pitchRatio = (float)((m_currentFrequency / m_keyRootFreq) * (m_playRate / m_sampleRate));

    // 音色モード (4.5.0)。再生区間を 1 周期として、1 秒に周波数の回数だけ回す。
    // 間引きは区間全体を 1 周期へ縮め (速さを変えるのと同じ)、スライスは素材の
    // 速さのまま 1 周期に入る長さだけを頭から使う。区間が 1 周期より短ければ
    // どちらも引き伸ばす。
    m_toneCycleFrac = 1.0;

    // 表へ作り直す端折り方では、表を 1 秒に周波数の回数だけ回す
    if (usesToneTable()) {
        if (m_currentFrequency > 0.0f) m_pitchRatio = (float)(PcmToneTable::size * m_currentFrequency / m_sampleRate);
    }
    else if (m_toneMode && m_pcm != nullptr && m_currentFrequency > 0.0f && m_playRate > 0.0) {
        const bool encoded = GenPcmHelper::isEncodedMode(m_qualityMode);
        const double totalSize = (double)(encoded ? m_pcm->encoded.size() : m_pcm->raw.size());

        if (totalSize > 0.0) {
            double offsetSamples = (m_pcmOffset / 1000.0) * m_playRate;

            if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;

            const double playSize = std::max(1.0, (totalSize - offsetSamples) * m_pcmRatio);

            double cycleSize = playSize;

            if (m_toneFit == 1) cycleSize = std::min(playSize, m_playRate / m_currentFrequency);

            cycleSize = std::max(1.0, cycleSize);

            m_toneCycleFrac = cycleSize / playSize;
            m_pitchRatio = (float)(cycleSize * m_currentFrequency / m_sampleRate);
        }
    }

    // 1 秒モード (4.5.0)。間引き・拡張では、素材を読む量がまとめた分だけ増え・減る。
    // 音色モードが優先
    m_oneSecScale = 1.0;

    if (m_oneSec && !m_toneMode && m_pcm != nullptr && m_playRate > 0.0) {
        const bool encoded = GenPcmHelper::isEncodedMode(m_qualityMode);
        const double totalSize = (double)(encoded ? m_pcm->encoded.size() : m_pcm->raw.size());

        if (totalSize > 0.0) {
            double offsetSamples = (m_pcmOffset / 1000.0) * m_playRate;

            if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;

            const double playSize = std::max(1.0, (totalSize - offsetSamples) * m_pcmRatio);

            m_oneSecScale = PcmOneSec::fit(playSize, m_playRate, m_oneSecLong, m_oneSecShort).scale;
        }
    }

    // QUALITY のノイズリダクション (再生側)。高域カットの上端は、素材が
    // 出力の 1 標本あたりに進む量 (m_pitchRatio。1 秒モードではまとめた分も) で決まる。
    m_noiseReducer.setup(m_sampleRate, (float)(m_pitchRatio * m_oneSecScale), m_nrGate, m_nrGateDb, m_nrLpf);
}

void AdpcmPlusCore::noteOn(float freq, float velocity, int midiNote, bool isLegato)
{
    // =====================================================================
    // 1. ベロシティとベースレベルの更新 (非レガート時のみ)
    // =====================================================================
    if (!isLegato) {
        m_baseLevel = std::max(0.01f, velocity);
    }

    // =====================================================================
    // 2. ピッチ・周波数の計算 (レガート時も音程は変わるため毎回実行)
    // =====================================================================
    float rootFreq = (float)juce::MidiMessage::getMidiNoteInHertz(m_rootNote);

    // 素材がまだ差さっていなければ何もしない。読み込み前や、
    // 音源が ADPCM でないときはプロセッサが渡してこない。
    if (m_pcm == nullptr) return;

    // ADPCMモードとDPCMモードを共通で「エンコードバッファ使用モード」として判定
    bool isEncodedMode = GenPcmHelper::isEncodedMode(m_qualityMode);
    double currentBufferRate = isEncodedMode ? m_pcm->encodedRate : m_pcm->sourceRate;

    // レガートでは再生位置を引き継ぐので、素材が差し替わっていれば先に数え直す
    followBufferRate(currentBufferRate);
    float finalFreq = m_unison.applyDetune(freq);

    m_keyFreq = finalFreq;
    m_keyRootFreq = rootFreq;
    updateFrequency();

    if (!isLegato) m_noiseReducer.reset();

    // =====================================================================
    // 3. 発音の初期化 (非レガート・新規発音時のみ実行)
    // =====================================================================
    if (!isLegato) {
        // 再生位置を先頭(オフセット位置)に戻す
        m_position = (m_pcmOffset / 1000.0) * currentBufferRate;

        // 音色モードの表は押したときに受け取り、頭から回す
        if (usesToneTable()) {
            acquireToneTable(isEncodedMode);
            m_position = 0.0;
        }
        m_hasFinished = false;
        m_isReleased = false;
        m_lpCounter = 0;
        m_lpDone = false;
        m_phase = (m_unison.getPhaseOffset() * juce::MathConstants<float>::twoPi);

        // 位相が 2π を超えた場合は安全にラップアラウンド（折り返し）させる
        while (m_phase >= juce::MathConstants<float>::twoPi) {
            m_phase -= juce::MathConstants<float>::twoPi;
        }

        // エンベロープの再トリガー
        m_currentLevel = m_adsr.noteOn();

        if (!m_pitchAdsr.isBypass() && !m_pitchResetOnLegato) {
            m_pitchAdsr.noteOn();
        }

        if (!m_ssgSwEnv256.isBypass()) {
            m_ssgSwEnv256.noteOn();
        }

        if (!m_ssgSwPenv256.isBypass()) {
            m_ssgSwPenv256.noteOn();
        }

        m_lfo.noteOn();
        m_ssgHwEnv.noteOn();
        m_ssgHwPEnv.noteOn();
    }

    if (!m_pitchAdsr.isBypass() && m_pitchResetOnLegato) {
        m_pitchAdsr.noteOn();
    }

    if (!m_ssgSwPenv256.isBypass() && m_pitchResetOnLegato) {
        m_ssgSwPenv256.noteOn();
    }
}

void AdpcmPlusCore::noteOff()
{
    m_isReleased = true;

    m_adsr.noteOff();

    if (!m_pitchAdsr.isBypass()) {
        m_pitchAdsr.noteOff();
    }

    if (!m_ssgSwEnv256.isBypass()) {
        m_ssgSwEnv256.noteOff();
    }

    if (!m_ssgSwPenv256.isBypass()) {
        m_ssgSwPenv256.noteOff();
    }
}

bool AdpcmPlusCore::isPlaying() const
{
    return m_adsr.isPlaying() || m_ssgSwEnv256.isPlaying();
}

// ピッチベンド (0 - 16383, Center=8192)
void AdpcmPlusCore::setPitchBend(int pitchWheelValue)
{
    // 範囲を -1.0 ～ 1.0 に正規化
    float norm = (float)(pitchWheelValue - 8192) / 8192.0f;

    // 半音単位のレンジ (例: +/- 2半音)
    float semitones = 2.0f;

    // 比率計算: 2^(semitones / 12)
    // norm * semitones で変化量を決定
    float ratio = std::pow(2.0f, (norm * semitones) / 12.0f);

    setPitchBendRatio(ratio);
}

// モジュレーションホイール (0 - 127)
void AdpcmPlusCore::setModulationWheel(int wheelValue)
{
    // 0.0 ～ 1.0 に正規化
    m_modWheel = (float)wheelValue / 127.0f;

    m_wtMod.setModWheel(m_modWheel);
}

float AdpcmPlusCore::getCurrentPan() const
{
    return m_pan;
}

void AdpcmPlusCore::setPitchBendRatio(float ratio)
{
    m_pitchBendRatio = ratio;
}

float AdpcmPlusCore::getSample()
{
    // 素材がまだ差さっていなければ鳴らすものがない。
    if (m_pcm == nullptr) return 0.0f;

    // すべてのアンプエンベロープがバイパスされているかどうかを判定
    bool isAllAmpBypassed = m_adsr.isBypass() && m_ssgSwEnv256.isBypass();

    if (isAllAmpBypassed) {
        // 全てのアンプエンベロープがバイパスの時は、完全な矩形波（Gate）動作
        // どれかが Release 状態（noteOffが呼ばれた直後）なら、即座に音を消す
        if (m_adsr.isRelease() || m_ssgSwEnv256.isRelease()) {
            m_adsr.bypassedReleasedProcess();
            m_ssgSwEnv256.bypassedReleasedProcess();
            m_pitchAdsr.bypassedReleasedProcess();
            m_ssgSwPenv256.bypassedReleasedProcess();
            return 0.0f;
        }
    }
    else if (!isPlaying()) {
        // いずれかのアンプエンベロープが有効で、全ての再生が終了（音が減衰しきった）時
        // ピッチエンベロープも強制終了させる（次のノートオンでピッチが変になるのを防ぐ）
        m_pitchAdsr.bypassedReleasedProcess();
        m_ssgSwPenv256.bypassedReleasedProcess();
        return 0.0f;
    }

    float finalEnv = 1.0f;

    if (!isAllAmpBypassed) {
        // 1. ADSR処理
        if (!m_adsr.isBypass()) {
            m_currentLevel = m_adsr.process(m_currentLevel);
            finalEnv *= m_currentLevel;
        }
        else {
            if (m_adsr.isRelease()) {
                m_adsr.bypassedReleasedProcess();
            }
            else {
                m_currentLevel = m_adsr.process(m_currentLevel);
                finalEnv *= m_currentLevel;
            }
        }

        // 3. SSG Sw Env 11 処理
        if (!m_ssgSwEnv256.isBypass()) {
            finalEnv *= m_ssgSwEnv256.process();
        }
        else {
            if (m_ssgSwEnv256.isRelease()) m_ssgSwEnv256.bypassedReleasedProcess();
        }
    }

    float output = 0.0f;
    bool isEncodedMode = GenPcmHelper::isEncodedMode(m_qualityMode);
    double currentBufferRate = m_sampleRate;

    // 鳴らしている最中に QUALITY を変えると、読む素材 (符号化したもの / 元の
    // もの) や、その標本化周波数が差し替わる。3.6.1 までは発音時の数え方の
    // ままだったので、その音が終わるまで高さがずれていた。
    followBufferRate(isEncodedMode ? m_pcm->encodedRate : m_pcm->sourceRate);

    // ノイズを出すために、バッファが空でも最後まで通す
    // 音色モードで表へ作り直す端折り方 (4.5.0)。素材の代わりに表を読む
    if (usesToneTable() && !(isEncodedMode ? m_pcm->encoded.empty() : m_pcm->raw.empty())) {
        output = readToneTable(isEncodedMode);
    }
    else if (isEncodedMode && !m_pcm->encoded.empty()) {
        if (m_hasFinished) return 0.0f;

        size_t totalSize = m_pcm->encoded.size();

        currentBufferRate = m_pcm->encodedRate;

        // 終端位置の計算
        double offsetSamples = (m_pcmOffset / 1000.0) * currentBufferRate;

        if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;

        double remainingSize = totalSize - offsetSamples;
        double playSize = remainingSize * m_pcmRatio;

        if (playSize < 1.0) playSize = 1.0;

        // 音色モード (4.5.0)。スライスでは 1 周期に入る長さだけを頭から使う
        if (m_toneMode) playSize = std::max(1.0, playSize * m_toneCycleFrac);

        // 1 秒モード (4.5.0)。区間を 1 秒の素材にまとめ、その上を進む。
        // 終わり・ループはこの 1 秒で数え、ループポイントは使わない。音色モードが優先
        const bool oneSec = m_oneSec && !m_toneMode;
        const double regionSize = playSize;
        const PcmOneSec::Fit oneSecFit = PcmOneSec::fit(regionSize, currentBufferRate, m_oneSecLong, m_oneSecShort);

        if (oneSec) playSize = std::max(1.0, currentBufferRate);

        double endPosition = offsetSamples + playSize;
        double loopStartPos = offsetSamples + playSize * m_loopPointStart;
        double loopEndPos = offsetSamples + playSize * m_loopPointEnd;

        // =========================================================
        // ループ・終了判定
        // =========================================================
        if (m_loopPointEnable && !m_toneMode && !oneSec) {
            if (!m_isReleased && !m_lpDone) {
                // リリース前：ループポイント間をループ
                if (m_position >= loopEndPos) {
                    // 決めた回数まで回ったら、折り返さずにその先へ進む
                    if (m_lpCount > 0 && ++m_lpCounter >= m_lpCount) {
                        m_lpDone = true;
                    }
                    else {
                        double loopLength = loopEndPos - loopStartPos;
                        if (loopLength > 0.0) {
                            m_position = loopStartPos + std::fmod(m_position - loopEndPos, loopLength);
                        }
                    }
                }
            }
            else {
                // リリース後：最後まで再生
                if (m_position >= endPosition) {
                    if (m_isLooping || m_toneMode) {
                        m_position = offsetSamples + std::fmod(m_position - endPosition, playSize);
                    }
                    else {
                        m_hasFinished = true;
                        return 0.0f;
                    }
                }
            }
        }
        else {
            // 従来の処理
            if (m_position >= endPosition) {
                if (m_isLooping || m_toneMode) {
                    m_position = offsetSamples + std::fmod(m_position - endPosition, playSize);
                }
                else {
                    m_hasFinished = true;
                    return 0.0f;
                }
            }
        }

        // =========================================================
        // 補間用の4点インデックス (過去1、現在、未来2) を計算
        // =========================================================
        // 1 秒モードでは、1 秒の素材の上の位置を元の素材の位置へ移して読む
        bool oneSecSilent = false;
        const double readPos = oneSec
            ? offsetSamples + PcmOneSec::map(oneSecFit, m_position - offsetSamples, regionSize, oneSecSilent)
            : m_position;
        const bool wrapRead = oneSec ? oneSecFit.repeat : (m_isLooping || m_toneMode);
        const double readEnd = oneSec ? offsetSamples + regionSize : endPosition;
        const double readSize = oneSec ? regionSize : playSize;

        int idx_0 = (int)readPos;
        int idx_1 = idx_0 + 1;
        int idx_2 = idx_0 + 2;
        int idx_m1 = idx_0 - 1;

        // ループ端の処理 (はみ出した場合はループ先頭/末尾に戻すか、クランプする)
        if (wrapRead) {
            if (idx_m1 < (int)offsetSamples) idx_m1 += (int)readSize;
            if (idx_1 >= (int)readEnd) idx_1 -= (int)readSize;
            if (idx_2 >= (int)readEnd) idx_2 -= (int)readSize;
        }
        else {
            if (idx_m1 < 0) idx_m1 = 0;
            if (idx_1 >= (int)totalSize) idx_1 = idx_0;
            if (idx_2 >= (int)totalSize) idx_2 = idx_1;
        }

        // 最終的な安全策 (バッファ外アクセス防止)
        idx_m1 = std::clamp(idx_m1, 0, (int)totalSize - 1);
        idx_0 = std::clamp(idx_0, 0, (int)totalSize - 1);
        idx_1 = std::clamp(idx_1, 0, (int)totalSize - 1);
        idx_2 = std::clamp(idx_2, 0, (int)totalSize - 1);

        // =========================================================
        // バッファから4点の値を取得 (-1.0f 〜 1.0f)
        // =========================================================
        float s_m1, s_0, s_1, s_2;

        // エンコードバッファ (int16_t) から読み込み、正規化
        s_m1 = m_pcm->encoded[idx_m1] / 32768.0f;
        s_0 = m_pcm->encoded[idx_0] / 32768.0f;
        s_1 = m_pcm->encoded[idx_1] / 32768.0f;
        s_2 = m_pcm->encoded[idx_2] / 32768.0f;

        // =========================================================
        // 補間処理 (Interpolation)
        // =========================================================
        float frac = (float)(readPos - idx_0);

        switch (m_interpolationMode) {
        case 0: // 0: Nearest (補間なし・エイリアスノイズが出るオールドスクール)
            output = (frac < 0.5f) ? s_0 : s_1;
            break;
        case 1: // 1: Linear (線形補間・現在の標準)
            output = s_0 * (1.0f - frac) + s_1 * frac;
            break;
        case 2: // 2: Gaussian/Cubic (SFC風の丸みのある補間)
        {
            // 3次エルミートスプライン近似による滑らかなカーブ生成
            float c0 = s_0;
            float c1 = 0.5f * (s_1 - s_m1);
            float c2 = s_m1 - 2.5f * s_0 + 2.0f * s_1 - 0.5f * s_2;
            float c3 = 0.5f * (s_2 - s_m1) + 1.5f * (s_0 - s_1);
            output = ((c3 * frac + c2) * frac + c1) * frac + c0;
            break;
        }
        case 3: // 3: Zero-Order Hold (最も粗いLo-Fiサンプラー風)
            output = s_0;
            break;
        case 4: // 4: Cosine (LinearとCubicの中間的な滑らかさ)
        {
            float mu2 = (1.0f - std::cos(frac * juce::MathConstants<float>::pi)) / 2.0f;
            output = s_0 * (1.0f - mu2) + s_1 * mu2;
            break;
        }
        case 5: // 5: B-Spline (強烈なローパス効果・SFCのこもり感を強調)
        {
            float c0 = (s_m1 + 4.0f * s_0 + s_1) / 6.0f;
            float c1 = (s_1 - s_m1) / 2.0f;
            float c2 = (s_m1 - 2.0f * s_0 + s_1) / 2.0f;
            float c3 = (s_2 - 3.0f * s_1 + 3.0f * s_0 - s_m1) / 6.0f;
            output = ((c3 * frac + c2) * frac + c1) * frac + c0;
            break;
        }
        case 6: // 6: Lagrange (4点補間、Cubicとは異なる倍音特性)
        {
            float l_m1 = -frac * (frac - 1.0f) * (frac - 2.0f) / 6.0f;
            float l_0 = (frac + 1.0f) * (frac - 1.0f) * (frac - 2.0f) / 2.0f;
            float l_1 = -(frac + 1.0f) * frac * (frac - 2.0f) / 2.0f;
            float l_2 = (frac + 1.0f) * frac * (frac - 1.0f) / 6.0f;
            output = s_m1 * l_m1 + s_0 * l_0 + s_1 * l_1 + s_2 * l_2;
            break;
        }
        }

        // 1 秒モードの無音: 区間の終わりから 1 秒までは鳴らさない
        if (oneSecSilent) output = 0.0f;
    }
    else if (!isEncodedMode && !m_pcm->raw.empty()) {
        if (m_hasFinished) return 0.0f;

        size_t totalSize = m_pcm->raw.size();

        currentBufferRate = m_pcm->sourceRate;

        // 終端位置の計算
        double offsetSamples = (m_pcmOffset / 1000.0) * currentBufferRate;

        if (offsetSamples >= totalSize) offsetSamples = totalSize - 1;

        double remainingSize = totalSize - offsetSamples;
        double playSize = remainingSize * m_pcmRatio;

        if (playSize < 1.0) playSize = 1.0;

        // 音色モード (4.5.0)。スライスでは 1 周期に入る長さだけを頭から使う
        if (m_toneMode) playSize = std::max(1.0, playSize * m_toneCycleFrac);

        // 1 秒モード (4.5.0)。区間を 1 秒の素材にまとめ、その上を進む。
        // 終わり・ループはこの 1 秒で数え、ループポイントは使わない。音色モードが優先
        const bool oneSec = m_oneSec && !m_toneMode;
        const double regionSize = playSize;
        const PcmOneSec::Fit oneSecFit = PcmOneSec::fit(regionSize, currentBufferRate, m_oneSecLong, m_oneSecShort);

        if (oneSec) playSize = std::max(1.0, currentBufferRate);

        double endPosition = offsetSamples + playSize;
        double loopStartPos = offsetSamples + playSize * m_loopPointStart;
        double loopEndPos = offsetSamples + playSize * m_loopPointEnd;

        // =========================================================
        // ループ・終了判定
        // =========================================================
        if (m_loopPointEnable && !m_toneMode && !oneSec) {
            if (!m_isReleased && !m_lpDone) {
                // リリース前：ループポイント間をループ
                if (m_position >= loopEndPos) {
                    // 決めた回数まで回ったら、折り返さずにその先へ進む
                    if (m_lpCount > 0 && ++m_lpCounter >= m_lpCount) {
                        m_lpDone = true;
                    }
                    else {
                        double loopLength = loopEndPos - loopStartPos;
                        if (loopLength > 0.0) {
                            m_position = loopStartPos + std::fmod(m_position - loopEndPos, loopLength);
                        }
                    }
                }
            }
            else {
                // リリース後：最後まで再生
                if (m_position >= endPosition) {
                    if (m_isLooping || m_toneMode) {
                        m_position = offsetSamples + std::fmod(m_position - endPosition, playSize);
                    }
                    else {
                        m_hasFinished = true;
                        return 0.0f;
                    }
                }
            }
        }
        else {
            // 従来の処理
            if (m_position >= endPosition) {
                if (m_isLooping || m_toneMode) {
                    m_position = offsetSamples + std::fmod(m_position - endPosition, playSize);
                }
                else {
                    m_hasFinished = true;
                    return 0.0f;
                }
            }
        }

        // =========================================================
        // 補間用の4点インデックス (過去1、現在、未来2) を計算
        // =========================================================
        // 1 秒モードでは、1 秒の素材の上の位置を元の素材の位置へ移して読む
        bool oneSecSilent = false;
        const double readPos = oneSec
            ? offsetSamples + PcmOneSec::map(oneSecFit, m_position - offsetSamples, regionSize, oneSecSilent)
            : m_position;
        const bool wrapRead = oneSec ? oneSecFit.repeat : (m_isLooping || m_toneMode);
        const double readEnd = oneSec ? offsetSamples + regionSize : endPosition;
        const double readSize = oneSec ? regionSize : playSize;

        int idx_0 = (int)readPos;
        int idx_1 = idx_0 + 1;
        int idx_2 = idx_0 + 2;
        int idx_m1 = idx_0 - 1;

        // ループ端の処理 (はみ出した場合はループ先頭/末尾に戻すか、クランプする)
        if (wrapRead) {
            if (idx_m1 < (int)offsetSamples) idx_m1 += (int)readSize;
            if (idx_1 >= (int)readEnd) idx_1 -= (int)readSize;
            if (idx_2 >= (int)readEnd) idx_2 -= (int)readSize;
        }
        else {
            if (idx_m1 < 0) idx_m1 = 0;
            if (idx_1 >= (int)totalSize) idx_1 = idx_0;
            if (idx_2 >= (int)totalSize) idx_2 = idx_1;
        }

        // 最終的な安全策 (バッファ外アクセス防止)
        idx_m1 = std::clamp(idx_m1, 0, (int)totalSize - 1);
        idx_0 = std::clamp(idx_0, 0, (int)totalSize - 1);
        idx_1 = std::clamp(idx_1, 0, (int)totalSize - 1);
        idx_2 = std::clamp(idx_2, 0, (int)totalSize - 1);

        // =========================================================
        // バッファから4点の値を取得 (-1.0f 〜 1.0f)
        // =========================================================
        float s_m1, s_0, s_1, s_2;

        // Rawバッファから読み込み
        s_m1 = m_pcm->raw[idx_m1];
        s_0 = m_pcm->raw[idx_0];
        s_1 = m_pcm->raw[idx_1];
        s_2 = m_pcm->raw[idx_2];

        // =========================================================
        // 補間処理 (Interpolation)
        // =========================================================
        float frac = (float)(readPos - idx_0);

        switch (m_interpolationMode) {
        case 0: // 0: Nearest (補間なし・エイリアスノイズが出るオールドスクール)
            output = (frac < 0.5f) ? s_0 : s_1;
            break;
        case 1: // 1: Linear (線形補間・現在の標準)
            output = s_0 * (1.0f - frac) + s_1 * frac;
            break;
        case 2: // 2: Gaussian/Cubic (SFC風の丸みのある補間)
        {
            // 3次エルミートスプライン近似による滑らかなカーブ生成
            float c0 = s_0;
            float c1 = 0.5f * (s_1 - s_m1);
            float c2 = s_m1 - 2.5f * s_0 + 2.0f * s_1 - 0.5f * s_2;
            float c3 = 0.5f * (s_2 - s_m1) + 1.5f * (s_0 - s_1);
            output = ((c3 * frac + c2) * frac + c1) * frac + c0;
            break;
        }
        case 3: // 3: Zero-Order Hold (最も粗いLo-Fiサンプラー風)
            output = s_0;
            break;
        case 4: // 4: Cosine (LinearとCubicの中間的な滑らかさ)
        {
            float mu2 = (1.0f - std::cos(frac * juce::MathConstants<float>::pi)) / 2.0f;
            output = s_0 * (1.0f - mu2) + s_1 * mu2;
            break;
        }
        case 5: // 5: B-Spline (強烈なローパス効果・SFCのこもり感を強調)
        {
            float c0 = (s_m1 + 4.0f * s_0 + s_1) / 6.0f;
            float c1 = (s_1 - s_m1) / 2.0f;
            float c2 = (s_m1 - 2.0f * s_0 + s_1) / 2.0f;
            float c3 = (s_2 - 3.0f * s_1 + 3.0f * s_0 - s_m1) / 6.0f;
            output = ((c3 * frac + c2) * frac + c1) * frac + c0;
            break;
        }
        case 6: // 6: Lagrange (4点補間、Cubicとは異なる倍音特性)
        {
            float l_m1 = -frac * (frac - 1.0f) * (frac - 2.0f) / 6.0f;
            float l_0 = (frac + 1.0f) * (frac - 1.0f) * (frac - 2.0f) / 2.0f;
            float l_1 = -(frac + 1.0f) * frac * (frac - 2.0f) / 2.0f;
            float l_2 = (frac + 1.0f) * frac * (frac - 1.0f) / 6.0f;
            output = s_m1 * l_m1 + s_0 * l_0 + s_1 * l_1 + s_2 * l_2;
            break;
        }
        }

        // 1 秒モードの無音: 区間の終わりから 1 秒までは鳴らさない
        if (oneSecSilent) output = 0.0f;

        // Raw/BitCrusher モード時のビットリダクション
        output = GenPcmHelper::bitReduction(output, m_qualityMode);
    }

    // QUALITY のノイズリダクション (再生側)。切れているときは素通し。
    if (m_noiseReducer.isActive()) output = m_noiseReducer.process(output);

    // SSGハードウェアエンベロープ(SsgHwEnv)処理
    float sshHwEnvVal = m_ssgHwEnv.process() * m_wtAmpMod.process(m_ampModDelta);

    // ==========================================
    // Opzx7 LFO の計算 (AM / PM)
    // ==========================================
    m_lfo.getSample();

    // 1. Amplitude Modulation (AM / 音量)
    float amMultiplier = 1.0f;

    if (m_lfo.am.enable) {
        // depthDb はセットアップ時に計算済みなので、そのままdB減衰に変換
        float attenDb = m_lfo.value.am * m_lfo.am.depthDb;
        amMultiplier = std::pow(10.0f, -attenDb / 20.0f);
    }

    // 2. Pitch Modulation (PM / 音程)
    float pitchModCents = 0.0f;

    if (m_lfo.pm.enable) {
        // depthCent も計算済みなので、そのままセント値に変換
        pitchModCents += m_lfo.value.pm * m_lfo.pm.depthCent;
    }

    // セントを周波数倍率(レシオ)に変換
    // PM を切っていれば 1 倍。pow は重いので、0 セントのときは呼ばない
    const float opzx7PitchMod = pitchModCents != 0.0f ? std::pow(2.0f, pitchModCents / 1200.0f) : 1.0f;
    float mwPitchMod = 1.0f + (m_lfo.value.pm * (m_modWheel * 0.03f));
    double currentIncrement = m_pitchAdsr.process(m_pitchRatio * m_pitchBendRatio * mwPitchMod);
    currentIncrement = m_ssgSwPenv256.process(currentIncrement);

    // ==========================================
    // 周波数倍率の決定
    // (PitchBend × Opzx7のPM × ModWheelのPM)
    // ==========================================
    // MODULATION は搬送波の周波数比として掛ける
    m_ampModDelta = m_phaseDelta;
    float freqMult = m_pitchBendRatio * opzx7PitchMod * m_wtMod.process(m_phaseDelta) * m_ssgHwPEnv.process(1.0f);

    // FORM の TONE の VALUE: 鍵盤の周波数へ To から決まる倍率を掛ける
    freqMult *= m_toneRatio;

    // Advance position
    m_position += currentIncrement * freqMult * m_speed;

    // ==========================================
    // 3. Noise Generator
    // ==========================================
    m_noiseGen.generate();

    // ==========================================
    // 4. Mixing
    // ==========================================
    float toneGain = 1.0f - m_mix;
    float noiseGain = m_mix;
    float rawMixed = (output * m_tone * toneGain * 4.0f) + m_noiseGen.generateSample(noiseGain) * 0.4f;

    // 生成中の波形の窓 (4.4.0)。音源の中の加工を通す前の音
    if (m_probe != nullptr) m_probeRaw = rawMixed * m_baseLevel;

    return rawMixed * m_level * finalEnv * m_baseLevel * amMultiplier * sshHwEnvVal;
}


void AdpcmPlusCore::renderNextBlock(float* outR, float* outL, int startSample, int sampleIdx, bool& isActive)
{
    float sample = getSample();

    probeWrite(sample);
    float pan = getCurrentPan();

    // ユニゾン・ハーモニー向けに変更
    float basePanL = m_panL;
    float basePanR = m_panR;

    m_unison.applyPan(basePanL, basePanR);
    sample *= m_unison.getGainComp();

    outL[startSample + sampleIdx] += sample * basePanL;
    outR[startSample + sampleIdx] += sample * basePanR;

    isActive = isPlaying();
}

