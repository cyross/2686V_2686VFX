#include "./SynthOp24.h"

#include "Shared/Core/Synth/SynthHelpers.h"
#include "../../Processor/Op24/ProcessorOp24Values.h"

void Op24Core::prepare(double sampleRate) {
    if (sampleRate > 0.0) m_hostSampleRate = sampleRate;

    m_targetRate = getTargetRate(m_rateIndex);
    double target = m_targetRate;

    for (int i = 0; i < Op24PrValue::ops; ++i) m_operators[(size_t)i].prepare(Op24PrValue::curvePosition(i), target);

    m_lfoPhase = 0.0;
    m_rateAccumulator = 1.0;
    m_amSmooth = 0.0f;

    m_lfo.prepare(target);
    m_ssgSwEnv256g.prepare(0, target);
    m_ssgSwPEnv256g.prepare(0, target);

    // オペレータにチップ全体のピッチ倍率の在りかを教える
    for (int i = 0; i < Op24PrValue::ops; ++i) {
        m_operators[i].setGlobalPitchRatioSource(&m_globalPitchRatio);
    }
    m_ampEnvG.prepare(target);
    m_ssgHwEnv.prepare(target);
    m_ssgHwPEnv.prepare(target);
}

void Op24Core::setCurveCore(CurveCore* p_curveCore)
{
    // 高速化のためのループアンローリング
    for (auto& op : m_operators) op.setCurveCore(p_curveCore);

    m_ampEnvG.setCurveCore(p_curveCore);
}

void Op24Core::setSampleRate(double sampleRate) {
    if (sampleRate > 0.0) {
        m_hostSampleRate = sampleRate;
    }
}

void Op24Core::setParameters(const SynthCoreParams& params) {
    // PARAM ENV / TAP PARAM SEQUENCER で置き換えた値 (置き換えが無ければ params.op24 そのもの)
    const auto& chipParams = paramModResolve(params, params.op24, m_modParams);

    m_level = chipParams.level;
    m_delaySeconds = chipParams.delay;

    m_algMatrix = chipParams.algFb.matrix;

    // ユニゾン・ハーモニー用
    m_isMonoMode = params.monoMode;

    m_lfo.setParameters(chipParams.glLfo);
    m_ssgSwEnv256g.setParameters(chipParams.ssgSwEnv256g);
    m_ssgSwPEnv256g.setParameters(chipParams.ssgSwPEnv256g);
    m_ampEnvG.setParameters(chipParams.ampEnvG);
    m_wtMod.setParameters(chipParams.wtMod);
    m_wtAmpMod.setParameters(chipParams.wtAmpMod);
    m_ssgHwEnv.setParameters(chipParams.ssgHwEnv);
    m_ssgHwPEnv.setParameters(chipParams.ssgHwPEnv);

    m_panpot = chipParams.panpot.pan;
    m_panpot_enable = chipParams.panpot.enable;

    if (m_panpot_enable) {
        float pan = (float)(m_panpot + 1) / 33.0f;

        m_panpot_l_rate = 1.0f - pan;
        m_panpot_r_rate = pan;
    }
    else {
        m_panpot_l_rate = 1.0f;
        m_panpot_r_rate = 1.0f;
    }

    if (m_rateIndex != chipParams.quality.rate) {
        m_rateIndex = chipParams.quality.rate;

        m_targetRate = getTargetRate(m_rateIndex);
        double target = m_targetRate;

        // 高速化のためのループアンローリング
        for (auto& op : m_operators) op.setSampleRate(target);

        m_lfo.updateTargetSampleRate(target);
        m_ssgSwEnv256g.updateTargetSampleRate(target);
        m_ssgSwPEnv256g.updateTargetSampleRate(target);
        m_ampEnvG.updateTargetSampleRate(target);
        m_ssgHwEnv.updateTargetSampleRate(target);
        m_ssgHwPEnv.updateTargetSampleRate(target);
    }

    m_quantizeSteps = getTargetBitDepth(chipParams.quality.bit);
	m_interpMode = chipParams.quality.interp;

    // 高速化のためのループアンローリング
    // FM のレートと DT を実機の値にするか (SETTINGS, 4.5.0)
    for (auto& op : m_operators) op.setHardwareValues(params.fmHwValues);

    for (int i = 0; i < Op24PrValue::ops; ++i) {
        auto& op = m_operators[(size_t)i];

        op.setParameters(chipParams.op[(size_t)i], chipParams.algFb.feedback[(size_t)i]);
        op.setMonoMode(m_isMonoMode);
        op.m_pitchResetOnLegato = params.pitchResetOnLegato;
        m_opMask[(size_t)i] = chipParams.op[(size_t)i].mask;
    }

    // オペレーター単位のステレオ化 (4.5.0)
    m_stereo.setEnable(chipParams.opStereo);

    if (m_stereo.enable) {
        for (size_t i = 0; i < (size_t)Op24PrValue::ops; ++i) m_stereo.setOp(i, chipParams.op[i].stereo, m_targetRate);
    }

    // アルゴリズムに基づくルーティングのキャッシュを更新
    updateRoutingCache();

    // MUL/DET・FIX を鳴らしている最中にも反映する (SETTINGS)
    if ((params.liveDetune || m_paramModLive)) {
        for (auto& op : m_operators) op.refreshFrequency();
    }
}

void Op24Core::noteOn(float freq, float velocity, int midiNote, bool isLegato) {
    int noteNum = (int)(69.0 + 12.0 * std::log2(freq / 440.0));
    float gain = std::max(0.01f, velocity * 0.25f);

    // ユニゾン・ハーモニー用
    // ユニゾンデチューンの計算
    float finalFreq = m_unison.applyDetune(freq);

    m_noteFreq = finalFreq;
    const float phaseOffsetNorm = m_unison.getPhaseOffset();

    // ユニゾン・ハーモニー向けに変更
    // 計算した位相のズレをオペレータに渡す
    for (auto& op : m_operators) op.setUnisonPhaseOffset(phaseOffsetNorm);

    for (auto& op : m_operators) op.noteOn(finalFreq, gain, noteNum, isLegato);

    m_lfoPhase = 0.0;
    m_rateAccumulator = 0.0;
    m_interp.reset();
    m_interpR.reset();
 
    m_lfo.noteOn();
    m_ssgHwEnv.noteOn();
    m_ssgHwPEnv.noteOn();

    if (!isLegato) {
        m_stereo.reset();
        m_wtMod.reset();
        m_wtAmpMod.reset();

        if (!m_ampEnvG.isBypass()) {
            m_ampEnvGLevel = m_ampEnvG.noteOn();
        }

        if (!m_ssgSwEnv256g.isBypass()) {
            m_ssgSwEnv256g.noteOn();
        }

        if (!m_ssgSwPEnv256g.isBypass()) {
            m_ssgSwPEnv256g.noteOn();
        }
    }
}

void Op24Core::noteOff()
{
    for (auto& op : m_operators) op.noteOff();

    if (!m_ampEnvG.isBypass()) {
        m_ampEnvG.noteOff();
    }

    if (!m_ssgSwEnv256g.isBypass()) {
        m_ssgSwEnv256g.noteOff();
    }

    if (!m_ssgSwPEnv256g.isBypass()) {
        m_ssgSwPEnv256g.noteOff();
    }
}

bool Op24Core::isPlaying() const
{
    // 回していないオペレーターは止まったまま進まないので、鳴り終わりの判定に入れない
    // (入れるとボイスが空かない。出力へ届かないので、外しても音は変わらない)
    for (int i = 0; i < Op24PrValue::ops; ++i) {
        if (m_opRun[(size_t)i] && m_operators[(size_t)i].isPlaying()) return true;
    }

    if (m_ampEnvG.isPlaying()) return true;
    if (m_ssgSwEnv256g.isPlaying()) return true;
    if (m_ssgSwPEnv256g.isPlaying()) return true;

    return false;
}

void Op24Core::setPitchBend(int pitchWheelValue)
{
    float norm = (float)(pitchWheelValue - 8192) / 8192.0f;
    float semitones = 2.0f;
    float ratio = std::pow(2.0f, (norm * semitones) / 12.0f);

    for (auto& op : m_operators) op.setPitchBendRatio(ratio);
}

void Op24Core::setModulationWheel(int wheelValue)
{
    m_modWheel = (float)wheelValue / 127.0f;

    m_wtMod.setModWheel((float)wheelValue / 127.0f);
    m_wtAmpMod.setModWheel((float)wheelValue / 127.0f);
}

float Op24Core::getSample()
{
    float l = 0.0f;
    float r = 0.0f;

    renderFrame(l, r);

    return m_stereo.enable ? (l + r) * 0.5f : l;
}

void Op24Core::renderFrame(float& outL, float& outR)
{
    const double targetRate = m_targetRate;

    // MODULATION の速度は搬送波に対する比なので、ノートの位相増分を渡す
    float notePhaseDelta = (float)(m_noteFreq / targetRate);
    double stepSize = targetRate / m_hostSampleRate;

    m_rateAccumulator += stepSize;

    float currentOut[Op24PrValue::ops];

    while (m_rateAccumulator >= 1.0)
    {
        m_rateAccumulator -= 1.0;

        m_prevSample = m_lastSample;

        // オペレータより先にチップ全体のピッチ倍率を確定させる
        updateGlobalPitchRatio(notePhaseDelta);

        m_lfo.getSample();
        updateGlobalLfoMod();

        std::fill(std::begin(currentOut), std::end(currentOut), 0.0f);

        // finalOut は左。右 (finalR) は OP STEREO が入っているときだけ使う
        float finalOut = 0.0f;
        float finalR = 0.0f;

        // =================================================================
        // オペレータの評価 (OP1からの正順で計算)
        // テンプレートを用いたループ展開 (Loop Unrolling) によりさらに高速化
        // =================================================================
        processAllOperators(std::make_index_sequence<Op24PrValue::ops>{}, currentOut, finalOut, finalR);

        // 生成中の波形の窓 (4.4.0)。オペレーターごとの音と、足しただけの音を写す
        if (m_probe != nullptr) {
            // 窓が並べるのは OP1〜8 まで (StageProbe::maxOps)
            for (int i = 0; i < std::min(Op24PrValue::ops, StageProbe::maxOps); ++i) m_probeOps[(size_t)i] = currentOut[i];

            m_probeRaw = finalOut * 2.0f;
            m_probeRawR = finalR * 2.0f;
        }

        // =================================================================
        // 履歴 (History) のシフト
        // =================================================================

        // 生配列から std::array へのコピー
        std::copy(std::begin(currentOut), std::end(currentOut), m_history1.begin());

        // 包絡は 1 サンプルに 1 回だけ進め、同じ倍率を左右へ掛ける
        auto applyGain = [&](float gain) {
            finalOut *= gain;
            finalR *= gain;
        };

        // SSGハードウェアエンベロープ(SsgHwEnv)処理
        applyGain(m_ssgHwEnv.process());

        // WT AMP MOD。速さは搬送波との比なので、ノートの位相増分を渡す。
        applyGain(m_wtAmpMod.process(notePhaseDelta));

        // チップ全体の AMP ENV 処理
        if (!m_ampEnvG.isBypass()) {
            m_ampEnvGLevel = m_ampEnvG.process(m_ampEnvGLevel);
            applyGain(m_ampEnvGLevel);
        }
        else {
            if (m_ampEnvG.isRelease()) m_ampEnvG.bypassedReleasedProcess();
        }

        // SSGソフトウェアエンベロープ(SsgSwEnv256)処理
        if (!m_ssgSwEnv256g.isBypass()) {
            applyGain(m_ssgSwEnv256g.process());
        }
        else {
            if (m_ssgSwEnv256g.isRelease()) m_ssgSwEnv256g.bypassedReleasedProcess();
        }

        applyGain(2.0f); // ゲイン補正

        // 量子化 (BIT)。Raw のときは quantizeSample が素通しする
        finalOut = quantizeSample(finalOut, m_quantizeSteps);

        m_lastSample = finalOut;
        m_interp.push(m_lastSample);
        m_interpR.push(m_stereo.enable ? quantizeSample(finalR, m_quantizeSteps) : m_lastSample);
    }

    // m_rateAccumulator は直近に生成したサンプルからの進み具合を
    // ソースサンプル単位 (0.0〜1.0) で保持しているので、そのまま補間係数になる。
    // prev→last を補間する形なので、出力はソース 1 サンプル分だけ遅れる。
    float fraction = (float)m_rateAccumulator;

    outL = m_interp.read(m_interpMode, fraction) * m_level;
    outR = m_stereo.enable ? m_interpR.read(m_interpMode, fraction) * m_level : outL;
}

void Op24Core::setPcmBuffer(int opIndex, std::vector<float>* pcmData)
{
    if (opIndex >= 0 && opIndex < Op24PrValue::ops) {
        m_operators[opIndex].setPcmBuffer(pcmData);
    }
}

void Op24Core::setWtBuffer(int opIndex, std::vector<float>* wtData)
{
    if (opIndex >= 0 && opIndex < Op24PrValue::ops) {
        m_operators[opIndex].setWtBuffer(wtData);
    }
}

void Op24Core::setWt2Buffer(int opIndex, std::vector<float>* wtData)
{
    if (opIndex >= 0 && opIndex < Op24PrValue::ops) {
        m_operators[opIndex].setWt2Buffer(wtData);
    }
}

void Op24Core::renderNextBlock(float* outR, float* outL, int startSample, int sampleIdx, bool& isActive)
{
    float sampleL = 0.0f;
    float sampleR = 0.0f;

    renderFrame(sampleL, sampleR);

    // OP STEREO が入っているときだけ、左右を別に写す
    if (m_stereo.enable) probeWriteStereo(sampleL, sampleR);
    else probeWrite(sampleL);

    // ユニゾン・ハーモニー向けに変更
    float basePanL = m_panpot_l_rate;
    float basePanR = m_panpot_r_rate;

    m_unison.applyPan(basePanL, basePanR);

    const float gainComp = m_unison.getGainComp();

    sampleL *= gainComp;
    sampleR *= gainComp;

    outL[startSample + sampleIdx] += sampleL * basePanL;
    outR[startSample + sampleIdx] += sampleR * basePanR;

    isActive = isPlaying() || m_probeHold;
}

void Op24Core::clearPcmBuffer(int opIndex) {
    if (opIndex >= 0 && opIndex < Op24PrValue::ops) {
        m_operators[opIndex].clearPcmBuffer();
    }
}

void Op24Core::clearWtBuffer(int opIndex) {
    if (opIndex >= 0 && opIndex < Op24PrValue::ops) {
        m_operators[opIndex].clearWtBuffer();
    }
}

void Op24Core::clearWt2Buffer(int opIndex) {
    if (opIndex >= 0 && opIndex < Op24PrValue::ops) {
        m_operators[opIndex].clearWt2Buffer();
    }
}
// マトリックスでキャリアにもモジュレーターにもなっていない OP は外す
bool Op24Core::stageOpUsed(int op) const
{
    if (op < 0 || op >= Op24PrValue::ops) return false;

    return m_opRun[(size_t)op];
}

void Op24Core::updateRunningOps()
{
    m_opRun = reachableOps(m_activeRoutings);
}

// OP24 は決まったアルゴリズムを持たず、いつもマトリックスで組む (4.5.0)
void Op24Core::updateRoutingCache()
{
    Op24Core::AlgRouting customRouting;
    customRouting.out.fill(0.0f);
    for (auto& row : customRouting.mod) row.fill(0.0f);
    for (auto& row : customRouting.fbMod) row.fill(0.0f);

    // キャリアの設定
    for (int i = 0; i < Op24PrValue::ops; ++i) {
        if (m_algMatrix.isCarrier[i]) {
            customRouting.out[i] = 1.0f;
        }
    }

    // モジュレータの設定 (順方向)
    for (int src = 0; src < Op24PrValue::ops; ++src) {
        for (int dest = src + 1; dest < Op24PrValue::ops; ++dest) {
            if (m_algMatrix.mod[src][dest]) {
                customRouting.mod[dest][src] = 1.0f;
            }
        }
    }

    // フィードバックの設定 (逆方向・自身)
    for (int src = 0; src < Op24PrValue::ops; ++src) {
        for (int dest = 0; dest <= src; ++dest) {
            if (m_algMatrix.fbMod[src][dest]) {
                customRouting.fbMod[dest][src] = 1.0f;
            }
        }
    }

    applyRoutingToCache(customRouting);
    updateRunningOps();
}

void Op24Core::applyRoutingToCache(const AlgRouting& r)
{
    for (int i = 0; i < Op24PrValue::ops; ++i) {
        m_activeRoutings[i].modCount = 0;
        m_activeRoutings[i].fbModCount = 0;
        m_activeRoutings[i].outLevel = r.out[i];

        // 順方向
        for (int src = 0; src < Op24PrValue::ops; ++src) {
            if (r.mod[i][src] > 0.0f) {
                auto& conn = m_activeRoutings[i].mods[m_activeRoutings[i].modCount++];
                conn.srcOp = src; conn.amount = r.mod[i][src]; conn.isForward = true;
            }
        }
        // 逆方向(FB)
        for (int src = 0; src < Op24PrValue::ops; ++src) {
            if (r.fbMod[i][src] > 0.0f) {
                auto& conn = m_activeRoutings[i].fbMods[m_activeRoutings[i].fbModCount++];
                conn.srcOp = src; conn.amount = r.fbMod[i][src]; conn.isForward = false;
            }
        }
    }
}

template<size_t I>
inline void Op24Core::processSingleOperator(float* currentOut, float& finalOut, float& finalR)
{
    // 出力へ届かないオペレーターは回さない (4.5.0)。届く OP はどれもこの OP を読まないので、
    // 音は変わらない
    if (!m_opRun[I]) return;

    float modulator = 0.0f;
    float fbModulator = 0.0f;
    const auto& routing = m_activeRoutings[I];

    // 1. 通常の変調入力 (接続されているもの"だけ"を処理)
    for (int m = 0; m < routing.modCount; ++m) {
        const auto& conn = routing.mods[m];
        float srcVal = conn.isForward ? currentOut[conn.srcOp] : m_history1[conn.srcOp];
        modulator += srcVal * conn.amount;
    }

    // 2. フィードバック変調入力
    for (int f = 0; f < routing.fbModCount; ++f) {
        const auto& conn = routing.fbMods[f];
        float averageFb = m_operators[conn.srcOp].getFeedbackAverage();
        fbModulator += averageFb * conn.amount;
    }

    // 3. オペレータを計算
    // 生成中の波形の窓 (4.4.0)。変調前の音を見るときは、変調を入れずに回す
    if (m_probeNoMod) {
        modulator = 0.0f;
        fbModulator = 0.0f;
    }

    m_operators[I].getSample(currentOut[I], modulator, fbModulator, m_lfo, m_glMod, m_modWheel);

    if (m_opMask[I]) currentOut[I] = 0.0f;

    // 4. そのまま FinalOutput へ加算
    if (!m_stereo.enable) {
        finalOut += currentOut[I] * routing.outLevel;
        return;
    }

    // オペレーター単位のステレオ化 (4.5.0)。変調は currentOut を読むので、ここで位置を付けても変わらない
    if (routing.outLevel > 0.0f) m_stereo.add(I, currentOut[I] * routing.outLevel, finalOut, finalR);
}

// グローバル LFO の倍率。以前は 8 つのオペレーターがそれぞれ同じ式で解いていた (4.5.0)
void Op24Core::updateGlobalLfoMod()
{
    // グローバル AM (最大 96dB の減衰)。揺れ幅が 0 のときは 1 倍なので pow を省く
    m_glMod.amGain = 1.0f;

    if (m_lfo.am.enable) {
        const float amDb = m_lfo.value.am * m_lfo.am.depthDb;

        if (amDb != 0.0f) m_glMod.amGain = std::pow(10.0f, -amDb / 20.0f);
    }

    // オペレーターの LFO の PM が切のときの音程。グローバル PM とモジュレーションホイール
    float cents = 0.0f;

    if (m_lfo.pm.enable) cents += m_lfo.value.pm * m_lfo.pm.depthCent;

    cents += m_lfo.value.pm * (m_modWheel * 200.0f);

    m_glMod.pitchRatio = (cents != 0.0f) ? std::pow(2.0f, cents / 1200.0f) : 1.0f;
}
