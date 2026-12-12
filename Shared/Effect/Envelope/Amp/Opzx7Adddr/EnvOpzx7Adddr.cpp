#include <algorithm>
#include <cmath>

#include "./EnvOpzx7Adddr.h"
#include "../../../../Core/Const/ConstGlobal.h"

Opzx7Adddr::Opzx7Adddr()
{
    auto calcTimeInSecond = [&](int effectiveRate, bool isAttack, bool hw) -> float {
        if (effectiveRate >= 60 && !hw) {
            // Rate 60以上はほぼ瞬時（1ミリ秒）
            return 0.001f;
        }

        // 実機(OPN/OPM)仕様に忠実な「レートが4下がるごとに時間が2倍」の式
        float diff = 60.0f - (float)effectiveRate;
        float timeFactor = std::pow(2.0f, diff / 4.0f);
        float baseTime = 0.0003f;
        float timeInSeconds = baseTime * timeFactor;

        if (isAttack) {
            timeInSeconds *= 0.33f;
        }

        return std::min(timeInSeconds, 15.0f) * 1.5f;
        };

    for (int i = 0; i < 64; i++) {
		timeInSecondsLut[i] = calcTimeInSecond(i, false, false);
        attcckTimeInSecondsLut[i] = calcTimeInSecond(i, true, false);
        timeInSecondsLutHw[i] = calcTimeInSecond(i, false, true);
        attcckTimeInSecondsLutHw[i] = calcTimeInSecond(i, true, true);
    }
}

void Opzx7Adddr::setHardwareRates(bool on)
{
    if (m_hwRates == on) return;

    m_hwRates = on;

    this->updateIncrements(m_noteNumber);
}

void Opzx7Adddr::prepare(int posIndex, double sampleRate) {
    this->m_positionIndex = posIndex;

    updateTargetSampleRate(sampleRate);
}

void Opzx7Adddr::updateTargetSampleRate(double newSampleRate)
{
    this->m_sampleRate = newSampleRate;
}

void Opzx7Adddr::updateSampleRate(double newSampleRate) {
    this->m_sampleRate = newSampleRate;
}

void Opzx7Adddr::setParameters(const Opzx7AdddrParams& params) {
    m_livePos = params.live;
    this->m_rgEnable = params.rgEnable;

    this->m_real.ar = params.real.ar;
    this->m_real.d1r = params.real.d1r;
    this->m_real.d2r = params.real.d2r;
    this->m_real.d1l = params.real.d1l;
    this->m_real.rr = params.real.rr;
    this->m_real.tl = params.real.tl;

    this->m_rg.ar = params.rg.ar;
    this->m_rg.d1r = params.rg.d1r;
    this->m_rg.d2r = params.rg.d2r;
    this->m_rg.d1l = params.rg.d1l;
    this->m_rg.rr = params.rg.rr;
    this->m_rg.tl = params.rg.tl;

    this->m_ksEn = params.ksEn;
    this->m_ksMode = params.ksMode;
    this->m_ksMA7.setParameters(params.ksMA7);
    this->m_ksOPZ.setParameters(params.ksOPZ);
    this->m_ksOPS.setParameters(params.ksOPS);

    this->m_sus = params.sus;
    this->m_xof = params.xof;
    this->m_kor = params.kor;

    this->m_bypass = params.bypass;

    this->m_al = std::clamp(params.al, 0.0f, 1.0f);
    this->m_alEnable = params.alEnable;

    if (this->m_curveCore == nullptr) {
        if (this->m_rgEnable)
        {
            this->m_zeroDecay = this->m_rg.d1r == 0;
            // サステインレベル (SL) の計算
            if (this->m_rg.d1l == 15) {
                this->m_sustain = 0.0f; // SL=15 は一気に0まで落ちる
            }
            else {
                // SL 1ステップにつき 3dB の減衰 (OPN/OPL共通)
                float slDb = this->m_rg.d1l * 3.0f;
                this->m_sustain = std::pow(10.0f, -slDb / 20.0f);
            }
        }
        else
        {
            this->m_zeroDecay = this->m_real.d1r == 0;
            // 従来モードのサステインレベルはそのまま適用する
            this->m_sustain = this->m_real.d1l;
        }

        this->updateIncrements(m_noteNumber);
    }
    else {
        if (this->m_rgEnable)
        {
            auto calcLevel = [this](int prmIdx, int value, float maxValue) -> float {
                float normRate = (float)value / maxValue;

                return m_curveCore->processAudio(m_positionIndex, (int)CurveParams::Target::RegValue, prmIdx, normRate);

                };

            this->m_totalLevel = calcLevel((int)CurveParams::TargetRegValue::Tl, this->m_rg.tl, 63.0f);

            this->m_zeroDecay = this->m_rg.d1r == 0;
            // サステインレベル (SL) の計算
            if (this->m_rg.d1l == 15) {
                this->m_sustain = 0.0f; // SL=15 は一気に0まで落ちる
            }
            else {
                // SL 1ステップにつき 3dB の減衰 (OPN/OPL共通)
                float baseSustainLevel = calcLevel((int)CurveParams::TargetRegValue::Sl, this->m_rg.d1l, 15.0f);
                float slDb = (baseSustainLevel * 15.0f) * 3.0f;
                this->m_sustain = std::pow(10.0f, -slDb / 20.0f);
            }
        }
        else
        {
            this->m_totalLevel = this->m_real.tl;

            this->m_zeroDecay = this->m_real.d1r == 0;
            // 従来モードのサステインレベルはそのまま適用する
            this->m_sustain = this->m_real.d1l;
        }

        this->updateIncrements(m_noteNumber);
    }
}

// ============================================================================
// レートスケーリング (KSR) の計算
// ============================================================================
int Opzx7Adddr::calcRateScaling() const
{
    if (!this->m_ksEn && !this->m_rgEnable) return 0; // KSRが無効な場合

    switch (m_ksMode) {
        case Opzx7AdddrKeyScaleMode::OPS:
            return m_ksOPS.calcKeyScaleRate(m_noteNumber);
        case Opzx7AdddrKeyScaleMode::MA7:
            return m_ksMA7.calcKeyScaleRate(m_noteNumber);
        case Opzx7AdddrKeyScaleMode::OPZ:
            return m_ksOPZ.calcKeyScaleRate(m_noteNumber);
    }

    return 0;
}

// ============================================================================
// レベルスケーリング (KSL) の計算 (dBで返す)
// ============================================================================
float Opzx7Adddr::calcLevelScalingDb() const
{
    if (!this->m_ksEn && !this->m_rgEnable) return 0.0f; // KSLが無効な場合

    switch (m_ksMode) {
    case Opzx7AdddrKeyScaleMode::OPS:
        return m_ksOPS.calcLevelScalingDb(m_noteNumber);
    case Opzx7AdddrKeyScaleMode::MA7:
        return m_ksMA7.calcLevelScalingDb(m_noteNumber);
    case Opzx7AdddrKeyScaleMode::OPZ:
        return m_ksOPZ.calcLevelScalingDb(m_noteNumber);
    }

    return 0.0f;
}

float Opzx7Adddr::noteOn(float velocity, int noteNumber) {
    // KSL はノートナンバーに依存するため、ここで先に確定させる。
    // (オペレータは noteOn() を updateIncrements() より先に呼ぶので、
    //  ここで受け取らないと 1音前のノートナンバーで KSL を計算してしまう)
    m_noteNumber = noteNumber;

    this->m_phaseProgress = 0.0f;

    if (this->m_bypass) {
        m_tlDb = 0.0f;
        return velocity;
    }

    m_state = State::Attack;

    // いちばん新しく押した音の位置をグラフへ見せる
    m_live.start(m_livePos);

    float attenuationDb = 0.0f;

    if (this->m_rgEnable) {
        // レジスタモード: TLレジスタ値から直接減衰量(dB)を計算
        // OPN/OPL共に、実機は 1ステップ = 0.75dB の減衰です。
        float tlReg = (this->m_curveCore == nullptr)
            ? (float)this->m_rg.tl
            : this->m_totalLevel * 63.0f;

        attenuationDb = tlReg * 0.75f;
    }
    else {
        // 従来モード: TL はレジスタ値ではなく 0.0〜1.0 の「レベル」(1.0 = 減衰なし)。
        // 0.75dB/step を掛けるとほとんど効かないうえ向きも逆になるため、
        // レベルをそのまま dB 減衰へ変換する。
        float level = std::clamp(this->m_real.tl, 0.0f, 1.0f);

        if (level <= 0.0f) {
            return 0.0f; // レベル0は無音
        }

        attenuationDb = -20.0f * std::log10(level);
    }

    m_tlDb = attenuationDb;

    float kslDb = calcLevelScalingDb();

    // マイナス値(+LIN, +EXP等による増幅)でも、最終ゲインが1.0を超えないようサチュレーションさせる。
    // TL はこの totalDb に一度だけ含める。tlGain を別に掛けると TL が二重に効いてしまう。
    //
    // 実機のレベルスケーリングは TL(出力レベルレジスタ)から引く形で働くので、
    // TL レジスタの全域 (tlMax × 0.75dB) より深くは減衰しない。同じ上限で頭打ちにする。
    float maxAttenDb = (this->m_rgMax.tl > 0) ? ((float)this->m_rgMax.tl * 0.75f) : 47.25f;
    float totalDb = std::clamp(attenuationDb + kslDb, 0.0f, maxAttenDb);
    float finalGain = std::pow(10.0f, -totalDb / 20.0f);

    return velocity * finalGain;
}

void Opzx7Adddr::noteOff() {
    // XOF/Bypassが有効なときはノートオフ処理を無効化
    if (m_xof || m_bypass)
    {
        return;
    }

    m_state = State::Release;

    this->m_phaseProgress = 0.0f; // フェーズ時間のリセット

    m_currentReleaseDec = getReleaseDec();
}

void Opzx7Adddr::updateIncrements(int noteNumber)
{
    m_noteNumber = noteNumber;

    if (m_sampleRate <= 0.0) {
        m_currentReleaseDec = getReleaseDec();

        return;
    }

    int ksrValue = calcRateScaling();

    if (this->m_curveCore == nullptr) {
        // ====================================================================
        // レジスタモード (RG-EN = ON) : 実機のアルゴリズムで増減量を計算
        // ====================================================================
        if (m_rgEnable)
        {
            // 2. レジスタ値から実効レート(0~63)を算出し、インクリメントに変換する関数
            // isAttack 引数を追加し、アタックと減衰で時間を調整する
            auto calcRegRate = [&](int regVal, int regMax, bool isRR, bool isAttack) -> float {
                // RR以外のRate0は停止（サステイン維持など）。
                if (regVal == 0 && !isRR) return 0.0f;

                // DAW向け安全装置: RRが0（baseRateが1）の場合でも、永遠に鳴り止まないのを防ぐため
                // ゆっくり（約5秒）減衰して消えるようにする。
                if (regVal <= 1 && isRR && !m_hwRates) {
                    return 1.0f / (Global::RateMaxSeconds::reg * (float)m_sampleRate);
                }

                // 実効レート = 基本レート(0-31) * 2 + KSR (0-3)
                // (regMax が 31 であることを前提とした 0-63 へのマッピング)
                int effectiveRate = (int)((float)regVal * 63.0 / (float)regMax) + ksrValue;
                if (effectiveRate > 63) effectiveRate = 63;

                float timeInSeconds = rateSeconds(effectiveRate, isAttack);

                // 最終的なデクリック保証
                if (isRR) {
                    // リリース時は最低 5ms (0.005秒) かけてフェードアウトし、プチプチを消す
                    timeInSeconds = std::max(timeInSeconds, 0.005f);
                }
                else if (isAttack) {
                    // アタック時も 1ms は最低保証
                    timeInSeconds = std::max(timeInSeconds, 0.001f);
                }
                else {
                    // それ以外は極小値
                    timeInSeconds = std::max(timeInSeconds, 0.0001f);
                }

                return 1.0f / (timeInSeconds * (float)m_sampleRate);
                };

            // 各レートの計算
            m_attackInc = calcRegRate(m_rg.ar, m_rgMax.ar, false, true);
            m_decayDec = calcRegRate(m_rg.d1r, m_rgMax.d1r, false, false);
            m_sustainRateDec = (m_rg.d2r == 0) ? 0.0f : calcRegRate(m_rg.d2r, m_rgMax.d2r, false, false);
            m_releaseTimeInc = calcRegRate(this->m_sus ? 5 : m_rg.rr, m_rgMax.rr, true, false);;
            m_releaseDec = m_kor ? 0.0f : m_releaseTimeInc;
        }
        // ====================================================================
        // 従来モード (RG-EN = OFF) : 既存の秒数ベースの計算
        // ====================================================================
        else
        {
            float rateScale = 1.0f;

            if (this->m_ksEn) {
                rateScale = 1.0f + ((float)ksrValue * 0.1f);
            }

            // param(秒数) に対してスケーリングを行う。
            // param が 0 の時（0.001fの時）に正しく 1ms になるように計算式を修正。
            auto calcInc = [&](float paramInSeconds, bool isRR = false) -> float {
                float scaledSeconds = paramInSeconds / rateScale;
                // リリース時(isRR)は最低 5ms、それ以外は 1ms を保証
                float minSeconds = isRR ? 0.005f : 0.001f;
                float finalSeconds = std::max(minSeconds, scaledSeconds);

                // サンプルレートから「1サンプルあたりに進む量」を返す
                return 1.0f / (finalSeconds * (float)m_sampleRate);
                };

            m_attackInc = calcInc(m_real.ar);
            m_decayDec = calcInc(m_real.d1r);
            m_releaseTimeInc = calcInc(this->m_sus ? 1.5f : m_real.rr, true);
            m_releaseDec = m_kor ? 0.0f : m_releaseTimeInc;

            if (m_real.d2r <= 0.001f) {
                m_sustainRateDec = 0.0f;
            }
            else {
                // Sustain Rate は値(0.0~1.0)が小さいほど遅い（長い）という特殊な仕様
                float srTime = Global::RateMaxSeconds::real * (1.0f - m_real.d2r);
                m_sustainRateDec = calcInc(srTime);
            }
        }

        m_currentReleaseDec = getReleaseDec();
    }
    else {
        // ====================================================================
        // レジスタモード (RG-EN = ON) : 実機のアルゴリズムで増減量を計算
        // ====================================================================
        if (m_rgEnable)
        {
            // 2. レジスタ値から実効レート(0~63)を算出し、インクリメントに変換する関数
            auto calcRegRate = [&](int regVal, int regMax, int prmIdx, bool isRR, bool isAttack) -> float {
                if (regVal == 0 && !isRR) return 0.0f;

                if (regVal <= 1 && isRR && !m_hwRates) {
                    return 1.0f / (Global::RateMaxSeconds::reg * (float)m_sampleRate);
                }

                int effectiveRate = (int)((float)regVal * 63.0 / (float)regMax) + ksrValue;
                if (effectiveRate > 63) effectiveRate = 63;

                float timeInSeconds = rateSeconds(effectiveRate, isAttack);
                float normRate = (float)effectiveRate / 63.0f;
                float curveFactor = m_curveCore->processAudio(m_positionIndex, (int)CurveParams::Target::RegValue, prmIdx, normRate);

                // カーブの影響を反映 (0.5倍〜2.0倍の範囲など、調整可能)
                float modulatedTime = timeInSeconds * (2.0f - (curveFactor * 2.0f));
                modulatedTime = std::max(0.00001f, modulatedTime);

                // 最終的なデクリック保証
                if (isRR) {
                    // リリース時は最低 5ms (0.005秒) かけてフェードアウトし、プチプチを消す
                    modulatedTime = std::max(modulatedTime, 0.005f);
                }
                else if (isAttack) {
                    modulatedTime = std::max(modulatedTime, 0.001f);
                }
                else {
                    modulatedTime = std::max(modulatedTime, 0.00001f);
                }

                return 1.0f / (modulatedTime * (float)m_sampleRate);
                };

            // 各レートの計算
            m_attackInc = calcRegRate(m_rg.ar, m_rgMax.ar, (int)CurveParams::TargetRegValue::Ar, false, true);
            m_decayDec = calcRegRate(m_rg.d1r, m_rgMax.d1r, (int)CurveParams::TargetRegValue::Dr, false, false);
            m_sustainRateDec = (m_rg.d2r == 0) ? 0.0f : calcRegRate(m_rg.d2r, m_rgMax.d2r, (int)CurveParams::TargetRegValue::Sr, false, false);
            m_releaseTimeInc = calcRegRate(this->m_sus ? 5 : m_rg.rr, m_rgMax.rr, (int)CurveParams::TargetRegValue::Rr, true, false);
            m_releaseDec = m_kor ? 0.0f : m_releaseTimeInc;
        }
        // ====================================================================
        // 従来モード (RG-EN = OFF) : 既存の秒数ベースの計算
        // ====================================================================
        else
        {
            float rateScale = 1.0f;

            if (this->m_ksEn) {
                rateScale = 1.0f + ((float)ksrValue * 0.1f);
            }

            // param(秒数) に対してスケーリングを行う。
            // param が 0 の時（0.001fの時）に正しく 1ms になるように計算式を修正。
            auto calcInc = [&](float paramInSeconds, bool isRR = false) -> float {
                float scaledSeconds = paramInSeconds / rateScale;
                // リリース時(isRR)は最低 5ms、それ以外は 1ms を保証
                float minSeconds = isRR ? 0.005f : 0.001f;
                float finalSeconds = std::max(minSeconds, scaledSeconds);

                // サンプルレートから「1サンプルあたりに進む量」を返す
                return 1.0f / (finalSeconds * (float)m_sampleRate);
                };

            m_attackInc = calcInc(m_real.ar);
            m_decayDec = calcInc(m_real.d1r);
            m_releaseTimeInc = calcInc(this->m_sus ? 1.5f : m_real.rr, true);
            m_releaseDec = m_kor ? 0.0f : m_releaseTimeInc;

            if (m_real.d2r <= 0.001f) {
                m_sustainRateDec = 0.0f;
            }
            else {
                // Sustain Rate は値(0.0~1.0)が小さいほど遅い（長い）という特殊な仕様
                float srTime = Global::RateMaxSeconds::real * (1.0f - m_real.d2r);
                m_sustainRateDec = calcInc(srTime);
            }
        }

        m_currentReleaseDec = getReleaseDec();
        }
}

float Opzx7Adddr::advanceEnvelope(float currentLevel)
{
    if (this->m_bypass) {
        return 1.0f;
    }

    if (this->m_curveCore == nullptr) {
        float limitLevel = 0.0f;

        switch (this->m_state) {
        case State::Idle:
            return currentLevel;
        case State::Attack:
            currentLevel += m_attackInc;

            // AL (4.5.0) を使うときは、1.0 ではなく AL で登り終える。登る速さ (AR) は変えない
            if (currentLevel >= peakLevel()) {
                currentLevel = peakLevel();
                m_state = State::Decay;
            }

            return currentLevel;
        case State::Decay:
            limitLevel = m_sustain;

            // DR(Decay Rate)が0の時は、減衰せずに1.0を永遠に維持する
            if (m_zeroDecay)
            {
                currentLevel = m_alEnable ? m_al : 1.0f;
                m_state = State::Sustain;
            }
            // AL (4.5.0) が D1L より低いときは、D1R の速さで D1L まで上がる
            else if (m_alEnable && currentLevel < limitLevel) {
                if (m_decayDec > 0.0f) {
                    currentLevel += m_decayDec;
                    if (currentLevel >= limitLevel) {
                        currentLevel = limitLevel;
                        m_state = State::Sustain;
                    }
                }
            }
            else if (currentLevel > limitLevel) {
                if (m_decayDec > 0.0f) {
                    currentLevel -= m_decayDec;
                    if (currentLevel <= limitLevel) {
                        currentLevel = limitLevel;
                        m_state = State::Sustain;
                    }
                }
            }
            else {
                currentLevel = limitLevel;
                m_state = State::Sustain;
            }

            return currentLevel;
        case State::Sustain:
            // SR(Sustain Rate / OPMではD2R) でゆっくり減衰する
            if (m_sustainRateDec > 0.0f) {
                currentLevel -= m_sustainRateDec;

                if (currentLevel <= 0.001f) {
                    currentLevel = 0.0f;
                    m_state = State::Idle;
                }
            }

            return currentLevel;
        case State::Release:
            // kor向けに時間を進める
            this->m_phaseProgress += this->m_releaseTimeInc;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f;
                this->m_state = State::Idle;
                currentLevel = 0.0f;
                return 0.0f;
            }

            currentLevel -= m_currentReleaseDec;

            if (currentLevel <= 0.001f) {
                currentLevel = 0.0f;
                m_state = State::Idle;
            }

            return currentLevel;
        }
    }
    else {
        float limitLevel = 0.0f;
        float y = 0.0f;
        float startLevel = 0.0f;
        float outLevel = 0.0f;
        float totalDecayRange = 0.0f;

        switch (this->m_state) {
        case State::Idle:
            return currentLevel;
        case State::Attack:
            if (this->m_phaseProgress == 0.0f) {
                this->m_attackStartLevel = currentLevel;
            }

            // ユニゾン・ハーモニー対応

            // 1. まず時間を進める
            // Decay や Release と同じく、進めてからカーブを引く。
            // 後ろで進めると出力が 1 サンプルぶん遅れて線形パスとずれる。
            this->m_phaseProgress += this->m_attackInc;

            // 2. その進行度でカーブを計算する
            y = this->m_curveCore->processAudio(
                this->m_positionIndex,
                (int)CurveParams::Target::AmpEnv,
                (int)CurveParams::TargetAmpEnv::Ar,
                this->m_phaseProgress);

            outLevel = this->m_attackStartLevel + (peakLevel() - this->m_attackStartLevel) * y;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f; // Decayに向けて確実に進行度を0にリセット！
                this->m_state = State::Decay;
                outLevel = peakLevel();
            }

            return outLevel;
        case State::Decay:
            limitLevel = this->m_sustain;

            if (this->m_zeroDecay) {
                this->m_state = State::Sustain;
                this->m_phaseProgress = 0.0f;

                return peakLevel();
            }

            // AL (4.5.0) を使うときは AL から D1L へ。AL が低ければ範囲は負になり、上がっていく
            totalDecayRange = peakLevel() - limitLevel;

            if (this->m_alEnable ? std::abs(totalDecayRange) <= 0.001f : totalDecayRange <= 0.001f) {
                this->m_state = State::Sustain;
                this->m_phaseProgress = 0.0f;

                return limitLevel;
            }

            // 1. 時間を進める (decayDec から 0〜1 の進行割合を逆算)
            this->m_phaseProgress += this->m_decayDec;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f; // Sustainに向けて確実に0にリセット！
                this->m_state = State::Sustain;

                return limitLevel; // 最後のサンプルはターゲットレベルをきっちり返す
            }

            // 2. カーブ取得
            y = this->m_curveCore->processAudio(
                this->m_positionIndex,
                (int)CurveParams::Target::AmpEnv,
                (int)CurveParams::TargetAmpEnv::Dr,
                this->m_phaseProgress);

            return peakLevel() - (y * totalDecayRange); // 1.0 (AL) から SL へ向かって減衰
        case State::Sustain:
            if (this->m_sustainRateDec <= 0.0f || m_sustain <= 0.0001f) {
                return currentLevel; // 減衰しない場合はそのまま維持
            }

            // Sustainフェーズの開始時(m_phaseProgress=0)に、減衰開始の始点を決める
            // ※通常は m_sustain と同じですが、何らかの理由でレベルがずれていた時の安全策
            startLevel = this->m_sustain;

            // ゼロ除算防止
            if (startLevel <= 0.001f) {
                this->m_state = State::Idle;
                this->m_phaseProgress = 0.0f;

                return 0.0f;
            }

            // 1. 時間を進める
            this->m_phaseProgress += this->m_sustainRateDec;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f;
                this->m_state = State::Idle;
                return 0.0f;
            }

            // 2. カーブ取得
            y = this->m_curveCore->processAudio(
                this->m_positionIndex,
                (int)CurveParams::Target::AmpEnv,
                (int)CurveParams::TargetAmpEnv::Sr,
                this->m_phaseProgress
            );

            return startLevel - (y * startLevel); // SL から 0.0 へ向かって減衰
        case State::Release:
            if (this->m_phaseProgress == 0.0f) {
                this->m_releaseStartLevel = currentLevel; // 離鍵時のレベルを記録
            }

            // 0.0f ではなく、0.001f (1000分の1の音量) 以下なら即座に消す。
            // 人間の耳には聞こえないレベルであり、かつゼロ除算(Infinity爆発)を完全に防ぐための必須の措置です。
            if (this->m_releaseStartLevel <= 0.001f) {
                this->m_state = State::Idle;
                this->m_phaseProgress = 0.0f;
                return 0.0f;
            }

            // 1. 時間を進める
            this->m_phaseProgress += this->m_releaseDec;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f;
                this->m_state = State::Idle;
                return 0.0f;
            }

            if (m_kor) {
                return this->m_releaseStartLevel;
            }

            // 2. カーブ取得
            y = this->m_curveCore->processAudio(
                this->m_positionIndex,
                (int)CurveParams::Target::AmpEnv,
                (int)CurveParams::TargetAmpEnv::Rr,
                this->m_phaseProgress);

            return this->m_releaseStartLevel - (y * this->m_releaseStartLevel);
        }
    }

    return currentLevel; // 念のため、どこにも当てはまらない場合は現在のレベルを維持
}

void Opzx7Adddr::setParamMax(int ar, int d1r, int d2r, int d1l, int rr, int tl) {
    m_rgMax.ar = ar;
    m_rgMax.d1r = d1r;
    m_rgMax.d2r = d2r;
    m_rgMax.d1l = d1l;
    m_rgMax.rr = rr;
    m_rgMax.tl = tl;
}

void Opzx7Adddr::bypassedReleasedProcess() {
    this->m_state = State::Idle;
}
