// OP24 の処理の重さを抑える設定 (SETTINGS, 4.5.0)
//
// パッチには入れず、プラグインごとの設定に持つ。マシンの重さに合わせるもので、
// 同じパッチを別の PC で開けば、その PC の設定で鳴る。
//
// 既定は「全部使う・軽量モードは切」で、これまでと同じに鳴る。
// 切った機能は、パッチの値にかかわらず鳴らさない (音源へ渡す値の入り切りを倒す)。
//
// OP24 だけのものなので、OP24 のディレクトリに置く。
// tools/gen_plugin.py が OP24 を持たないプラグインを作るとき、この型を使う行はまとめて消える。
#pragma once

#include <algorithm>
#include <array>

#include "Shared/Core/Const/ConstGlobal.h"

struct Op24CpuLoad
{
	// 使う機能。切ると、そのまとまりはオペレーター・チャンネルを問わず鳴らさない
	// AMP ENV 以外のエンベロープ (PITCH ENV・SSG SW ENV・SSG SW PITCH ENV・SSG HW ENV・
	// SSG HW PITCH ENV・PARAM ENV[256]・ALG ENV・TL ENV)
	bool envelopes = true;

	// TAP AMP / PITCH / PARAM SEQUENCER
	bool sequencers = true;

	// WT MOD・WT AMP MOD
	bool modulators = true;

	// LFO (チャンネル・オペレーター)
	bool lfo = true;

	// ユニゾン (切ると 1 声)
	bool unison = true;

	// 軽量モード。入れると、上の機能のうちユニゾン以外を切り、
	// ユニゾンの数・同時発音数・内部レートを下の上限までに抑える
	bool light = false;
	int lightUnison = 2;
	int lightPolyphony = 6;
	int lightRate = 5;

	// GPU を使う (NVIDIA の RTX があるときだけ効く)。入れると、GPU で鳴らせる声を GPU で鳴らし、
	// 出力が 1 ブロックぶん遅れる。既定は切 (これまでと同じく CPU だけで鳴らし、遅れもない)
	bool gpu = false;

	// CPU スレッド数 (4.5.0)。声を、オーディオスレッドを含めてこの数のスレッドで分けて鳴らす。
	// 既定の 1 はこれまでと同じ (オーディオスレッドだけで鳴らす)。このマシンの論理プロセッサーの数までに抑える
	int threads = 1;

	// 軽量モードで選べる上限
	static inline constexpr std::array<int, 4> unisonChoices{ 1, 2, 4, 8 };
	static inline constexpr std::array<int, 5> polyphonyChoices{ 2, 4, 6, 8, 10 };

	// 内部レート (RATE の番号。小さいほど高い)。1: 96k、2: 55.5k、4: 48k、5: 44.1k、7: 32k、8: 22.05k
	static inline constexpr std::array<int, 5> rateChoices{ 2, 4, 5, 7, 8 };

	// CPU スレッド数の上限 (このマシンの論理プロセッサーの数が少なければ、そこまで)
	static inline constexpr int threadsMax = 32;

	bool useEnvelopes() const { return envelopes && !light; }
	bool useSequencers() const { return sequencers && !light; }
	bool useModulators() const { return modulators && !light; }
	bool useLfo() const { return lfo && !light; }

	// GPU を使うか。GPU が無いマシンでは入っていても使わない (呼ぶ側が GpuCl::status() と合わせて見る)
	bool useGpu() const { return gpu; }

	// ユニゾンの数の上限
	int unisonMax() const
	{
		if (!unison) return 1;

		return light ? std::clamp(lightUnison, 1, Global::unisonVoices) : Global::unisonVoices;
	}

	// 同時発音数の上限
	int polyphonyMax() const { return light ? std::clamp(lightPolyphony, 1, Global::voices) : Global::voices; }

	// 内部レートの番号の下限 (これより高いレートは使わない)。0 は抑えない
	int rateIndexMin() const { return light ? lightRate : 0; }

	// 環境設定のファイルへ読み書きする。visit(キー, 値) を項目ごとに呼ぶ
	template <class Visit>
	void visit(Visit& v)
	{
		v("opzx7LoadEnvelopes", envelopes);
		v("opzx7LoadSequencers", sequencers);
		v("opzx7LoadModulators", modulators);
		v("opzx7LoadLfo", lfo);
		v("opzx7LoadUnison", unison);
		v("opzx7LoadLight", light);
		v("opzx7LoadLightUnison", lightUnison);
		v("opzx7LoadLightPolyphony", lightPolyphony);
		v("opzx7LoadLightRate", lightRate);
		v("opzx7LoadGpu", gpu);
		v("op24LoadThreads", threads);
	}

	// 読み込んだ値が選べるものでなければ、既定へ戻す
	// hardwareThreads はこのマシンの論理プロセッサーの数
	void clamp(int hardwareThreads)
	{
		const Op24CpuLoad initial;

		auto pick = [](int v, const auto& choices, int fallback) {
			for (int c : choices) if (c == v) return v;
			return fallback;
		};

		lightUnison = pick(lightUnison, unisonChoices, initial.lightUnison);
		lightPolyphony = pick(lightPolyphony, polyphonyChoices, initial.lightPolyphony);
		lightRate = pick(lightRate, rateChoices, initial.lightRate);
		threads = std::clamp(threads, 1, std::clamp(hardwareThreads, 1, threadsMax));
	}
};
