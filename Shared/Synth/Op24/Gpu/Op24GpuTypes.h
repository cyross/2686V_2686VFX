// OP24 を GPU で鳴らすときに CPU と GPU でやりとりする形 (4.5.0)
//
// 同じ並びを Op24GpuKernel.h の OpenCL C にも書いてある。片方を変えたら必ずもう片方も変えること。
// double を先に置き、残りは 4 バイトの値だけにして、どちらの側でも詰め方が同じになるようにしてある。
#pragma once

#include <cstdint>

#include "Shared/Core/Fm/FmOpStereo.h"

namespace Op24Gpu
{
	inline constexpr int ops = 24; // Op24PrValue::ops と同じ (4.5.0 で 8 から 24 へ)

	// 1 ブロックのうちに、1 つの声が持てる区切りと値の組の数
	inline constexpr int maxSegments = 16;
	inline constexpr int maxParamSets = 4;

	// 区切りの頭で起こすこと
	inline constexpr std::int32_t flagStart = 1;    // 押した。頭の状態 (Init) から始める
	inline constexpr std::int32_t flagRelease = 2;  // 離した

	// オペレーター 1 つの値 (ブロックごとに CPU の音源から写す)
	struct OpParams
	{
		double phaseDelta;
		float targetLevel;
		float attackInc;
		float decayDec;
		float sustainRateDec;
		float releaseDec;
		float currentReleaseDec;
		float releaseTimeInc;
		float sustain;
		float al;
		float fbScale;
		float pcmSpeed;
		float ampConst;      // 切ってある WT AMP MOD・SSG HW ENV が返す倍率をまとめたもの
		std::int32_t wave;
		std::int32_t flags;  // opFlag*

		// PITCH ENV (PitchAdsrEnv から写す)。単位はセント、速さは 1 サンプルに進む割合
		float pitchAttackDelta;
		float pitchDecayDelta;
		float pitchReleaseDelta;
		float pitchStl;
		float pitchAtl;
		float pitchSsl;
		float pitchRll;
		float pitchEnd;      // リリースを走り終えたあとに保つセント (ENDL か RLL)
	};

	inline constexpr std::int32_t opFlagBypass = 1;
	inline constexpr std::int32_t opFlagAlEnable = 2;
	inline constexpr std::int32_t opFlagZeroDecay = 4;
	inline constexpr std::int32_t opFlagKor = 8;
	inline constexpr std::int32_t opFlagXof = 16;
	inline constexpr std::int32_t opFlagCurvePath = 32;  // カーブの音源が付いている (カーブそのものは切) ときの進め方
	inline constexpr std::int32_t opFlagRun = 64;
	inline constexpr std::int32_t opFlagMask = 128;
	inline constexpr std::int32_t opFlagCurveLinear = 256;  // カーブが入っていて、AMP ENV の 4 つがどれも線形
	inline constexpr std::int32_t opFlagPitch = 512;              // PITCH ENV を使う (入っていてバイパスでない)
	inline constexpr std::int32_t opFlagPitchKeep = 1024;         // PITCH ENV の KEEP
	inline constexpr std::int32_t opFlagPitchDrZero = 2048;       // PITCH ENV の DR が 0 (ATL を保つ)
	inline constexpr std::int32_t opFlagPitchCurveLinear = 4096;  // カーブが入っていて、PITCH ENV の 3 つがどれも線形

	// 声 1 つの値の組
	struct VoiceParams
	{
		OpParams op[ops];
		double stepSize;          // 内部レート / ホストのレート

		// 変調。dest ごとに、使う変調元 (src) だけを前から詰めたもの (src の小さい順)。
		// ふつうの変調は、同じ 1 点のうちに先に作られる src (src < dest で鳴らすもの) だけを入れる
		float modAmt[ops][ops];   // [dest][k]
		float fbAmt[ops][ops];    // [dest][k]
		float outLevel[ops];
		std::uint8_t modSrc[ops][ops];
		std::uint8_t fbSrc[ops][ops];
		std::int32_t modCount[ops];
		std::int32_t fbCount[ops];

		// 段。同じ段のオペレーターは GPU でいっしょに作る。-1 は鳴らさない (opFlagRun が無い)
		std::int32_t stage[ops];
		std::int32_t stageCount;
		std::int32_t pad;
		float level;
		float quantSteps;
		float panL;
		float panR;
		float gainComp;           // ユニゾンの音量補正
		float coreAmp;            // チャンネルの、切ってある WT AMP MOD・SSG HW ENV が返す倍率
		std::int32_t interpMode;
		float tapGain;            // TAP AMP SEQUENCER の倍率

		// オペレーター単位のステレオ化 (FmOpStereo から写す)
		float opGainL[ops];
		float opGainR[ops];
		float opLpfCoef[ops];     // 1.0 は素通し
		float opWide[ops];        // 広がり。負は切
		std::int32_t opStereo;    // 0: 切
		std::int32_t stereoPad;
	};

	// 声 1 つの、鳴らしながら変わる状態 (GPU が持ち続ける。押したときだけ CPU から渡す)
	struct VoiceState
	{
		double phase[ops];
		double rateAcc;
		float level[ops];
		float progress[ops];
		float attackStart[ops];
		float releaseStart[ops];
		float fb1[ops];
		float fb2[ops];
		float pitchProgress[ops];
		float pitchCents[ops];
		float pitchReleaseStart[ops];
		float interp[4];
		float interpR[4];             // OP STEREO の右。切のあいだは interp と同じ
		float opLpf[ops];             // OP STEREO の、高域を削るフィルターの状態
		float opWideState[ops][FmOpWide::stateSize]; // OP STEREO の、位相をずらすフィルターの状態
		float lastSample;
		float prevSample;
		std::int32_t envState[ops];  // 0: Idle 1: Attack 2: Decay 3: Sustain 4: Release
		std::int32_t pitchState[ops];  // PITCH ENV。並びは envState と同じ
		std::int32_t alive;
		std::int32_t pad;
	};

	// ブロックの中の 1 区切り
	struct Segment
	{
		std::int32_t start;
		std::int32_t count;
		std::int32_t flags;
		std::int32_t paramSet;   // 値の組の番号
		float bend;              // ピッチベンドの倍率
		std::int32_t initIndex;  // flagStart のときに使う、押したときの状態の番号
	};

	static_assert(sizeof(OpParams) % 8 == 0);
	static_assert(sizeof(VoiceParams) % 8 == 0);
	static_assert(sizeof(VoiceState) % 8 == 0);
	static_assert(FmOpWide::stateSize == 21); // カーネルの WIDE_STATE
}
