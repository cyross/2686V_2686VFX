#pragma once

#include <JuceHeader.h>

#include "../Const/ConstGlobal.h"

namespace CPV
{
	inline constexpr float boolThread = 0.5f; // 0.5以上をON、未満をOFFとみなす閾値
	inline constexpr float rateMin = 0.001f;
	inline constexpr float rateMax = Global::RateMaxSeconds::real;
	inline constexpr float levelMin = 0.0;
	inline constexpr float levelMax = 10.0f;
	inline constexpr float levelIni = 1.0f;
	inline constexpr int pitchLevelMin = -4800;
	inline constexpr int pitchLevelMax = 4800;
	inline constexpr int pitchLevelIni = 0;

	// JUCE の AudioParameterFloat は範囲だけを渡すと刻みを 0.01 に決めてしまう
	// (juce_AudioParameterFloat.cpp の { minValue, maxValue, 0.01f })。
	// 実機由来の値は 1 フレーム = 0.0167 秒、SSG のレベル 1/15 = 0.0667 のように
	// 0.01 では表せないものが多く、読み込んだ値がその場でずれていた。
	// 実数パラメータはすべてこの刻みで作る。書き出しの桁数
	// (Global::floatDecimalPlaces = 6) より粗いので、保存した値は往復しても動かない。
	inline constexpr float floatInterval = 0.0001f;
	inline constexpr int floatTextDecimals = 4; // floatInterval の桁数

	// 実際にパラメータを組むのは ProcessorFloat.h の makeFloat。
	// このファイルはテストの JuceHeader 差し替えを通るため、
	// 本物の JUCE を要るものは置けない。

	namespace Midi
	{
		namespace MonoMode
		{
			inline constexpr bool initial = true;
		}

		namespace UseVelocity
		{
			inline constexpr bool initial = true;
		}

		namespace PitchResetOnLegato
		{
			inline constexpr bool initial = true;
		}

		namespace FixedVelocity
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}
	}

	// 再生速度。ノートによる速さの変化へ掛ける。
	//
	// 0 まで落とすと止まってしまい、戻す手が無くなるので、下限は
	// 止まる手前で止めてある。
	// キーを押してから鳴り始めるまでの間 (秒)。
	// 待っている間は位相も包絡も進めない。
	// CPV::Delay の目印
	namespace Delay
	{
		inline constexpr float min = 0.0f;
		inline constexpr float max = 60.0f;
		inline constexpr float initial = 0.0f;
	}

	// CPV::Speed の目印
	namespace Speed
	{
		inline constexpr float min = 0.0001f;
		inline constexpr float max = 100.0f;
		inline constexpr float initial = 1.0f;
	}

	namespace Level
	{
		inline constexpr float min = CPV::levelMin;
		inline constexpr float max = CPV::levelMax;
		inline constexpr float initial = CPV::levelIni;
	}

	namespace Vol
	{
		inline constexpr float min = CPV::levelMin;
		inline constexpr float max = CPV::levelMax;
		inline constexpr float initial = CPV::levelIni;
	}

	namespace Note
	{
		inline constexpr int min = 0; // 最小値
		inline constexpr int max = 127; // 最大値
		inline constexpr int initial = 60; // 初期値
	}

	namespace OneShot
	{
		inline constexpr float initial = true; // 初期値
	}

	namespace Loop
	{
		inline constexpr float initial = true;
	}

	namespace SsgWaveForm
	{
		inline constexpr int min = 0; // 最小値
		inline constexpr int max = 1; // 最大値
		inline constexpr int initial = 0; // 最大値
	}

	namespace Tn
	{
		namespace Tone
		{
			inline constexpr float min = 0.0f; // 最小値
			inline constexpr float max = 1.0f;  // 最大値
			inline constexpr float initial = 1.0f; // 初期値
		}

		namespace Noise
		{
			inline constexpr float min = 0.0f; // 最小値
			inline constexpr float max = 1.0f;  // 最大値
			inline constexpr float initial = 1.0f; // 初期値
		}

		namespace Freq
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 30000.0f;
			inline constexpr float initial = 12000.0f; // 初期値
		}

		namespace NON
		{
			inline constexpr float initial = false; // 初期値
		}

		namespace Mix
		{
			inline constexpr float min = 0.0f; // 最小値
			inline constexpr float max = 1.0f;  // 最大値
			inline constexpr float initial = 0.0f; // 初期値
		}

		// 実機の設定値で決めるか。既存のパッチの鳴りを変えないよう、切から
		namespace ToneValueOn { inline constexpr bool initial = false; }
		namespace NoiseValueOn { inline constexpr bool initial = false; }

		// トーンの設定値 To。初期値が倍率 1 の基準 (SsgRegister::toneBase)
		namespace ToneValue
		{
			inline constexpr int min = 0;
			inline constexpr int max = 4095;
			inline constexpr int initial = 47;
		}

		// ノイズの設定値 Tn。初期値は N.FREQ の初期値 (12000 Hz) にいちばん近いもの
		namespace NoiseValue
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 2;
		}
	}

	namespace Wt {
		namespace SammpleSize
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace Steps
		{
			// 0, +16, +32, +64, +128, +256, -16, -32, -64, -128, -256
			inline constexpr int min = 0;
			inline constexpr int max = 10;
			inline constexpr int initial = 0;
		}

		namespace WaveForm
		{
			inline constexpr int min = 0;
			inline constexpr int max = 8;
			inline constexpr int initial = 8;
		}

		namespace CustomValue
		{
			inline constexpr float min = -1.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		// 波形テーブルの読み出しを線形補間するかどうか。
		// OFF にすると実機の波形メモリと同じ階段状の出力になる。
		namespace Interpolate
		{
			inline constexpr bool initial = true;
		}

		// WT+ が鳴らす波形メモリのスロット番号
		namespace Slot
		{
			inline constexpr int min = 0;
			inline constexpr int max = Global::WtPlus::slots - 1;
			inline constexpr int initial = 0;
		}

		inline constexpr int CustomSize32 = 32;
		inline constexpr int CustomSize64 = 64;
		inline constexpr int CustomSize128 = 128;
		inline constexpr int CustomSize256 = 256;
	}

	namespace AdpcmPlus {
		// ADPCM+ が鳴らす PCM のスロット番号
		namespace Slot
		{
			inline constexpr int min = 0;
			inline constexpr int max = Global::AdpcmPlus::slots - 1;
			inline constexpr int initial = 0;
		}
	}

	namespace Wt2 {
		namespace WaveForm
		{
			inline constexpr int min = 0;
			inline constexpr int max = 8;
			inline constexpr int initial = 8;
		}

		namespace SammpleSize
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace Resolution
		{
			// 16, 32, 64, 128, 256
			inline constexpr int min = 0;
			inline constexpr int max = 4;
			inline constexpr int initial = 0;
		}

		namespace CustomValue
		{
			inline constexpr int min = 0;
			inline constexpr int max = 255;
			inline constexpr int initial = 0;
		}
	}

	namespace FixMode {
		namespace Enable
		{
			inline constexpr bool initial = false;
		}

		namespace Freq
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 8000.0f;
			inline constexpr float initial = 440.0f;
			inline constexpr float initialBeep = 2000.0f; // BEEP・WT+
		}
	}

	namespace PcmPan
	{
		inline constexpr float min = 0.0f;
		inline constexpr float max = 1.0f;
		inline constexpr float initial = 0.5f;
	}

	namespace OpmPan {
		inline constexpr int min = -1;
		inline constexpr int max = 1;
		inline constexpr int initial = 0;
	}

	namespace OpnaPan
	{
		inline constexpr int min = -1;
		inline constexpr int max = 1;
		inline constexpr int initial = 0;
	}

	namespace Panpot {
		namespace Enable
		{
			inline constexpr bool initial = false;
		}

		namespace Panpot
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 15;
		}
	}

	namespace Quality
	{
		namespace Bit
		{
			// 1:4bit, 2:5bit, 3:6bit, 4:7bit, 5:8bit, 6:9bit, 7:10bit, 8:12bit, 9:16bit, 10:20bit, 11:24bit, 12:raw(32bit)
			inline constexpr int min = 1; // 4-bit (16 steps)
			inline constexpr int max = 12; // Raw
			inline constexpr int initial = 9; // 16-bit

			// WT2 は 3.6.0 より前、QUALITY が音源へ届かず、つまみの値に関わらず
			// この値で鳴っていた。古い保存を読んだときに、鳴っていた音のまま
			// 保つために使う。
			inline constexpr int wt2Legacy = 4; // 7-bit
		}

		namespace Rate
		{
			// 1:96k, 2:55.5k, 3: 49.7k 4: 48k, 5: 44.1k, 6: 33.08k, 7: 32k 8: 22.05k, 9: 16k, 10: 12k, 11: 11k 12: 8k 13: 5.55k 14: 4.41k 15: 2.21k
			inline constexpr int min = 1; // 96kHz
			inline constexpr int max = 15; // 2.21kHz
			inline constexpr int initial = 2; // 55.5kHz

			// BIT と同じ事情で、WT2 が 3.6.0 より前に鳴らしていたレート。
			inline constexpr int wt2Legacy = 2; // 55.5kHz
		}

		namespace Interp
		{
			// 0:Nearest 1:Linear 2:Gaussian 3:Zero-Order Hold 4:Cosine 5:B-Spline 6:Lagrange
			//
			// 目標レートで作った波を、ホストのレートへ戻すときの埋め方。
			// 番号は QUALITY(PCM) の INTERP と同じ。
			inline constexpr int min = 0;
			inline constexpr int max = 6;

			// 既定はチャンネルによって違う。3.6.0 より前の音をそのまま保つため、
			// 線形補間で出していたチャンネル (FM 系・SSG) は Linear、階段のまま
			// 出していた WT 系は Zero-Order Hold から始める。
			inline constexpr int initial = 1;          // Linear
			inline constexpr int initialStepped = 3;   // Zero-Order Hold (WT / WT2 / WT+)
		}

		// CHIP DAC。切っていればこれまでと同じ音で鳴る。
		inline constexpr bool chipDac = false;
	}

	namespace QualityPcm
	{
		namespace Bit
		{
			// 1:32bit, 2:24bit, 3:20bit, 4:16bit, 5:12bit, 6:10bit, 7:9bit, 8:8bit, 9:7bit, 10:6bit, 11:5bit, 12:4bit PCM, 13: 4bit ADPCM, 14: 1bit DPCM
			inline constexpr int min = 1; // Raw (32bit)
			inline constexpr int max = 21; // K54
			inline constexpr int initial = 13; // YM2608 ADPCM

			// ここから先は符号化するモード (13: YM2608 ADPCM 〜 21: K54)。
			// GenPcmHelper の PcmCodecMode::first と同じ。
			inline constexpr int encodedFirst = 13;
		}

		namespace Rate
		{
			// 1:96k, 2:55.5k, 3: 49.7k 4: 48k, 5: 44.1k, 6: 33.08k, 7: 32k 8: 22.05k, 9: 16k, 10: 12k, 11: 11k 12: 8k 13: 5.55k 14: 4.41k 15: 2.21k
			inline constexpr int min = 1; // 96kHz
			inline constexpr int max = 15; // 2.21kHz
			inline constexpr int initial = 9; // 16kHz
		}

		namespace Interp
		{
			// 0:Nearest 1:Linear 2:Gaussian 3:Zero-Order Hold 4:Cosine 5:B-Spline 6:Lagrange
			inline constexpr int min = 0;
			inline constexpr int max = 6;
			inline constexpr int initial = 1;
		}

		// ノイズリダクション。既存のパッチの鳴りを変えないよう、どれも
		// 切れた状態から始める。
		namespace Nr
		{
			inline constexpr bool resample = false;
			inline constexpr bool gate = false;

			// 無音ゲートのしきい値 (dBFS)
			namespace GateLevel
			{
				inline constexpr float min = -96.0f;
				inline constexpr float max = -24.0f;
				inline constexpr float initial = -60.0f;
			}

			// 高域カット。1:切 2:弱 3:中 4:強
			namespace Lpf
			{
				inline constexpr int min = 1;
				inline constexpr int max = 4;
				inline constexpr int initial = 1;
			}
		}
	}

	namespace Pcm
	{
		namespace Offset
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 2000.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Ratio
		{
			inline constexpr float min = 0.05f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		// 等速 (4.5.0)。入れると、どのキーでも素材の速さのまま鳴らす
		namespace FixedSpeed
		{
			inline constexpr bool initial = false;
		}

		// 音色モード (4.5.0)。再生区間を 1 周期として、キーの周波数で繰り返す
		namespace Tone
		{
			inline constexpr bool initial = false;
		}

		// 音色モードで 1 周期に入りきらない長い素材の端折り方 (4.5.0)
		namespace ToneFit
		{
			// 間引き (速さを変えて区間全体を 1 周期へ縮める)
			inline constexpr int decimate = 0;
			// スライス (素材の速さのまま、1 周期に入る長さだけ頭から抜き出す)
			inline constexpr int slice = 1;
			// ここから下は、区間を 1 周期の表へ作り直す (PcmToneTable)
			// 圧縮 (平均値)。1 周期の 1 点ぶんに入る標本を平均する
			inline constexpr int mean = 2;
			// 圧縮 (中央値)。同じく中央値をとる
			inline constexpr int median = 3;
			// ピーク。同じく絶対値が最も大きい標本を符号ごと採る
			inline constexpr int peak = 4;
			// 周期平均。素材の周期を見つけ、全周期を重ねて平均する
			inline constexpr int periodAverage = 5;
			// 倍音抽出。区間のスペクトルを倍音の強さへ写し、足し合わせる
			inline constexpr int harmonics = 6;

			inline constexpr int min = decimate;
			inline constexpr int max = harmonics;
			inline constexpr int initial = decimate;
		}

		// 1 秒モード (4.5.0)。再生区間を 1 秒の素材にまとめてから、いつもどおり鳴らす
		namespace OneSec
		{
			inline constexpr bool initial = false;
		}

		// 1 秒モードで、区間が 1 秒より長いときのまとめ方 (4.5.0)
		namespace OneSecLong
		{
			// 間引き (間を置いて拾い、区間全体を 1 秒へ縮める)
			inline constexpr int decimate = 0;
			// スライス (頭から 1 秒だけ抜き出す)
			inline constexpr int slice = 1;

			inline constexpr int min = decimate;
			inline constexpr int max = slice;
			inline constexpr int initial = decimate;
		}

		// 1 秒モードで、区間が 1 秒より短いときのまとめ方 (4.5.0)
		namespace OneSecShort
		{
			// 拡張 (区間全体を 1 秒へ引き伸ばす)
			inline constexpr int stretch = 0;
			// 繰り返し (区間の終わりまで来たら頭へ戻る)
			inline constexpr int repeat = 1;
			// 無音 (区間の終わりから 1 秒までは鳴らさない)
			inline constexpr int silence = 2;

			inline constexpr int min = stretch;
			inline constexpr int max = silence;
			inline constexpr int initial = stretch;
		}
	}

	namespace Lp
	{
		namespace Enable
		{
			inline constexpr float initial = false;
		}

		namespace Start
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 0.999999f;
			inline constexpr float initial = 0.0f;
		}

		namespace End
		{
			inline constexpr float min = 0.000001f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		// ループポイントのあいだを何周したら先へ進むか。
		// 0 は無限で、これまでどおりキーを離すまで回り続ける。
		namespace Count
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3000;
			inline constexpr int initial = 0;
		}
	}

	namespace Alg
	{
		inline constexpr int min = 0;
	}

	namespace Fb
	{
		inline constexpr int min = 0;
		inline constexpr int max = 7;
		inline constexpr int initial = 0;
	}

	namespace Opzx7Fb
	{
		inline constexpr float min = -8.0f;
		inline constexpr float max = 8.0f;
		inline constexpr float initial = 0.0f;
	}

	namespace Op24Fb
	{
		inline constexpr float min = -8.0f;
		inline constexpr float max = 8.0f;
		inline constexpr float initial = 0.0f;
	}

	namespace Unison
	{
		namespace Voices
		{
			inline constexpr int min = 1;
			inline constexpr int max = Global::unisonVoices;
			inline constexpr int initial = 1;
		}

		namespace Detune
		{
			inline constexpr int min = -4800;
			inline constexpr int max = 4800;
			inline constexpr int initial = 0;
		}

		namespace Spread
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.5f;
		}

		namespace ArpEnable
		{
			inline constexpr bool initial = false;
		}

		// 疑似高速アルペジオの切り替え速度 (Hz)
		namespace ArpFreq
		{
			inline constexpr int min = 1;
			inline constexpr int max = 4000;
			inline constexpr int initial = 60;
		}

		// 低速時のクリック対策ランプ (OFF ならハードゲート)
		namespace ArpSmooth
		{
			inline constexpr bool initial = true;
		}

		// ボイス単位の定位オフセット (Distance に加算)
		namespace ParaDistance
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		// ボイス単位のデチューン (従来のデチューンに加算)
		namespace ParaDetune
		{
			inline constexpr int min = -4800;
			inline constexpr int max = 4800;
			inline constexpr int initial = 0;
		}
	}

	// アタックが登り着くレベル (AL。4.5.0)。チャンネル全体の AMP ENV と OPZX7 のオペレーターで使う。
	// 既定は使わない (USE AL 切) ので、これまでのパッチの鳴りは変わらない
	namespace AttackLevel
	{
		inline constexpr float min = 0.0f;
		inline constexpr float max = 1.0f;
		inline constexpr float initial = 1.0f;

		namespace Enable
		{
			inline constexpr bool initial = false;
		}
	}

	namespace Adsr
	{
		namespace Bypass
		{
			inline constexpr float initial = false;
		}

		namespace Ar
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Dr
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Sl
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		// リリースを走り終えたあとに保つレベル。
		// 既定の 0.0 はこれまでと同じ鳴り方になる。
		namespace EndL
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		// ENDL を使うかどうか。切のあいだは、これまでどおり
		// リリースが到達する先をそのまま保つ。
		namespace EndLEnable
		{
			inline constexpr float initial = false;
		}

		namespace Sr
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Rr
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace D1r
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace D1l
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace D2r
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Stl
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}
	}

	namespace PitchAdsr
	{
		namespace Bypass
		{
			inline constexpr float initial = false;
		}

		// 段ごとのレベルを斜めに繋がず、その段のあいだ保ち続ける。
		// 切ってあるときはこれまでどおり補間する。
		namespace Keep
		{
			inline constexpr float initial = false;
		}

		namespace Enable
		{
			inline constexpr float initial = true;
		}

		namespace R
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace L
		{
			inline constexpr int min = CPV::pitchLevelMin;
			inline constexpr int max = CPV::pitchLevelMax;
			inline constexpr int initial = CPV::pitchLevelIni;
		}

		// リリースを走り終えたあとに保つセント。
		namespace EndL
		{
			inline constexpr int min = CPV::pitchLevelMin;
			inline constexpr int max = CPV::pitchLevelMax;
			inline constexpr int initial = CPV::pitchLevelIni;
		}

		// ENDL を使うかどうか。切のあいだは、これまでどおり
		// リリースが到達する先をそのまま保つ。
		namespace EndLEnable
		{
			inline constexpr float initial = false;
		}
	}

	namespace SsgSwEnv256
	{
		namespace Bypass
		{
			inline constexpr float initial = true;
		}

		namespace Enable
		{
			inline constexpr float initial = false;
		}

		// 段の数。リリース (LR / RR) は別に持つので、ここには入らない。
		namespace Steps
		{
			inline constexpr int min = 1;
			inline constexpr int max = 256;
			inline constexpr int initial = 10;
		}

		namespace Loop
		{
			inline constexpr float initial = false;
		}

		namespace LoopTo
		{
			inline constexpr int min = 0;
			inline constexpr int max = 254;
			inline constexpr int initial = 0;
		}

		namespace LoopCount
		{
			inline constexpr int min = 0;
			inline constexpr int max = 200;
			inline constexpr int initial = 0;
		}

		// 段の R。表 (StepTable) の初期値にも使う。
		namespace R
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		// 段の L。表 (StepTable) の初期値にも使う。
		namespace L
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace SRL
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		// 離したあとに向かうレベルと、そこへ届くまでの秒
		namespace LR
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace RR
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		// リリースを走り終えたあとに保つレベル。
		namespace EndL
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		// ENDL を使うかどうか。切のあいだは LR をそのまま保つ。
		namespace EndLEnable
		{
			inline constexpr float initial = false;
		}

		// 段ごとのレベルを斜めに繋がず、その段のあいだ保ち続ける。
		// 切ってあるときは補間する。
		namespace Keep
		{
			inline constexpr float initial = false;
		}

		// R を厳密に守る (4.3.0)。切ると 4.2.x までと同じく、行き先に着いたら段を終える
		namespace StrictRate
		{
			inline constexpr float initial = false;
		}

		// 押したときにまだ走っていれば、その時点の値から始める (4.3.0)。切ると STL から
		namespace StartNow
		{
			inline constexpr float initial = false;
		}

		// RATE の段の 1 刻みをテンポに合わせる (4.3.0)。切ると秒
		namespace TickSync
		{
			inline constexpr float initial = false;
		}
	}

	namespace SsgSwPEnv256
	{
		namespace Bypass
		{
			inline constexpr float initial = true;
		}

		// 段ごとのレベルを斜めに繋がず、その段のあいだ保ち続ける。
		// 切ってあるときは補間する。
		namespace Keep
		{
			inline constexpr float initial = false;
		}

		// R を厳密に守る (4.3.0)。切ると 4.2.x までと同じく、行き先に着いたら段を終える
		namespace StrictRate
		{
			inline constexpr float initial = false;
		}

		// 押したときにまだ走っていれば、その時点の値から始める (4.3.0)。切ると STL から
		namespace StartNow
		{
			inline constexpr float initial = false;
		}

		// RATE の段の 1 刻みをテンポに合わせる (4.3.0)。切ると秒
		namespace TickSync
		{
			inline constexpr float initial = false;
		}

		namespace Enable
		{
			inline constexpr float initial = false;
		}

		namespace Steps
		{
			inline constexpr int min = 1;
			inline constexpr int max = 256;
			inline constexpr int initial = 10;
		}

		namespace Loop
		{
			inline constexpr float initial = false;
		}

		namespace LoopTo
		{
			inline constexpr int min = 0;
			inline constexpr int max = 254;
			inline constexpr int initial = 0;
		}

		namespace LoopCount
		{
			inline constexpr int min = 0;
			inline constexpr int max = 200;
			inline constexpr int initial = 0;
		}

		namespace R
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		// 段の値 (セント)
		namespace L
		{
			inline constexpr int min = CPV::pitchLevelMin;
			inline constexpr int max = CPV::pitchLevelMax;
			inline constexpr int initial = CPV::pitchLevelIni;
		}

		// 離したあとに向かうセントと、そこへ届くまでの秒
		namespace LR
		{
			inline constexpr int min = CPV::pitchLevelMin;
			inline constexpr int max = CPV::pitchLevelMax;
			inline constexpr int initial = CPV::pitchLevelIni;
		}

		namespace RR
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		// リリースを走り終えたあとに保つセント。
		namespace EndL
		{
			inline constexpr int min = CPV::pitchLevelMin;
			inline constexpr int max = CPV::pitchLevelMax;
			inline constexpr int initial = CPV::pitchLevelIni;
		}

		// ENDL を使うかどうか。切のあいだは、リリースを走り終えたら素通しする。
		namespace EndLEnable
		{
			inline constexpr float initial = false;
		}
	}

	namespace OpSsgEnv {
		namespace Se
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace SeFreq
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 30.0f;
			inline constexpr float initial = 1.0f;
		}
	}

	namespace OpMask
	{
		inline constexpr bool initial = false;
	}

	// オペレーター単位のステレオ化 (4.5.0)
	// 聴く人を 0 とした位置 (メートル)。PAN は正が右、DEPTH は正が前・負が後ろ
	namespace OpStereo
	{
		namespace Enable
		{
			inline constexpr bool initial = false;
		}

		namespace Pan
		{
			inline constexpr float min = -10.0f;
			inline constexpr float max = 10.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Depth
		{
			inline constexpr float min = -10.0f;
			inline constexpr float max = 10.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace UseWidth
		{
			inline constexpr bool initial = false;
		}

		namespace Width
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 10.0f;
			inline constexpr float initial = 0.0f;
		}
	}

	namespace OplRg
	{
		namespace En
		{
			inline constexpr bool initial = true;
		}

		namespace Ar
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 15;
		}

		namespace Dr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 15;
		}

		namespace Sl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace Rr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 15;
		}

		namespace Tl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 63;
			inline constexpr int initial = 0;
		}

		namespace EgType
		{
			inline constexpr bool initial = true;
		}

		namespace Sus
		{
			inline constexpr bool initial = false;
		}

		namespace Xof
		{
			inline constexpr bool initial = false;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}

		namespace Bypass
		{
			inline constexpr bool initial = false;
		}
	}

	namespace OpmRg
	{
		namespace Ar
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace D1r
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace D1l
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace D2r
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 0;
		}

		namespace Rr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 15;
		}

		namespace Tl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 127;
			inline constexpr int initial = 0;
		}

		namespace Xof
		{
			inline constexpr bool initial = false;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}

		namespace Bypass
		{
			inline constexpr bool initial = false;
		}
	}

	namespace OpnRg
	{
		namespace Ar
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace Dr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace Sl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace Sr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 0;
		}

		namespace Rr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 15;
		}

		namespace Tl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 127;
			inline constexpr int initial = 0;
		}

		namespace Sus
		{
			inline constexpr bool initial = false;
		}

		namespace Xof
		{
			inline constexpr bool initial = false;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}

		namespace Bypass
		{
			inline constexpr bool initial = false;
		}
	}

	namespace Opzx7Rg {
		namespace Enable
		{
			inline constexpr bool initial = true;
		}

		namespace Ar
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace Rr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace Tl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 63;
			inline constexpr int initial = 0;
		}

		namespace D1r
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace D1l
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace D2r
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 0;
		}

		namespace Sus
		{
			inline constexpr bool initial = false;
		}

		namespace Xof
		{
			inline constexpr bool initial = false;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}

		namespace Bypass
		{
			inline constexpr bool initial = false;
		}
	}

	namespace Op24Rg {
		namespace Enable
		{
			inline constexpr bool initial = true;
		}

		namespace Ar
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace Rr
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace Tl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 63;
			inline constexpr int initial = 0;
		}

		namespace D1r
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 31;
		}

		namespace D1l
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace D2r
		{
			inline constexpr int min = 0;
			inline constexpr int max = 31;
			inline constexpr int initial = 0;
		}

		namespace Sus
		{
			inline constexpr bool initial = false;
		}

		namespace Xof
		{
			inline constexpr bool initial = false;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}

		namespace Bypass
		{
			inline constexpr bool initial = false;
		}
	}

	namespace Opzx7Real {
		namespace Ar
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace D1r
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace D1l
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace D2r
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Rr
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Tl
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace Sus
		{
			inline constexpr bool initial = false;
		}

		namespace Xof
		{
			inline constexpr bool initial = false;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}

		namespace Bypass
		{
			inline constexpr bool initial = false;
		}
	}

	namespace Op24Real {
		namespace Ar
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace D1r
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace D1l
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace D2r
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Rr
		{
			inline constexpr float min = CPV::rateMin;
			inline constexpr float max = CPV::rateMax;
			inline constexpr float initial = CPV::rateMin;
		}

		namespace Tl
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace Sus
		{
			inline constexpr bool initial = false;
		}

		namespace Xof
		{
			inline constexpr bool initial = false;
		}

		namespace Kor
		{
			inline constexpr bool initial = false;
		}

		namespace Bypass
		{
			inline constexpr bool initial = false;
		}
	}

	namespace OplKs {
		namespace Ksr
		{
			inline constexpr bool initial = false;
		}

		namespace Ksl
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}
	}

	namespace OpmKs {
		namespace KsMode
		{
			inline constexpr int min = 0;
			inline constexpr int max = 1;
			inline constexpr int initial = 0;
		}

		namespace Ks
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KsrOPP
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KslOPP
		{
			inline constexpr int min = 0;
			inline constexpr int max = 99;
			inline constexpr int initial = 0;
		}
	}

	namespace OpnKs {
		namespace Ks
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}
	}

	namespace Opzx7Ks {
		namespace KsEn
		{
			inline constexpr bool initial = false;
		}

		namespace KsMode
		{
			inline constexpr int min = 0;
			inline constexpr int max = 2;
			inline constexpr int initial = 0;
		}

		namespace KsMA7
		{
			inline constexpr bool initial = false;
		}

		namespace KslMA7
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KsrOPZ
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KslOPZ
		{
			inline constexpr int min = 0;
			inline constexpr int max = 99;
			inline constexpr int initial = 0;
		}

		namespace KsBp
		{
			inline constexpr int min = 0;
			inline constexpr int max = 127;
			inline constexpr int initial = 60;
		}

		namespace KsLc
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KsRc
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KsLd
		{
			inline constexpr float min = 0.0;
			inline constexpr float max = 1.0;
			inline constexpr float initial = 0.0;
		}

		namespace KsRd
		{
			inline constexpr float min = 0.0;
			inline constexpr float max = 1.0;
			inline constexpr float initial = 0.0;
		}

		namespace KsRs
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}
	}

	namespace Op24Ks {
		namespace KsEn
		{
			inline constexpr bool initial = false;
		}

		namespace KsMode
		{
			inline constexpr int min = 0;
			inline constexpr int max = 2;
			inline constexpr int initial = 0;
		}

		namespace KsMA7
		{
			inline constexpr bool initial = false;
		}

		namespace KslMA7
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KsrOPZ
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KslOPZ
		{
			inline constexpr int min = 0;
			inline constexpr int max = 99;
			inline constexpr int initial = 0;
		}

		namespace KsBp
		{
			inline constexpr int min = 0;
			inline constexpr int max = 127;
			inline constexpr int initial = 60;
		}

		namespace KsLc
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KsRc
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace KsLd
		{
			inline constexpr float min = 0.0;
			inline constexpr float max = 1.0;
			inline constexpr float initial = 0.0;
		}

		namespace KsRd
		{
			inline constexpr float min = 0.0;
			inline constexpr float max = 1.0;
			inline constexpr float initial = 0.0;
		}

		namespace KsRs
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}
	}

	namespace OplDetune {
		namespace Mul
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 1;
		}
	}

	namespace OpmDetune {
		namespace Mul
		{
			inline constexpr int min = 0;
			inline constexpr int max = 16;
			inline constexpr int initial = 1;
		}

		namespace MulRatio
		{
			inline constexpr float min = 0.01f;
			inline constexpr float max = 100.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace Dt
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}

		namespace Dt1
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}

		namespace Dt2
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}
	}

	namespace OpnDetune {
		namespace Mul
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 1;
		}

		namespace Dt
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}
	}

	namespace Opzx7Detune {
		namespace Mul
		{
			inline constexpr int min = 0;
			inline constexpr int max = 21;
			inline constexpr int initial = 2;
		}

		namespace MulRatio
		{
			inline constexpr float min = 0.01f;
			inline constexpr float max = 100.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace Dt1
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace Dt2
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace Dt3
		{
			inline constexpr int min = -4800;
			inline constexpr int max = 4800;
			inline constexpr int initial = 0;
		}
	}

	namespace Op24Detune {
		namespace Mul
		{
			inline constexpr int min = 0;
			inline constexpr int max = 21;
			inline constexpr int initial = 2;
		}

		namespace MulRatio
		{
			inline constexpr float min = 0.01f;
			inline constexpr float max = 100.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace Dt1
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace Dt2
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace Dt3
		{
			inline constexpr int min = -4800;
			inline constexpr int max = 4800;
			inline constexpr int initial = 0;
		}
	}

	namespace OplLfo
	{
		namespace Am
		{
			inline constexpr bool initial = false;
		}

		namespace Ams
		{
			inline constexpr float min = 1.0f;
			inline constexpr float max = 20.0f;
			inline constexpr float initial = 3.7f;
		}

		namespace Amd
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 10.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace Vib
		{
			inline constexpr bool initial = false;
		}

		namespace Pms
		{
			inline constexpr float min = 1.0f;
			inline constexpr float max = 20.0f;
			inline constexpr float initial = 6.4f;
		}

		namespace Pmd
		{
			inline constexpr float min = 1.0f;
			inline constexpr float max = 100.0f;
			inline constexpr float initial = 7.0f;
		}
	}

	namespace OpmLfo
	{
		namespace Freq
		{
			inline constexpr int min = 0;
			inline constexpr int max = 255;
			inline constexpr int initial = 0;
		}

		namespace AmSmRt
		{
			inline constexpr float min = 0.005f;
			inline constexpr float max = 0.5f;
			inline constexpr float initial = 0.005f;
		}

		namespace PgShape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace EgShape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace Pm
		{
			inline constexpr bool initial = false;
		}

		namespace Pms
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}

		namespace Pmd
		{
			inline constexpr int min = 0;
			inline constexpr int max = 127;
			inline constexpr int initial = 0;
		}

		namespace Am
		{
			inline constexpr bool initial = false;
		}

		namespace Ams
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace Amd
		{
			inline constexpr int min = 0;
			inline constexpr int max = 127;
			inline constexpr int initial = 0;
		}

		namespace SyncDelay
		{
			inline constexpr int min = 0;
			inline constexpr int max = 127;
			inline constexpr int initial = 0;
		}

		namespace AmsEn
		{
			inline constexpr bool initial = true;
		}
	}

	namespace OpnaLfo
	{
		namespace Freqs
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}

		namespace Am
		{
			inline constexpr bool initial = false; // 初期値
		}

		namespace AmSmRt
		{
			inline constexpr float min = 0.005f;
			inline constexpr float max = 0.5f;
			inline constexpr float initial = 0.005f;
		}

		namespace Ams
		{
			inline constexpr int min = 0;
			inline constexpr int max = 3;
			inline constexpr int initial = 0;
		}

		namespace AmsEn
		{
			inline constexpr bool initial = true; // 初期値
		}

		namespace Vib
		{
			inline constexpr bool initial = false; // 初期値
		}

		namespace Pms
		{
			inline constexpr int min = 0;
			inline constexpr int max = 7;
			inline constexpr int initial = 0;
		}

		namespace SyncDelay
		{
			inline constexpr int min = 0;
			inline constexpr int max = 255;
			inline constexpr int initial = 0;
		}
	}

	namespace Opzx7Lfo
	{
		namespace AmFreq
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 50.0f;
			inline constexpr float initial = 5.0f;
		}

		namespace PmFreq
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 50.0f;
			inline constexpr float initial = 5.0f;
		}

		namespace AmSmRt
		{
			inline constexpr float min = 0.005f;
			inline constexpr float max = 0.5f;
			inline constexpr float initial = 0.005f;
		}

		namespace Am
		{
			inline constexpr bool initial = false;
		}

		namespace Ams
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Amd
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Pm
		{
			inline constexpr bool initial = false;
		}

		namespace Pms
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Pmd
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace SyncDelay
		{
			inline constexpr int min = 0;
			inline constexpr int max = 255;
			inline constexpr int initial = 0;
		}

		namespace PmShape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 12;
			inline constexpr int initial = 0;
		}

		namespace AmShape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 12;
			inline constexpr int initial = 0;
		}
	}

	namespace Op24Lfo
	{
		namespace AmFreq
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 50.0f;
			inline constexpr float initial = 5.0f;
		}

		namespace PmFreq
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 50.0f;
			inline constexpr float initial = 5.0f;
		}

		namespace AmSmRt
		{
			inline constexpr float min = 0.005f;
			inline constexpr float max = 0.5f;
			inline constexpr float initial = 0.005f;
		}

		namespace Am
		{
			inline constexpr bool initial = false;
		}

		namespace Ams
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Amd
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Pm
		{
			inline constexpr bool initial = false;
		}

		namespace Pms
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Pmd
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace SyncDelay
		{
			inline constexpr int min = 0;
			inline constexpr int max = 255;
			inline constexpr int initial = 0;
		}

		namespace PmShape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 12;
			inline constexpr int initial = 0;
		}

		namespace AmShape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 12;
			inline constexpr int initial = 0;
		}
	}

	namespace N88Lfo
	{
		namespace Freq
		{
			inline constexpr int min = 0;
			inline constexpr int max = 16383;
			inline constexpr int initial = 0;
		}

		namespace Shape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 5;
			inline constexpr int initial = 0;
		}

		namespace SyncDelay
		{
			inline constexpr int min = 0;
			inline constexpr int max = 255;
			inline constexpr int initial = 0;
		}

		namespace AmSmRt
		{
			inline constexpr float min = 0.005f;
			inline constexpr float max = 0.5f;
			inline constexpr float initial = 0.005f;
		}

		namespace Pm
		{
			inline constexpr bool initial = false;
		}

		namespace Pmd
		{
			inline constexpr int min = -127;
			inline constexpr int max = 127;
			inline constexpr int initial = 0;
		}

		namespace Pms
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace Am
		{
			inline constexpr bool initial = false;
		}

		namespace Amd
		{
			inline constexpr int min = -127;
			inline constexpr int max = 127;
			inline constexpr int initial = 0;
		}

		namespace Ams
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}
	}

	// ホールドと部分再生。7 か所で同じつまみが並ぶので、値の範囲も
	// ここへ集めてある。保つ値だけは当て先で単位が変わるため、
	// 倍率 (Level) とセント (Cent) の 2 通りを用意してある。
	namespace WaveHold
	{
		namespace Hold
		{
			namespace Enable
			{
				inline constexpr bool initial = false;
			}

			// 保ちに入るまでに回す回数
			namespace Count
			{
				inline constexpr int min = 1;
				inline constexpr int max = 3000;
				inline constexpr int initial = 8;
			}

			// 止まる側。0 = MIN / 1 = MAX
			namespace Target
			{
				inline constexpr int min = 0;
				inline constexpr int max = 1;
				inline constexpr int initial = 1;
			}

			// 音量へ掛けるものは倍率
			namespace Level
			{
				namespace Min
				{
					inline constexpr float min = 0.0f;
					inline constexpr float max = 1.0f;
					inline constexpr float initial = 0.0f;
				}

				namespace Max
				{
					inline constexpr float min = 0.0f;
					inline constexpr float max = 1.0f;
					inline constexpr float initial = 1.0f;
				}
			}

			// 深さを掛ける前の形をそのまま保つものは両振り
			namespace Bipolar
			{
				namespace Min
				{
					inline constexpr float min = -1.0f;
					inline constexpr float max = 1.0f;
					inline constexpr float initial = -1.0f;
				}

				namespace Max
				{
					inline constexpr float min = -1.0f;
					inline constexpr float max = 1.0f;
					inline constexpr float initial = 1.0f;
				}
			}

			// 音程へ効くものはセント。ほかのピッチ系と範囲を揃える。
			namespace Cent
			{
				namespace Min
				{
					inline constexpr int min = -4800;
					inline constexpr int max = 4800;
					inline constexpr int initial = -1200;
				}

				namespace Max
				{
					inline constexpr int min = -4800;
					inline constexpr int max = 4800;
					inline constexpr int initial = 1200;
				}
			}
		}

		// 部分再生。1 周を 0.0〜1.0 として見る。
		namespace Keep
		{
			namespace Enable
			{
				inline constexpr bool initial = false;
			}

			namespace Start
			{
				inline constexpr float min = 0.0f;
				inline constexpr float max = 1.0f;
				inline constexpr float initial = 0.0f;
			}

			// Start より手前へは行かない
			namespace End
			{
				inline constexpr float min = 0.0f;
				inline constexpr float max = 1.0f;
				inline constexpr float initial = 1.0f;
			}

			// 区間の外で端の値を保つかどうか
			namespace KeepStart
			{
				inline constexpr bool initial = false;
			}

			namespace KeepEnd
			{
				inline constexpr bool initial = false;
			}
		}
	}

	namespace WtMod
	{
		namespace Enable
		{
			inline constexpr float initial = false;
		}

		namespace Depth
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.2f;
		}

		namespace Speed
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 10.0f;
			inline constexpr float initial = 1.0f;
		}

		// 変調方式
		//   0    : 正弦波 (FDS の簡易版)
		//   1〜4 : FDS(2C33) の 32ステップ階段テーブル
		//          (1:Triangle / 2:Saw / 3:Reset / 4:Pulse)
		//   5, 6 : WS ch3 のハードウェアスイープ (上昇 / 下降)
		//   7    : PCE の LFO (32サンプルの波形メモリで変調)
		//   8    : FDS(2C33) の 32ステップ階段テーブル (ユーザー編集)
		namespace Shape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 8;
			inline constexpr int initial = 0;
		}

		// FDS(2C33) の変調テーブル。32 エントリ・各 3bit の増減値で、
		// 0 = +0 / 1 = +1 / 2 = +2 / 3 = +4 / 4 = カウンタをリセット /
		// 5 = -4 / 6 = -2 / 7 = -1 を表す。初期値は対称三角のテーブル。
		// 使う変調波形スロットの番号
		namespace WaveSlot
		{
			inline constexpr int min = 0;
			inline constexpr int max = Global::WtMod::slots - 1;
			inline constexpr int initial = 0;
		}

		namespace FdsTable
		{
			inline constexpr int size = 32;
			inline constexpr int min = 0;
			inline constexpr int max = 7;
		}

		// PCE の波形メモリは 32 サンプル。変調用の波形もそれに合わせる。
		namespace WaveSize
		{
			inline constexpr int size = 32;
		}

		// 64/128/256 点の波形を 32 点へ落とすときの方法。
		// ON  : 区間平均してから元のピークへ正規化する (折り返しが減る)
		// OFF : 単純間引き (元波形の値をそのまま拾う)
		namespace WaveSmooth
		{
			inline constexpr bool initial = true;
		}

	}

	// WT AMP MOD。変調波形の種類と速さはピッチ版と同じで、
	// 当て先が音量になる。DEPTH は MAX からどれだけ下げるかの割合。
	namespace WtAmpMod
	{
		namespace Enable
		{
			inline constexpr float initial = false;
		}

		namespace Depth
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.5f;
		}

		namespace Speed
		{
			inline constexpr float min = CPV::WtMod::Speed::min;
			inline constexpr float max = CPV::WtMod::Speed::max;
			inline constexpr float initial = CPV::WtMod::Speed::initial;
		}

		// 変調方式はピッチ版と同じ WtModShape を使う
		namespace Shape
		{
			inline constexpr int min = CPV::WtMod::Shape::min;
			inline constexpr int max = CPV::WtMod::Shape::max;
			inline constexpr int initial = CPV::WtMod::Shape::initial;
		}

		namespace WaveSlot
		{
			inline constexpr int min = CPV::WtMod::WaveSlot::min;
			inline constexpr int max = CPV::WtMod::WaveSlot::max;
			inline constexpr int initial = CPV::WtMod::WaveSlot::initial;
		}

		namespace FdsTable
		{
			inline constexpr int size = CPV::WtMod::FdsTable::size;
			inline constexpr int min = CPV::WtMod::FdsTable::min;
			inline constexpr int max = CPV::WtMod::FdsTable::max;
		}

		namespace WaveSmooth
		{
			inline constexpr bool initial = CPV::WtMod::WaveSmooth::initial;
		}

		// 音量の倍率。波形スロットをまたいで 1 組だけ持つ。
		namespace Min
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Max
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

	}

	namespace SsgDuty
	{
		namespace Mode
		{
			inline constexpr int min = 0;
			inline constexpr int max = 1;
			inline constexpr int initial = 0;
		}

		namespace Preset
		{
			inline constexpr int min = 0;
			inline constexpr int max = 8;
			inline constexpr int initial = 0;
		}

		namespace Var
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 0.5f;
			inline constexpr float initial = 0.5f;
		}

		namespace Inv
		{
			inline constexpr float initial = false;
		}

		namespace Fc
		{
			inline constexpr float initial = false;
		}

		namespace FcFluc
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.2f;
		}

		namespace MoreFc
		{
			inline constexpr bool initial = false;
		}

		namespace MoreNes
		{
			inline constexpr bool initial = false;
		}

		namespace MoreSsg
		{
			inline constexpr bool initial = false;
		}
	}

	namespace SsgTri
	{
		namespace KeyTrack
		{
			inline constexpr float initial = true;
		}

		namespace Peak
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.5f;
		}

		namespace ManualFreq
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 8000.0f;
			inline constexpr float initial = 440.0f;
		}

		namespace MoreFc
		{
			inline constexpr bool initial = false;
		}
	}

	namespace SsgNoise
	{
		namespace MoreFc
		{
			inline constexpr bool initial = false;
		}
	}

	namespace SsgHwEnv
	{
		namespace Enable
		{
			inline constexpr bool initial = false;
		}

		// 0〜7 は実機 AY-3-8910 の shape 8〜15、8 以降はオリジナル波形。
		// 実体は SsgHwShape (EnvSsgHwParams.h) を参照。
		namespace Shape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 43;
			inline constexpr int initial = 0;
		}

		namespace Period
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 200.0f;
			inline constexpr float initial = 1.0f;
		}

		// PERIOD の代わりに使う設定値 Te。初期値は PERIOD の初期値 (1 Hz) にいちばん近いもの
		namespace ValueOn { inline constexpr bool initial = false; }

		namespace Value
		{
			inline constexpr int min = 0;
			inline constexpr int max = 65535;
			inline constexpr int initial = 1303;
		}

		namespace Min
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 0.0f;
		}

		namespace Max
		{
			inline constexpr float min = 0.0f;
			inline constexpr float max = 1.0f;
			inline constexpr float initial = 1.0f;
		}

		namespace Smooth
		{
			inline constexpr bool initial = false;
		}
	}

	// SSG HW PITCH ENV。波形スロットは SSG HW AMP ENV と同じものを使うので、
	// Shape と Period の範囲は音量版に合わせてある。
	// Min / Max だけがセント値で、こちらは音程の振れ幅になる。
	namespace SsgHwPEnv
	{
		namespace Enable
		{
			inline constexpr bool initial = false;
		}

		namespace Shape
		{
			inline constexpr int min = 0;
			inline constexpr int max = 43;
			inline constexpr int initial = 0;
		}

		namespace Period
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 200.0f;
			inline constexpr float initial = 1.0f;
		}

		// PERIOD の代わりに使う設定値 Te。初期値は PERIOD の初期値 (1 Hz) にいちばん近いもの
		namespace ValueOn { inline constexpr bool initial = false; }

		namespace Value
		{
			inline constexpr int min = 0;
			inline constexpr int max = 65535;
			inline constexpr int initial = 1303;
		}

		// 単位はセント。振れ幅は他のピッチ系と同じく ±4 オクターブ。
		namespace Min
		{
			inline constexpr int min = CPV::pitchLevelMin;
			inline constexpr int max = CPV::pitchLevelMax;
			inline constexpr int initial = 0;
		}

		namespace Max
		{
			inline constexpr int min = CPV::pitchLevelMin;
			inline constexpr int max = CPV::pitchLevelMax;
			inline constexpr int initial = 1200;
		}

		namespace Smooth
		{
			inline constexpr bool initial = false;
		}
	}

	namespace OplEg {
		inline constexpr int min = 0;
		inline constexpr int max = 3;
		inline constexpr int initial = 0;
	}

	namespace Opl3Eg {
		inline constexpr int min = 0;
		inline constexpr int max = 9;
		inline constexpr int initial = 0;
	}

	namespace OpmSeFreq
	{
		inline constexpr float min = 0.1f;
		inline constexpr float max = 30.0f;
		inline constexpr float initial = 1.0f;
	}

	namespace OpnaSe
	{
		namespace Se
		{
			inline constexpr int min = 0;
			inline constexpr int max = 15;
			inline constexpr int initial = 0;
		}

		namespace Freq
		{
			inline constexpr float min = 0.1f;
			inline constexpr float max = 30.0f;
			inline constexpr float initial = 1.0f;
		}
	}

	namespace Opzx7Ws
	{
		inline constexpr int min = 0;
		inline constexpr int max = 73;
		inline constexpr int initial = 0;
	}

	namespace Op24Ws
	{
		inline constexpr int min = 0;
		inline constexpr int max = 73;
		inline constexpr int initial = 0;
	}
}
