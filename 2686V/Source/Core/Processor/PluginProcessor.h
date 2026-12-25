#pragma once
#include "Shared/Generator/Pcm/Helper/GenPcmShared.h"
#include "../../Processor/Rhythm/ProcessorRhythmPads.h"
#include "../Const/ConstPlugin.h"
#include <array>
#include <atomic>
#include <bitset>
#include <map>
#include <JuceHeader.h>

#include "Shared/Core/Io/ParamFile.h"
#include "../../Gui/Settings/SettingsKeys.h"
#include "../../Gui/Settings/SettingsValues.h"
#include "Shared/Core/Gui/GuiGroupFoldKeys.h"
#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Core/Gui/GuiSimpleView.h"
#include "Shared/Core/Gui/GuiToggleAlign.h"
#include <algorithm>

#include "../Synth/SynthVoice.h"

#include "Shared/Processor/Opna/ProcessorOpna.h"
#include "Shared/Processor/Opn/ProcessorOpn.h"
#include "Shared/Processor/Opl/ProcessorOpl.h"
#include "Shared/Processor/Opl3/ProcessorOpl3.h"
#include "Shared/Processor/Opm/ProcessorOpm.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7.h"
#include "Shared/Processor/Ssg/ProcessorSsg.h"
#include "Shared/Processor/Wavetable/ProcessorWt.h"
#include "Shared/Processor/Wt2/ProcessorWt2.h"
#include "Shared/Processor/WtPlus/ProcessorWtPlus.h"
#include "Shared/Processor/Rhythm/ProcessorRhythm.h"
#include "Shared/Processor/Adpcm/ProcessorAdpcm.h"
#include "Shared/Processor/AdpcmPlus/ProcessorAdpcmPlus.h"
#include "Shared/Processor/Beep/ProcessorBeep.h"
#include "../../Processor/Fx/ProcessorFx.h"
#include "Shared/Processor/Curve/ProcessorCurve.h"

#include "Shared/Core/Const/ConstGlobal.h"
#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Core/Const/ConstFileValues.h"
#include "../../Gui/Preset/PresetKeys.h"
#include "../../Gui/Preset/PresetValues.h"

#include "../Editor/PluginEditor.h"

#include "Shared/Processor/Rhythm/ProcessorRhythmValues.h"
#include "Shared/Processor/Opzx7/ProcessorOpzx7Values.h"
#include "Shared/Processor/Wt2/ProcessorWt2Values.h"

#include "./PluginProcessorStateKey.h"

#include "Shared/Gui/Components/AlgMatrix/FmAlgState.h"
#include "Shared/Core/Gui/GuiHost.h"
#include "Shared/Synth/Opzx7/Gpu/Opzx7GpuEngine.h"

#include "Shared/Core/Processor/PcmTonePrebuild.h"
#include "Shared/Processor/Threads/VoiceThreads.h"
#include "Shared/Core/Io/IoMidiParam.h"

class RetroSynthesiser : public juce::Synthesiser
{
private:
    // モノフォニック用の「押されているキーの履歴（スタック）」
    juce::Array<int> heldNotes;

    // 押している鍵盤。再生ランプを出すために、どのモードでも数える。
    std::bitset<128> m_midiHeldKeys;
public:
    RetroSynthesiser() : juce::Synthesiser() {
    }

    // 声をいくつかの CPU スレッドで分けて鳴らす (SETTINGS, 4.5.0)。
    // 鳴らす音のシンセだけが持つ (プレビューなどのシンセは、これまでどおり 1 スレッド)。
    // MONO でも分ける (ユニゾンの声どうしは描画中に書き合わない)
    VoiceThreads* voiceThreads = nullptr;

    void renderVoices(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override
    {
        if (voiceThreads != nullptr
            && voiceThreads->render(voices, buffer, startSample, numSamples,
                [](juce::SynthesiserVoice* v) { return rendersOnCaller(v); }))
            return;

        juce::Synthesiser::renderVoices(buffer, startSample, numSamples);
    }

    // 分けずに呼んだスレッド (オーディオスレッド) で鳴らす声。OPZX7 を GPU で鳴らしている声は、
    // GPU へ渡すところを 1 本で通すため分けない (4.5.0)
    static bool rendersOnCaller(juce::SynthesiserVoice* v)
    {
        juce::ignoreUnused(v);

        if (static_cast<SynthVoice*>(v)->isOnGpu()) return true;

        return false;
    }

    bool isMonoMode = false;
    bool useVelocity = false;
    bool pitchResetOnLegato = false;
    float fixedVelocity = 1.0f;

    // 鍵盤が押されているか。再生ランプが読む。
    //
    // 以前は「最後に来たのが押しか離しか」を覚える札だった。和音の 1 つを
    // 離しただけで倒れてしまい、逆にオールノートオフ (CC123 / CC120) は
    // noteOff を通らないので立ったまま残り、ランプが消えなかった。
    // 押している鍵盤を数えて持てば、どちらも正しく出る。
    //
    // オーディオスレッドが書き、画面のスレッドが読む。
    std::atomic<bool> isMidiProcessing{ false };

    void midiKeyDown(int note)
    {
        if (note >= 0 && note < (int)m_midiHeldKeys.size()) m_midiHeldKeys.set((size_t)note);

        isMidiProcessing = m_midiHeldKeys.any();
    }

    void midiKeyUp(int note)
    {
        if (note >= 0 && note < (int)m_midiHeldKeys.size()) m_midiHeldKeys.reset((size_t)note);

        isMidiProcessing = m_midiHeldKeys.any();
    }

    // 全部離した扱いにする。オールノートオフ・パニック・チャンネルの
    // 切り替えで使う。
    void midiKeysClear()
    {
        m_midiHeldKeys.reset();
        heldNotes.clear();

        isMidiProcessing = false;
    }

    // オールノートオフ (CC123) とオールサウンドオフ (CC120) は JUCE が直に
    // 受け取るので、noteOff を通らない。押している鍵盤もここで落とす。
    void allNotesOff(int midiChannel, bool allowTailOff) override
    {
        midiKeysClear();

        juce::Synthesiser::allNotesOff(midiChannel, allowTailOff);
    }

    SynthParams* currentParams = nullptr;

    // パターン (4.5.0)。UNISON の区分の始め直しの数が進んだら、鳴っている音の ARP を
    // 頭のボイスから始め直す。ブロックの頭で呼ぶ
    void restartArps(uint32_t restart)
    {
        if (restart == m_unisonRestart) return;

        m_unisonRestart = restart;

        for (int i = 0; i < getNumVoices(); ++i) {
            if (auto* voice = dynamic_cast<SynthVoice*>(getVoice(i))) {
                if (voice->isVoiceActive()) voice->restartArp();
            }
        }
    }

    uint32_t m_unisonRestart = 0;

    // TAP AMP / PITCH SEQUENCER の、いま鳴らしている打鍵の値 (割合とセント)。
    // モノで鍵を離して前の鍵へ戻るときは、段を進めずにこの値で鳴らし続ける。
    float m_tapGain = 1.0f;
    float m_tapCents = 0.0f;

    // TAP PARAM SEQUENCER の、いま鳴らしている打鍵の組 (4.3.0)
    ParamMod::TapStep m_tapParam;

    // pressed は鍵を押したとき。モノで鍵を離して前の鍵へ戻るときは false
    void voiceUnison(const UnisonParams& unison, int midiChannel, int midiNoteNumber, float velocity, bool isLegato, bool pressed = true)
    {
        const int voices = unison.voices;
        const int detune = unison.detuneCents;
        const float spread = unison.spread;

        // paraXxx の添字はボイスの番号。ボイス0 (元の音) も持つ。
        auto paraDetuneOf = [&unison](int i) -> float {
            if (i < 0 || i >= Global::unisonVoices) return 0.0f;
            return (float)unison.paraDetune[(size_t)i];
            };
        auto paraDistanceOf = [&unison](int i) -> float {
            if (i < 0 || i >= Global::unisonVoices) return 0.0f;
            return unison.paraDistance[(size_t)i];
            };

        int uVoices = voices; // (※モードに応じて切り替えるように後で調整)

        // ポリフォニックで同時に鳴らせるのは、最大同時発音数ぶんの音。
        // ユニゾンは 1 音でボイスをその数だけ使うので、上限もその倍にする。
        // SETTINGS の軽量モードで同時発音数を抑えているときは、その数にする (4.5.0)
        const int poly = currentParams->polyphony > 0 ? currentParams->polyphony : Global::voices;

        m_polyVoiceLimit = poly * juce::jmax(1, uVoices);

        // TAP AMP / PITCH SEQUENCER は打鍵 1 回につき 1 段だけ進め、ユニゾンの声すべてへ
        // 同じ値を配る。鳴り残っているボイスのコアを直に叩く経路 (モノ) でも同じ。
        // ボイスの startNote で取り出していたころは、ユニゾンの声の数だけ段が進み、
        // モノで鳴り残っているあいだは startNote を通らないので段が進まなかった。
        // 鍵を離して前の鍵へ戻るのは打鍵ではないので、段を進めない。
        if (pressed) {
            m_tapGain = tapSeqTake(currentParams->tapAmp, 1.0f);
            m_tapCents = tapSeqTake(currentParams->tapPitch, 0.0f);
            tapParamTakeAll(currentParams->tapParam, currentParams->tapParamOps.data(), currentParams->tapParamOpCount, m_tapParam);
        }

        const float tapGain = m_tapGain;
        const float tapCents = m_tapCents;

        if (!isMonoMode && uVoices <= 1) {
            if (auto* voice = dynamic_cast<SynthVoice*>(findFreeVoice(getSound(0).get(), midiChannel, midiNoteNumber, true))) {
                voice->setUnisonParams(0, 1, 0.0f, 0.0f);
                voice->setArpParams(false, unison.arpFreq, unison.arpSmooth);
                voice->setTapValues(tapGain, tapCents);
                voice->setTapParams(m_tapParam);
                startVoice(voice, getSound(0).get(), midiChannel, midiNoteNumber, velocity);
            }
            return;
        }

        for (int i = 0; i < uVoices; ++i)
        {
            if (isMonoMode) {
                // モノフォニック時は、ユニゾン数ぶんの専用ボイス(0番目から順)を使用する
                if (auto* voice = dynamic_cast<SynthVoice*>(getVoice(i))) {
                    voice->setUnisonParams(i, uVoices, detune, spread, paraDetuneOf(i), paraDistanceOf(i));
                    voice->setArpParams(unison.arpEnable, unison.arpFreq, unison.arpSmooth);
                    voice->setTapValues(tapGain, tapCents);
                    voice->setTapParams(m_tapParam);

                    // 真のレガート処理: JUCEの startVoice は呼ばず、直接コアを叩く！
                    // これにより、波形が強制キルされず、位相や音量が完全に引き継がれます。
                    if (voice->isVoiceActive()) {
                        auto cyclesPerSecond = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);

                        if (tapCents != 0.0f) cyclesPerSecond *= std::pow(2.0, (double)tapCents / 1200.0);

                        voice->beginParamMod(isLegato);
                        voice->coreMap[(size_t)currentParams->mode]->noteOn(cyclesPerSecond, velocity, midiNoteNumber, isLegato);
                    }
                    else {
                        // 完全に音が消えている時だけ、通常の startVoice でボイスを起こす
                        startVoice(voice, getSound(0).get(), midiChannel, midiNoteNumber, velocity);
                    }
                }
            }
            else {
                // ポリフォニック時 (既存のまま)
                juce::SynthesiserVoice* rawVoice = findFreeVoice(getSound(0).get(), midiChannel, midiNoteNumber, true);
                if (auto* voice = dynamic_cast<SynthVoice*>(rawVoice)) {
                    voice->setUnisonParams(i, uVoices, detune, spread, paraDetuneOf(i), paraDistanceOf(i));
                    voice->setArpParams(unison.arpEnable, unison.arpFreq, unison.arpSmooth);
                    voice->setTapValues(tapGain, tapCents);
                    voice->setTapParams(m_tapParam);
                    startVoice(voice, getSound(0).get(), midiChannel, midiNoteNumber, velocity);
                }
            }
        }
    }

    // ユニゾン・ハーモニー向けにオーバーライド
    // 鍵盤を押した時の挙動をハックする
    void noteOn(int midiChannel, int midiNoteNumber, float velocity) override
    {
        midiKeyDown(midiNoteNumber);

        if (currentParams == nullptr) {
            juce::Synthesiser::noteOn(midiChannel, midiNoteNumber, velocity);
            return;
        }

        float targetVelocity = useVelocity ? velocity : fixedVelocity;
        bool isLegato = false;

        if (isMonoMode) {
            // 前のキーが押されたままならレガート（シングル・トリガー）と判定！
            if (heldNotes.size() > 0) {
                isLegato = true;
            }

            // 履歴から一旦削除して末尾に追加 (最新のキーを一番後ろにする)
            heldNotes.removeAllInstancesOf(midiNoteNumber);
            heldNotes.add(midiNoteNumber);
        }

		switch (currentParams->mode) {
		case OscMode::OPNA:
            voiceUnison(
                currentParams->opna.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::OPN:
            voiceUnison(
                currentParams->opn.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::OPL:
            voiceUnison(
                currentParams->opl.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::OPL3:
            voiceUnison(
                currentParams->opl3.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::OPM:
            voiceUnison(
                currentParams->opm.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::OPZX7:
            voiceUnison(
                currentParams->opzx7.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::SSG:
            voiceUnison(
                currentParams->ssg.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::WAVETABLE:
            voiceUnison(
                currentParams->wt.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
        case OscMode::WT2:
            voiceUnison(
                currentParams->wt2.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
        case OscMode::WTPLUS:
            voiceUnison(
                currentParams->wtPlus.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
        case OscMode::RHYTHM:
            voiceUnison(
                currentParams->rhythm.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::ADPCM:
            voiceUnison(
                currentParams->adpcm.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;

        case OscMode::ADPCMPLUS:
            voiceUnison(
                currentParams->adpcmPlus.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
		case OscMode::BEEP:
            voiceUnison(
                currentParams->beep.unison,
                midiChannel,
                midiNoteNumber,
                targetVelocity,
                isLegato
            );
            break;
        };
    }

    // ユニゾン・ハーモニー向けにオーバーライド
    // 鍵盤を離した時の挙動をハックする
    void noteOff(int midiChannel, int midiNoteNumber, float velocity, bool allowTailOff) override
    {
        midiKeyUp(midiNoteNumber);

        float targetVelocity = useVelocity ? velocity : fixedVelocity;

        if (isMonoMode)
        {
            // 離されたキーを履歴から削除
            heldNotes.removeAllInstancesOf(midiNoteNumber);

            // まだ押されているキーが残っているか？
            if (heldNotes.isEmpty()) {
                // もう何も押されていないので、全ボイス(ユニゾン含む)を停止して音を消す
                for (int i = 0; i < getNumVoices(); ++i) {
                    if (auto* voice = getVoice(i)) {
                        if (voice->isVoiceActive()) {
                            voice->stopNote(targetVelocity, allowTailOff);
                        }
                    }
                }
            }
            else {
                // まだ別のキーが押されている！
                // 最新のキー(スタックの末尾)の音程に、レガートで戻して鳴らし続ける
                int previousNote = heldNotes.getLast();
                // ※ベロシティは再トリガー時のもの（ここでは便宜上 velocity を渡しますが、
                // 実機感を出したい場合は記録しておいた当時のベロシティを使うこともあります）
                switch (currentParams->mode) {
                case OscMode::OPNA:
                    voiceUnison(
                        currentParams->opna.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::OPN:
                    voiceUnison(
                        currentParams->opn.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::OPL:
                    voiceUnison(
                        currentParams->opl.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::OPL3:
                    voiceUnison(
                        currentParams->opl3.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::OPM:
                    voiceUnison(
                        currentParams->opm.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::OPZX7:
                    voiceUnison(
                        currentParams->opzx7.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::SSG:
                    voiceUnison(
                        currentParams->ssg.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::WAVETABLE:
                    voiceUnison(
                        currentParams->wt.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::WT2:
                    voiceUnison(
                        currentParams->wt2.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::WTPLUS:
                    voiceUnison(
                        currentParams->wtPlus.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::RHYTHM:
                    voiceUnison(
                        currentParams->rhythm.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::ADPCM:
                    voiceUnison(
                        currentParams->adpcm.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;

                case OscMode::ADPCMPLUS:
                    voiceUnison(
                        currentParams->adpcmPlus.unison,
                        midiChannel,
                        previousNote,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                case OscMode::BEEP:
                    voiceUnison(
                        currentParams->beep.unison,
                        midiChannel,
                        midiNoteNumber,
                        targetVelocity,
                        true,
                        false
                    );
                    break;
                };
            }
        }
        else
        {
            juce::Synthesiser::noteOff(midiChannel, midiNoteNumber, targetVelocity, allowTailOff);
        }
    }

    // 新しい音が鳴る時、どのボイス(回路)を使うかを決める関数をハックする
    juce::SynthesiserVoice* findFreeVoice(juce::SynthesiserSound* soundToPlay,
        int midiChannel,
        int midiNoteNumber,
        bool stealIfNoneAvailable) const override
    {
        if (isMonoMode)
        {
            // モノフォニック時は、和音が弾かれても「強制的にVoice 0（最初の回路）」だけを返す
            if (auto* voice = getVoice(0))
            {
                return voice; // 現在鳴っていても、容赦なく奪い取る(Steal)
            }
        }
        // ポリフォニック時は、同時に鳴らすボイスを「最大同時発音数 × ユニゾン数」に抑える。
        //
        // ボイスは最大のユニゾン数ぶん (10 × 8 = 80) 用意してある。以前はここで
        // JUCE の割り当てをそのまま使っていたので、ユニゾン 1 でも 80 音まで重なった。
        // 短い音符を続けて弾くと、前の音の余韻が残ったまま次のボイスが使われていき、
        // 80 音近くまで積み上がって処理が追いつかなくなる。
        int active = 0;

        for (auto* voice : voices) {
            if (voice->isVoiceActive()) ++active;
        }

        if (active < m_polyVoiceLimit) {
            if (auto* free = juce::Synthesiser::findFreeVoice(soundToPlay, midiChannel, midiNoteNumber, false)) {
                return free;
            }
        }

        if (!stealIfNoneAvailable) return nullptr;

        // 上限に達していれば、古い音から譲ってもらう。離したあとの余韻に
        // 入っているものを先に選ぶ。押さえている音は、なるべく切らない。
        juce::SynthesiserVoice* oldestReleased = nullptr;
        juce::SynthesiserVoice* oldest = nullptr;

        for (auto* voice : voices) {
            if (!voice->isVoiceActive()) continue;

            if (oldest == nullptr || voice->wasStartedBefore(*oldest)) oldest = voice;

            if (voice->isPlayingButReleased()
                && (oldestReleased == nullptr || voice->wasStartedBefore(*oldestReleased))) {
                oldestReleased = voice;
            }
        }

        if (oldestReleased != nullptr) return oldestReleased;
        if (oldest != nullptr) return oldest;

        return juce::Synthesiser::findFreeVoice(soundToPlay, midiChannel, midiNoteNumber, stealIfNoneAvailable);
    }

private:
    // ポリフォニックで同時に鳴らしてよいボイスの数。発音のたびに、
    // そのときのユニゾン数から決め直す (voiceUnison)。
    int m_polyVoiceLimit = Global::voices;
};

class AudioPlugin2686V : public juce::AudioProcessor,
    public GuiProcessorHost,
    public juce::AsyncUpdater
{
private:
    OpnaProcessor prOpna;
    OpnProcessor prOpn;
    OplProcessor prOpl;
    Opl3Processor prOpl3;
    OpmProcessor prOpm;
    Opzx7Processor prOpzx7;
    SsgProcessor prSsg;
    WtProcessor prWt;
    Wt2Processor prWt2;
    WtPlusProcessor prWtPlus;
    RhythmProcessor prRhythm{ RhythmPrValue::pads };
    AdpcmProcessor prAdpcm;
    AdpcmPlusProcessor prAdpcmPlus;
    BeepProcessor prBeep;
    FxProcessor prFx;

    CurveCore m_curveCore;

    // ADPCM の素材と符号化したもの。ボイスごとに複製せず、ここで 1 つだけ持つ。
    // 符号化はメッセージスレッドで行い、オーディオスレッドは出来たものを指すだけ。
    PcmSharedStore m_adpcmPcm;

    // オーディオスレッドが「この指定で作り直してほしい」と置いていく場所。
    std::atomic<int> m_adpcmWantQuality{ -1 };
    std::atomic<int> m_adpcmWantRate{ -1 };

    // QUALITY のノイズリダクション (きれいな間引き) も、作り直しの条件に入る。
    std::atomic<bool> m_adpcmWantClean{ false };

    // ADPCM+ も同じ。PCM のスロットごとに 1 つずつ持つ。
    // 鳴らすのは TARGET で選んだ 1 本だけだが、差し替えずに済むよう
    // 読み込んだものはすべて持っておく。
    std::array<PcmSharedStore, Global::AdpcmPlus::slots> m_adpcmPlusPcm;
    std::array<std::atomic<int>, Global::AdpcmPlus::slots> m_adpcmPlusWantQuality{};
    std::array<std::atomic<int>, Global::AdpcmPlus::slots> m_adpcmPlusWantRate{};
    std::array<std::atomic<bool>, Global::AdpcmPlus::slots> m_adpcmPlusWantClean{};

    // RHYTHM も同じ。パッドごとに 1 つずつ持つ。
    std::array<PcmSharedStore, RhythmPrValue::pads> m_rhythmPcm;
    std::array<std::atomic<int>, RhythmPrValue::pads> m_rhythmWantQuality{};
    std::array<std::atomic<int>, RhythmPrValue::pads> m_rhythmWantRate{};
    std::array<std::atomic<bool>, RhythmPrValue::pads> m_rhythmWantClean{};

    SynthParams m_currentParams;

    // 直近のブロックで鳴らしたチャンネル。切り替わりを見つけるために持つ。
    // Count は「まだ鳴らしていない」印で、どのチャンネルとも一致しない。
    OscMode m_lastRenderedMode = OscMode::Count;

    // 音が出ているか (再生ランプ用)。オーディオスレッドが書き、画面が読む。
    //
    // ボイスが生きているかでは足りない。RR を遅くした音色では、耳に届かなく
    // なったあとも包絡だけが数秒走り続ける。音が消えているのにランプだけが
    // 点いたままになるので、出てきた音そのものを見る。
    std::atomic<bool> m_audible{ false };

    // 消えた瞬間に落とすと、音のうねりや音と音の間でちらつく。
    // 最後に音が出てからしばらくは点けたままにする。
    int m_audibleHoldLeft = 0;

    // これを下回ったら「音は出ていない」とみなす (-100dB ほど)
    static inline constexpr float audibleLevel = 1.0e-5f;

    // 音が絶えてからランプを落とすまで
    static inline constexpr double audibleHoldSeconds = 0.15;

    // 上の秒数を、いまのレートでのサンプル数に直したもの (prepareToPlay で決める)
    int m_audibleHoldSamples = 0;

    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pMonoMode = nullptr;
    std::atomic<float>* pUseVelocity = nullptr;
    std::atomic<float>* pPitchResetOnLegato = nullptr;
    std::atomic<float>* pFixedVelocity = nullptr;

    std::map<OscMode, PrBase*> prMap;

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // 今のパラメータに無い項目を状態から落とす。
    //
    // かつて登録していたパラメータは、古いファイルを読み込むと状態へ入り、
    // そのまま保存で書き戻され続ける。Curve を APVTS から外したときの名残が
    // 実際に 2,000 件近く残っていた。動きはしないが、ファイルを太らせる。
    void removeUnknownParams(juce::XmlElement& xml) const;

    // 読み込む前に、状態に無い PARAM を初期値で足す。
    //
    // APVTS の replaceState は、状態に書かれたパラメータしか動かさない。
    // 項目を絞ったプリセットや古い版のプリセットを読むと、書かれていない
    // ものは前に読んだプリセットの値のまま残っていた。
    // 値が空のもの (以前の保存の不具合で書かれた) も、初期値で埋める。
    void fillMissingParamsWithDefaults(juce::XmlElement& xml) const;

    RetroSynthesiser m_synth;

    // 声を分けて鳴らす CPU スレッド (4.5.0)。voiceThreadsSetting を入れているときだけ働き手を持つ
    VoiceThreads m_voiceThreads;

    void loadStartupSettings(); // 設定の自動読み込み用関数

    // スタンドアロンの起動時は、前回の状態より MIDI の標準設定を優先する (4.5.0)
    MidiParamFile::StandaloneStartup m_midiStartup{ wrapperType };

    // オーディオスレッドから頼まれた符号化をここで行う (メッセージスレッド)
    void handleAsyncUpdate() override;
    void setPresetToXml(std::unique_ptr<juce::XmlElement>& xml);
    void getPresetFromXml(std::unique_ptr<juce::XmlElement>& xmlState);
public:
    AudioPlugin2686V();
    ~AudioPlugin2686V() override;

    CurveProcessor prCurve;

    static inline constexpr int previewBufferSize = 200;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;
    // Function to load ADPCM file (Global/Voice)
    void loadAdpcmFile(const juce::File& file);
    void unloadAdpcmFile();
    // ADPCM+ はスロットごとに 1 本ずつ読む
    void loadAdpcmPlusFile(int slot, const juce::File& file);
    void unloadAdpcmPlusFile(int slot);
    bool isAdpcmPlusFileLoaded(int slot) const;
    // Function to load Rhythm sample file (Specific Pad)
    void loadRhythmFile(const juce::File& file, int padIndex);
    void unloadRhythmFile(int padIndex);

    juce::File lastSampleDirectory{ juce::File::getSpecialLocation(juce::File::userHomeDirectory) };

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // SETTINGS の GPU を入れたときに、GPU の用意をする (メッセージスレッドから。4.5.0)
    void syncOpzx7Gpu();
    juce::AudioProcessorValueTreeState apvts;

    // --- Metadata ---
    juce::String presetName = PresetValue::MetaData::Initial::name;
    juce::String presetAuthor = PresetValue::MetaData::Initial::author;
    juce::String presetVersion = PresetValue::MetaData::Initial::version;
    juce::String presetComment = PresetValue::MetaData::Initial::comment;
    juce::String presetGenre = PresetValue::MetaData::Initial::genre;
    juce::String presetFilePath = "";
    juce::String presetPluginVersion = Global::Plugin::version;

    OscMode lastActiveSynthMode = OscMode::OPNA;

    // --- File Paths (To restore samples) ---
    juce::String adpcmFilePath;

    // ADPCM+ が読んだ PCM のパス。スロットの数だけ持つ。
    std::array<juce::String, Global::AdpcmPlus::slots> adpcmPlusFilePaths;


    // 変調波形の読み書き。実データは modWaveSlots が持ち、
    // state へは相対パスだけを保存して読み直す。
    void loadWtModWaveFile(const juce::String& code, int slot, const juce::File& file) override;
    void unloadWtModWaveFile(const juce::String& code, int slot) override;
    std::array<juce::String, RhythmPrValue::pads> rhythmFilePaths;

    // 画面へ波形を描くために持っておくサンプル。
    // 音は各ボイスが自分の持ち分で鳴らすので、こちらは表示専用。
    // 読み込んだままのデータなので、音源側の品質劣化は掛かっていない。
    std::vector<float> adpcmPreviewBuffer;
    double adpcmPreviewRate = 44100.0;

    std::array<std::vector<float>, RhythmPrValue::pads> rhythmPreviewBuffers;
    std::array<double, RhythmPrValue::pads> rhythmPreviewRates{};

    std::array<std::vector<float>, Global::AdpcmPlus::slots> adpcmPlusPreviewBuffers;
    std::array<double, Global::AdpcmPlus::slots> adpcmPlusPreviewRates{};

    // ------------------------------------------------------------------
    // 波形プレビューの計算用
    // ------------------------------------------------------------------
    // プレビューは、鳴っている音とは別に、出荷される音源のクラスを
    // そのまま回して計算する。プラグインをもう一つ立てて鳴らす造りには
    // しない。状態の複製もファイルの読み直しも要らないうえ、一覧の
    // 一括生成のように何百件も回す使い方に耐えない。
    //
    // どちらもメッセージスレッドから呼ぶこと。仕立てたボイスを回すのは
    // 別のスレッドでよい。
    SynthParams buildRenderParams();
    void prepareRenderVoice(SynthVoice& voice, double sampleRate);

    // 上の 2 つで、生成波形の計算に使う音源一式を組み立てる (窓口の実装)
    std::unique_ptr<GuiRenderRig> createRenderRig(double sampleRate) override;

    // 生成中の波形の窓 (4.4.0) の音源一式
    std::unique_ptr<GuiStageRig> createStageRig(double sampleRate, StageSwitch::Mask off, bool noModulation, int voices) override;
    // 3D 波形表示 (4.5.0) のウェーブテーブルが読む WT+ の 32 スロット
    const WtPlusWaveSlots* wtPlusWaveSlotsForView() const override { return &wtPlusWaves; }
    const std::vector<float>* adpcmPlusSampleForView(int slot, double& rate) const override { if (slot < 0 || slot >= Global::AdpcmPlus::slots) return nullptr; rate = adpcmPlusPreviewRates[(size_t)slot]; return &adpcmPlusPreviewBuffers[(size_t)slot]; } // 同じく ADPCM+ のスロットの素材

    // --- Preset I/O ---
    void savePreset(const juce::File& file);
    void loadPreset(const juce::File& file);

    // 別のプラグインで書かれたプリセットなら、断って false を返す。
    bool isPresetForThisPlugin(const juce::XmlElement* xmlState, const juce::File& file);
    void initPreset();

    void initParams(const juce::String& code);

    // --- OPZX7 PCM File ---
    std::array<std::vector<float>, Opzx7PrValue::ops> opzx7PcmBuffers;
    std::array<juce::String, Opzx7PrValue::ops> opzx7PcmFilePaths;

    void loadOpzx7PcmFile(int opIndex, const juce::File& file);
    void unloadOpzx7PcmFile(int opIndex);

    // --- OPZX7 Wavetable ---
    std::array<std::vector<float>, Opzx7PrValue::ops> opzx7WtBuffers;
    std::array<juce::String, Opzx7PrValue::ops> opzx7WtFilePaths;

    void loadOpzx7WtFile(int opIndex, const juce::File& file);
    void unloadOpzx7WtFile(int opIndex);

    // --- OPZX7 WT2 ---
    std::array<std::vector<float>, Opzx7PrValue::ops> opzx7Wt2Buffers;
    std::array<juce::String, Opzx7PrValue::ops> opzx7Wt2FilePaths;

    void loadOpzx7Wt2File(int opIndex, const juce::File& file);
    void unloadOpzx7Wt2File(int opIndex);

    // --- WT+ Wave Memory ---
    // 実体は WtPlusWaveSlot (Core/Synth/WtPlusWave.h)。
    // 音源コアはこの配列をポインタで参照するだけで、コピーは持たない。
    WtPlusWaveSlots wtPlusWaves;
    std::array<juce::String, Global::WtPlus::slots> wtPlusWavePaths;

    void loadWtPlusWaveFile(int slot, const juce::File& file);
    void publishWtPlusWaveSlots();
    void unloadWtPlusWaveFile(int slot);

    // 読み込んである波形に、ファイル名のラベル (4.5.0) を付け直す
    void resetWtPlusLabels();
    bool isWtPlusWaveLoaded(int slot) const;

    // --- Preview(Static) ---

    // --- 仮想キーボード ---
    juce::MidiKeyboardState keyboardState;

    // --- Preview ---
    bool previewVisiblity = true; // Editorとの同期用

    // L, Mono, R の3チャンネル分のバッファを用意
    // 余裕を持たせたリングバッファ (ただのfloat配列でOK)
    static inline constexpr int ringBufferSize = 2048;
    float realTimeBufferL[ringBufferSize] = { 0.0f };
    float realTimeBufferMono[ringBufferSize] = { 0.0f };
    float realTimeBufferR[ringBufferSize] = { 0.0f };

    // 現在の書き込み位置だけをスレッドセーフに管理
    std::atomic<int> realTimeWritePos{ 0 };

    // --- Settings Data ---
    // 画面に出す文字列の言語。"ja" か "en" で持つ。
    //
    // 空は「まだ決めていない」を表す。初めて立ち上げたときは設定
    // ファイルが無いのでここが空のままになり、applyLanguage が OS の
    // 言語から見立てる。
    juce::String languageCode;

    // 言語を設定から画面へ映す。設定を読んだ後に呼ぶ。
    void applyLanguage()
    {
        if (languageCode.isEmpty()) languageCode = I18n::toCode(I18n::detect());

        I18n::setCurrent(I18n::fromCode(languageCode));
    }

    int uiScaleIndex = 7; // 高解像度対応(0ベース、初期値: 80%)

    // パラメータファイルを書き出す形。0 = JSON, 1 = YAML。
    // 設定として持ち回るので番号で持つ。
    int fileFormatIndex = 0;

    // 番号を実際の書き出し先へ映す。設定を読んだ後と、画面で
    // 変えたときに呼ぶ。
    void applyFileFormat() const
    {
        Io::setFileFormat(fileFormatIndex == 1 ? Io::FileFormat::yaml : Io::FileFormat::json);
    }
    juce::String wallpaperPath;
    int wallpaperMode = 0; // 0=Stretch, 1=Fill, 2=Fit, 3=Original
    juce::String defaultSampleDir;  // For ADPCM & Rhythm
    juce::String defaultPresetDir; // For Presets
    juce::String defaultFxOrderDir; // For FX Order
    juce::String defaultFxParamDir;
    juce::String defaultCurveParamDir;
    juce::String defaultQualityParamDir;
    juce::String defaultPcmPlayParamDir;
    juce::String defaultToneNoiseParamDir;
    juce::String defaultColorSettingDir;

    // ------------------------------------------------------------------
    // 環境設定の項目
    // ------------------------------------------------------------------
    // 保存と読み込みをこの 1 つの並びから作る。同じ項目を 2 か所に書くと、
    // 片方だけ書き忘れて値が失われる。実際に起きていた。
    template <typename Visitor>
    void visitEnvironment(Visitor& visit)
    {
        visit(SettingsKey::language, languageCode);
        visit(SettingsKey::uiScaleIndex, uiScaleIndex);
        visit(SettingsKey::fileFormat, fileFormatIndex);
        visit(SettingsKey::wallpaperPath, wallpaperPath);
        visit(SettingsKey::wallpaperMode, wallpaperMode);

        visit(SettingsKey::defaultSampleDir, defaultSampleDir);
        visit(SettingsKey::defaultPresetDir, defaultPresetDir);
        visit(SettingsKey::defaultWavetableDir, defaultWavetableDir);
        visit(SettingsKey::defaultFxOrderDir, defaultFxOrderDir);
        visit(SettingsKey::defaultFxParamDir, defaultFxParamDir);
        visit(SettingsKey::defaultChannelParamDir, defaultChannelParamDir);
        visit(SettingsKey::defaultCurveParamDir, defaultCurveParamDir);
        visit(SettingsKey::defaultLfoParamDir, defaultLfoParamDir);
        visit(SettingsKey::defaultAmpEnvParamDir, defaultAmpEnvParamDir);
        visit(SettingsKey::defaultPitchEnvParamDir, defaultPitchEnvParamDir);
        visit(SettingsKey::defaultSsgSwEnvParamDir, defaultSsgSwEnvParamDir);
        visit(SettingsKey::defaultSsgHwEnvParamDir, defaultSsgHwEnvParamDir);
        visit(SettingsKey::defaultDetuneParamDir, defaultDetuneParamDir);
        visit(SettingsKey::defaultUnisonParamDir, defaultUnisonParamDir);
        visit(SettingsKey::defaultMidiParamDir, defaultMidiParamDir);
        visit(SettingsKey::defaultQualityParamDir, defaultQualityParamDir);
        visit(SettingsKey::defaultPcmPlayParamDir, defaultPcmPlayParamDir);
        visit(SettingsKey::defaultToneNoiseParamDir, defaultToneNoiseParamDir);
        visit(SettingsKey::defaultWtModParamDir, defaultWtModParamDir);
        visit(SettingsKey::defaultAlgMatrixParamDir, defaultAlgMatrixParamDir);
        visit(SettingsKey::defaultColorSettingDir, defaultColorSettingDir);

        visit(SettingsKey::showTooltips, showTooltips);
        visit(SettingsKey::simpleView, simpleView);

        // 隠さない区分。項目の並びを変えても迷子にならないよう名前で持つ。
        for (int i = 0; i < SimpleView::Size; ++i) {
            visit(juce::String(SimpleView::items()[(size_t)i].key), simpleViewShow[(size_t)i]);
        }
        visit(SettingsKey::toggleAlign, toggleAlign);
        visit(SettingsKey::relativePathRoot, relativePathRoot);
        visit(SettingsKey::useHeadroom, useHeadroom);
        visit(SettingsKey::headroomGain, headroomGain);
        visit(SettingsKey::liveDetune, liveDetune);
        visit(SettingsKey::voiceThreadsUse, voiceThreadsSetting.use);
        visit(SettingsKey::voiceThreadsCount, voiceThreadsSetting.count);
        visit(SettingsKey::fmN88Display, fmN88Display);
        visit(SettingsKey::fmHwValues, fmHwValues);
        opzx7Load.visit(visit);
        visit(SettingsKey::tapLiveGraph, tapLiveGraph);
        visit(SettingsKey::tapLiveFps, tapLiveFps);
        visit(SettingsKey::paramEnvLiveGraph, paramEnvLiveGraph);
        visit(SettingsKey::paramEnvLiveFps, paramEnvLiveFps);
        visit(SettingsKey::envLiveGraph, envLiveGraph);
        visit(SettingsKey::envLiveFps, envLiveFps);
        visit(SettingsKey::levelMeterShow, levelMeterShow);
        visit(SettingsKey::levelMeterFps, levelMeterFps);
        visit(SettingsKey::levelMeterStyle, levelMeterStyle);
        visit(SettingsKey::levelMeterBands, levelMeterBands);
        visit(SettingsKey::levelMeterPeakHold, levelMeterPeakHold);
        visit(SettingsKey::scopeZoom, scopeZoom);
        visit(SettingsKey::stageBpm, stageBpm);
        visit(SettingsKey::stageFollowDaw, stageFollowDaw);
        visit(SettingsKey::stageBars, stageBars);
        visit(SettingsKey::stageIntervalDiv, stageIntervalDiv);
        visit(SettingsKey::stageIntervalTriplet, stageIntervalTriplet);
        visit(SettingsKey::stageIntervalDotted, stageIntervalDotted);
        visit(SettingsKey::stageLengthDiv, stageLengthDiv);
        visit(SettingsKey::stageLengthTriplet, stageLengthTriplet);
        visit(SettingsKey::stageLengthDotted, stageLengthDotted);
        visit(SettingsKey::stageMidiNote, stageMidiNote);
        visit(SettingsKey::stageCycles, stageCycles);
        visit(SettingsKey::stageFps, stageFps);
        visit(SettingsKey::stageLoop, stageLoop);
        visit(SettingsKey::stageReleaseTail, stageReleaseTail);
        visit(SettingsKey::stageBeatDiv, stageBeatDiv);
        visit(SettingsKey::stageBeatCount, stageBeatCount);
        visit(SettingsKey::stageAutoGenerate, stageAutoGenerate);
        visit(SettingsKey::stageAutoInterval, stageAutoInterval);
        visit(SettingsKey::stageAlwaysOnTop, stageAlwaysOnTop);
        visit(SettingsKey::stageAutoPlay, stageAutoPlay);
        visit(SettingsKey::stageWallpaperPath, stageWallpaperPath);
        visit(SettingsKey::stageWallpaperMode, stageWallpaperMode);
        visit(SettingsKey::wave3dWallpaperPath, wave3dWallpaperPath);
        visit(SettingsKey::wave3dWallpaperMode, wave3dWallpaperMode);
        visit(SettingsKey::wave3dZoom, wave3dZoom);
        visit(SettingsKey::wave3dPeakValues, wave3dPeakValues);
        visit(SettingsKey::stageDrawStyle, stageDrawStyle);
        visit(SettingsKey::browserBpm, browserBpm);
        visit(SettingsKey::browserFollowDaw, browserFollowDaw);
        visit(SettingsKey::browserBars, browserBars);
        visit(SettingsKey::browserIntervalDiv, browserIntervalDiv);
        visit(SettingsKey::browserIntervalTriplet, browserIntervalTriplet);
        visit(SettingsKey::browserIntervalDotted, browserIntervalDotted);
        visit(SettingsKey::browserLengthDiv, browserLengthDiv);
        visit(SettingsKey::browserLengthTriplet, browserLengthTriplet);
        visit(SettingsKey::browserLengthDotted, browserLengthDotted);
        visit(SettingsKey::browserMidiNote, browserMidiNote);
        visit(SettingsKey::browserCycles, browserCycles);
        visit(SettingsKey::browserZoom, browserZoom);
        visit(SettingsKey::browserFps, browserFps);
        visit(SettingsKey::browserDrawStyle, browserDrawStyle);
        visit(SettingsKey::browserRowHeight, browserRowHeight);
        visit(SettingsKey::browserAutoGenerate, browserAutoGenerate);
        visit(SettingsKey::showVirtualKeyboard, showVirtualKeyboard);

        // 非表示にした枠 (4.5.0)。タブごとに 1 項目
        for (const auto& foldKey : GuiGroupFoldKey::all()) {
            visit(GuiGroupFoldKey::hiddenSettingsKey(foldKey), hiddenGroups[foldKey]);
        }
    }
    bool showTooltips = true; // For show Parameter Range Tooltop

    // 簡易表示モード。区分の一部を隠して画面を短くする。表示だけの話で、
    // 音には影響しない。
    bool simpleView = false;

    // 簡易表示モードでも隠さない区分。既定はどれも隠す。
    std::array<bool, SimpleView::Size> simpleViewShow{};

    // 隠す対象の区分を、いま出すかどうか
    bool isSimpleShown(SimpleView::Cat cat) const {
        return SimpleView::isShown(simpleView, simpleViewShow, cat);
    }

    bool useHeadroom = true; // ヘッドルーム適応
    float headroomGain = 0.25; // ヘッドルーム圧縮値

    // MUL/DET・FIX を鳴らしている最中にも反映するか。切っていれば、
    // 押したときの値のまま鳴らす (3.6.1 までと同じ)。
    bool liveDetune = SettingsValue::Initial::liveDetune;

    // 声を CPU スレッドで分けて鳴らす (4.5.0)。既定は切 (これまでと同じく 1 スレッド)
    VoiceThreadsSetting voiceThreadsSetting;

    // voiceThreadsSetting を働き手のスレッドへ映す。メッセージスレッドから呼ぶ
    void syncVoiceThreads();

    // FM のレート (RR 0・1 と実効レート 60 以上) と DT / DT1 を実機の値にするか (4.5.0)。
    // 切っていれば 4.4.1 までと同じ値で鳴らす。
    bool fmHwValues = SettingsValue::Initial::fmHwValues;
    // OPZX7 の処理の重さを抑える設定 (4.5.0)。既定は全部使う・軽量モードは切
    Opzx7CpuLoad opzx7Load;

    // OPZX7 を GPU で鳴らす (4.5.0)。opzx7Load.gpu を入れ、NVIDIA の RTX があるときだけ働く
    Opzx7Gpu::Engine m_opzx7Gpu;
    bool showVirtualKeyboard = true; // 仮想キーボードの表示フラグ（デフォルトON）

    bool saveEnvironment(const juce::File& file);
    // プラグインが使うフォルダ。ドキュメントの下に 1 つ作り、
    // 既定の保存先はすべてこの中にする。
    juce::File getPluginDirectory() const override
    {
        auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
            .getChildFile(Io::Folder::asset);

        if (!dir.exists()) dir.createDirectory();

        return dir;
    }

    // 起動時に読む設定ファイル。JSON と YAML のどちらで保存されていても
    // 拾えるよう、あるほうを返す。両方あれば新しいほう。どちらも無ければ
    // 今の形で作る名前を返す。
    juce::File getStartupSettingsFile() const
    {
        return Io::resolveFile(getPluginDirectory(), SettingsValue::File::Name::initial);
    }

    // 標準設定を書き出す先。今の形の名前になる。
    juce::File getStartupSettingsFileToWrite() const
    {
        return Io::fileToWrite(getPluginDirectory(), SettingsValue::File::Name::initial);
    }

    bool loadEnvironment(const juce::File& file, bool tellIfLegacy = true); 

    void panic();

    juce::String makePathRelative(const juce::File& targetFile); // 相対ディレクトリへ変換
    juce::File resolvePath(const juce::String& pathStr); // 相対ディレクトリからの展開
    juce::String makeWtPathRelative(const juce::File& targetFile); // 相対ディレクトリへ変換
    juce::File resolveWtPath(const juce::String& pathStr); // 相対ディレクトリからの展開
    juce::String makeFxOrderPathRelative(const juce::File& targetFile); // 相対ディレクトリへ変換
    juce::File resolveFxOrderPath(const juce::String& pathStr); // 相対ディレクトリからの展開

    juce::String getDefaultPresetDir();
    static juce::String sanitizeString(const juce::String& input, int length);
    CurveCore* getCurveCore();

    void bakeCurves();
    void bakeCurvesPrim(int positionIndex, int targetIndex, int paramIndex);
    void resetMidiSettings();
    std::vector<int> getFxOrder();
    void updateFxOrder(std::vector<int> newOrder);
    bool isPlaying();
    bool isMidiProcessing();

    // いま鳴っているボイスの数。ポリフォニックの上限が効いているかを
    // テストで確かめるために使う。
    int getActiveVoiceCount() const
    {
        int count = 0;

        for (int i = 0; i < m_synth.getNumVoices(); ++i) {
            if (m_synth.getVoice(i)->isVoiceActive()) ++count;
        }

        return count;
    }
    OscMode getCurrentMode();
public:
    // =========================================================================
    // OPZX7S アルゴリズムマトリックス用インターフェース
    // =========================================================================
    void setOpzx7AlgMode(int mode);
    int getOpzx7AlgMode() const;

    void setOpzx7AlgMatrix(const FmAlgState& state);

    // 画面から読むほう。メッセージスレッド専用。
    FmAlgState getOpzx7AlgMatrix() const;

    // processBlock から読むほう。錠を取らないので待たされない。
    const FmAlgState& getOpzx7AlgMatrixForAudio();

    // プリセットロード時などにAPVTSからキャッシュを復元するための関数
    void updateAlgMatrixCacheFromState();
private:
    // 出来上がった中身をオーディオスレッドへ渡す。
    void publishAlgMatrix();

    // オーディオスレッドから安全に読み取るためのキャッシュ
    std::atomic<int> m_opzx7AlgMode{ 0 };

    // 正本。触るのはメッセージスレッドだけ (画面の操作と、状態の読み込み)。
    FmAlgState m_opzx7AlgMatrixState;

    // オーディオスレッドへの受け渡し。枠を 3 枚回す。
    //
    // 以前は juce::CriticalSection を processBlock の中で取っていた。
    // 画面側が同じ錠を持っている間に OS が画面スレッドを止めると、
    // オーディオが解放待ちで止まる (優先度の逆転)。数ミリ秒でも音が途切れる。
    //
    // 書き手は書き枠へ書いてから ready と入れ替え、読み手は読み枠を
    // ready と入れ替える。枠は 3 枚あるので、書き手と読み手が同じ枠に
    // 触ることがない。待ちも確保も無い。
    std::array<FmAlgState, 3> m_algMatrixSlots;
    std::atomic<int> m_algMatrixReady{ 0 };       // 出来上がっている枠
    std::atomic<bool> m_algMatrixDirty{ false };  // 新しい枠があるか
    int m_algMatrixWriteSlot = 1;                 // 書き手だけが触る
    int m_algMatrixReadSlot = 2;                  // 読み手だけが触る
private:
    // PCM の音色モードの表を先に作っておく (4.5.0)。素材より先に止まるよう、持ち物の最後に置く
    PcmTonePrebuild m_tonePrebuild;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioPlugin2686V)
};
