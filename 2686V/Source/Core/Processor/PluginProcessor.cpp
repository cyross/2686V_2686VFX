#include "PluginProcessor.h"

#include "Shared/Core/Gui/GuiColorFile.h"
#include "Shared/Gui/Components/StageWave/StageRig.h"
#include "Shared/Core/Synth/StepTableIo.h"
#include "Shared/Core/Io/IoStepEnvLegacy.h"
#include "Shared/Core/Io/IoMidiParam.h"
#include "Shared/Core/Io/IoParamEnvLegacy.h"
#include "../../Processor/Rhythm/ProcessorRhythmPads.h"
#include "../Const/ConstPlugin.h"
#include "../../Effect/Fx/FxOrder.h"
#include <limits>
#include <algorithm>
#include <cmath>
#include <set>

#include "Shared/Core/Processor/ProcessorNames.h"
#include "Shared/Core/Processor/ProcessorHelper.h"
#include "Shared/Core/Synth/ChipDac.h"
#include "Shared/Core/Io/IoMovedFile.h"
#include "Shared/Core/Io/IoVersion.h"
#include "Shared/Processor/Wt2/ProcessorWt2Keys.h"
#include "../../Gui/Settings/SettingsKeys.h"
#include "../../Gui/Settings/SettingsValues.h"

#include "Shared/Core/Gui/GuiValues.h"
#include "../Gui/GuiTabCount.h"
#include "../Const/ConstPresetFolder.h"

namespace
{
	// ファイルの中身を見分ける印
	const Io::ParamFormat settingsFormat{ "settings", 1 };
	const Io::ParamFormat presetFormat{ "preset", 1 };

	// CHIP DAC (QUALITY)。鳴らしている音源が実機の DAC を通すよう指定して
	// いれば、その DAC の形を返す。SSG は音源の中で通すので、ここには無い。
	const ChipDac::Spec* chipDacOf(const SynthParams& params)
	{
		switch (params.mode) {
		case OscMode::OPNA: return params.opna.quality.chipDac ? &ChipDac::opna : nullptr;
		case OscMode::OPN:  return params.opn.quality.chipDac ? &ChipDac::opn : nullptr;
		case OscMode::OPL:  return params.opl.quality.chipDac ? &ChipDac::opl : nullptr;
		case OscMode::OPL3: return params.opl3.quality.chipDac ? &ChipDac::opl3 : nullptr;
		case OscMode::OPM:  return params.opm.quality.chipDac ? &ChipDac::opm : nullptr;
		default: return nullptr;
		}
	}

	// 読み込んだ音声ファイルが、そのまま扱える大きさかどうか。
	// createReaderFor は「形式が分かった」ことしか言わない。チャンネル数 0 や、
	// int に収まらない長さがそのまま来ることがある。AudioBuffer::setSize は
	// 負の大きさを、getReadPointer(0) は無いチャンネルを、どちらも黙って受け取る。
	// 読み込みの上限。音色の素材なので、何十分もある音声を丸ごと抱える必要は無い。
	// 上限が int の最大値のままだと、間違えて大きなファイルを選んだときに
	// そのぶんだけメモリを取ってしまう。
	// 32bit float へ展開するので、1 チャンネル 64M サンプルでおよそ 256MB。
	// 44.1kHz なら 25 分ぶんにあたる。
	constexpr juce::int64 maxLoadableSamples = 64ll * 1024 * 1024;

	inline bool isLoadableAudio(const juce::AudioFormatReader& reader)
	{
		return reader.numChannels > 0
			&& reader.lengthInSamples > 0
			&& reader.lengthInSamples <= maxLoadableSamples;
	}

	// 読めないファイルを選んだときの断り。黙って何も起きないと、
	// 読み込めたのか失敗したのか分からない。
	inline void tellAudioNotLoadable(const juce::File& file, const juce::AudioFormatReader& reader)
	{
		const juce::String reason = (reader.lengthInSamples > maxLoadableSamples)
			? I18n::pick(u8"長すぎて読み込めません。", u8"It is too long to read.")
			: I18n::pick(u8"音声として読み取れませんでした。", u8"It could not be read as audio.");

		juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
			I18n::pick(u8"音声ファイルを読み込めません", u8"Cannot read this audio file"),
			reason + "\n\n" + file.getFileName());
	}

	// 環境設定を書き出す側。項目の型ごとに受け口を分けてある。
	struct EnvironmentWriter
	{
		Io::ParamWriter& writer;

		void operator()(const juce::String& key, int value) { writer.set(key, value); }
		void operator()(const juce::String& key, bool value) { writer.set(key, value); }
		void operator()(const juce::String& key, float value) { writer.set(key, value); }
		void operator()(const juce::String& key, const juce::String& value) { writer.set(key, value); }
	};

	// 読み込む側。書かれていない項目は今の値のまま残す。
	struct EnvironmentReader
	{
		const Io::ParamReader& reader;

		void operator()(const juce::String& key, int& value) { value = reader.getInt(key, value); }
		void operator()(const juce::String& key, bool& value) { value = reader.getBool(key, value); }
		void operator()(const juce::String& key, float& value) { value = reader.getFloat(key, value); }
		void operator()(const juce::String& key, juce::String& value) { value = reader.getString(key, value); }
	};
}

// ============================================================================
// Constructor
// ============================================================================
AudioPlugin2686V::AudioPlugin2686V()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
        // シンセモード: 入力なし、ステレオ出力あり
        .withOutput(Global::Audio::output, juce::AudioChannelSet::stereo(), true)
    ),
    // Initialize APVTS (Parameters are created here)
    apvts(*this, &undoManager, Global::Plugin::parameters, createParameterLayout()) // APVTSの初期化
#endif
{
    prMap[OscMode::OPNA] = &prOpna;
    prMap[OscMode::OPN] = &prOpn;
    prMap[OscMode::OPL] = &prOpl;
    prMap[OscMode::OPL3] = &prOpl3;
    prMap[OscMode::OPM] = &prOpm;
    prMap[OscMode::OPZX7] = &prOpzx7;
    prMap[OscMode::SSG] = &prSsg;
    prMap[OscMode::WAVETABLE] = &prWt;
    prMap[OscMode::WT2] = &prWt2;
    prMap[OscMode::WTPLUS] = &prWtPlus;
    prMap[OscMode::RHYTHM] = &prRhythm;
    prMap[OscMode::ADPCM] = &prAdpcm;
    prMap[OscMode::ADPCMPLUS] = &prAdpcmPlus;
    prMap[OscMode::BEEP] = &prBeep;

    pMode = apvts.getRawParameterValue(CPK::mode);
    pMonoMode = apvts.getRawParameterValue(CPK::Midi::monoMode);
    pUseVelocity = apvts.getRawParameterValue(CPK::Midi::useVelocity);
    pPitchResetOnLegato = apvts.getRawParameterValue(CPK::Midi::pitchResetOnLegato);
    pFixedVelocity = apvts.getRawParameterValue(CPK::Midi::fixedVelocity);

    // パターン (4.5.0)。音源の init (パラメータのポインタを引く) より前に、区分を集めておく
    patterns.attach(apvts, stepTables);

    prOpna.init(apvts, modWaveSlots, stepTables);
    prOpn.init(apvts, modWaveSlots, stepTables);
    prOpl.init(apvts, modWaveSlots, stepTables);
    prOpl3.init(apvts, modWaveSlots, stepTables);
    prOpm.init(apvts, modWaveSlots, stepTables);
    prOpzx7.init(apvts, modWaveSlots, stepTables);
    prOpzx7.setCpuLoad(&opzx7Load);
    prSsg.init(apvts, modWaveSlots, stepTables);
    prWt.init(apvts, modWaveSlots, stepTables);
    prWt2.init(apvts, modWaveSlots, stepTables);
    prWtPlus.init(apvts, modWaveSlots, stepTables);
    prRhythm.init(apvts, modWaveSlots, stepTables);
    prAdpcm.init(apvts, modWaveSlots, stepTables);
    prAdpcmPlus.init(apvts, modWaveSlots, stepTables);
    prBeep.init(apvts, modWaveSlots, stepTables);
    prFx.init(apvts);
    prCurve.init(apvts);
    m_curveCore.setParameters(prCurve.m_curveParams);

    m_synth.addSound(new SynthSound());
    for (int i = 0; i < Global::totalVoices; i++) {
        auto voice = new SynthVoice();

        voice->prepare(44100.0);
        voice->setGpu(&m_opzx7Gpu, i);
        voice->setCurveCore(&m_curveCore);

        // WT+ の波形メモリはプロセッサが所有し続けるので、参照は一度渡せば足りる
        voice->setWtPlusWaveSlots(&wtPlusWaves);

        m_synth.addVoice(voice);
    }

    prFx.prepare(44100.0);

    m_curveCore.bakeCurves();

    formatManager.registerBasicFormats();
    // 声を CPU スレッドで分けて鳴らす (4.5.0)。働き手は prepareToPlay で用意する
    m_synth.voiceThreads = &m_voiceThreads;

    loadStartupSettings();

    // 起動時の色 (4.5.0)
    GuiColorFile::applyOnce(wrapperType, getPluginDirectory(), getStartupSettingsFile(), defaultColorSettingDir);

    // PCM の音色モードの表を先に作っておく (4.5.0)
    m_tonePrebuild.add([this](PcmTonePrebuild& tone) { prOpzx7.prebuildTone(tone, opzx7PcmBuffers, getSampleRate()); });
    m_tonePrebuild.add([this](PcmTonePrebuild& tone) { prAdpcm.prebuildTone(tone, m_adpcmPcm); });
    m_tonePrebuild.add([this](PcmTonePrebuild& tone) { prAdpcmPlus.prebuildTone(tone, m_adpcmPlusPcm); });

    // MIDI の標準設定 (4.5.0)。DAW の状態やプリセットを読めば、そちらの MIDI の設定に替わる
    MidiParamFile::applyAtStartup(getPluginDirectory(), apvts);
}

// ============================================================================
// Destructor
// ============================================================================
AudioPlugin2686V::~AudioPlugin2686V() {}

// ============================================================================
// Parameter Layout Definition (Visible to DAW and GUI)
// ============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout AudioPlugin2686V::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Mode: 0:OPNA, 1:OPN, 2:OPL, 3:OPLL, 4:OPL3, 5:OPM, 6: OPZX7 7:SSG, 8:WAVETABLE 9:WT2 10:RHYTHM, 11:ADPCM. 12:FX, 13:PRESET, 14:SETTING, 15:ABOUT
    layout.add(std::make_unique<juce::AudioParameterInt>(CPK::mode, CPN::mode, 0, CoreGuiValue::TabNumber, 0));

    prOpna.createLayout(layout);
	prOpn.createLayout(layout);
	prOpl.createLayout(layout);
	prOpl3.createLayout(layout);
	prOpm.createLayout(layout);
	prOpzx7.createLayout(layout);
	prSsg.createLayout(layout);
	prWt.createLayout(layout);
    prWt2.createLayout(layout);
    prWtPlus.createLayout(layout);
    prRhythm.createLayout(layout);
	prAdpcm.createLayout(layout);
	prAdpcmPlus.createLayout(layout);
    prBeep.createLayout(layout);
	prFx.createLayout(layout);
	prCurve.createLayout(layout);

    layout.add(std::make_unique<juce::AudioParameterBool>(
        CPK::Midi::monoMode,
        CPN::Midi::monoMode,
        CPV::Midi::MonoMode::initial
    ));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        CPK::Midi::useVelocity,
        CPN::Midi::useVelocity,
        CPV::Midi::UseVelocity::initial
    ));

    layout.add(std::make_unique<juce::AudioParameterBool>(
        CPK::Midi::pitchResetOnLegato,
        CPN::Midi::pitchResetOnLegato,
        CPV::Midi::PitchResetOnLegato::initial
    ));

    layout.add(CPV::makeFloat(
        CPK::Midi::fixedVelocity,
        CPN::Midi::fixedVelocity,
        CPV::Midi::FixedVelocity::min,
        CPV::Midi::FixedVelocity::max,
        CPV::Midi::FixedVelocity::initial
    ));

    return layout;
}

// ============================================================================
// Prepare To Play
// ============================================================================
void AudioPlugin2686V::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    // 再生ランプを、音が絶えてから落とすまでの長さ
    m_audibleHoldSamples = (int)(sampleRate * audibleHoldSeconds);
    m_audibleHoldLeft = 0;
    m_audible.store(false, std::memory_order_relaxed);

    m_synth.setCurrentPlaybackSampleRate(sampleRate);

    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = static_cast<SynthVoice*>(m_synth.getVoice(i))) {
            voice->prepare(sampleRate);
            voice->reserveBlock(samplesPerBlock);
        }
    }

    prFx.prepare(sampleRate);

    // 声を CPU スレッドで分けて鳴らす (4.5.0)。入れているときだけ、働き手のスレッドを用意する
    m_voiceThreads.reserveVoices(m_synth.getNumVoices());
    m_voiceThreads.setThreads(voiceThreadsSetting.threads(VoiceThreads::hardwareThreads()), samplesPerBlock);

    // GPU (4.5.0)。入れているときだけ用意し、出力の遅れをホストへ知らせる。
    // 切っているときは GPU のメモリーを取らない (プラグインをいくつ立てても GPU を食わない)
    if (opzx7Load.useGpu())
        m_opzx7Gpu.prepare(sampleRate, samplesPerBlock, m_synth.getNumVoices());
    else
        m_opzx7Gpu.release();

    setLatencySamples(opzx7Load.useGpu() && m_opzx7Gpu.ready() ? m_opzx7Gpu.latencySamples() : 0);
}

void AudioPlugin2686V::syncVoiceThreads()
{
    // まだ prepareToPlay が来ていなければ、そこでそろえる
    if (getBlockSize() <= 0) return;

    m_voiceThreads.reserveVoices(m_synth.getNumVoices());
    m_voiceThreads.setThreads(voiceThreadsSetting.threads(VoiceThreads::hardwareThreads()), getBlockSize());
}

void AudioPlugin2686V::syncOpzx7Gpu()
{
    // 鳴らしながら入れたときは、オーディオを止めているあいだに用意する。
    // 切ったときは、次のブロックで GPU の声を止めて遅れを 0 に戻す (用意したものは次の prepareToPlay で放す)
    if (!opzx7Load.useGpu() || m_opzx7Gpu.ready() || getSampleRate() <= 0.0 || getBlockSize() <= 0) return;

    suspendProcessing(true);
    m_opzx7Gpu.prepare(getSampleRate(), getBlockSize(), m_synth.getNumVoices());
    suspendProcessing(false);
}

// ============================================================================
// Release Resources
// ============================================================================
void AudioPlugin2686V::releaseResources()
{
    // Memory release is handled automatically by JUCE Synthesiser class,
    // so this can basically be empty.
}

// ============================================================================
// Process Block (Main Audio Processing Loop)
// ============================================================================
void AudioPlugin2686V::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // 生成中の波形の窓の「DAW 追従」で使う、DAW のテンポと拍子 (4.4.0)
    captureHostTempo(getPlayHead());

    // DAW の再生を止めたら、TAP SEQUENCER を開始前へ戻す。鍵を見る前に
    stepTables.followTransport(getPlayHead());

    // パターン (4.5.0)。使う組の値を音の側へ写す。組を切り替えて RESET TO CHANGE が
    // 入っていれば、鳴っている音の UNISON の ARP を頭から始め直す
    patterns.process();
    m_synth.restartArps(patterns.restartSum(EnvPattern::unison));
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

    m_synth.currentParams = &m_currentParams;

    // 【シンセモード】
    // 入力バッファはノイズの原因になるのでクリアする
    buffer.clear();

    // --- Global ---
    int m = PrHelper::getInt(pMode);

    // 持っていないチャンネルの番号が来ることがある。チャンネルを全部持つ
    // プラグインで作ったプリセットを読み込んだときで、MODE の上限はタブの
    // 数なので、チャンネルの少ないプラグインでは通ってしまう。
    //
    // そのまま引くと、prMap が無いキーへ空のポインタを挿し込んで返す。
    // 辿った先で落ちるので、知らない番号は先頭のチャンネルへ戻す。
    if (m < 0 || m >= (int)OscMode::Count) m = 0;

    m_currentParams.mode = (OscMode)m;

    // チャンネルが変わったら、鳴っていた音と押している鍵盤を落とす。
    // 切り替えた先では前のチャンネルの音は鳴らないので、押しっぱなしの
    // 扱いを残すと、音が出ていないのに再生ランプが点いたままになる。
    if (m_currentParams.mode != m_lastRenderedMode) {
        m_lastRenderedMode = m_currentParams.mode;

        for (int i = 0; i < m_synth.getNumVoices(); ++i) {
            if (auto* voice = m_synth.getVoice(i)) voice->stopNote(0.0f, false);
        }

        m_synth.midiKeysClear();
    }

    // map を [] で引くと、無いキーのときに空のポインタを挿し込んでしまう。
    // 上で丸めてあるので届かないはずだが、辿る前に確かめておく。
    auto found = prMap.find(m_currentParams.mode);

    if (found == prMap.end() || found->second == nullptr) return;

    found->second->processBlock(m_currentParams, apvts);

    if (m_currentParams.mode == OscMode::OPZX7)
    {
        // プラグインプロセッサから直接最新のマトリックス情報を引っ張ってくる
        m_currentParams.opzx7.algFb.matrix.mode = getOpzx7AlgMode();

        // DSP用に定義した AlgMatrixParams へ移し替える
        const AlgMatrixState& guiState = getOpzx7AlgMatrixForAudio();
        for (int i = 0; i < 8; ++i) {
            m_currentParams.opzx7.algFb.matrix.isCarrier[i] = guiState.isCarrier[i];
            for (int j = 0; j < 8; ++j) {
                // UIで設定した値をそのままDSPの配列にマッピングする
                m_currentParams.opzx7.algFb.matrix.mod[i][j] = guiState.mod[i][j];
                m_currentParams.opzx7.algFb.matrix.fbMod[i][j] = guiState.fbMod[i][j];
            }
        }
    }

    // ADPCM の素材。新しく符号化されたものが出ていれば持ち替える。
    m_adpcmPcm.acquireForAudio();
    m_currentParams.adpcm.source = &m_adpcmPcm.forAudio();

    for (int i = 0; i < RhythmPrValue::pads; ++i) {
        m_rhythmPcm[(size_t)i].acquireForAudio();
        m_currentParams.rhythm.pads[(size_t)i].source = &m_rhythmPcm[(size_t)i].forAudio();
    }

    // ADPCM+ の素材。鳴らすのは TARGET で選んだ 1 本だけ。
    //
    // 添え字は adpcmPlusSlot という名前で持つ。音源を絞ったプラグインを
    // 作るときは ADPCM+ に触れる行ごと落とすので、この 3 行がそろって
    // 消えるよう、名前に音源の名を入れてある (tools/gen_plugin.py)。
    const int adpcmPlusSlot = std::clamp(m_currentParams.adpcmPlus.slot, 0, Global::AdpcmPlus::slots - 1);

    m_adpcmPlusPcm[(size_t)adpcmPlusSlot].acquireForAudio();
    m_currentParams.adpcmPlus.source = &m_adpcmPlusPcm[(size_t)adpcmPlusSlot].forAudio();

    // PARAM ENV / TAP PARAM SEQUENCER が ADPCM+ の VOICE を置き換えると、選んでいないスロットも鳴る (4.3.0)。
    // ADPCM+ の行は音源を絞ったプラグインで丸ごと落とすので、1 行に収めてある (tools/gen_plugin.py)
    for (int adpcmPlusIdx = 0; adpcmPlusIdx < Global::AdpcmPlus::slots; ++adpcmPlusIdx) { m_adpcmPlusPcm[(size_t)adpcmPlusIdx].acquireForAudio(); m_currentParams.adpcmPlus.sources[(size_t)adpcmPlusIdx] = &m_adpcmPlusPcm[(size_t)adpcmPlusIdx].forAudio(); }

    if (m_currentParams.mode == OscMode::RHYTHM)
    {
        for (int i = 0; i < RhythmPrValue::pads; ++i) {
            const auto& q = m_currentParams.rhythm.pads[(size_t)i].quality;

            if (m_rhythmPcm[(size_t)i].needsRebuild(q.mode, q.rate, q.nrResample)) {
                m_rhythmWantQuality[(size_t)i].store(q.mode, std::memory_order_relaxed);
                m_rhythmWantRate[(size_t)i].store(q.rate, std::memory_order_relaxed);
                m_rhythmWantClean[(size_t)i].store(q.nrResample, std::memory_order_relaxed);

                triggerAsyncUpdate();
            }
        }
    }

    if (m_currentParams.mode == OscMode::ADPCMPLUS)
    {
        const int q = m_currentParams.adpcmPlus.quality.mode;
        const int r = m_currentParams.adpcmPlus.quality.rate;
        const bool clean = m_currentParams.adpcmPlus.quality.nrResample;

        // 符号化は鳴らしている 1 本だけでよい。ほかは選ばれたときに作る。
        if (m_adpcmPlusPcm[(size_t)adpcmPlusSlot].needsRebuild(q, r, clean)) {
            m_adpcmPlusWantQuality[(size_t)adpcmPlusSlot].store(q, std::memory_order_relaxed);
            m_adpcmPlusWantRate[(size_t)adpcmPlusSlot].store(r, std::memory_order_relaxed);
            m_adpcmPlusWantClean[(size_t)adpcmPlusSlot].store(clean, std::memory_order_relaxed);

            triggerAsyncUpdate();
        }

        // VOICE を置き換えると選んでいないスロットも鳴るので、読み込んであるスロットはすべて符号化しておく (4.3.0)
        for (int adpcmPlusIdx = 0; adpcmPlusIdx < Global::AdpcmPlus::slots; ++adpcmPlusIdx) if (adpcmPlusIdx != adpcmPlusSlot && m_adpcmPlusPcm[(size_t)adpcmPlusIdx].needsRebuild(q, r, clean)) { m_adpcmPlusWantQuality[(size_t)adpcmPlusIdx].store(q, std::memory_order_relaxed); m_adpcmPlusWantRate[(size_t)adpcmPlusIdx].store(r, std::memory_order_relaxed); m_adpcmPlusWantClean[(size_t)adpcmPlusIdx].store(clean, std::memory_order_relaxed); triggerAsyncUpdate(); }
    }

    if (m_currentParams.mode == OscMode::ADPCM)
    {
        const int q = m_currentParams.adpcm.quality.mode;
        const int r = m_currentParams.adpcm.quality.rate;
        const bool clean = m_currentParams.adpcm.quality.nrResample;

        // 符号化は素材まるごとを舐める上に中で確保する。ここでやると音が途切れる
        // ので、指定だけ置いてメッセージスレッドへ頼む。出来上がるまでは
        // 前の符号化で鳴らし続ける (数ミリ秒遅れて切り替わる)。
        if (m_adpcmPcm.needsRebuild(q, r, clean)) {
            m_adpcmWantQuality.store(q, std::memory_order_relaxed);
            m_adpcmWantRate.store(r, std::memory_order_relaxed);
            m_adpcmWantClean.store(clean, std::memory_order_relaxed);

            triggerAsyncUpdate();
        }
    }

    bool isMono = PrHelper::getBool(pMonoMode);

    m_synth.isMonoMode = isMono;
    m_currentParams.monoMode = isMono;

    bool useVelo = PrHelper::getBool(pUseVelocity);

    m_synth.useVelocity = useVelo;
    m_currentParams.useVelocity = useVelo;

    bool ptResetOnLegato = PrHelper::getBool(pPitchResetOnLegato);

    m_synth.pitchResetOnLegato = ptResetOnLegato;
    m_currentParams.pitchResetOnLegato = ptResetOnLegato;

    m_currentParams.liveDetune = liveDetune;
    m_currentParams.fmHwValues = fmHwValues;
    m_currentParams.polyphony = m_currentParams.mode == OscMode::OPZX7 ? opzx7Load.polyphonyMax() : 0;

    float fixedVelocity = PrHelper::getFloat(pFixedVelocity);

    m_synth.fixedVelocity = fixedVelocity;
    m_currentParams.fixedVelocity = fixedVelocity;

    // Apply to each voice
    for (int i = 0; i < m_synth.getNumVoices(); ++i)
    {
        if (auto* voice = static_cast<SynthVoice*>(m_synth.getVoice(i)))
        {
            voice->setParameters(m_currentParams);
        }
    }

    // 画面から新しい枠が出ていたら持ち替える。中身のコピーはしない。
    m_curveCore.acquireForAudio();

    // GPU で鳴らすか (4.5.0)。入り切りしたら鳴っている音を止め、出力の遅れをホストへ知らせ直す
    const bool useGpu = opzx7Load.useGpu() && m_currentParams.mode == OscMode::OPZX7;

    if (m_opzx7Gpu.beginBlock(useGpu, buffer.getNumSamples()))
    {
        for (int i = 0; i < m_synth.getNumVoices(); ++i) {
            if (auto* voice = m_synth.getVoice(i)) voice->stopNote(0.0f, false);
        }

        setLatencySamples(m_opzx7Gpu.active() ? m_opzx7Gpu.latencySamples() : 0);
    }

    // シンセの発音
    m_synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());

    // GPU で鳴らした声を足す。入れているあいだは、CPU の声も同じだけ遅らせて揃える
    m_opzx7Gpu.endBlock(buffer);

    // CHIP DAC。実機は全チャンネルを足してから DAC へ送るので、ボイスを
    // 混ぜ終えたあとの音へ通す。
    if (const auto* dac = chipDacOf(m_currentParams)) {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            ChipDac::process(buffer.getWritePointer(ch), buffer.getNumSamples(), *dac);
        }
    }

    // 再生ランプ用に、音が出ているかを見る。FX を通す前の、音源そのものの音。
    {
        const int numSamples = buffer.getNumSamples();

        if (buffer.getMagnitude(0, numSamples) > audibleLevel) {
            m_audibleHoldLeft = m_audibleHoldSamples;
        }
        else {
            m_audibleHoldLeft = juce::jmax(0, m_audibleHoldLeft - numSamples);
        }

        m_audible.store(m_audibleHoldLeft > 0, std::memory_order_relaxed);
    }

    // ヘッドルーム適応
    if (useHeadroom)
    {
        buffer.applyGain(headroomGain);
    }

	prFx.processBlock(buffer, m_currentParams, apvts);

    // レベルメーター (4.4.0)。出し終えた音をそのまま渡す。メーターを出していなければ何もしない
    if (buffer.getNumChannels() > 0) levelMeterFeed.push(buffer.getReadPointer(0), buffer.getNumChannels() > 1 ? buffer.getReadPointer(1) : nullptr,
        buffer.getNumSamples(), getSampleRate());

    if (previewVisiblity)
    {
        auto* finalOutL = buffer.getReadPointer(0);
        auto* finalOutR = buffer.getReadPointer(1);
        int numSamples = buffer.getNumSamples();

        // 現在の書き込み位置を取得
        int pos = realTimeWritePos.load(std::memory_order_relaxed);

        for (int i = 0; i < numSamples; ++i) {
            float l = finalOutL[i];
            float r = finalOutR[i];

            // リングバッファに書き込み
            realTimeBufferL[pos] = l;
            realTimeBufferR[pos] = r;
            realTimeBufferMono[pos] = (l + r) * 0.5f;

            // 位置を進め、バッファ終端に来たら0に戻す
            pos++;

            if (pos >= ringBufferSize) pos = 0;
        }

        // 最新の書き込み位置を保存 (GUI側がここを読み取る)
        realTimeWritePos.store(pos, std::memory_order_release);
    }
    // 画面の鍵盤ぶんを混ぜたので、入ってきたときより数が増えている。
    // MIDI は出さない宣言なので、ここで片付けておかないと、受け皿が
    // 「送るつもりの音が捨てられている」と見なして止まる。
    midiMessages.clear();
}

// ============================================================================
// Editor (GUI) Related
// ============================================================================
juce::AudioProcessorEditor* AudioPlugin2686V::createEditor()
{
    m_midiStartup.editorCreated();

    // Use custom editor instead of Generic editor
    return new AudioPlugin2686VEditor(*this);
}

void AudioPlugin2686V::loadAdpcmFile(const juce::File& file)
{
    auto* reader = formatManager.createReaderFor(file);
    if (reader != nullptr)
    {
        std::unique_ptr<juce::AudioFormatReader> audioReader(reader);

        if (!isLoadableAudio(*audioReader)) {
            tellAudioNotLoadable(file, *audioReader);

            return;
        }

        adpcmFilePath = file.getFullPathName();

        // Buffer to load the entire file
        juce::AudioBuffer<float> fileBuffer;
        fileBuffer.setSize(audioReader->numChannels, (int)audioReader->lengthInSamples);

        // Execute load
        audioReader->read(&fileBuffer, 0, (int)audioReader->lengthInSamples, 0, true, true);

        // Convert to mono std::vector<float>
        std::vector<float> sourceData;
        sourceData.resize(fileBuffer.getNumSamples());

        // Get only L channel or mix LR
        auto* channelData = fileBuffer.getReadPointer(0);
        for (int i = 0; i < fileBuffer.getNumSamples(); ++i)
        {
            sourceData[i] = channelData[i];
            // Add mixing logic here if stereo support is needed
        }

        // 素材はここで 1 つだけ持ち、ボイスへは指させるだけにする。
        // 以前は全ボイスへ丸ごと複製し、その場で符号化までしていた。
        m_adpcmPcm.setSource(sourceData, audioReader->sampleRate);
        m_adpcmPcm.rebuildIfNeeded(m_adpcmWantQuality.load(std::memory_order_relaxed),
                                   m_adpcmWantRate.load(std::memory_order_relaxed),
                                   m_adpcmWantClean.load(std::memory_order_relaxed),
                                   16000.0);

        // 画面表示用の控え
        adpcmPreviewBuffer = std::move(sourceData);
        adpcmPreviewRate = audioReader->sampleRate;
    }
}


// ADPCM+ の PCM をスロットへ読み込む。造りは ADPCM と同じで、
// 置き場所がスロットごとに分かれているだけ。
void AudioPlugin2686V::loadAdpcmPlusFile(int slot, const juce::File& file)
{
    if (slot < 0 || slot >= Global::AdpcmPlus::slots) return;

    auto* reader = formatManager.createReaderFor(file);

    if (reader == nullptr) return;

    std::unique_ptr<juce::AudioFormatReader> audioReader(reader);

    if (!isLoadableAudio(*audioReader)) {
        tellAudioNotLoadable(file, *audioReader);

        return;
    }

    adpcmPlusFilePaths[(size_t)slot] = file.getFullPathName();

    juce::AudioBuffer<float> fileBuffer;

    fileBuffer.setSize(audioReader->numChannels, (int)audioReader->lengthInSamples);
    audioReader->read(&fileBuffer, 0, (int)audioReader->lengthInSamples, 0, true, true);

    std::vector<float> sourceData((size_t)fileBuffer.getNumSamples());

    auto* channelData = fileBuffer.getReadPointer(0);

    for (int i = 0; i < fileBuffer.getNumSamples(); ++i) {
        sourceData[(size_t)i] = channelData[i];
    }

    m_adpcmPlusPcm[(size_t)slot].setSource(sourceData, audioReader->sampleRate);
    m_adpcmPlusPcm[(size_t)slot].rebuildIfNeeded(
        m_adpcmPlusWantQuality[(size_t)slot].load(std::memory_order_relaxed),
        m_adpcmPlusWantRate[(size_t)slot].load(std::memory_order_relaxed),
        m_adpcmPlusWantClean[(size_t)slot].load(std::memory_order_relaxed),
        16000.0);

    // 画面表示用の控え
    adpcmPlusPreviewBuffers[(size_t)slot] = std::move(sourceData);
    adpcmPlusPreviewRates[(size_t)slot] = audioReader->sampleRate;

    nameLabels.set(NameLabel::adpcmPlusSlotKey(slot), file.getFileNameWithoutExtension());
}
// Function to load Rhythm file
void AudioPlugin2686V::loadRhythmFile(const juce::File& file, int padIndex)
{
    auto* reader = formatManager.createReaderFor(file);
    if (reader != nullptr)
    {
        if (padIndex >= 0 && padIndex < RhythmPrValue::pads) {
            rhythmFilePaths[padIndex] = file.getFullPathName();
        }

        std::unique_ptr<juce::AudioFormatReader> audioReader(reader);

        if (!isLoadableAudio(*audioReader)) {
            tellAudioNotLoadable(file, *audioReader);

            return;
        }

        juce::AudioBuffer<float> fileBuffer;
        fileBuffer.setSize(audioReader->numChannels, (int)audioReader->lengthInSamples);
        audioReader->read(&fileBuffer, 0, (int)audioReader->lengthInSamples, 0, true, true);

        std::vector<float> sourceData(fileBuffer.getNumSamples());
        auto* channelData = fileBuffer.getReadPointer(0);
        for (int i = 0; i < fileBuffer.getNumSamples(); ++i) {
            sourceData[i] = channelData[i];
        }

        // 素材はパッドごとに 1 つだけ持ち、ボイスへは指させるだけにする。
        if (padIndex >= 0 && padIndex < RhythmPrValue::pads) {
            m_rhythmPcm[(size_t)padIndex].setSource(sourceData, audioReader->sampleRate);
            m_rhythmPcm[(size_t)padIndex].rebuildIfNeeded(
                m_rhythmWantQuality[(size_t)padIndex].load(std::memory_order_relaxed),
                m_rhythmWantRate[(size_t)padIndex].load(std::memory_order_relaxed),
                m_rhythmWantClean[(size_t)padIndex].load(std::memory_order_relaxed),
                55500.0);
        }

        // 画面表示用の控え
        if (padIndex >= 0 && padIndex < RhythmPrValue::pads) {
            rhythmPreviewBuffers[padIndex] = std::move(sourceData);
            rhythmPreviewRates[padIndex] = audioReader->sampleRate;

            nameLabels.set(NameLabel::rhythmPadKey(padIndex), file.getFileNameWithoutExtension());
        }
    }
}

bool AudioPlugin2686V::hasEditor() const { return true; }

// Parameters / Settings Related
const juce::String AudioPlugin2686V::getName() const { return Global::Plugin::name; }
bool AudioPlugin2686V::acceptsMidi() const { return true; }
bool AudioPlugin2686V::producesMidi() const { return false; }
bool AudioPlugin2686V::isMidiEffect() const { return false; }
double AudioPlugin2686V::getTailLengthSeconds() const { return 0.0; }
int AudioPlugin2686V::getNumPrograms() { return 1; }
int AudioPlugin2686V::getCurrentProgram() { return 0; }
void AudioPlugin2686V::setCurrentProgram(int index) {}
const juce::String AudioPlugin2686V::getProgramName(int index) { return {}; }
void AudioPlugin2686V::changeProgramName(int index, const juce::String& newName) {}

void AudioPlugin2686V::setPresetToXml(std::unique_ptr<juce::XmlElement>& xml)
{
    // セーブ時にAPVTSから現在のModeを確実に取得して同期させる
    int currentMode = PrHelper::getInt(pMode);

    if (currentMode >= 0 && currentMode < (int)OscMode::Count) {
        lastActiveSynthMode = (OscMode)currentMode;
    }

    // メタデータとパスを属性として追加
    xml->setAttribute(PresetKey::name, sanitizeString(presetName, PresetValue::MetaData::Length::name));
    xml->setAttribute(PresetKey::author, sanitizeString(presetAuthor, PresetValue::MetaData::Length::author));
    xml->setAttribute(PresetKey::version, sanitizeString(presetVersion, PresetValue::MetaData::Length::version));
    xml->setAttribute(PresetKey::comment, sanitizeString(presetComment, PresetValue::MetaData::Length::comment));
    xml->setAttribute(PresetKey::genre, sanitizeString(presetGenre, PresetValue::MetaData::Length::genre));
    xml->setAttribute(PresetKey::mode, getModeName(lastActiveSynthMode));
    xml->setAttribute(PresetKey::puginVersion, Global::Plugin::version);
    xml->setAttribute(PresetKey::plugin, JucePlugin_Name);

    // サンプルパス保存 (ADPCM)
    xml->setAttribute(PresetKey::adpcmPath, makePathRelative(juce::File(adpcmFilePath)));

    // WT+ の波形メモリは実データをプロセッサが持つので、state には相対パスを保存して復帰させる
    for (int i = 0; i < Global::WtPlus::slots; ++i) {
        xml->setAttribute(PresetKey::wtPlusWavePathPrefix + juce::String(i),
            makeWtPathRelative(juce::File(wtPlusWavePaths[i])));
    }

    // 変調波形は 32 パラメータ側に入っているので、ここではファイル名表示用のパスだけ保存する
    // チャンネルごとの WT PITCH MOD 変調波形パス。
    // 属性名の末尾にスロット番号を付ける。
    for (const auto& kv : modWavePaths) {
        for (int i = 0; i < Global::WtMod::slots; ++i) {
            if (kv.second[i].isEmpty()) continue;

            xml->setAttribute(PresetKey::modWavePathPrefix + kv.first + "_" + juce::String(i),
                makeWtPathRelative(juce::File(kv.second[i])));
        }
    }

    // サンプルパス保存 (ADPCM+)
    for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
        xml->setAttribute(PresetKey::adpcmPlusPathPrefix + juce::String(i),
            makePathRelative(juce::File(adpcmPlusFilePaths[(size_t)i])));
    }

    // サンプルパス保存 (RHYTHM)
    for (int i = 0; i < RhythmPrValue::pads; ++i) {
        xml->setAttribute(PresetKey::rhythmPathPrefix + juce::String(i), makePathRelative(juce::File(rhythmFilePaths[i])));
    }

    // サンプルパス保存 (OPZX7 PCM/WT/WT2)
    for (int i = 0; i < Opzx7PrValue::ops; ++i) {
        xml->setAttribute(PresetKey::opzx7PathPrefix + juce::String(i), makePathRelative(juce::File(opzx7PcmFilePaths[i])));
        xml->setAttribute(PresetKey::opzx7WtPathPrefix + juce::String(i), makeWtPathRelative(juce::File(opzx7WtFilePaths[i])));
        xml->setAttribute(PresetKey::opzx7Wt2PathPrefix + juce::String(i), makeWtPathRelative(juce::File(opzx7Wt2FilePaths[i])));
    }

    // FXルーティング
    //
    // 名前で書く。番号だと、効果の数が違うプラグインとの間で位置がずれ、
    // 別の効果として読まれてしまう。専用の書き出し (GuiFx) は既に名前で
    // 書いているのに、状態のほうだけ番号のままだった。
    juce::StringArray sa;
    for (int fxId : prFx.getOrder())
        sa.add(fxTypeName(fxId));

    xml->setAttribute(SettingsKey::fxOrder, sa.joinIntoString(" "));

    prCurve.saveToXml(xml.get());

    // 段の表 (SSG SW AMP / PITCH ENV[256] など)
    StepTableIo::write(stepTables, *xml);

    // パターン (4.5.0)。組ごとの値
    patterns.write(*xml);

    // 識別用ラベル (4.5.0)
    nameLabels.write(*xml);
};

void AudioPlugin2686V::getPresetFromXml(std::unique_ptr<juce::XmlElement>& xmlState)
{
    if (xmlState.get() != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        // 段の表 (SSG SW AMP / PITCH ENV[256] など)。3.6.3 までの [11] と 6 段は [256] へ写す。
        // 表はパラメータではないので、APVTS へ渡す前に読んで外しておく。
        // パターン (4.5.0)。組の表を作ってから表を読み、組の写しを読む
        patterns.prepareTables(*xmlState);
        StepTableIo::read(stepTables, *xmlState);
        patterns.read(*xmlState);
        StepEnvLegacy::convertState(*xmlState, stepTables, StepEnvLegacy::ssgSwEnv);
        StepEnvLegacy::convertState(*xmlState, stepTables, StepEnvLegacy::ssgSwPEnv);
        StepEnvLegacy::convertSixStep(*xmlState, stepTables);

        // 4.2.x までの TL ENV は PARAM ENV[256] (TARGET が TL) へ写す
        ParamEnvLegacy::convertState(*xmlState, stepTables);

        while (auto* tables = xmlState->getChildByName(StepTableIo::xmlTag)) xmlState->removeChildElement(tables, true);
        while (auto* pats = xmlState->getChildByName(PatternStore::xmlTag)) xmlState->removeChildElement(pats, true);

        // 識別用ラベル (4.5.0)。波形・音声を読み込むと、そのファイル名が付く。
        // 書かれていたものは、全部読み終えてから入れる (下の FXルーティング の手前)
        auto storedLabels = NameLabelStore::take(*xmlState);

        nameLabels.replaceAll({});

        // MIDI の設定が書かれていなければ、標準設定ファイルの値を使う (4.5.0)
        MidiParamFile::fillMissing(getPluginDirectory(), *xmlState, apvts);

        // パラメータ復帰 (書かれていないものは初期値へ戻す)
        fillMissingParamsWithDefaults(*xmlState);

        replaceParamState(apvts, juce::ValueTree::fromXml(*xmlState));

        // パターン (4.5.0)。戻した APVTS (いま選んでいる組) を組の写しへ
        patterns.settle();
        stateLoads.fetch_add(1, std::memory_order_release); // 画面が畳み具合などを当て直す (GuiGroupFolds)

        // メタデータ復帰
        presetName = xmlState->getStringAttribute(PresetKey::name, PresetValue::MetaData::Initial::name);
        presetAuthor = xmlState->getStringAttribute(PresetKey::author, PresetValue::MetaData::Initial::author);
        presetVersion = xmlState->getStringAttribute(PresetKey::version, PresetValue::MetaData::Initial::version);
        presetComment = xmlState->getStringAttribute(PresetKey::comment, PresetValue::MetaData::Initial::comment);
        presetGenre = xmlState->getStringAttribute(PresetKey::genre, PresetValue::MetaData::Initial::genre);
        presetPluginVersion = xmlState->getStringAttribute(PresetKey::puginVersion, Global::Plugin::version);

        // ------------------------------------------------------------------
        // WT2 の QUALITY を、保存したころの鳴り方へ合わせる
        // ------------------------------------------------------------------
        // 3.6.0 より前、WT2 のプロセッサは QUALITY を WT の側へ書き込んでいて、
        // WT2 の音源へは届いていなかった。つまみを何にしていても、実際は
        // BIT 7bit / SMP.RATE 55.5kHz で鳴っていた。
        //
        // 3.6.0 でつまみが効くようになったので、そのまま読むと古いパッチの音が
        // 変わってしまう。保存に書かれた版が 3.6.0 より前なら、鳴っていた値へ
        // 揃える。画面にも、本当に鳴っていた値が出る。
        if (Io::isVersionOlderThan(xmlState->getStringAttribute(PresetKey::puginVersion), Global::Plugin::wt2QualityFixedVersion))
        {
            auto setParam = [this](const juce::String& id, int value) {
                if (auto* p = apvts.getParameter(id)) {
                    p->setValueNotifyingHost(p->convertTo0to1((float)value));
                }
            };

            setParam(Wt2PrKey::prefix + CPK::Quality::bit, CPV::Quality::Bit::wt2Legacy);
            setParam(Wt2PrKey::prefix + CPK::Quality::rate, CPV::Quality::Rate::wt2Legacy);

            // 読み込みの続きなので、Undo で戻せるようにはしない
            apvts.copyState();
            undoManager.clearUndoHistory();
        }

        // WT+ の波形メモリ復帰 (実データはファイルから読み直す)
        for (int i = 0; i < Global::WtPlus::slots; ++i) {
            juce::String storedWtPlus =
                xmlState->getStringAttribute(PresetKey::wtPlusWavePathPrefix + juce::String(i));

            if (storedWtPlus.isEmpty()) {
                unloadWtPlusWaveFile(i);
                continue;
            }

            juce::File wtPlusFile = resolveWtPath(storedWtPlus);

            if (wtPlusFile.existsAsFile()) {
                loadWtPlusWaveFile(i, wtPlusFile);
            }
        }


        // チャンネルごとの WT PITCH MOD 変調波形。
        // エディタが開いていないと map は空なので、属性側から拾って作る。
        // 実データはファイルから読み直す。
        modWavePaths.clear();

        // modWaveSlots は音源側へ要素のポインタを配ってあるので、
        // 要素そのものを消してはいけない。中身だけ空にする。
        for (auto& kv : modWaveSlots) {
            for (auto& slot : kv.second) {
                slot.data.fill(0.0f);
                slot.hasData = false;
            }
        }

        for (int i = 0; i < xmlState->getNumAttributes(); ++i) {
            const juce::String& name = xmlState->getAttributeName(i);

            if (!name.startsWith(PresetKey::modWavePathPrefix)) continue;

            // 「プレフィックス + コード + _ + スロット番号」から後ろ 2 つを外す
            juce::String tail = name.substring(PresetKey::modWavePathPrefix.length());
            int sep = tail.lastIndexOfChar('_');

            if (sep < 0) continue;

            juce::String code = tail.substring(0, sep);
            int slot = tail.substring(sep + 1).getIntValue();

            if (slot < 0 || slot >= Global::WtMod::slots) continue;

            juce::String stored = xmlState->getAttributeValue(i);

            if (stored.isEmpty()) continue;

            juce::File file = resolveWtPath(stored);

            if (file.existsAsFile()) loadWtModWaveFile(code, slot, file);
        }

        // サンプル復帰 (ADPCM)
        juce::String storedAdpcm = xmlState->getStringAttribute(PresetKey::adpcmPath);
        juce::File adpcmFile = resolvePath(storedAdpcm);
        if (adpcmFile.existsAsFile()) {
            loadAdpcmFile(adpcmFile);
        }

        // サンプル復帰 (ADPCM+)
        for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
            juce::String storedPlus = xmlState->getStringAttribute(PresetKey::adpcmPlusPathPrefix + juce::String(i));
            juce::File plusFile = resolvePath(storedPlus);

            if (plusFile.existsAsFile()) {
                loadAdpcmPlusFile(i, plusFile);
            }
        }

        // サンプル復帰 (RHYTHM)
        for (int i = 0; i < RhythmPrValue::pads; ++i) {
            juce::String storedRhy = xmlState->getStringAttribute(PresetKey::rhythmPathPrefix + juce::String(i));
            juce::File rhyFile = resolvePath(storedRhy);
            if (rhyFile.existsAsFile()) {
                loadRhythmFile(rhyFile, i);
            }
        }

        // サンプル復帰 (OPZX7)
        for (int i = 0; i < Opzx7PrValue::ops; ++i) {
            juce::String storedPcmPath = xmlState->getStringAttribute(PresetKey::opzx7PathPrefix + juce::String(i));
            juce::File pcmFile = resolvePath(storedPcmPath);
            if (pcmFile.existsAsFile()) {
                loadOpzx7PcmFile(i, pcmFile);
            }

            juce::String storedWtPath = xmlState->getStringAttribute(PresetKey::opzx7WtPathPrefix + juce::String(i));
            juce::File wtFile = resolveWtPath(storedWtPath);
            if (wtFile.existsAsFile()) {
                loadOpzx7WtFile(i, wtFile);
            }

            juce::String storedWt2Path = xmlState->getStringAttribute(PresetKey::opzx7Wt2PathPrefix + juce::String(i));
            juce::File wt2File = resolveWtPath(storedWt2Path);
            if (wt2File.existsAsFile()) {
                loadOpzx7Wt2File(i, wt2File);
            }
        }

        // 識別用ラベル (4.5.0)
        if (storedLabels.has_value()) nameLabels.replaceAll(std::move(*storedLabels));

        // FXルーティング
        //
        // 名前で読む。3.1.0 より前は番号で書いていたので、名前として
        // 読めなければ番号として読み直す。効果の数が違うプラグインで
        // 書かれたものが来ても、知らない名前は読み飛ばし、足りないものは
        // 後ろへ足して必ず全部そろえる。
        //
        // 以前は生の番号をそのまま流し込んでいたため、例えば 2686VFX で
        // 9 番目の効果を途中へ動かした状態を他のプラグインで読むと、
        // その位置だけ更新されず、ある効果が処理から抜け落ちて別の効果が
        // 二重に掛かっていた。
        juce::StringArray sa;
        sa.addTokens(xmlState->getStringAttribute(SettingsKey::fxOrder), " ", "");

        const int effectSize = prFx.getEffectsNumber();

        std::vector<int> loadedFxOrder;

        for (const auto& token : sa)
        {
            int id = fxTypeFromName(token);

            // 数で書かれていたときはここへ来る
            if (id < 0 && token.containsOnly("0123456789")) id = token.getIntValue();

            loadedFxOrder.push_back(id);
        }

        prFx.updateOrder(normalizeFxOrder(loadedFxOrder, effectSize));
        prCurve.loadFromXml(xmlState.get());
        m_curveCore.setParameters(prCurve.m_curveParams);
    }
};

// ============================================================================
// State Information
// ============================================================================
void AudioPlugin2686V::getStateInformation(juce::MemoryBlock& destData) {
    // APVTSの状態をXMLとして取得
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    // 使われていない項目を落としてから書く
    removeUnknownParams(*xml);

    setPresetToXml(xml);

    copyXmlToBinary(*xml, destData);
}

void AudioPlugin2686V::setStateInformation(const void* data, int sizeInBytes) {
// 1. データ自体のバリデーション
    if (data == nullptr || sizeInBytes <= 0) return;

    std::unique_ptr<juce::XmlElement> xmlState;

    // データの先頭をチェックして、テキストかバイナリかを判別する
    // 先頭の空白をスキップして '<' で始まっていればテキストとみなす
    const char* charData = static_cast<const char*>(data);
    int start = 0;
    while (start < sizeInBytes && std::isspace(charData[start])) {
        start++;
    }

    bool isProbablyText = (start < sizeInBytes && charData[start] == '<');

    if (isProbablyText)
    {
        // テキストとして解析 (不正なタグがあれば nullptr が返る)
        juce::String textData = juce::String::createStringFromData(data, sizeInBytes);
        xmlState = juce::XmlDocument::parse(textData);
    }
    else
    {
        // バイナリとして解析 (テキストではない場合のみ実行することで jassert を回避)
        xmlState = getXmlFromBinary(data, sizeInBytes);
    }

    // 3. バイナリ読み込みに失敗した場合、テキストXMLとして解析を試みる (フォールバック)
    // (手動で編集されたXMLや、DAWによってはテキストで保存される場合があるため)
    if (xmlState == nullptr)
    {
        juce::String textData = juce::String::createStringFromData(data, sizeInBytes);
        xmlState = juce::XmlDocument::parse(textData);
    }

    // 4. XMLオブジェクトが生成できた場合のみ処理を進める
    if (xmlState != nullptr)
    {
        // さらに安全性を高めるなら、ここでルートタグ名のチェックも可能です
        // if (xmlState->hasTagName("Plugin_2686V") || xmlState->hasTagName("Parameters")) 
        // {
        getPresetFromXml(xmlState);
        m_midiStartup.stateLoaded(getPluginDirectory(), apvts);
        // }
    }
    else
    {
        // 読み込み失敗（データ破損など）。
        // ここでは何もしないか、デバッグログを出す程度に留めることでクラッシュを防ぎます。
        DBG("setStateInformation: Failed to parse XML state.");
    }

    updateAlgMatrixCacheFromState();
}

void AudioPlugin2686V::savePreset(const juce::File& file)
{
    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(*this, file);

    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    // 使われていない項目を落としてから書く
    removeUnknownParams(*xml);

    setPresetToXml(xml);

    // 中身の組み立ては今までどおり。書き出す形だけを名前式にする。
    Io::ParamWriter writer(presetFormat);

    Io::writeStateXml(writer, *xml);

    if (writer.writeTo(file)) editMark.markSaved(apvts);
}

// 別のプラグインで書かれたプリセットかどうか。
//
// 6 製品はプリセットの印が同じなので、これまで拒めなかった。読ませると
// 名前の一致するパラメータだけが上書きされ、こちらにしかないものは
// 初期化されずに前の値が残るため、中途半端な状態になる。しかもその旨は
// どこにも出ない。
//
// 3.1.0 より前のファイルは印を持たないので、そのときは今までどおり読ませる。
bool AudioPlugin2686V::isPresetForThisPlugin(const juce::XmlElement* xmlState, const juce::File& file)
{
    if (xmlState == nullptr) return true;

    const juce::String owner = xmlState->getStringAttribute(PresetKey::plugin);

    if (owner.isEmpty() || owner == JucePlugin_Name) return true;

    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
        I18n::pick(u8"別のプラグインのプリセット", u8"A preset for another plugin"),
        I18n::pick(u8"このファイルは %s のプリセットです。\n",
                   u8"This file is a preset for %s.\n").replace("%s", owner)
        + I18n::pick(u8"%s では読み込めません。\n\n",
                     u8"%s cannot read it.\n\n").replace("%s", JucePlugin_Name)
        + file.getFileName());

    return false;
}

void AudioPlugin2686V::loadPreset(const juce::File& file)
{
    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(*this, file);

    // 3.0.0 より前のプリセットは XML。作り溜めたものが読めなくなると困るので、
    // 読み込みだけは残してある。書き出しは新しい形式だけ。
    if (auto reader = Io::ParamReader::open(file, presetFormat, false))
    {
        auto xmlState = Io::readStateXml(*reader, apvts.state.getType().toString());

        if (!isPresetForThisPlugin(xmlState.get(), file)) return;

        getPresetFromXml(xmlState);

        return;
    }

    juce::XmlDocument xmlDoc(file);
    std::unique_ptr<juce::XmlElement> xmlState = xmlDoc.getDocumentElement();

    if (!isPresetForThisPlugin(xmlState.get(), file)) return;

    getPresetFromXml(xmlState);
}

// 環境設定を保存
bool AudioPlugin2686V::saveEnvironment(const juce::File& file)
{
    Io::ParamWriter writer(settingsFormat);

    EnvironmentWriter visit{ writer };

    visitEnvironment(visit);

    return writer.writeTo(file);
}

// 環境設定を読み込み
bool AudioPlugin2686V::loadEnvironment(const juce::File& file, bool tellIfLegacy)
{
    auto reader = Io::ParamReader::open(file, settingsFormat, tellIfLegacy);

    if (!reader.has_value()) return false;

    EnvironmentReader visit{ *reader };

    visitEnvironment(visit);
    opzx7Load.clamp(); // OPZX7 の処理の重さの設定。選べない値は既定へ戻す

    // ファイルから来た値は画面の制限を通っていない。音に直に掛かるものと
    // 表を引くものだけ、ここで妥当な範囲へ丸める。
    // headroomGain は processBlock で buffer.applyGain に渡るので、
    // 桁違いの値や NaN が入ると爆音や NaN 汚染になる。
    if (std::isfinite(headroomGain)) {
        headroomGain = std::clamp(headroomGain, 0.0f, 1.0f);
    }
    else {
        headroomGain = SettingsValue::Initial::headroomGain;
    }

    // 読んだ番号を書き出し先へ映す
    applyFileFormat();

    // 読んだ言語を画面へ映す
    applyLanguage();

    // 声を CPU スレッドで分けて鳴らす (4.5.0)。選べない数は寄せてから映す
    voiceThreadsSetting.clamp(VoiceThreads::hardwareThreads());
    syncVoiceThreads();

    // 内部変数の更新
    if (juce::File(defaultSampleDir).isDirectory()) {
        lastSampleDirectory = juce::File(defaultSampleDir);
    }

    return true;
}

// オーディオスレッドから頼まれた符号化を、ここ (メッセージスレッド) で行う。
void AudioPlugin2686V::handleAsyncUpdate()
{
    m_adpcmPcm.rebuildIfNeeded(m_adpcmWantQuality.load(std::memory_order_relaxed),
                               m_adpcmWantRate.load(std::memory_order_relaxed),
                               m_adpcmWantClean.load(std::memory_order_relaxed),
                               16000.0);

    for (size_t i = 0; i < (size_t)RhythmPrValue::pads; ++i) {
        m_rhythmPcm[i].rebuildIfNeeded(m_rhythmWantQuality[i].load(std::memory_order_relaxed),
                                       m_rhythmWantRate[i].load(std::memory_order_relaxed),
                                       m_rhythmWantClean[i].load(std::memory_order_relaxed),
                                       55500.0);
    }

    for (size_t i = 0; i < (size_t)Global::AdpcmPlus::slots; ++i) {
        m_adpcmPlusPcm[i].rebuildIfNeeded(m_adpcmPlusWantQuality[i].load(std::memory_order_relaxed),
                                         m_adpcmPlusWantRate[i].load(std::memory_order_relaxed),
                                         m_adpcmPlusWantClean[i].load(std::memory_order_relaxed),
                                         16000.0);
    }
}

void AudioPlugin2686V::loadStartupSettings()
{
    // 1. 読み込むディレクトリとファイル名を指定
    // 例: マイドキュメントフォルダ内の "2686V" フォルダにある "init_preset.xml"
    auto pluginDir = getPluginDirectory();
    auto presetFile = getStartupSettingsFile();

    if (!pluginDir.exists()) {
        pluginDir.createDirectory();
    }

    bool loadSuccess = false;

    // 2. ファイルが存在するかチェック
    if (presetFile.existsAsFile())
    {
        // 読めるかどうかは読み込み側が判断する。ここで形を決め打ちすると、
        // 形式を変えたときに正しいファイルまで壊れていると見なしてしまう。
        //
        // 読めなくても消さない。こちらから開いたわけではないので黙って
        // 見送り、初期値で立ち上げる。
        loadSuccess = loadEnvironment(presetFile, false);
    }

    // 言語を決める。設定ファイルが無かったときと、あっても言語が
    // 書かれていなかったとき (3.4.0 までの設定) は、ここで OS の
    // 言語から見立てる。
    applyLanguage();

    // プリセットディレクトリ・ADPCMディレクトリが空の時は初期値を設定する
    if (defaultPresetDir.isEmpty() || !juce::File(defaultPresetDir).isDirectory())
    {
        auto newPresetDir = pluginDir.getChildFile(Io::Folder::preset);

        // 存在していなければ作成
        if (!newPresetDir.exists()) {
            newPresetDir.createDirectory();
        }

        defaultPresetDir = newPresetDir.getFullPathName();
    }

    if (defaultSampleDir.isEmpty() || !juce::File(defaultSampleDir).isDirectory())
    {
        auto newSampleDir = pluginDir.getChildFile(Io::Folder::sample);

        // 存在していなければ作成
        if (!newSampleDir.exists()) {
            newSampleDir.createDirectory();
        }

        defaultSampleDir = newSampleDir.getFullPathName();
        lastSampleDirectory = newSampleDir;
    }

    if (defaultWavetableDir.isEmpty() || !juce::File(defaultWavetableDir).isDirectory())
    {
        auto newWavetableDir = pluginDir.getChildFile(Io::Folder::wavetable);

        // 存在していなければ作成
        if (!newWavetableDir.exists()) {
            newWavetableDir.createDirectory();
        }

        defaultWavetableDir = newWavetableDir.getFullPathName();
    }

    if (defaultFxOrderDir.isEmpty() || !juce::File(defaultFxOrderDir).isDirectory())
    {
        auto newFxOrderDir = pluginDir.getChildFile(Io::Folder::fxOrder);

        // 存在していなければ作成
        if (!newFxOrderDir.exists()) {
            newFxOrderDir.createDirectory();
        }

        defaultFxOrderDir = newFxOrderDir.getFullPathName();
    }

    if (defaultFxParamDir.isEmpty() || !juce::File(defaultFxParamDir).isDirectory())
    {
        auto newFxParamDir = pluginDir.getChildFile(Io::Folder::fxParam);

        // 存在していなければ作成
        if (!newFxParamDir.exists()) {
            newFxParamDir.createDirectory();
        }

        defaultFxParamDir = newFxParamDir.getFullPathName();
    }

    if (defaultChannelParamDir.isEmpty() || !juce::File(defaultChannelParamDir).isDirectory())
    {
        auto newChannelParamDir = pluginDir.getChildFile(Io::Folder::channelParam);

        // 存在していなければ作成
        if (!newChannelParamDir.exists()) {
            newChannelParamDir.createDirectory();
        }

        defaultChannelParamDir = newChannelParamDir.getFullPathName();
    }

    if (defaultCurveParamDir.isEmpty() || !juce::File(defaultCurveParamDir).isDirectory())
    {
        auto newCurveParamDir = pluginDir.getChildFile(Io::Folder::curveParam);

        // 存在していなければ作成
        if (!newCurveParamDir.exists()) {
            newCurveParamDir.createDirectory();
        }

        defaultCurveParamDir = newCurveParamDir.getFullPathName();
    }

    if (defaultLfoParamDir.isEmpty() || !juce::File(defaultLfoParamDir).isDirectory())
    {
        auto newLfoParamDir = pluginDir.getChildFile(Io::Folder::lfoParam);

        // 存在していなければ作成
        if (!newLfoParamDir.exists()) {
            newLfoParamDir.createDirectory();
        }

        defaultLfoParamDir = newLfoParamDir.getFullPathName();
    }

    if (defaultAmpEnvParamDir.isEmpty() || !juce::File(defaultAmpEnvParamDir).isDirectory())
    {
        auto newAmpEnvParamDir = pluginDir.getChildFile(Io::Folder::ampEnvParam);

        // 存在していなければ作成
        if (!newAmpEnvParamDir.exists()) {
            newAmpEnvParamDir.createDirectory();
        }

        defaultAmpEnvParamDir = newAmpEnvParamDir.getFullPathName();
    }

    if (defaultPitchEnvParamDir.isEmpty() || !juce::File(defaultPitchEnvParamDir).isDirectory())
    {
        auto newPitchEnvParamDir = pluginDir.getChildFile(Io::Folder::pitchEnvParam);

        // 存在していなければ作成
        if (!newPitchEnvParamDir.exists()) {
            newPitchEnvParamDir.createDirectory();
        }

        defaultPitchEnvParamDir = newPitchEnvParamDir.getFullPathName();
    }

    if (defaultSsgSwEnvParamDir.isEmpty() || !juce::File(defaultSsgSwEnvParamDir).isDirectory())
    {
        auto newSsgSwEnvParamDir = pluginDir.getChildFile(Io::Folder::ssgSwEnvParam);

        // 存在していなければ作成
        if (!newSsgSwEnvParamDir.exists()) {
            newSsgSwEnvParamDir.createDirectory();
        }

        defaultSsgSwEnvParamDir = newSsgSwEnvParamDir.getFullPathName();
    }

    if (defaultSsgHwEnvParamDir.isEmpty() || !juce::File(defaultSsgHwEnvParamDir).isDirectory())
    {
        auto newSsgHwEnvParamDir = pluginDir.getChildFile(Io::Folder::ssgHwEnvParam);

        // 存在していなければ作成
        if (!newSsgHwEnvParamDir.exists()) {
            newSsgHwEnvParamDir.createDirectory();
        }

        defaultSsgHwEnvParamDir = newSsgHwEnvParamDir.getFullPathName();
    }

    if (defaultDetuneParamDir.isEmpty() || !juce::File(defaultDetuneParamDir).isDirectory())
    {
        auto newDetuneParamDir = pluginDir.getChildFile(Io::Folder::detuneParam);

        // 存在していなければ作成
        if (!newDetuneParamDir.exists()) {
            newDetuneParamDir.createDirectory();
        }

        defaultDetuneParamDir = newDetuneParamDir.getFullPathName();
    }

    if (defaultUnisonParamDir.isEmpty() || !juce::File(defaultUnisonParamDir).isDirectory())
    {
        auto newUnisonParamDir = pluginDir.getChildFile(Io::Folder::unisonParam);

        // 存在していなければ作成
        if (!newUnisonParamDir.exists()) {
            newUnisonParamDir.createDirectory();
        }

        defaultUnisonParamDir = newUnisonParamDir.getFullPathName();
    }

    if (defaultMidiParamDir.isEmpty() || !juce::File(defaultMidiParamDir).isDirectory())
    {
        auto newMidiParamDir = pluginDir.getChildFile(Io::Folder::midiParam);

        // 存在していなければ作成
        if (!newMidiParamDir.exists()) {
            newMidiParamDir.createDirectory();
        }

        defaultMidiParamDir = newMidiParamDir.getFullPathName();
    }

    if (defaultQualityParamDir.isEmpty() || !juce::File(defaultQualityParamDir).isDirectory())
    {
        auto newQualityParamDir = pluginDir.getChildFile(Io::Folder::qualityParam);

        // 存在していなければ作成
        if (!newQualityParamDir.exists()) {
            newQualityParamDir.createDirectory();
        }

        defaultQualityParamDir = newQualityParamDir.getFullPathName();
    }

    if (defaultPcmPlayParamDir.isEmpty() || !juce::File(defaultPcmPlayParamDir).isDirectory())
    {
        auto newPcmPlayParamDir = pluginDir.getChildFile(Io::Folder::pcmPlayParam);

        // 存在していなければ作成
        if (!newPcmPlayParamDir.exists()) {
            newPcmPlayParamDir.createDirectory();
        }

        defaultPcmPlayParamDir = newPcmPlayParamDir.getFullPathName();
    }

    if (defaultToneNoiseParamDir.isEmpty() || !juce::File(defaultToneNoiseParamDir).isDirectory())
    {
        auto newToneNoiseParamDir = pluginDir.getChildFile(Io::Folder::toneNoiseParam);

        // 存在していなければ作成
        if (!newToneNoiseParamDir.exists()) {
            newToneNoiseParamDir.createDirectory();
        }

        defaultToneNoiseParamDir = newToneNoiseParamDir.getFullPathName();
    }

    if (defaultWtModParamDir.isEmpty() || !juce::File(defaultWtModParamDir).isDirectory())
    {
        auto newWtModParamDir = pluginDir.getChildFile(Io::Folder::wtModParam);

        // 存在していなければ作成
        if (!newWtModParamDir.exists()) {
            newWtModParamDir.createDirectory();
        }

        defaultWtModParamDir = newWtModParamDir.getFullPathName();
    }

    // ALG/FB (アルゴリズムマトリックス) のファイル (4.5.0)
    if (defaultAlgMatrixParamDir.isEmpty() || !juce::File(defaultAlgMatrixParamDir).isDirectory())
    {
        auto newAlgMatrixParamDir = pluginDir.getChildFile(Io::Folder::algMatrixParam);

        // 存在していなければ作成
        if (!newAlgMatrixParamDir.exists()) {
            newAlgMatrixParamDir.createDirectory();
        }

        defaultAlgMatrixParamDir = newAlgMatrixParamDir.getFullPathName();
    }

    if (defaultColorSettingDir.isEmpty() || !juce::File(defaultColorSettingDir).isDirectory())
    {
        auto newColorSettingDir = pluginDir.getChildFile(Io::Folder::colorSetting);

        // 存在していなければ作成
        if (!newColorSettingDir.exists()) {
            newColorSettingDir.createDirectory();
        }

        defaultColorSettingDir = newColorSettingDir.getFullPathName();
    }
}

juce::String AudioPlugin2686V::getDefaultPresetDir()
{
    return defaultPresetDir;
}

void AudioPlugin2686V::unloadAdpcmFile()
{
    // パス情報を削除
    adpcmFilePath.clear();

    // 画面表示用の控えも捨てる
    adpcmPreviewBuffer.clear();

    m_adpcmPcm.clear();
}


void AudioPlugin2686V::unloadAdpcmPlusFile(int slot)
{
    if (slot < 0 || slot >= Global::AdpcmPlus::slots) return;

    adpcmPlusFilePaths[(size_t)slot].clear();
    nameLabels.reset(NameLabel::adpcmPlusSlotKey(slot));
    adpcmPlusPreviewBuffers[(size_t)slot].clear();

    m_adpcmPlusPcm[(size_t)slot].clear();
}

bool AudioPlugin2686V::isAdpcmPlusFileLoaded(int slot) const
{
    if (slot < 0 || slot >= Global::AdpcmPlus::slots) return false;

    return adpcmPlusFilePaths[(size_t)slot].isNotEmpty();
}
void AudioPlugin2686V::unloadRhythmFile(int padIndex)
{
    // インデックスチェック
    if (padIndex < 0 || padIndex >= 8) return;

    // パス情報を削除
    rhythmFilePaths[padIndex].clear();
    nameLabels.reset(NameLabel::rhythmPadKey(padIndex));

    // 画面表示用の控えも捨てる
    if (padIndex < RhythmPrValue::pads) rhythmPreviewBuffers[padIndex].clear();

    if (padIndex < RhythmPrValue::pads) m_rhythmPcm[(size_t)padIndex].clear();
}

// 絶対パスの File を、書き出す形へ直す。
//
// 相対パスの基準は Io::PathRoot で選ぶ (設定の置き場か、書き出している
// プリセットの置き場か)。DAW のプロジェクトへ書くときは、プリセットの
// ファイルが無いので設定の置き場になる。
juce::String AudioPlugin2686V::makePathRelative(const juce::File& targetFile)
{
    return toStoredPath(targetFile.getFullPathName(), defaultSampleDir, true);
}

// 書かれた場所 (相対 or 絶対) を、読み込み可能な File に戻す
juce::File AudioPlugin2686V::resolvePath(const juce::String& pathStr)
{
    return fromStoredPath(pathStr, defaultSampleDir);
}

juce::String AudioPlugin2686V::makeWtPathRelative(const juce::File& targetFile)
{
    return toStoredPath(targetFile.getFullPathName(), defaultWavetableDir, true);
}

juce::File AudioPlugin2686V::resolveWtPath(const juce::String& pathStr)
{
    auto file = fromStoredPath(pathStr, defaultWavetableDir);

    // 3.6.0 までは、波形を読み込むたびに基準の置き場が書き換わっていた。
    // そのころ保存したものは相対パスの基準がずれていることがあるので、
    // 見つからなければ置き場の下、次にプラグインの置き場の下を名前で探す。
    if (!juce::File::isAbsolutePath(pathStr) && file != juce::File() && !file.existsAsFile()
        && defaultWavetableDir.isNotEmpty())
    {
        auto moved = Io::findMovedFile(juce::File(defaultWavetableDir), pathStr);

        if (moved == juce::File()) moved = Io::findMovedFile(getPluginDirectory(), pathStr);
        if (moved != juce::File()) return moved;
    }

    return file;
}

// 絶対パスのFileを、defaultSampleDirからの相対パス文字列に変換する
juce::String AudioPlugin2686V::makeFxOrderPathRelative(const juce::File& targetFile)
{
    // ファイルが無効、またはディレクトリ未設定ならそのまま絶対パスを返す
    if (targetFile == juce::File() || defaultFxOrderDir.isEmpty())
        return targetFile.getFullPathName();

    juce::File baseDir(defaultFxOrderDir);

    // JUCEネイティブの相対パス取得メソッドを使用（文字化けしない！）
    return targetFile.getRelativePathFrom(baseDir);
}

// パス文字列（相対 or 絶対）を、読み込み可能なFileオブジェクトに復元する
juce::File AudioPlugin2686V::resolveFxOrderPath(const juce::String& pathStr)
{
    if (pathStr.isEmpty()) return juce::File();

    // すでに絶対パスであれば、そのまま使う (JUCEのメソッドで判定)
    if (juce::File::isAbsolutePath(pathStr))
    {
        return juce::File(pathStr);
    }

    // 相対パスの場合は defaultFxOrderDir と結合する
    if (defaultFxOrderDir.isNotEmpty())
    {
        juce::File baseDir(defaultFxOrderDir);

        // getChildFile は相対パス文字列を渡すと安全にフルパスに結合してくれます
        return baseDir.getChildFile(pathStr);
    }

    // ベースディレクトリがない場合は一応そのまま返す
    return juce::File(pathStr);
}

// コメントなどのサニタイズ (static)
juce::String AudioPlugin2686V::sanitizeString(const juce::String& input, int length = 1024)
{
    // 1. 文字列のトリム（前後の空白除去）
    juce::String clean = input.trim();

    // 2. 文字数制限 (例: length文字まで)
    // バッファオーバーフロー対策の基本です
    if (clean.length() > length)
    {
        clean = clean.substring(0, length);
    }

    juce::String sanitized = "";
    for (auto t : clean)
    {
        // 印字可能文字、または許可された制御文字なら採用
        if (juce::CharacterFunctions::isPrintable(t) || Global::Plugin::allowedControlChars.containsChar(t))
        {
            sanitized += t;
        }
    }

    return sanitized;
}

// ============================================================================
// Entry Point
// ============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPlugin2686V();
}

void AudioPlugin2686V::initPreset()
{
    // 1. 全パラメータをデフォルト値(Normalized 0.0-1.0)にリセット
    auto& params = getParameters();
    for (auto* param : params)
    {
        if (auto* p = static_cast<juce::AudioProcessorParameterWithID*>(param))
        {
            // getDefaultValue() は正規化された値を返すのでそのままセット
            p->setValueNotifyingHost(p->getDefaultValue());
        }
    }

    // 段の表 (SSG SW AMP / PITCH ENV[256] など) も初期の値へ
    stepTables.resetAll();

    // パターン (4.5.0) の組も初期値へ
    patterns.reset();

    // 2. メタデータのリセット
    presetName = PresetValue::MetaData::Initial::name;
    presetAuthor = PresetValue::MetaData::Initial::author;
    presetVersion = PresetValue::MetaData::Initial::version;
    presetComment = PresetValue::MetaData::Initial::comment;
    presetGenre = PresetValue::MetaData::Initial::genre;
    presetFilePath = "";

    // 3. サンプルのアンロードとパスクリア
    unloadAdpcmFile();
    // unloadAdpcmFile内で adpcmFilePath.clear() されています

    for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
        unloadAdpcmPlusFile(i);
    }

    for (int i = 0; i < RhythmPrValue::pads; ++i) {
        unloadRhythmFile(i);
        // unloadRhythmFile内で rhythmFilePaths[i].clear() されています
    }

    for (int i = 0; i < Opzx7PrValue::ops; i++) {
        unloadOpzx7PcmFile(i);
        unloadOpzx7WtFile(i);
    }

    // 識別用ラベル (4.5.0)。まだ読み込んである波形には、そのファイル名を付け直す
    resetNameLabels();

    resetWtPlusLabels();
}

void AudioPlugin2686V::initParams(const juce::String& code)
{
    // 1. 全パラメータをデフォルト値(Normalized 0.0-1.0)にリセット
    auto& params = getParameters();
    for (auto* param : params)
    {
        if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*>(param))
        {
            if (p->paramID.startsWith(code) || p->paramID == "MASTER_VOL") { // マスターボリュームも初期化
                p->setValueNotifyingHost(p->getDefaultValue());
            }
        }
    }

    // 段の表 (SSG SW AMP / PITCH ENV[256] など) も、このチャンネルのぶんを初期の値へ
    stepTables.forEach([&code](const juce::String& key, StepTable& table) {
        if (key.startsWith(code)) table.reset();
    });

    // パターン (4.5.0) の組も、このチャンネルのぶんを初期値へ
    patterns.reset(code);

    // チャンネルとオペレーターの識別用ラベル (4.5.0) も外す。波形・音声のものは、読み込んだままなら残す
    nameLabels.resetChannel(code);


    if (code == "ADPCM_") {
        unloadAdpcmFile();
    }

    if (code == "ADPCMP_") {
        for (int i = 0; i < Global::AdpcmPlus::slots; ++i) {
            unloadAdpcmPlusFile(i);
        }
    }

    if (code == "RHYTHM_") {
        for (int i = 0; i < RhythmPrValue::pads; ++i) {
            unloadRhythmFile(i);
        }
    }

    if (code == "OPZX7_") {
        for (int i = 0; i < Opzx7PrValue::ops; i++) {
            unloadOpzx7PcmFile(i);
            unloadOpzx7WtFile(i);
        }
    }
}


void AudioPlugin2686V::loadOpzx7PcmFile(int opIndex, const juce::File& file)
{
    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    if (auto* reader = formatManager.createReaderFor(file))
    {
        std::unique_ptr<juce::AudioFormatReader> audioReader(reader);

        if (!isLoadableAudio(*audioReader)) {
            tellAudioNotLoadable(file, *audioReader);

            return;
        }

        juce::AudioBuffer<float> tempBuffer(1, (int)audioReader->lengthInSamples);
        audioReader->read(&tempBuffer, 0, (int)audioReader->lengthInSamples, 0, true, true);

        auto* readPtr = tempBuffer.getReadPointer(0);
        {
            const juce::ScopedLock lock(m_tonePrebuild.sourceLock);
            opzx7PcmBuffers[opIndex].assign(readPtr, readPtr + tempBuffer.getNumSamples());
        }

        opzx7PcmFilePaths[opIndex] = file.getFullPathName();

        for (int i = 0; i < m_synth.getNumVoices(); ++i) {
            if (auto* voice = dynamic_cast<SynthVoice*>(m_synth.getVoice(i))) {
                voice->setOpzx7PcmBuffer(opIndex, &opzx7PcmBuffers[opIndex]);
            }
        }
    }
}

void AudioPlugin2686V::unloadOpzx7PcmFile(int opIndex)
{
    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    {
        const juce::ScopedLock lock(m_tonePrebuild.sourceLock);
        opzx7PcmBuffers[opIndex].clear();
    }

    opzx7PcmFilePaths[opIndex] = juce::String();

    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = dynamic_cast<SynthVoice*>(m_synth.getVoice(i))) {
            voice-> clearOpzx7PcmBuffer(opIndex);
        }
    }
}

void AudioPlugin2686V::panic()
{
    // 1. 全てのボイス（回路）の音を強制的に停止（切り離し）します
    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = m_synth.getVoice(i)) {
            // clearCurrentNote() を呼ぶと、JUCE側で即座にそのボイスの計算がスキップされます
            voice->stopNote(0.0f, false);
        }
    }

    // 押している鍵盤も落とす。残すと再生ランプが点いたままになる。
    m_synth.midiKeysClear();

    prFx.clear();
}

void AudioPlugin2686V::loadOpzx7WtFile(int opIndex, const juce::File& file)
{
    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    juce::StringArray lines;
    file.readLines(lines);

    if (lines.size() == 0) return;

    int sampleCount = lines[0].trim().getIntValue();

    if (sampleCount != 32 && sampleCount != 64 && sampleCount != 128 && sampleCount != 256) return;

    std::vector<float> values(sampleCount, 0.0f);

    for (int i = 0; i < sampleCount; ++i) {
        if (i + 1 < lines.size()) {
            float val = lines[i + 1].getFloatValue();
            values[i] = std::clamp(val, -1.0f, 1.0f);
        }
    }

    opzx7WtBuffers[opIndex] = values;
    opzx7WtFilePaths[opIndex] = file.getFullPathName();

    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = dynamic_cast<SynthVoice*>(m_synth.getVoice(i))) {
            voice->setOpzx7WtBuffer(opIndex, &opzx7WtBuffers[opIndex]);
        }
    }
}

void AudioPlugin2686V::unloadOpzx7WtFile(int opIndex)
{
    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    opzx7WtBuffers[opIndex].clear();
    opzx7WtFilePaths[opIndex] = juce::String();

    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = dynamic_cast<SynthVoice*>(m_synth.getVoice(i))) {
            voice->clearOpzx7WtBuffer(opIndex);
        }
    }
}

void AudioPlugin2686V::loadOpzx7Wt2File(int opIndex, const juce::File& file)
{
    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    juce::StringArray lines;
    file.readLines(lines);

    if (lines.size() == 0) return;

    int sampleCount = lines[0].trim().getIntValue();

    if (sampleCount != 32 && sampleCount != 64 && sampleCount != 128 && sampleCount != 256) return;

    int resolution = lines[1].trim().getIntValue();

    if (resolution != 16 && resolution != 32 && resolution != 64 && resolution != 128 && resolution != 256) return;

    int center = resolution / 2;
    std::vector<float> values(sampleCount, 0.0f);

    for (int i = 0; i < sampleCount; ++i) {
        if (i + 2 < lines.size()) {
            int val = lines[i + 2].getIntValue();
            val = std::clamp(val, 0, resolution - 1);

            // 整数を実数に変換 (0 -> -1.0f, center -> 0.0f, max -> ~1.0f)
            values[i] = (float)(val - center) / (float)center;
        }
    }

    opzx7Wt2Buffers[opIndex] = values;
    opzx7Wt2FilePaths[opIndex] = file.getFullPathName();

    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = dynamic_cast<SynthVoice*>(m_synth.getVoice(i))) {
            voice->setOpzx7Wt2Buffer(opIndex, &opzx7Wt2Buffers[opIndex]);
        }
    }
}

void AudioPlugin2686V::unloadOpzx7Wt2File(int opIndex)
{
    if (opIndex < 0 || opIndex >= Opzx7PrValue::ops) return;

    opzx7Wt2Buffers[opIndex].clear();
    opzx7Wt2FilePaths[opIndex] = juce::String();

    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = dynamic_cast<SynthVoice*>(m_synth.getVoice(i))) {
            voice->clearOpzx7Wt2Buffer(opIndex);
        }
    }
}

// ============================================================================
// WT+ Wave Memory
// ============================================================================
// .wt / .wt2 を読み込み、Global::WtPlus::waveResolution 点へ展開して保持する。
// 展開はサンプル & ホールド。線形補間しないのは、波形メモリの階段状の質感を
// そのまま残すためで、WtCore が custom 波形を展開するときと同じ流儀。
void AudioPlugin2686V::loadWtPlusWaveFile(int slot, const juce::File& file)
{
    if (slot < 0 || slot >= Global::WtPlus::slots) return;

    juce::StringArray lines;
    file.readLines(lines);

    if (lines.size() == 0) return;

    int sampleCount = lines[0].trim().getIntValue();

    if (sampleCount != 32 && sampleCount != 64 && sampleCount != 128 && sampleCount != 256) return;

    std::vector<float> values(sampleCount, 0.0f);

    if (file.getFileExtension().equalsIgnoreCase(".wt2")) {
        // .wt2 は 1行目=サンプル数 / 2行目=解像度 / 3行目以降=0〜(解像度-1) の整数。
        // 中央を 0 として -1.0〜1.0 へ正規化する。
        int resolution = (lines.size() > 1) ? lines[1].trim().getIntValue() : 0;

        if (resolution != 16 && resolution != 32 && resolution != 64
            && resolution != 128 && resolution != 256) {
            return;
        }

        float center = (float)(resolution >> 1);

        for (int i = 0; i < sampleCount; ++i) {
            if (i + 2 < lines.size()) {
                int raw = std::clamp(lines[i + 2].getIntValue(), 0, resolution - 1);

                values[i] = std::clamp(((float)raw - center) / center, -1.0f, 1.0f);
            }
        }
    }
    else {
        // .wt は 1行目=サンプル数 / 2行目以降= -1.0〜1.0 の実数
        for (int i = 0; i < sampleCount; ++i) {
            if (i + 1 < lines.size()) {
                values[i] = std::clamp(lines[i + 1].getFloatValue(), -1.0f, 1.0f);
            }
        }
    }

    const int resolutionPoints = Global::WtPlus::waveResolution;
    const int hold = resolutionPoints / sampleCount;

    std::vector<float> expanded(resolutionPoints, 0.0f);

    for (int i = 0; i < resolutionPoints; ++i) {
        expanded[i] = values[i / hold];
    }

    // 音源コアはこの配列を直接読むので、差し替えの瞬間だけ処理を止める
    suspendProcessing(true);

    wtPlusWaves[slot].data = std::move(expanded);
    wtPlusWaves[slot].sampleCount = sampleCount;

    suspendProcessing(false);

    wtPlusWavePaths[slot] = file.getFullPathName();
    nameLabels.set(NameLabel::wtPlusSlotKey(slot), file.getFileNameWithoutExtension());
}

// WT PITCH MOD (PCE モード) の変調波形を読み込む。
//
// 実機の波形メモリは 32 サンプルなので、そこへ落としてから持つ。
// 落とし方は Smooth の設定で変わる。
//   Smooth ON  : 区間平均してから元のピークへ正規化する。
//                32 点のナイキストより上の成分が低い次数へフルの振幅で
//                折り返すのを抑えつつ、変調の振れ幅は保つ。
//   Smooth OFF : 単純間引き。元波形の値をそのまま拾う。
void AudioPlugin2686V::loadWtModWaveFile(const juce::String& code, int slot, const juce::File& file)
{
    if (slot < 0 || slot >= Global::WtMod::slots) return;

    juce::StringArray lines;
    file.readLines(lines);

    if (lines.size() == 0) return;

    int sampleCount = lines[0].trim().getIntValue();

    if (sampleCount != 32 && sampleCount != 64 && sampleCount != 128 && sampleCount != 256) return;

    std::vector<float> values((size_t)sampleCount, 0.0f);

    if (file.getFileExtension().equalsIgnoreCase(".wt2")) {
        // .wt2 は 2 行目が解像度、3 行目以降が 0〜(解像度-1) の整数。
        // 中央を 0 として -1.0〜1.0 へ正規化する。
        int resolution = (lines.size() > 1) ? lines[1].trim().getIntValue() : 0;

        if (resolution != 16 && resolution != 32 && resolution != 64
            && resolution != 128 && resolution != 256) {
            return;
        }

        float center = (float)(resolution >> 1);

        for (int i = 0; i < sampleCount; ++i) {
            if (i + 2 < lines.size()) {
                int raw = std::clamp(lines[i + 2].getIntValue(), 0, resolution - 1);

                values[(size_t)i] = std::clamp(((float)raw - center) / center, -1.0f, 1.0f);
            }
        }
    }
    else {
        // .wt は 2 行目以降が -1.0〜1.0 の実数
        for (int i = 0; i < sampleCount; ++i) {
            if (i + 1 < lines.size()) {
                values[(size_t)i] = std::clamp(lines[i + 1].getFloatValue(), -1.0f, 1.0f);
            }
        }
    }

    const int step = sampleCount / Global::WtMod::waveSize;

    bool smooth = false;

    if (auto* p = apvts.getRawParameterValue(code + CPK::WtMod::waveSmooth)) {
        smooth = p->load() > 0.5f;
    }

    std::array<float, Global::WtMod::waveSize> reduced = { 0.0f };

    if (smooth && step > 1) {
        float srcPeak = 0.0f;

        for (float v : values) srcPeak = std::max(srcPeak, std::fabs(v));

        float dstPeak = 0.0f;

        for (int i = 0; i < Global::WtMod::waveSize; ++i) {
            float sum = 0.0f;

            for (int k = 0; k < step; ++k) sum += values[(size_t)(i * step + k)];

            reduced[(size_t)i] = sum / (float)step;
            dstPeak = std::max(dstPeak, std::fabs(reduced[(size_t)i]));
        }

        // 平均でなまったぶんのピークを戻す (無音の波形はそのまま)
        if (srcPeak > 1.0e-6f && dstPeak > 1.0e-6f) {
            float gain = srcPeak / dstPeak;

            for (auto& v : reduced) v = std::clamp(v * gain, -1.0f, 1.0f);
        }
    }
    else {
        for (int i = 0; i < Global::WtMod::waveSize; ++i) reduced[(size_t)i] = values[(size_t)(i * step)];
    }

    // 音源コアはこの配列を直接読むので、差し替えの瞬間だけ処理を止める
    suspendProcessing(true);

    auto& slots = modWaveSlots[code];

    slots[(size_t)slot].data = reduced;
    slots[(size_t)slot].hasData = true;

    suspendProcessing(false);

    modWavePaths[code][(size_t)slot] = file.getFullPathName();
    nameLabels.set(NameLabel::modWaveKey(code, slot), file.getFileNameWithoutExtension());
}

void AudioPlugin2686V::unloadWtModWaveFile(const juce::String& code, int slot)
{
    if (slot < 0 || slot >= Global::WtMod::slots) return;

    suspendProcessing(true);

    auto& slots = modWaveSlots[code];

    slots[(size_t)slot].data.fill(0.0f);
    slots[(size_t)slot].hasData = false;

    suspendProcessing(false);

    modWavePaths[code][(size_t)slot].clear();
    nameLabels.reset(NameLabel::modWaveKey(code, slot));
}

void AudioPlugin2686V::resetWtPlusLabels()
{
    for (int i = 0; i < Global::WtPlus::slots; ++i) {
        const auto& path = wtPlusWavePaths[i];

        if (path.isNotEmpty()) nameLabels.set(NameLabel::wtPlusSlotKey(i), juce::File(path).getFileNameWithoutExtension());
    }
}

void AudioPlugin2686V::unloadWtPlusWaveFile(int slot)
{
    if (slot < 0 || slot >= Global::WtPlus::slots) return;

    suspendProcessing(true);

    wtPlusWaves[slot].data.clear();
    wtPlusWaves[slot].sampleCount = 0;

    suspendProcessing(false);

    wtPlusWavePaths[slot] = juce::String();
    nameLabels.reset(NameLabel::wtPlusSlotKey(slot));
}

// 全ボイスへ波形メモリ配列の参照を渡す。
// 実体はプロセッサが持ち続けるので、読み込みのたびに配り直す必要はない。
void AudioPlugin2686V::publishWtPlusWaveSlots()
{
    for (int i = 0; i < m_synth.getNumVoices(); ++i) {
        if (auto* voice = dynamic_cast<SynthVoice*>(m_synth.getVoice(i))) {
            voice->setWtPlusWaveSlots(&wtPlusWaves);
        }
    }
}

bool AudioPlugin2686V::isWtPlusWaveLoaded(int slot) const
{
    if (slot < 0 || slot >= Global::WtPlus::slots) return false;

    return !wtPlusWaves[slot].data.empty();
}

CurveCore* AudioPlugin2686V::getCurveCore()
{
    return &m_curveCore;
}

void AudioPlugin2686V::bakeCurves()
{
	m_curveCore.bakeCurves(); // 内部で必要な計算を行う
}

void AudioPlugin2686V::bakeCurvesPrim(int positionIndex, int targetIndex, int paramIndex)
{
	m_curveCore.bakeCurvesPrim(positionIndex, targetIndex, paramIndex); // 内部で必要な計算を行う
}

void AudioPlugin2686V::resetMidiSettings() {
    m_synth.isMonoMode = false;
    m_synth.useVelocity = false;
    m_synth.fixedVelocity = 0.5f;
    m_synth.pitchResetOnLegato = false;
}

std::vector<int> AudioPlugin2686V::getFxOrder() {
    return prFx.getOrder();
}

void AudioPlugin2686V::updateFxOrder(std::vector<int> newOrder)
{
    prFx.updateOrder(newOrder);
}

bool AudioPlugin2686V::isPlaying()
{
    // 出てきた音そのものを見る (processBlock で見て、ここへ書き写してある)。
    //
    // 以前はボイスが生きているかで決めていた。ボイスは包絡が終わるまで
    // 生き続けるので、RR を遅くした音色では、耳に届かなくなってから数秒
    // 残る。その間ずっと、音が出ていないのに再生ランプが点いたままだった。
    return m_audible.load(std::memory_order_relaxed);
}

bool AudioPlugin2686V::isMidiProcessing() {
    return m_synth.isMidiProcessing;
}

OscMode AudioPlugin2686V::getCurrentMode()
{
    int m = PrHelper::getInt(pMode);

    return (OscMode)m;
}

// ==============================================================================
// OPZX7S アルゴリズムマトリックス処理
// ==============================================================================

void AudioPlugin2686V::setOpzx7AlgMode(int mode)
{
    m_opzx7AlgMode.store(mode);
    // DAWの保存データに含めるため、APVTSのプロパティとして保存
    apvts.state.setProperty("OPZX7_ALG_MODE", mode, nullptr);
}

int AudioPlugin2686V::getOpzx7AlgMode() const
{
    return m_opzx7AlgMode.load();
}

void AudioPlugin2686V::setOpzx7AlgMatrix(const FmAlgState& state)
{
    // 正本を書き換えて、オーディオスレッドへ渡す。ここはメッセージスレッド。
    m_opzx7AlgMatrixState = state;
    publishAlgMatrix();

    // 状態を 1 と 0 の文字列にシリアライズしてAPVTSに保存
    // 例: キャリア "10000000" / モジュレータ "010000000010..."
    juce::String cStr;
    for (int i = 0; i < 8; ++i) {
        cStr += state.isCarrier[i] ? "1" : "0";
    }

    juce::String mStr;
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            mStr += state.mod[i][j] ? "1" : "0";
        }
    }

    juce::String fStr;
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            fStr += state.fbMod[i][j] ? "1" : "0";
        }
    }

    apvts.state.setProperty("OPZX7_ALG_MATRIX_C", cStr, nullptr);
    apvts.state.setProperty("OPZX7_ALG_MATRIX_M", mStr, nullptr);
    apvts.state.setProperty("OPZX7_ALG_MATRIX_F", fStr, nullptr);
}

FmAlgState AudioPlugin2686V::getOpzx7AlgMatrix() const
{
    // 正本を触るのはメッセージスレッドだけなので、そのまま返せる。
    return m_opzx7AlgMatrixState;
}

void AudioPlugin2686V::publishAlgMatrix()
{
    m_algMatrixSlots[(size_t)m_algMatrixWriteSlot] = m_opzx7AlgMatrixState;

    // 書き終えた枠を差し出し、代わりに前に差し出されていた枠を受け取る。
    // 受け取った枠が次に書く枠になる。
    m_algMatrixWriteSlot = m_algMatrixReady.exchange(m_algMatrixWriteSlot, std::memory_order_acq_rel);
    m_algMatrixDirty.store(true, std::memory_order_release);
}

const FmAlgState& AudioPlugin2686V::getOpzx7AlgMatrixForAudio()
{
    // 新しい枠が出ていたときだけ持ち替える。出ていなければ前の枠をそのまま使う。
    if (m_algMatrixDirty.exchange(false, std::memory_order_acquire)) {
        m_algMatrixReadSlot = m_algMatrixReady.exchange(m_algMatrixReadSlot, std::memory_order_acq_rel);
    }

    return m_algMatrixSlots[(size_t)m_algMatrixReadSlot];
}

void AudioPlugin2686V::updateAlgMatrixCacheFromState()
{
    // プロジェクトのロード時やプリセット読み込み時に呼ばれる想定
    if (apvts.state.hasProperty("OPZX7_ALG_MODE")) {
        m_opzx7AlgMode.store((int)apvts.state.getProperty("OPZX7_ALG_MODE"));
    }

    juce::String cStr = apvts.state.getProperty("OPZX7_ALG_MATRIX_C", "00000000").toString();
    juce::String mStr = apvts.state.getProperty("OPZX7_ALG_MATRIX_M", "0000000000000000000000000000000000000000000000000000000000000000").toString();
    juce::String fStr = apvts.state.getProperty("OPZX7_ALG_MATRIX_F", "0000000000000000000000000000000000000000000000000000000000000000").toString();

    // メンバ変数の初期化サイズを設定
    m_opzx7AlgMatrixState.numOps = Opzx7PrValue::ops; // OPZX7S用なので一旦8固定

    // 文字列から構造体へ復元
    for (int i = 0; i < 8 && i < cStr.length(); ++i) {
        m_opzx7AlgMatrixState.isCarrier[i] = (cStr[i] == '1');
    }

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            int index = i * 8 + j;
            if (index < mStr.length()) m_opzx7AlgMatrixState.mod[i][j] = (mStr[index] == '1');
            if (index < fStr.length()) m_opzx7AlgMatrixState.fbMod[i][j] = (fStr[index] == '1');
        }
    }

    // 読み込んだ中身をオーディオスレッドへ渡す。
    publishAlgMatrix();
}

void AudioPlugin2686V::fillMissingParamsWithDefaults(juce::XmlElement& xml) const
{
    // 1 万を超えるので、書かれている PARAM を引ける形に入れておく
    std::map<juce::String, juce::XmlElement*> present;

    for (auto* child : xml.getChildWithTagNameIterator(Io::StateKey::param))
    {
        present.emplace(child->getStringAttribute(Io::StateKey::id), child);
    }

    for (auto* param : getParameters())
    {
        auto* ranged = dynamic_cast<const juce::RangedAudioParameter*>(param);

        if (ranged == nullptr) continue;

        auto found = present.find(ranged->paramID);
        juce::XmlElement* child = found != present.end() ? found->second : nullptr;

        if (child != nullptr && child->getStringAttribute(Io::StateKey::value).isNotEmpty()) continue;

        if (child == nullptr)
        {
            child = xml.createNewChildElement(Io::StateKey::param);
            child->setAttribute(Io::StateKey::id, ranged->paramID);
        }

        child->setAttribute(Io::StateKey::value,
            juce::var((double)ranged->convertFrom0to1(ranged->getDefaultValue())).toString());
    }
}

void AudioPlugin2686V::removeUnknownParams(juce::XmlElement& xml) const
{
    // 7,000 を超えるので、端から順に見比べると保存のたびに数千万回の
    // 文字列比較になる。引ける形に入れておく。
    std::set<juce::String> known;

    for (auto* param : getParameters())
    {
        if (auto* withId = dynamic_cast<const juce::AudioProcessorParameterWithID*>(param))
        {
            known.insert(withId->paramID);
        }
    }

    juce::Array<juce::XmlElement*> doomed;

    for (auto* child : xml.getChildWithTagNameIterator(Io::StateKey::param))
    {
        if (known.find(child->getStringAttribute(Io::StateKey::id)) == known.end())
        {
            doomed.add(child);
        }
    }

    // 回している最中に消さない
    for (auto* child : doomed) xml.removeChildElement(child, true);
}

// ============================================================================
// 波形プレビューの計算用
// ============================================================================
// processBlock の前半と同じ組み立て。違うのは 2 つだけで、
//   ・符号化の作り直しを頼まない (鳴っている音まで作り直しになるため)
//   ・シンセのボイスへは配らない (プレビューは自前のボイスで回す)
SynthParams AudioPlugin2686V::buildRenderParams()
{
    SynthParams params;

    int m = PrHelper::getInt(pMode);

    if (m < 0 || m >= (int)OscMode::Count) m = 0;

    params.mode = (OscMode)m;

    auto found = prMap.find(params.mode);

    if (found == prMap.end() || found->second == nullptr) return params;

    found->second->processBlock(params, apvts);

    // TAP SEQUENCER は鍵を押すたびに段を進めるので、プレビューでは切る。
    // 切らないと、プレビューを描き直すたびに段が進み、次に押した音が 1 段目にならない。
    params.tapAmp.enable = false;
    params.tapPitch.enable = false;
    params.tapParam.enable = false;
    params.tapParamOpCount = 0;

    if (params.mode == OscMode::OPZX7)
    {
        params.opzx7.algFb.matrix.mode = getOpzx7AlgMode();

        const AlgMatrixState& guiState = getOpzx7AlgMatrixForAudio();

        for (int i = 0; i < 8; ++i) {
            params.opzx7.algFb.matrix.isCarrier[i] = guiState.isCarrier[i];

            for (int j = 0; j < 8; ++j) {
                params.opzx7.algFb.matrix.mod[i][j] = guiState.mod[i][j];
                params.opzx7.algFb.matrix.fbMod[i][j] = guiState.fbMod[i][j];
            }
        }
    }

    // 素材は今できているものをそのまま指す
    params.adpcm.source = &m_adpcmPcm.forAudio();

    for (int i = 0; i < RhythmPrValue::pads; ++i) {
        params.rhythm.pads[(size_t)i].source = &m_rhythmPcm[(size_t)i].forAudio();
    }

    const int adpcmPlusSlot = std::clamp(params.adpcmPlus.slot, 0, Global::AdpcmPlus::slots - 1);

    params.adpcmPlus.source = &m_adpcmPlusPcm[(size_t)adpcmPlusSlot].forAudio();
    for (int adpcmPlusIdx = 0; adpcmPlusIdx < Global::AdpcmPlus::slots; ++adpcmPlusIdx) params.adpcmPlus.sources[(size_t)adpcmPlusIdx] = &m_adpcmPlusPcm[(size_t)adpcmPlusIdx].forAudio();

    params.monoMode = PrHelper::getBool(pMonoMode);
    params.useVelocity = PrHelper::getBool(pUseVelocity);
    params.pitchResetOnLegato = PrHelper::getBool(pPitchResetOnLegato);
    params.fixedVelocity = PrHelper::getFloat(pFixedVelocity);

    return params;
}

// 鳴らすためのボイスと同じ参照を与える。波形メモリや PCM は
// プロセッサが持ち続けているものを指すだけで、複製はしない。
void AudioPlugin2686V::prepareRenderVoice(SynthVoice& voice, double sampleRate)
{
    voice.prepare(sampleRate);
    voice.setCurrentPlaybackSampleRate(sampleRate);
    voice.setCurveCore(&m_curveCore);
    voice.setWtPlusWaveSlots(&wtPlusWaves);

    for (int op = 0; op < Opzx7PrValue::ops; ++op)
    {
        if (opzx7PcmBuffers[op].empty()) voice.clearOpzx7PcmBuffer(op);
        else voice.setOpzx7PcmBuffer(op, &opzx7PcmBuffers[op]);

        if (opzx7WtBuffers[op].empty()) voice.clearOpzx7WtBuffer(op);
        else voice.setOpzx7WtBuffer(op, &opzx7WtBuffers[op]);

        if (opzx7Wt2Buffers[op].empty()) voice.clearOpzx7Wt2Buffer(op);
        else voice.setOpzx7Wt2Buffer(op, &opzx7Wt2Buffers[op]);
    }
}

// ============================================================================
// 生成波形の計算に使う音源一式 (窓口 GuiProcessorHost::createRenderRig)
// ============================================================================
// 画面の部品は 12 本で共有するので、このプラグインのボイスとパラメータで
// 組み立てたものを窓口越しに渡す。
namespace
{
    struct RenderRig : GuiRenderRig
    {
        RetroSynthesiser synth;
        SynthParams params;

        void renderNextBlock(juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi,
            int startSample, int numSamples) override
        {
            synth.renderNextBlock(buffer, midi, startSample, numSamples);
        }
    };
}

std::unique_ptr<GuiRenderRig> AudioPlugin2686V::createRenderRig(double sampleRate)
{
    auto rig = std::make_unique<RenderRig>();

    rig->params = buildRenderParams();

    rig->synth.clearVoices();
    rig->synth.clearSounds();
    rig->synth.addSound(new SynthSound());

    // 1 音ぶんなので、ユニゾンの最大数だけあれば足りる
    for (int i = 0; i < Global::unisonVoices; ++i)
    {
        auto* voice = new SynthVoice();

        rig->synth.addVoice(voice);

        prepareRenderVoice(*voice, sampleRate);

        voice->setParameters(rig->params);
    }

    rig->synth.setCurrentPlaybackSampleRate(sampleRate);

    // 本体と同じ鳴らし方にするため、シンセ側の設定も写す
    rig->synth.currentParams = &rig->params;
    rig->synth.isMonoMode = rig->params.monoMode;
    rig->synth.useVelocity = rig->params.useVelocity;
    rig->synth.pitchResetOnLegato = rig->params.pitchResetOnLegato;
    rig->synth.fixedVelocity = rig->params.fixedVelocity;

    return rig;
}

// ============================================================================
// 生成中の波形の窓 (4.4.0) の音源一式 (窓口 GuiProcessorHost::createStageRig)
// ============================================================================
// 生成波形と同じボイスとパラメータに、CHIP DAC・ヘッドルーム・FX を足したもの。
// FX は鳴らしているものとは別に作る (余韻の残りが混ざらないように)。
std::unique_ptr<GuiStageRig> AudioPlugin2686V::createStageRig(double sampleRate, StageSwitch::Mask off, bool noModulation, int voices)
{
    auto rig = std::make_unique<StageRig<RetroSynthesiser, SynthVoice, SynthSound, FxProcessor, SynthParams>>();

    rig->params = buildRenderParams();

    // 切ったまとまりは、写しの値だけを書き換える (パッチは変わらない)
    StageSwitch::applyAll(rig->params, off);

    rig->prepareSynth(voices, sampleRate, noModulation, [this, sampleRate](SynthVoice& voice) { prepareRenderVoice(voice, sampleRate); });

    rig->dac = chipDacOf(rig->params);
    rig->setHeadroom(useHeadroom, headroomGain, off);
    rig->apvts = &apvts;

    rig->fx.init(apvts);
    rig->fx.prepare(sampleRate);
    rig->fx.updateOrder(prFx.getOrder());

    return rig;
}
