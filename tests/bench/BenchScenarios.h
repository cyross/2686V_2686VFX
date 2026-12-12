// SynthBench で測る場面 (OPZX7)
//
// 機能の場面は、どれも「10 音・ユニゾン 1」の上で 1 つだけ入れて、base 10 notes と比べる。
// どの場面もポリ (MONO_MODE 切) で測る。既定のモノのままだと和音が 1 音になる。
#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "Core/Processor/PluginProcessor.h"

namespace Bench
{
	struct Setting
	{
		juce::String id;
		float value;
	};

	struct Scenario
	{
		juce::String name;
		int notes = 1;
		std::vector<Setting> settings;

		// パラメーターでは届かないもの (アルゴリズムマトリックス) を決める
		std::function<void(AudioPlugin2686V&)> setup;
	};

	constexpr int ops = 8;

	// 全オペレーターの同じパラメーター
	inline std::vector<Setting> allOps(std::initializer_list<Setting> each)
	{
		std::vector<Setting> out;

		for (int op = 0; op < ops; ++op)
			for (const auto& s : each) out.push_back({ "OPZX7_OP" + juce::String(op) + s.id, s.value });

		return out;
	}

	inline std::vector<Setting> join(std::vector<Setting> a, const std::vector<Setting>& b)
	{
		a.insert(a.end(), b.begin(), b.end());

		return a;
	}

	inline std::vector<Setting> globalLfo() { return { { "OPZX7_LFO_AM", 1 }, { "OPZX7_LFO_PM", 1 }, { "OPZX7_LFO_AMD", 0.5f }, { "OPZX7_LFO_PMD", 0.5f }, { "OPZX7_LFO_AMS", 0.5f }, { "OPZX7_LFO_PMS", 0.5f } }; }
	inline std::vector<Setting> opLfo() { return allOps({ { "_LFO_AM", 1 }, { "_LFO_PM", 1 }, { "_LFO_AMD", 0.5f }, { "_LFO_PMD", 0.5f }, { "_LFO_AMS", 0.5f }, { "_LFO_PMS", 0.5f } }); }
	inline std::vector<Setting> opSsgHwEnv() { return allOps({ { "_SSGHWENV_ENABLE", 1 }, { "_SSGHWPENV_ENABLE", 1 } }); }
	inline std::vector<Setting> opWtMod() { return allOps({ { "_MOD_ENABLE", 1 }, { "_AMPMOD_ENABLE", 1 } }); }
	inline std::vector<Setting> opSsgSwEnv() { return allOps({ { "_SSGSW256_ENABLE", 1 }, { "_SSGSWP256_ENABLE", 1 } }); }
	inline std::vector<Setting> opParamEnv() { return allOps({ { "_PRMENV_ENABLE", 1 } }); }
	inline std::vector<Setting> opTapParam() { return allOps({ { "_TAPPARAM_ENABLE", 1 } }); }
	inline std::vector<Setting> pitchEnvOff() { return allOps({ { "_PITCH_ENABLE", 0 } }); }

	// PITCH ENV で音程を動かす。アタック・ディケイ・サステイン・リリースを、測る 80 ブロックのうちに一通り通る
	inline std::vector<Setting> pitchEnvMoving()
	{
		return allOps({ { "_PITCH_STL", 1200 }, { "_PITCH_ATL", -600 }, { "_PITCH_SSL", 300 }, { "_PITCH_RLL", -1200 },
			{ "_PITCH_AR", 0.05f }, { "_PITCH_DR", 0.1f }, { "_PITCH_RR", 0.2f } });
	}

	inline std::vector<Setting> channelMods()
	{
		return { { "OPZX7_PRMENV_ENABLE", 1 }, { "OPZX7_TAPPARAM_ENABLE", 1 }, { "OPZX7_TAPAMP_ENABLE", 1 }, { "OPZX7_TAPPITCH_ENABLE", 1 },
			{ "OPZX7_SSGHWENV_ENABLE", 1 }, { "OPZX7_SSGHWPENV_ENABLE", 1 }, { "OPZX7_MOD_ENABLE", 1 }, { "OPZX7_AMPMOD_ENABLE", 1 } };
	}

	inline std::vector<Setting> everything()
	{
		auto s = join(globalLfo(), opLfo());

		for (const auto& more : { opSsgHwEnv(), opWtMod(), opSsgSwEnv(), opParamEnv(), opTapParam(), channelMods() }) s = join(s, more);

		return s;
	}

	// マトリックス。carriers 個のキャリアを置き、ほかはどこへもつながない
	inline std::function<void(AudioPlugin2686V&)> matrix(int carriers)
	{
		return [carriers](AudioPlugin2686V& p) {
			FmAlgState state;

			for (int i = 0; i < carriers; ++i) state.isCarrier[(size_t)i] = true;

			p.setOpzx7AlgMode(1);
			p.setOpzx7AlgMatrix(state);
		};
	}

	// マトリックス。OP1 → OP2 (キャリア)、OP3 → OP2 のフィードバック、OP4 は自分へのフィードバックだけで、
	// どこへもつながない。届く OP・届かない OP・フィードバックだけでつながる OP が混ざる
	inline std::function<void(AudioPlugin2686V&)> matrixChain()
	{
		return [](AudioPlugin2686V& p) {
			FmAlgState state;

			state.isCarrier[1] = true;
			state.mod[0][1] = true;
			state.fbMod[2][1] = true;
			state.fbMod[3][3] = true;

			p.setOpzx7AlgMode(1);
			p.setOpzx7AlgMatrix(state);
		};
	}

	// SETTINGS の軽量モード (4.5.0)。上限は既定のまま
	inline std::function<void(AudioPlugin2686V&)> lightMode()
	{
		return [](AudioPlugin2686V& p) { p.opzx7Load.light = true; };
	}

	// SETTINGS の機能のオン・オフ (4.5.0)。ユニゾン以外を切る
	inline std::function<void(AudioPlugin2686V&)> featuresOff()
	{
		return [](AudioPlugin2686V& p) {
			p.opzx7Load.envelopes = false;
			p.opzx7Load.sequencers = false;
			p.opzx7Load.modulators = false;
			p.opzx7Load.lfo = false;
		};
	}

	inline std::vector<Scenario> scenarios()
	{
		const std::vector<Setting> uni2{ { "OPZX7_UNI_VOICES", 2 } };
		const std::vector<Setting> uni4{ { "OPZX7_UNI_VOICES", 4 } };
		const std::vector<Setting> uni8{ { "OPZX7_UNI_VOICES", 8 } };

		return {
			// ---- 規模 (既定の音色。RATE は既定の 55.5k) ----
			{ "scale 10 notes, MONO (default)", 10, { { "MONO_MODE", 1 } } },
			{ "scale 1 note", 1, {} },
			{ "scale 4 notes", 4, {} },
			{ "base 10 notes", 10, {} },
			{ "scale 10 notes x uni 2", 10, uni2 },
			{ "scale 10 notes x uni 4", 10, uni4 },
			{ "scale 10 notes x uni 8", 10, uni8 },

			// ---- 内部レート (10 音) ----
			{ "rate 96k", 10, { { "OPZX7_RATE", 1 } } },
			{ "rate 55.5k (default)", 10, { { "OPZX7_RATE", 2 } } },
			{ "rate 44.1k", 10, { { "OPZX7_RATE", 5 } } },
			{ "rate 22.05k", 10, { { "OPZX7_RATE", 8 } } },

			// ---- 機能を 1 つずつ (10 音) ----
			{ "feat op PITCH ENV off (default on)", 10, pitchEnvOff() },
			{ "feat global LFO", 10, globalLfo() },
			{ "feat op LFO x8", 10, opLfo() },
			{ "feat op SSG HW ENV+PENV x8", 10, opSsgHwEnv() },
			{ "feat op WT MOD+AMP MOD x8", 10, opWtMod() },
			{ "feat op SSG SW ENV+PENV x8", 10, opSsgSwEnv() },
			{ "feat op PARAM ENV x8", 10, opParamEnv() },
			{ "feat op TAP PARAM SEQ x8", 10, opTapParam() },
			{ "feat channel ENV/SEQ/MOD", 10, channelMods() },
			{ "feat ALG ENV", 10, { { "OPZX7_ALGENV_ENABLE", 1 } } },
			{ "feat everything", 10, everything() },

			// ---- マトリックス (10 音)。出力へ届かない OP も回しているか ----
			{ "matrix 8 carriers", 10, {}, matrix(8) },
			{ "matrix 1 carrier, 7 unreachable", 10, {}, matrix(1) },
			{ "mask OP2-8 (still computed?)", 10, { { "OPZX7_OP1_MASK", 1 }, { "OPZX7_OP2_MASK", 1 }, { "OPZX7_OP3_MASK", 1 }, { "OPZX7_OP4_MASK", 1 }, { "OPZX7_OP5_MASK", 1 }, { "OPZX7_OP6_MASK", 1 }, { "OPZX7_OP7_MASK", 1 } }, matrix(8) },

			{ "matrix chain + fb, 5 unreachable", 10, {}, matrixChain() },
			{ "matrix chain + fb + op LFO", 10, opLfo(), matrixChain() },
			{ "matrix chain + fb, mask OP1", 10, { { "OPZX7_OP0_MASK", 1 } }, matrixChain() },
			{ "matrix 1 carrier + everything", 10, everything(), matrix(1) },

			// ---- いちばん重い組み合わせ ----
			{ "worst 10 x uni 8 x 96k x everything", 10, join(join(uni8, { { "OPZX7_RATE", 1 } }), everything()) },

			// ---- SETTINGS の処理の重さ (4.5.0) ----
			{ "load: everything, features off", 10, everything(), featuresOff() },
			{ "load: everything, light mode", 10, everything(), lightMode() },
			{ "load: worst, features off", 10, join(join(uni8, { { "OPZX7_RATE", 1 } }), everything()), featuresOff() },
			{ "load: worst, light mode", 10, join(join(uni8, { { "OPZX7_RATE", 1 } }), everything()), lightMode() },

			// ---- GPU で鳴らせる音色 (4.5.0)。PITCH ENV を切ると GPU へ回せる。--gpu と --paced で比べる ----
			{ "gpu: 10 notes, PITCH ENV off", 10, pitchEnvOff() },
			{ "gpu: 10 x uni 8, PITCH ENV off", 10, join(uni8, pitchEnvOff()) },
			{ "gpu: 10 x uni 8 x 96k, PITCH ENV off", 10, join(join(uni8, { { "OPZX7_RATE", 1 } }), pitchEnvOff()) },

			// PITCH ENV も GPU で鳴らす (4.5.0)。既定の音色と、音程を動かすもの
			{ "gpu: 10 notes (default, PITCH ENV on)", 10, {} },
			{ "gpu: 10 notes, PITCH ENV moving", 10, pitchEnvMoving() },
			{ "gpu: 10 notes, PITCH ENV keep + endl", 10, join(pitchEnvMoving(), allOps({ { "_PITCH_KEEP", 1 }, { "_PITCH_ENDL_EN", 1 }, { "_PITCH_ENDL", 700 } })) },
			{ "gpu: 10 x uni 8, PITCH ENV moving", 10, join(uni8, pitchEnvMoving()) },
		};
	}
}
