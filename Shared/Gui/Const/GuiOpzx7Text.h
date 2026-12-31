// UI のラベルで使用する文字列を管理

#pragma once

#include<JuceHeader.h>

#include "Shared/Core/Gui/GuiI18n.h"

namespace Opzx7GuiText
{
	static inline const juce::String bit = u8"BIT";
	static inline const juce::String rate = u8"RATE";

	namespace Category
	{
		static inline const juce::String quality = u8"QUALITY";
		static inline const juce::String algFb = u8"ALGORITHM/FEEDBACK";
		static inline const juce::String waveShape = u8"WAVE SHAPE";
		static inline const juce::String ampEnv = u8"AMP ENV";
		static inline const juce::String lfo = u8"LFO";
		static inline const juce::String ssgEnv = u8"SSG HW ENV";
		static inline const juce::String ks = u8"KEY SCALE";
		static inline const juce::String mask = u8"MASK";
		static inline const juce::String panner = u8"PANNER";
		static inline const juce::String panpot = u8"PANPOT";
		static inline const juce::String optional = u8"OPTIONAL";
		static inline const juce::String util = u8"UTILITY";
	}

	namespace File
	{
		static inline const juce::String load = u8"Load";
		static inline const juce::String Pcm = u8"PCM";
		static inline const juce::String clear = u8"X";
	}

	namespace Group
	{
		static inline const I18n::Text mainGroup{ u8"OPZX7チャンネル設定", u8"OPZX7 channel" };
	}

	namespace PitchAdsr
	{
		static inline const juce::String enable = u8"Enable";
	}

	namespace SsgSwEnv256
	{
		static inline const juce::String enable = u8"Enable";
	}

	namespace SsgSwPEnv256
	{
		static inline const juce::String enable = u8"Enable";
	}

	namespace Fm
	{
		static inline const juce::String level = u8"LEVEL";
		static inline const juce::String alg = u8"ALG";
		static inline const juce::String fb = u8"FB";
		static inline const juce::String lfoFreq = u8"FREQ";
		static inline const juce::String lfoSpeed = u8"SPEED";
		static inline const juce::String lfoShape = u8"SHAPE";
		static inline const juce::String lfoSyncDelay = u8"SY.DELAY";
		static inline const juce::String amEn = u8"AM Enable";
		static inline const juce::String pmEn = u8"PM Enable";
		static inline const juce::String ams = u8"AMS";
		static inline const juce::String pms = u8"PMS";
		static inline const juce::String amd = u8"AMD";
		static inline const juce::String pmd = u8"PMD";
		static inline const juce::String amSmoothRatio = u8"SM.RATIO";
		static inline const juce::String panpot = u8"PANPOT";
		static inline const juce::String panpotEnable = u8"Enable";
		static inline const juce::String opStereo = u8"OP STEREO";

		namespace Pan
		{
			static inline const juce::String l = u8"L";
			static inline const juce::String c = u8"C";
			static inline const juce::String r = u8"R";
		}

		namespace Op
		{
			static inline const I18n::Text key{ u8"オペレーター", u8"Operator" };
			static inline const juce::String Ar = u8"AR";
			static inline const juce::String Rr = u8"RR";
			static inline const juce::String D1r = u8"DR";
			static inline const juce::String D1l = u8"SL";
			static inline const juce::String D2r = u8"SR";
			static inline const juce::String Mul = u8"MUL";
			static inline const juce::String Tl = u8"TL";
			static inline const juce::String Dt = u8"DT";
			static inline const juce::String Dt1 = u8"DT1";
			static inline const juce::String Dt2 = u8"DT2";
			static inline const juce::String KsEn = u8"Enable";
			static inline const juce::String KsMode = u8"MODE";
			static inline const juce::String Ksr = u8"KSR";
			static inline const juce::String Ksl = u8"KSL";
			static inline const juce::String Mask = u8"MASK";
			static inline const juce::String StereoPan = u8"PAN";
			static inline const juce::String StereoDepth = u8"DEPTH";
			static inline const juce::String StereoUseWidth = u8"USE WIDTH";
			static inline const juce::String StereoWidth = u8"WIDTH";
			static inline const juce::String StereoUnit = u8" m";
			static inline const juce::String StereoWidest = u8"-9.9999 m"; // 数値の枠の幅を決める、いちばん長い値
			static inline const juce::String Fix = u8"Enable";
			static inline const juce::String SEnv = u8"SSG.SHAPE";
			static inline const juce::String SFreq = u8"FREQ";
			static inline const juce::String Am = u8"AM";
			static inline const juce::String Pm = u8"PM";
			static inline const juce::String AmEn = u8"AM Enable";
			static inline const juce::String PmEn = u8"PM Enable";
			static inline const juce::String AmsEn = u8"AMS Enable";
			static inline const juce::String Vib = u8"VIB";
			static inline const juce::String Ams = u8"AMS";
			static inline const juce::String Pms = u8"PMS";
			static inline const juce::String Amd = u8"AMD";
			static inline const juce::String Pmd = u8"PMD";
			static inline const juce::String Eg = u8"EG";
			static inline const juce::String Ws = u8"WS";
			static inline const juce::String Opzx7FreqTo440 = u8"->440";
			static inline const juce::String PcmOffset = u8"P.OFFSET";
			static inline const juce::String PcmRatio = u8"P.RATIO";
			static inline const juce::String loopPointEnable = u8"Loop Point Enable";

			// PCM の等速・音色モード (4.5.0)
			static inline const I18n::Text pcmFixedSpeed{ u8"等速", u8"Fixed speed" };
			static inline const I18n::Text pcmTone{ u8"音色モード", u8"Tone mode" };
			static inline const I18n::Text pcmToneFit{ u8"端折り方", u8"Fit" };
			static inline const I18n::Text pcmOneSec{ u8"1秒モード", u8"1 sec mode" };
			static inline const I18n::Text pcmOneSecLong{ u8"長いとき", u8"If longer" };
			static inline const I18n::Text pcmOneSecShort{ u8"短いとき", u8"If shorter" };
			static inline const juce::String loopPointStart = u8"LP.START";
			static inline const juce::String loopPointEnd = u8"LP.END";
			static inline const juce::String RgEn = u8"Register Mode";

			static inline const juce::String sus = u8"SUS";
			static inline const juce::String xof = u8"XOF";
			static inline const juce::String kor = u8"KOR";
			static inline const juce::String bypass = u8"Bypass";

			// アタックが登り着くレベル (4.5.0)
			static inline const juce::String alParts = u8"AL";
			static inline const juce::String useAl = u8"USE AL";
			static inline const juce::String al = u8"AL";
		}
	}

	namespace Utility
	{
		// アルゴリズムマトリックスのダイアログを開く (4.5.0)
		static inline const I18n::Text algMatrixEdit{ u8"編集", u8"Edit" };
		static inline const juce::String bcLevel = u8"Level -> All Ch";
		static inline const juce::String opLfoFileImport = u8"[IM]OP LFO";
		static inline const juce::String opLfoFileExport = u8"[EX]OP LFO";
		static inline const juce::String lfoFileImport = u8"[IM]LFO";
		static inline const juce::String lfoFileExport = u8"[EX]LFO";
		static inline const juce::String ampEnvFileImport = u8"[IM]Amp Env";
		static inline const juce::String ampEnvFileExport = u8"[EX]Amp Env";
		static inline const juce::String pitchEnvFileImport = u8"[IM]Pitch Env";
		static inline const juce::String pitchEnvFileExport = u8"[EX]Pitch Env";
		static inline const juce::String detuneFileImport = u8"[IM]Detune";
		static inline const juce::String detuneFileExport = u8"[EX]Detune";
		static inline const juce::String unisonFileImport = u8"[IM]Unison";
		static inline const juce::String unisonFileExport = u8"[EX]Unison";
		static inline const juce::String qualityFileImport = u8"[IM]Quality";
		static inline const juce::String qualityFileExport = u8"[EX]Quality";
		static inline const juce::String pcmPlayFileImport = u8"[IM]PCM Play";
		static inline const juce::String pcmPlayFileExport = u8"[EX]PCM Play";
		static inline const juce::String toneNoiseFileImport = u8"[IM]Tone/Noise";
		static inline const juce::String toneNoiseFileExport = u8"[EX]Tone/Noise";
	}
}
