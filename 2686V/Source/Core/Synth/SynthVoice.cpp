#include "./SynthVoice.h"
#include "../../Processor/Rhythm/ProcessorRhythmPads.h"

SynthVoice::SynthVoice()
{
    coreMap[(size_t)OscMode::OPNA] = &m_opnaCore;
    coreMap[(size_t)OscMode::OPN] = &m_opnCore;
    coreMap[(size_t)OscMode::OPL] = &m_oplCore;
    coreMap[(size_t)OscMode::OPL3] = &m_opl3Core;
    coreMap[(size_t)OscMode::OPM] = &m_opmCore;
    coreMap[(size_t)OscMode::OPZX7] = &m_opzx7Core;
    coreMap[(size_t)OscMode::SSG] = &m_ssgCore;
    coreMap[(size_t)OscMode::WAVETABLE] = &m_wtCore;
    coreMap[(size_t)OscMode::WT2] = &m_wt2Core;
    coreMap[(size_t)OscMode::RHYTHM] = &m_rhythmCore;
    coreMap[(size_t)OscMode::ADPCM] = &m_adpcmCore;
    coreMap[(size_t)OscMode::ADPCMPLUS] = &m_adpcmPlusCore;
    coreMap[(size_t)OscMode::BEEP] = &m_beepCore;
    coreMap[(size_t)OscMode::WTPLUS] = &m_wtPlusCore;
}

void SynthVoice::prepare(double sampleRate) {
    m_opnaCore.prepare(sampleRate);
    m_opnCore.prepare(sampleRate);
    m_oplCore.prepare(sampleRate);
    m_opl3Core.prepare(sampleRate);
    m_opmCore.prepare(sampleRate);
    m_opzx7Core.prepare(sampleRate);
    m_ssgCore.prepare(sampleRate);
    m_wtCore.prepare(sampleRate);
    m_wt2Core.prepare(sampleRate);
    // 使うパッドの数 (86V は 6)。後ろのパッドは鳴らさない。
    m_rhythmCore.setPadCount(RhythmPrValue::pads);
    m_rhythmCore.prepare(sampleRate);
    m_adpcmCore.prepare(sampleRate);
    m_adpcmPlusCore.prepare(sampleRate);
    m_beepCore.prepare(sampleRate);
    m_wtPlusCore.prepare(sampleRate);
}

void SynthVoice::reserveBlock(int samplesPerBlock)
{
    const auto n = (size_t)juce::jmax(0, samplesPerBlock);

    if (m_tapKeepL.size() < n) m_tapKeepL.resize(n);
    if (m_tapKeepR.size() < n) m_tapKeepR.resize(n);
}

void SynthVoice::setParameters(const SynthParams& params)
{
    m_mode = params.mode;

    // 鳴らすのは m_mode のコアだけ。renderNextBlock も startNote も
    // activeCore() しか見ないので、残りへ配っても捨てられる。
    // params は WtMod の波形表だけで 25KB あり、これを毎ブロック・全ボイス分、
    // コアの数だけ配っていた。
    //
    // 音は変わらない。この関数はブロックごとに renderNextBlock より先に呼ばれるので、
    // 音源を切り替えた直後でも、新しいコアは鳴る前に必ず最新の値を受け取る。
    // 各コアの setParameters は代入と派生値の作り直しだけで、値を溜め込まない
    // (refreshPcmBuffer や updatePhaseDelta も、そのとき持っている値から作り直すだけ)。
    //
    // 鳴っていないボイスへも配ると、ボイスの数 (ユニゾン込みで 80) だけ値の写しと
    // 派生値の作り直しが毎ブロック走る。PARAM ENV / TAP PARAM SEQUENCER を一度でも
    // 使ったボイスは、さらに値の丸ごとのコピーと読み直しまで続ける。鳴っていない
    // ボイスには配らず、押したとき (startNote の頭) に最新の値を配る (4.3.0)。
    m_latestParams = &params;

    if (!isVoiceActive()) return;

    if (auto* core = activeCore()) core->setParameters(params);
}

void SynthVoice::startNote(int midiNote, float velocity, juce::SynthesiserSound*, int)
{
    // 周波数計算
    auto cyclesPerSecond = juce::MidiMessage::getMidiNoteInHertz(midiNote);

    auto* core = activeCore();

    // 鳴っていないあいだに配られた値を、押す前に渡す
    if (m_latestParams != nullptr) core->setParameters(*m_latestParams);

    // 再生遅延は 1 音ごとに数え直す
    core->setDelaySampleRate(getSampleRate());
    core->beginDelay();

    // TAP AMP / PITCH SEQUENCER。段はシンセが打鍵ごとに 1 回だけ取り出して、
    // setTapValues で渡してある。音量は割合 (最後に決まった音量へ掛ける)、
    // 音程はセント (最後に決まった音程へ足す)。
    if (m_tapCents != 0.0f) cyclesPerSecond *= std::pow(2.0, (double)m_tapCents / 1200.0);

    // PARAM ENV / TAP PARAM SEQUENCER。押す前に値を置き換えておく (MUL や AR などは押したときに効く)
    beginParamMod(false);

    core->noteOn(cyclesPerSecond, velocity, midiNote);

    startOnGpu();
}

// GPU で鳴らせる声なら GPU へ渡す (4.5.0)。CPU の音源が押したときの計算を済ませたあとに呼ぶ
void SynthVoice::startOnGpu()
{
    stopOnGpu();

    if (m_gpu == nullptr || !m_gpu->active() || m_latestParams == nullptr) return;
    if (activeCore() != &m_opzx7Core) return;

    const bool usesArp = m_arpEnable && m_opzx7Core.m_unison.getTotal() > 1;

    if (!Opzx7Gpu::Engine::eligible(m_latestParams->opzx7, m_opzx7Core, usesArp)) return;

    m_onGpu = m_gpu->startVoice(m_gpuSlot, m_opzx7Core, m_tapGain);
}

void SynthVoice::stopOnGpu()
{
    if (!m_onGpu) return;

    m_gpu->killVoice(m_gpuSlot);
    m_onGpu = false;
}

void SynthVoice::beginParamMod(bool isLegato)
{
    auto* core = activeCore();

    core->m_paramMod.setTap(m_tapParam);
    core->m_paramMod.noteOn(isLegato);
    core->reapplyParamMod();

    applyArpOverride();
}

void SynthVoice::applyArpOverride()
{
    int freq = m_arpFreqBase;

    if (activeCore()->m_paramMod.arpOverride(freq)) freq = juce::jmax(1, freq);

    m_arpFreq = freq;
}

// n サンプルぶん PARAM ENV を進め、値が変わっていれば音源の値を読み直す
void SynthVoice::advanceParamMod(SynthCore* core, int n)
{
    if (!core->m_paramMod.advance(n)) return;

    core->reapplyParamMod();

    applyArpOverride();
}

// コアにブロックを描かせる。PARAM ENV が走っているあいだは paramModChunk サンプルずつ
// 区切り、区切りごとに値を進める (ブロックの途中でも指し先が動くように)
void SynthVoice::renderCore(SynthCore* core, float* outR, float* outL, int startSample, int numSamples, bool& isActive)
{
    if (!core->m_paramMod.hasEnvs()) {
        core->renderRange(outR, outL, startSample, numSamples, isActive);
        return;
    }

    for (int done = 0; done < numSamples;) {
        const int len = std::min(paramModChunk, numSamples - done);

        advanceParamMod(core, len);

        core->renderRange(outR, outL, startSample + done, len, isActive);

        done += len;

        if (!isActive) return;
    }
}

void SynthVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff)
    {
        activeCore()->m_paramMod.noteOff();

        m_opnaCore.noteOff();
        m_opnCore.noteOff();
        m_oplCore.noteOff();
        m_opl3Core.noteOff();
        m_opmCore.noteOff();
        m_opzx7Core.noteOff();

        if (m_onGpu) m_gpu->releaseVoice(m_gpuSlot);
        m_ssgCore.noteOff();
        m_wtCore.noteOff();
        m_wt2Core.noteOff();
        m_rhythmCore.noteOff();
        m_adpcmCore.noteOff();
        m_adpcmPlusCore.noteOff();
        m_beepCore.noteOff();
        m_wtPlusCore.noteOff();
    }
    else
    {
        stopOnGpu();
        clearCurrentNote();
    }
}

// 現在のスロットがこのボイスの番でなければ 0.0、番であれば 1.0 を返す。
// m_arpSmooth が有効なときは、スロットの先頭と末尾に極短いランプを掛けて
// 低速時のクリックノイズを抑える (高速時は実質ハードゲートのまま)。
float SynthVoice::getArpGain() const
{
    const auto& unison = activeCore()->m_unison;
    const int total = unison.getTotal();

    if (total <= 1) return 1.0f;

    const int slot = (int)m_arpPhase % total;
    if (slot != unison.getIndex()) return 0.0f;

    if (!m_arpSmooth) return 1.0f;

    // スロット内の位置 (0.0〜1.0)
    const float pos = (float)(m_arpPhase - std::floor(m_arpPhase));

    // ランプ長は 0.5ms 相当。ただしスロット長の 1/4 を上限とする
    const double slotSeconds = 1.0 / (double)juce::jmax(1, m_arpFreq);
    const float ramp = juce::jmin(0.25f, (float)(0.0005 / slotSeconds));

    if (ramp <= 0.0f) return 1.0f;
    if (pos < ramp) return pos / ramp;
    if (pos > 1.0f - ramp) return (1.0f - pos) / ramp;

    return 1.0f;
}

void SynthVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (!isVoiceActive()) return;

    // GPU で鳴らしている声 (4.5.0)。音は GPU が作るので、区切りを渡すだけ。
    // 鳴り終わりは、ひとつ前のブロックで GPU が出した結果で知る
    if (m_onGpu)
    {
        if (!m_gpu->active() || m_gpu->finished(m_gpuSlot))
        {
            m_onGpu = false;
            clearCurrentNote();
            return;
        }

        m_gpu->render(m_gpuSlot, m_opzx7Core, m_latestParams->opzx7, startSample, numSamples);
        return;
    }

    float* outL = outputBuffer.getWritePointer(0);
    float* outR = outputBuffer.getWritePointer(1);

    auto* core = activeCore();

    // 再生遅延。待っている間はコアを回さないので、位相も包絡も進まない。
    // 鳴らない時間を作るだけで、音そのものは待ったあとの頭から始まる。
    if (core->m_delayLeft > 0)
    {
        const int skip = core->consumeDelay(numSamples);

        startSample += skip;
        numSamples -= skip;

        if (numSamples <= 0) return;
    }

    // 生成中の波形の窓 (4.4.0)。コアが写す位置を、このブロックの頭から数える
    if (core->m_probe != nullptr) core->m_probe->cursor = startSample;

    // アルペジオはユニゾンが2ボイス以上のときだけ意味を持つ
    const bool useArp = m_arpEnable && core->m_unison.getTotal() > 1;

    // スロットは 1 サンプルあたりこれだけ進む
    const double arpDelta = (getSampleRate() > 0.0)
        ? ((double)m_arpFreq / getSampleRate())
        : 0.0;

    // アルペジオが要らないときは、ブロックぶんをまとめてコアへ任せる。
    // 1 サンプルごとに仮想呼び出しを通していたのを、1 ブロックに 1 回にする。
    if (!useArp)
    {
        bool isActive = false;

        if (m_tapGain == 1.0f) {
            renderCore(core, outR, outL, startSample, numSamples, isActive);
        }
        else {
            // コアは出力へ足し込むので、足した分だけに TAP AMP の倍率を掛ける
            if ((int)m_tapKeepL.size() < numSamples) {
                m_tapKeepL.resize((size_t)numSamples);
                m_tapKeepR.resize((size_t)numSamples);
            }

            std::copy(outL + startSample, outL + startSample + numSamples, m_tapKeepL.begin());
            std::copy(outR + startSample, outR + startSample + numSamples, m_tapKeepR.begin());

            renderCore(core, outR, outL, startSample, numSamples, isActive);

            for (int i = 0; i < numSamples; ++i) {
                outL[startSample + i] = m_tapKeepL[(size_t)i] + (outL[startSample + i] - m_tapKeepL[(size_t)i]) * m_tapGain;
                outR[startSample + i] = m_tapKeepR[(size_t)i] + (outR[startSample + i] - m_tapKeepR[(size_t)i]) * m_tapGain;
            }
        }

        if (!isActive) clearCurrentNote();

        return;
    }

    for (int i = 0; i < numSamples; ++i)
    {
        bool isActive = false;

        // コアは outX[startSample + sampleIdx] へ加算するだけなので、
        // (0, 0) を渡せば単一の float へ書かせることができる。
        // 消音中もコアを回すことで位相とエンベロープは走り続ける。
        float scratchL = 0.0f;
        float scratchR = 0.0f;

        // PARAM ENV。区切りごとに値を進める (アルペジオのない描き方と同じ間隔)
        if (i % paramModChunk == 0 && core->m_paramMod.hasEnvs()) advanceParamMod(core, std::min(paramModChunk, numSamples - i));

        core->renderNextBlock(&scratchR, &scratchL, 0, 0, isActive);

        const float gain = getArpGain() * m_tapGain;

        outL[startSample + i] += scratchL * gain;
        outR[startSample + i] += scratchR * gain;

        m_arpPhase += arpDelta;

        // total スロットで一巡するので、そこで折り返して精度落ちを防ぐ
        const double cycle = (double)core->m_unison.getTotal();
        if (m_arpPhase >= cycle) m_arpPhase -= cycle;

        if (!isActive)
        {
            clearCurrentNote();
            break;
        }
    }
}

void SynthVoice::setCurrentPlaybackSampleRate(double newRate)
{
    juce::SynthesiserVoice::setCurrentPlaybackSampleRate(newRate);

    if (newRate > 0.0)
    {
        // PARAM ENV はホストのレートで進める
        for (auto* core : coreMap) if (core != nullptr) core->m_paramMod.prepare(newRate);

        m_opnaCore.prepare(newRate);
        m_opnCore.prepare(newRate);
        m_oplCore.prepare(newRate);
        m_opl3Core.prepare(newRate);
        m_opmCore.prepare(newRate);
        m_opzx7Core.prepare(newRate);
        m_ssgCore.prepare(newRate);
        m_wtCore.prepare(newRate);
        m_wt2Core.prepare(newRate);
        m_rhythmCore.prepare(newRate);
        m_adpcmCore.prepare(newRate);
        m_adpcmPlusCore.prepare(newRate);
        m_beepCore.prepare(newRate);
        m_wtPlusCore.prepare(newRate);
    }
}

// ピッチベンド
void SynthVoice::pitchWheelMoved(int newPitchWheelValue)
{
    activeCore()->setPitchBend(newPitchWheelValue);
}

void SynthVoice::controllerMoved(int controllerNumber, int newControllerValue)
{
    // CC #1 = Modulation Wheel
    if (controllerNumber == 1)
    {
        activeCore()->setModulationWheel(newControllerValue);
    }
}

void SynthVoice::setOpzx7PcmBuffer(int opIndex, std::vector<float>* pcmData)
{
    m_opzx7Core.setPcmBuffer(opIndex, pcmData);
}

void SynthVoice::setWtPlusWaveSlots(const WtPlusWaveSlots* slots)
{
    m_wtPlusCore.setWaveSlots(slots);
}

void SynthVoice::setOpzx7WtBuffer(int opIndex, std::vector<float>* wtData)
{
    m_opzx7Core.setWtBuffer(opIndex, wtData);
}

void SynthVoice::setOpzx7Wt2Buffer(int opIndex, std::vector<float>* wtData)
{
    m_opzx7Core.setWt2Buffer(opIndex, wtData);
}

void SynthVoice::clearOpzx7PcmBuffer(int opIndex)
{
    m_opzx7Core.clearPcmBuffer(opIndex);
}

void SynthVoice::clearOpzx7WtBuffer(int opIndex)
{
    m_opzx7Core.clearWtBuffer(opIndex);
}

void SynthVoice::clearOpzx7Wt2Buffer(int opIndex)
{
    m_opzx7Core.clearWt2Buffer(opIndex);
}

void SynthVoice::setCurveCore(CurveCore* p_curveCore)
{
    m_opnaCore.setCurveCore(p_curveCore);
    m_opnCore.setCurveCore(p_curveCore);
    m_oplCore.setCurveCore(p_curveCore);
    m_opl3Core.setCurveCore(p_curveCore);
    m_opmCore.setCurveCore(p_curveCore);
    m_opzx7Core.setCurveCore(p_curveCore);
    m_ssgCore.setCurveCore(p_curveCore);
    m_wtCore.setCurveCore(p_curveCore);
    m_wt2Core.setCurveCore(p_curveCore);
    m_rhythmCore.setCurveCore(p_curveCore);
    m_adpcmCore.setCurveCore(p_curveCore);
    m_adpcmPlusCore.setCurveCore(p_curveCore);
    m_beepCore.setCurveCore(p_curveCore);
    m_wtPlusCore.setCurveCore(p_curveCore);
}

bool SynthVoice::isPlaying()
{
    return activeCore()->isPlaying();
}
