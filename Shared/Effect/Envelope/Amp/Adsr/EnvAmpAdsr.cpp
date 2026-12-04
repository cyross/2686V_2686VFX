#include <algorithm>

#include "./EnvAmpAdsr.h"

AmpAdsrEnv::AmpAdsrEnv() {
}

void AmpAdsrEnv::prepare(double sampleRate) {
    updateTargetSampleRate(sampleRate);
}

void AmpAdsrEnv::updateTargetSampleRate(double newSampleRate)
{
    this->sampleRate = newSampleRate;
    this->updateIncrements();
}

void AmpAdsrEnv::setParameters(const AmpAdsrParams& params) {
	this->m_livePos = params.live;
	this->ar = params.ar;
	this->dr = params.dr;
	this->sl = params.sl;
	this->rr = params.rr;
	this->stl = params.stl;
    this->kor = params.kor;
	this->endl = params.endl;
	this->endlEnable = params.endlEnable;
	this->al = std::clamp(params.al, 0.0f, 1.0f);
	this->alEnable = params.alEnable;
	this->bypass = params.bypass;
    this->updateIncrements();
}

void AmpAdsrEnv::updateIncrements()
{
    if (this->sampleRate <= 0.0) return;

    // 1. 純粋な時間進行度 (1サンプルあたりに 0.0 から 1.0 に向かうステップ量)
    this->attackTimeInc = 1.0f / (float)(std::max(0.00001f, this->ar) * this->sampleRate);
    this->decayTimeInc = 1.0f / (float)(std::max(0.00001f, this->dr) * this->sampleRate);
    this->releaseTimeInc = 1.0f / (float)(std::max(0.00001f, this->rr) * this->sampleRate);

    // 2. リニアモード用のレベル増減量
    // AL (4.5.0) を使うときは、STL から AL へ AR の時間で、AL から SL へ DR の時間で動く。
    // AL が STL・SL より低ければ、その区間は下がる・上がる向きになる
    this->attackInc = (this->peakLevel() - this->stl) * this->attackTimeInc;
    this->decayDec = (this->peakLevel() - this->sl) * this->decayTimeInc;
    this->releaseDec = this->kor ? 0.0f : this->sl * this->releaseTimeInc;
}

void AmpAdsrEnv::updateSampleRate(double newSampleRate) {
    this->sampleRate = newSampleRate;
    this->updateIncrements();
}

float AmpAdsrEnv::noteOn() {
    if (this->bypass) {
        return 1.0f;
    }

    // いちばん新しく押した音の位置をグラフへ見せる
    this->m_live.start(this->m_livePos);

    if (this->m_curveCore == nullptr) {
        this->state = State::Attack;

        return this->stl;
    }
    else {
        this->state = State::Attack;
        this->m_phaseProgress = 0.0f;

        return this->stl;
    }
}

void AmpAdsrEnv::noteOff() {
    if (this->bypass) {
        return;
    }

    if (this->m_curveCore == nullptr) {
        this->state = State::Release;
        this->m_phaseProgress = 0.0f; // kor向け
    }
    else {
        this->state = State::Release;
        this->m_phaseProgress = 0.0f;
    }
}

float AmpAdsrEnv::bypassedReleasedProcess() {
    this->state = State::Idle;

    return 0.0f;
}

float AmpAdsrEnv::bypassedProcess() {
    return 1.0f;
}

// 1 サンプル進め、鳴っている位置を書く
float AmpAdsrEnv::process(float currentLevel) {
    const float level = this->advance(currentLevel);

    if (this->m_live.active()) this->m_live.write(this->livePhase(), level, this->liveTarget());

    return level;
}

float AmpAdsrEnv::advance(float currentLevel) {
    if (this->bypass) {
        return 1.0f;
    }

    if (this->m_curveCore == nullptr) {
        float limitLevel = 0.0f;

        switch (this->state) {
        case State::Idle:
            return currentLevel;
        case State::Attack:
            currentLevel += this->attackInc;

            if (!this->alEnable) {
                if (currentLevel >= 1.0f) {
                    currentLevel = 1.0f;
                    this->state = State::Decay;
                }
            }
            // AL (4.5.0)。STL より低いときは下がりながら着く
            else if (this->attackInc >= 0.0f ? currentLevel >= this->al : currentLevel <= this->al) {
                currentLevel = this->al;
                this->state = State::Decay;
            }

            return currentLevel;
        case State::Decay:
            // DR(Decay Rate)が0の時は、減衰せずに1.0を永遠に維持する
            if (this->dr <= 0.0f)
            {
                currentLevel = this->peakLevel();
                this->state = State::Sustain;
            }
            // AL (4.5.0) が SL より低いときは、SL まで上がる
            else if (this->alEnable && currentLevel < this->sl - 0.001f) {
                currentLevel -= this->decayDec;

                if (currentLevel >= this->sl - 0.001f) {
                    currentLevel = this->sl;
                    this->state = State::Sustain;
                }
            }
            else if (currentLevel > this->sl) {
                currentLevel -= this->decayDec;

                if (currentLevel <= (this->sl + 0.001f)) {
                    currentLevel = this->sl;
                    this->state = State::Sustain;
                }
            }
            else {
                currentLevel = this->sl;
                this->state = State::Sustain;
            }

            return currentLevel;
        case State::Sustain:
            return currentLevel;
        case State::Release:
            // kor向けに時間を進める
            this->m_phaseProgress += this->releaseTimeInc;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f;
                this->state = State::Idle;
                return this->endLevel();
            }

            currentLevel -= this->releaseDec;

            if (currentLevel <= 0.001f) {
                currentLevel = this->endLevel();
                this->state = State::Idle;
            }

            return currentLevel;
        }
    }
    else {
        float y = 0.0f;
        float outLevel = 0.0f;
        float totalDecayRange = 0.0f;

        switch (this->state) {
        case State::Idle:
            return currentLevel;
        case State::Attack:
            if (this->m_phaseProgress == 0.0f) {
                // stl(Start Level) ではなく、現在の音量(currentLevel)を記録する
                this->m_attackStartLevel = currentLevel;
            }

            // 1. 時間(x)を進める
            // attackIncは「1サンプルあたりに進む量」としてそのまま流用できる
            // Decay や Release と同じく、進めてからカーブを引く。
            // 後ろで進めると出力が 1 サンプルぶん遅れて線形パスとずれる。
            this->m_phaseProgress += this->attackTimeInc;

            y = this->m_curveCore->processAudio(
                (int)CurveParams::Position::Common,
                (int)CurveParams::Target::AmpEnv,
                (int)CurveParams::TargetAmpEnv::Ar,
                this->m_phaseProgress);

            outLevel = this->m_attackStartLevel + (this->peakLevel() - this->m_attackStartLevel) * y;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f;
                this->state = State::Decay;
                outLevel = this->peakLevel();
            }

            return outLevel;
        case State::Decay:
            if (this->dr <= 0.0f) {
                this->state = State::Sustain;
                return currentLevel;
            }

            // Decayの開始レベルを記録
            if (this->m_phaseProgress == 0.0f) {
                this->m_releaseStartLevel = currentLevel; // releaseStartLevel を流用
            }

            // 1. 時間(x)を進める
            // decayDecから「1サンプルあたりに進む割合(0〜1)」を逆算する
            // decayDecは「this->m_releaseStartLevelからslへ向かう絶対値」になっているため、全体幅(this->m_releaseStartLevel - sl)で割る
            totalDecayRange = this->m_releaseStartLevel - this->sl;

            // AL (4.5.0) が SL より低いときは、範囲が負になり SL まで上がる
            if (this->alEnable ? totalDecayRange == 0.0f : totalDecayRange <= 0.0f) {
                this->m_phaseProgress = 0.0f;
                this->state = State::Sustain;
                return this->sl;
            }

            this->m_phaseProgress += this->decayTimeInc;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f; // Sustainに向けて確実に0にリセット！
                this->state = State::Sustain;

                return this->sl; // 最後のサンプルはターゲットレベルをきっちり返す
            }

            // 2. カーブコアからYを取得
            y = m_curveCore->processAudio(
                (int)CurveParams::Position::Common,
                (int)CurveParams::Target::AmpEnv,
                (int)CurveParams::TargetAmpEnv::Dr,
                this->m_phaseProgress);

            // Decayは 1.0 から SL へ向かう (減少なので、1.0から引いていく)
            return this->m_releaseStartLevel - (y * totalDecayRange);
        case State::Sustain:
            return this->sl; // Sustainは変化しないのでそのまま
        case State::Release:
            // noteOffされた最初のフレームで、現在のレベルを始点として記録する
            if (this->m_phaseProgress == 0.0f) {
                this->m_releaseStartLevel = currentLevel;
            }

            // 0.0f ではなく、0.001f (1000分の1の音量) 以下なら即座に消す。
            // 人間の耳には聞こえないレベルであり、かつゼロ除算(Infinity爆発)を完全に防ぐための必須の措置です。
            if (this->m_releaseStartLevel <= 0.001f) {
                this->state = State::Idle;
                this->m_phaseProgress = 0.0f;
                return this->endLevel();
            }

            // 1. 時間(x)を進める
            this->m_phaseProgress += this->releaseTimeInc;

            if (this->m_phaseProgress >= 1.0f) {
                this->m_phaseProgress = 0.0f;
                this->state = State::Idle;
                return this->endLevel();
            }

            if (this->kor) {
                return this->m_releaseStartLevel;
            }

            // 2. カーブコアからYを取得
            y = m_curveCore->processAudio(
                (int)CurveParams::Position::Common,
                (int)CurveParams::Target::AmpEnv,
                (int)CurveParams::TargetAmpEnv::Rr,
                this->m_phaseProgress);

            // Releaseは 開始レベル から 0.0 へ向かう
            return this->m_releaseStartLevel - (y * this->m_releaseStartLevel);
        }
    }

    return currentLevel; // 念のため、どこにも当てはまらない場合は現在のレベルを維持
}
