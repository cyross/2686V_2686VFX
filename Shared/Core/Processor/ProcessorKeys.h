// オートメーションで使用するパラメータキー(パラメータ名)を構成する文字列を管理

#pragma once

#include <JuceHeader.h>

namespace CPK
{
	static inline const juce::String mode = "MODE";

	namespace Midi
	{
		static inline const juce::String monoMode = "MONO_MODE";
		static inline const juce::String useVelocity = "USE_VELICITY";
		static inline const juce::String pitchResetOnLegato = "PITCH_RESET_LEGATO";
		static inline const juce::String fixedVelocity = "FIXED_VELICITY";
	}

	namespace Wt
	{
		static inline const juce::String wave = "_WAVE";
		static inline const juce::String sampleSize = "_SIZE";
		static inline const juce::String steps = "_STEPS";
		static inline const juce::String interpolate = "_INTERPOLATE";
		static inline const juce::String slot = "_SLOT";
	}

	namespace AdpcmPlus
	{
		// 鳴らす PCM のスロット番号。この頭に番号を足したものが、
		// スロットごとの値の頭になる (ADPCMP_SLOT3_PAN など)。
		static inline const juce::String slot = "_SLOT";
	}

	namespace Wt2
	{
		static inline const juce::String wave = "_WAVE";
		static inline const juce::String sampleSize = "_SIZE";
		static inline const juce::String resolution = "_RES";
	}

	static inline const juce::String custom32 = "_CUSTOM32_";
	static inline const juce::String custom64 = "_CUSTOM64_";
	static inline const juce::String custom128 = "_CUSTOM128_";
	static inline const juce::String custom256 = "_CUSTOM256_";

	static inline const juce::String op = "_OP";

	static inline const juce::String pitchAdsr = "_PITCHENV";
	static inline const juce::String adsr = "_ADSR";
	// SSG SW AMP / PITCH ENV[256]。段の表 (StepTable) の鍵にも使う
	static inline const juce::String ssgSwEnv256 = "_SSGSW256";
	static inline const juce::String ssgSwPEnv256 = "_SSGSWP256";

	static inline const juce::String bypass = "_BYPASS";

	static inline const juce::String level = "_LEVEL";
	static inline const juce::String speed = "_SPEED";
	static inline const juce::String delay = "_DELAY";
	static inline const juce::String vol = "_VOL";

	static inline const juce::String fix = "_FIX";
	static inline const juce::String fixFreq = "_FREQ";

	static inline const juce::String ssgWaveform = "_WAVEFORM";

	static inline const juce::String pcmOffset = "_PCM_OFFSET";
	static inline const juce::String pcmRatio = "_PCM_RATIO";

	// 等速 (OPZX7 のオペレーター)・音色モードと、その端折り方 (4.5.0)
	static inline const juce::String pcmFixedSpeed = "_PCM_FIXED_SPEED";
	static inline const juce::String pcmTone = "_PCM_TONE";
	static inline const juce::String pcmToneFit = "_PCM_TONE_FIT";

	// 1 秒モードと、長いとき・短いときのまとめ方 (4.5.0)
	static inline const juce::String pcmOneSec = "_PCM_ONE_SEC";
	static inline const juce::String pcmOneSecLong = "_PCM_ONE_SEC_LONG";
	static inline const juce::String pcmOneSecShort = "_PCM_ONE_SEC_SHORT";

	static inline const juce::String lpEnable = "_LOOPPOINT_EN";
	static inline const juce::String lpStart = "_LOOPPOINT_ST";
	static inline const juce::String lpEnd = "_LOOPPOINT_END";
	static inline const juce::String lpCount = "_LOOPPOINT_CNT";

	static inline const juce::String mul = "_MUL";
	static inline const juce::String mulRatio = "_MUL_RATIO";
	static inline const juce::String dt = "_DT";
	static inline const juce::String dt2 = "_DT2";
	static inline const juce::String dt3 = "_DT3";

	static inline const juce::String pan = "_PAN";
	static inline const juce::String panpot = "_PANPOT";
	static inline const juce::String panpot_en = "_PANPOT_EN";

	static inline const juce::String note = "_NOTE";
	static inline const juce::String oneShot = "_ONESHOT";
	static inline const juce::String loop = "_LOOP";

	namespace Tn
	{
		static inline const juce::String tone = "_TONE";
		static inline const juce::String noise = "_NOISE";
		static inline const juce::String freq = "_NOISEFREQ";
		static inline const juce::String nON = "_NOISE_ON_NOTE";
		static inline const juce::String mix = "_NOISEMIX";

		// 実機の設定値で決める (SsgRegister)。TONE は鍵盤の周波数へ To から
		// 決まる倍率を掛け、NOISE は N.FREQ の代わりに Tn で決める
		static inline const juce::String toneValueOn = "_TONE_VALUE_ON";
		static inline const juce::String toneValue = "_TONE_VALUE";
		static inline const juce::String noiseValueOn = "_NOISE_VALUE_ON";
		static inline const juce::String noiseValue = "_NOISE_VALUE";
	}

	namespace Fm
	{
		static inline const juce::String alg = "_ALG";
		static inline const juce::String fb = "_FB1";
		static inline const juce::String fb1 = "_FB1";
		static inline const juce::String fb2 = "_FB2";
		static inline const juce::String fb3 = "_FB3";
		static inline const juce::String fb4 = "_FB4";
		static inline const juce::String fb5 = "_FB5";
		static inline const juce::String fb6 = "_FB6";
		static inline const juce::String fb7 = "_FB7";
		static inline const juce::String fb8 = "_FB8";

		// OP24 のフィードバック (4.5.0)。後ろにオペレーターの番号 (1 から) を付ける
		static inline const juce::String fbPrefix = "_FB";

		static inline const juce::String tl = "_TL";

		static inline const juce::String ar = "_AR";
		static inline const juce::String dr = "_DR";
		static inline const juce::String sl = "_SL";
		static inline const juce::String sr = "_SR";
		static inline const juce::String rr = "_RR";

		static inline const juce::String d1r = "_D1R";
		static inline const juce::String d1l = "_D1L";
		static inline const juce::String d2r = "_D2R";

		static inline const juce::String ksEn = "_KS_EN";
		static inline const juce::String ksMode = "_KS_MODE";
		static inline const juce::String ks = "_KS";
		static inline const juce::String ksr = "_KSR";
		static inline const juce::String ksl = "_KSL";
		static inline const juce::String ksrMA7 = "_KSR";
		static inline const juce::String kslMA7 = "_KSL";
		static inline const juce::String ksrOPZ = "_KSR_OPZ";
		static inline const juce::String kslOPZ = "_KSL_OPZ";
		static inline const juce::String ksrOPP = "_KSR_OPP";
		static inline const juce::String kslOPP = "_KSL_OPP";
		static inline const juce::String ksBp = "_KS_BP";
		static inline const juce::String ksLc = "_KS_LC";
		static inline const juce::String ksRc = "_KS_RC";
		static inline const juce::String ksLd = "_KS_LD";
		static inline const juce::String ksRd = "_KS_RD";
		static inline const juce::String ksRs = "_KS_RS";

		static inline const juce::String se = "_SE";
		static inline const juce::String seFreq = "_SEFREQ";

		static inline const juce::String lfoFreq = "_LFO_FREQ";
		static inline const juce::String freqs = "_LFO_FREQS";

		static inline const juce::String am = "_LFO_AM";
		static inline const juce::String vib = "_LFO_VIB";
		static inline const juce::String pm = "_LFO_PM";
		static inline const juce::String amsEn = "_AMS_EN";

		static inline const juce::String pgShape = "_LFO_PG_SHAPE";
		static inline const juce::String egShape = "_LFO_EG_SHAPE";

		static inline const juce::String pmFreq = "_LFO_PM_FREQ";
		static inline const juce::String amFreq = "_LFO_AM_FREQ";
		static inline const juce::String shape = "_LFO_SHAPE";
		static inline const juce::String amSmoothRatio = "_LFO_ASMRT";

		static inline const juce::String pms = "_LFO_PMS";
		static inline const juce::String ams = "_LFO_AMS";
		static inline const juce::String pmd = "_LFO_PMD";
		static inline const juce::String amd = "_LFO_AMD";

		static inline const juce::String n88Amd = "_N88AMD";
		static inline const juce::String n88Ams = "_N88AMS";
		static inline const juce::String n88Pmd = "_N88PMD";
		static inline const juce::String n88Pms = "_N88PMS";

		static inline const juce::String syncDelay = "_LFO_SYNC_DELAY";
		static inline const juce::String pmSyncDelay = "_LFO_PM_SYNC_DELAY";
		static inline const juce::String amSyncDelay = "_LFO_AM_SYNC_DELAY";

		static inline const juce::String ws = "_WS";

		static inline const juce::String eg = "_EG";
		static inline const juce::String egType = "_EG_TYP";

		static inline const juce::String fix = "_FIX";
		static inline const juce::String fixFreq = "_FREQ";
		static inline const juce::String fixFreqTo0 = "_FREQ_TO_0";
		static inline const juce::String fixFreqTo440 = "_FREQ_TO_440";

		static inline const juce::String pcmOffset = "_PCM_OFFSET";
		static inline const juce::String pcmRatio = "_PCM_RATIO";

		static inline const juce::String mask = "_MASK";

		// オペレーター単位のステレオ化 (4.5.0)。opStereo はチャンネル、あとはオペレーターごと
		static inline const juce::String opStereo = "_STEREO_EN";
		static inline const juce::String stereoPan = "_ST_PAN";
		static inline const juce::String stereoDepth = "_ST_DEPTH";
		static inline const juce::String stereoUseWidth = "_ST_WIDTH_EN";
		static inline const juce::String stereoWidth = "_ST_WIDTH";

		static inline const juce::String rgEn = "_R_EN";
		static inline const juce::String rgAr = "_R_AR";
		static inline const juce::String rgDr = "_R_DR";
		static inline const juce::String rgSl = "_R_SL";
		static inline const juce::String rgSr = "_R_SR";
		static inline const juce::String rgRr = "_R_RR";
		static inline const juce::String rgTl = "_R_TL";
		static inline const juce::String rgD1r = "_R_D1R";
		static inline const juce::String rgD1l = "_R_D1L";
		static inline const juce::String rgD2r = "_R_D2R";

		static inline const juce::String sus = "_SUS";
		static inline const juce::String xof = "_XOF";
		static inline const juce::String kor = "_KOR";
		static inline const juce::String bypass = "_AMP_BYPASS";

		// アタックが登り着くレベルと、それを使うか (4.5.0。OPZX7 のオペレーター)
		static inline const juce::String al = "_AL";
		static inline const juce::String alEnable = "_AL_EN";
	};

	namespace Quality {
		static inline const juce::String bit = "_BIT";
		static inline const juce::String rate = "_RATE";
		static inline const juce::String interp = "_INTERP";

		// CHIP DAC。FM 音源と SSG だけが持つ。既定は切れている。
		static inline const juce::String chipDac = "_CHIP_DAC";
	}

	namespace QualityPcm {
		static inline const juce::String mode = "_MODE";
		static inline const juce::String rate = "_RATE";
		static inline const juce::String interp = "_INTERP";

		// ノイズリダクション。どれも既定は切れている。
		static inline const juce::String nrResample = "_NR_RESAMPLE";
		static inline const juce::String nrGate = "_NR_GATE";
		static inline const juce::String nrGateLevel = "_NR_GATE_LV";
		static inline const juce::String nrLpf = "_NR_LPF";
	}

	namespace Unison
	{
		static inline const juce::String voices = "_UNI_VOICES";
		static inline const juce::String detune = "_UNI_DETUNE";
		static inline const juce::String spread = "_UNI_SPREAD";
		static inline const juce::String arpEnable = "_UNI_ARP";
		static inline const juce::String arpFreq = "_UNI_ARPFREQ";
		static inline const juce::String arpSmooth = "_UNI_ARPSMTH";
		// ボイス単位の設定 (末尾に 1〜7 のボイス番号が付く)
		static inline const juce::String paraDistance = "_UNI_PDIST";
		static inline const juce::String paraDetune = "_UNI_PDET";
	}

	namespace Adsr
	{
		static inline const juce::String ar = "_AR";
		static inline const juce::String dr = "_DR";
		static inline const juce::String sl = "_SL";
		static inline const juce::String rr = "_RR";
		static inline const juce::String stl = "_STL";
		static inline const juce::String kor = "_KOR";
		static inline const juce::String endl = "_ENDL";
		static inline const juce::String endlEnable = "_ENDL_EN";

		// アタックが登り着くレベルと、それを使うか (4.5.0)
		static inline const juce::String al = "_AL";
		static inline const juce::String alEnable = "_AL_EN";
	};

	namespace PitchAdsr
	{
		static inline const juce::String enable = "_PITCH_ENABLE";
		static inline const juce::String ar = "_PITCH_AR";
		static inline const juce::String dr = "_PITCH_DR";
		static inline const juce::String rr = "_PITCH_RR";
		static inline const juce::String stl = "_PITCH_STL";
		static inline const juce::String atl = "_PITCH_ATL";
		static inline const juce::String ssl = "_PITCH_SSL";
		static inline const juce::String rll = "_PITCH_RLL";
		static inline const juce::String endl = "_PITCH_ENDL";
		static inline const juce::String endlEnable = "_PITCH_ENDL_EN";
		static inline const juce::String keep = "_PITCH_KEEP";
	};

	namespace SsgSwEnv256
	{
		static inline const juce::String enable = "_SSGSW256_ENABLE";
		static inline const juce::String bypass = "_SSGSW256_BYPASS";
		static inline const juce::String steps = "_SSGSW256_STEPS";
		static inline const juce::String loop = "_SSGSW256_LOOP";
		static inline const juce::String loopTo = "_SSGSW256_LOOPTO";
		static inline const juce::String loopCount = "_SSGSW256_LOOPCNT";
		static inline const juce::String loopMode = "_SSGSW256_LOOPMODE";
		static inline const juce::String stl = "_SSGSW256_STL";
		static inline const juce::String lr = "_SSGSW256_LR";
		static inline const juce::String rr = "_SSGSW256_RR";
		static inline const juce::String endl = "_SSGSW256_ENDL";
		static inline const juce::String endlEnable = "_SSGSW256_ENDL_EN";
		static inline const juce::String keep = "_SSGSW256_KEEP";
		static inline const juce::String strictRate = "_SSGSW256_STRICT_R";
		static inline const juce::String startNow = "_SSGSW256_START_NOW";
		static inline const juce::String tickSync = "_SSGSW256_TSYNC";
	};

	namespace SsgSwPEnv256
	{
		static inline const juce::String enable = "_SSGSWP256_ENABLE";
		static inline const juce::String bypass = "_SSGSWP256_BYPASS";
		static inline const juce::String steps = "_SSGSWP256_STEPS";
		static inline const juce::String loop = "_SSGSWP256_LOOP";
		static inline const juce::String loopTo = "_SSGSWP256_LOOPTO";
		static inline const juce::String loopCount = "_SSGSWP256_LOOPCNT";
		static inline const juce::String loopMode = "_SSGSWP256_LOOPMODE";
		static inline const juce::String stl = "_SSGSWP256_STL";
		static inline const juce::String lr = "_SSGSWP256_LR";
		static inline const juce::String rr = "_SSGSWP256_RR";
		static inline const juce::String endl = "_SSGSWP256_ENDL";
		static inline const juce::String endlEnable = "_SSGSWP256_ENDL_EN";
		static inline const juce::String keep = "_SSGSWP256_KEEP";
		static inline const juce::String strictRate = "_SSGSWP256_STRICT_R";
		static inline const juce::String startNow = "_SSGSWP256_START_NOW";
		static inline const juce::String tickSync = "_SSGSWP256_TSYNC";
	};

	namespace Opzx7Lfo
	{
		static inline const juce::String pmFreq = "_LFO_PM_FREQ";
		static inline const juce::String amFreq = "_LFO_AM_FREQ";
		static inline const juce::String shape = "_LFO_SHAPE";
		static inline const juce::String pgShape = "_LFO_PG_SHAPE";
		static inline const juce::String egShape = "_LFO_EG_SHAPE";
		static inline const juce::String am = "_LFO_AM";
		static inline const juce::String pm = "_LFO_PM";
		static inline const juce::String vib = "_LFO_VIB";
		static inline const juce::String pms = "_LFO_PMS";
		static inline const juce::String ams = "_LFO_AMS";
		static inline const juce::String pmd = "_LFO_PMD";
		static inline const juce::String amd = "_LFO_AMD";
		static inline const juce::String amSmoothRatio = "_LFO_ASMRT";
		static inline const juce::String pmSyncDelay = "_LFO_PM_SYNC_DELAY";
		static inline const juce::String amSyncDelay = "_LFO_AM_SYNC_DELAY";

		// ホールドと部分再生。PM と AM で別に持つ。尻尾は CPK::WaveHold。
		static inline const juce::String pmHoldPrefix = "_LFO_PM";
		static inline const juce::String amHoldPrefix = "_LFO_AM";
	};

	namespace Op24Lfo
	{
		static inline const juce::String pmFreq = "_LFO_PM_FREQ";
		static inline const juce::String amFreq = "_LFO_AM_FREQ";
		static inline const juce::String shape = "_LFO_SHAPE";
		static inline const juce::String pgShape = "_LFO_PG_SHAPE";
		static inline const juce::String egShape = "_LFO_EG_SHAPE";
		static inline const juce::String am = "_LFO_AM";
		static inline const juce::String pm = "_LFO_PM";
		static inline const juce::String vib = "_LFO_VIB";
		static inline const juce::String pms = "_LFO_PMS";
		static inline const juce::String ams = "_LFO_AMS";
		static inline const juce::String pmd = "_LFO_PMD";
		static inline const juce::String amd = "_LFO_AMD";
		static inline const juce::String amSmoothRatio = "_LFO_ASMRT";
		static inline const juce::String pmSyncDelay = "_LFO_PM_SYNC_DELAY";
		static inline const juce::String amSyncDelay = "_LFO_AM_SYNC_DELAY";

		// ホールドと部分再生。PM と AM で別に持つ。尻尾は CPK::WaveHold。
		static inline const juce::String pmHoldPrefix = "_LFO_PM";
		static inline const juce::String amHoldPrefix = "_LFO_AM";
	};

	namespace OplLfo {
		static inline const juce::String am = "_LFO_AM";
		static inline const juce::String vib = "_LFO_VIB";
		static inline const juce::String pms = "_LFO_PMS";
		static inline const juce::String ams = "_LFO_AMS";
		static inline const juce::String pmd = "_LFO_PMD";
		static inline const juce::String amd = "_LFO_AMD";
	}

	namespace OpmLfo {
		static inline const juce::String freq = "_LFO_FREQ";
		static inline const juce::String shape = "_LFO_SHAPE";
		static inline const juce::String pgShape = "_LFO_PG_SHAPE";
		static inline const juce::String egShape = "_LFO_EG_SHAPE";
		static inline const juce::String am = "_LFO_AM";
		static inline const juce::String pm = "_LFO_PM";
		static inline const juce::String pms = "_LFO_PMS";
		static inline const juce::String ams = "_LFO_AMS";
		static inline const juce::String pmd = "_LFO_PMD";
		static inline const juce::String amd = "_LFO_AMD";
		static inline const juce::String amSmoothRatio = "_LFO_ASMRT";
		static inline const juce::String syncDelay = "_LFO_SYNC_DELAY";
		static inline const juce::String amsEn = "_AMS_EN";
	}

	namespace OpnaLfo {
		static inline const juce::String freqs = "_LFO_FREQS";
		static inline const juce::String am = "_LFO_AM";
		static inline const juce::String vib = "_LFO_VIB";
		static inline const juce::String pms = "_LFO_PMS";
		static inline const juce::String ams = "_LFO_AMS";
		static inline const juce::String syncDelay = "_LFO_SYNC_DELAY";
	}

	namespace N88Lfo {
		static inline const juce::String freq = "_LFO_FREQ";
		static inline const juce::String shape = "_LFO_SHAPE";
		static inline const juce::String pgShape = "_LFO_PG_SHAPE";
		static inline const juce::String egShape = "_LFO_EG_SHAPE";
		static inline const juce::String am = "_LFO_AM";
		static inline const juce::String pm = "_LFO_PM";
		static inline const juce::String pms = "_LFO_PMS";
		static inline const juce::String pmd = "_LFO_PMD";
		static inline const juce::String amd = "_LFO_AMD";
		static inline const juce::String amSmoothRatio = "_LFO_ASMRT";
		static inline const juce::String syncDelay = "_LFO_SYNC_DELAY";
		static inline const juce::String ams = "_N88AMS";
	}

	// ホールドと部分再生。どの区分へ付けても同じ尻尾になるよう、
	// 頭に付く印 (holdPrefix) と組み合わせて使う。
	namespace WaveHold {
		static inline const juce::String holdEnable = "_HOLD_EN";
		static inline const juce::String holdCount = "_HOLD_CNT";
		static inline const juce::String holdTarget = "_HOLD_TGT";
		static inline const juce::String holdMin = "_HOLD_MIN";
		static inline const juce::String holdMax = "_HOLD_MAX";
		static inline const juce::String keepEnable = "_KEEP_EN";
		static inline const juce::String waveStart = "_WAVE_ST";
		static inline const juce::String keepStart = "_KEEP_ST";
		static inline const juce::String waveEnd = "_WAVE_ED";
		static inline const juce::String keepEnd = "_KEEP_ED";
	}
	namespace WtMod {
		static inline const juce::String enable = "_MOD_ENABLE";
		static inline const juce::String depth = "_MOD_DEPTH";
		static inline const juce::String speed = "_MOD_SPEED";
		static inline const juce::String shape = "_MOD_SHAPE";
		// 変調波形そのものはプロセッサが持つので、パラメータは
		// 「どのスロットを使うか」だけ。
		static inline const juce::String waveSlot = "_MOD_WAVE_SLOT";
		static inline const juce::String fdsTable = "_MOD_FDS_";
		static inline const juce::String waveSmooth = "_MOD_WAVE_SMOOTH";
		// ホールドと部分再生。尻尾は CPK::WaveHold が持つ。
		static inline const juce::String holdPrefix = "_MOD";
	};

	// WT PITCH MOD と同じ変調波形を音量へ当てるもの。
	// 変調波形スロットはピッチ版と別に持てるよう、置き場所の鍵も分けてある。
	namespace WtAmpMod {
		static inline const juce::String enable = "_AMPMOD_ENABLE";
		static inline const juce::String depth = "_AMPMOD_DEPTH";
		static inline const juce::String speed = "_AMPMOD_SPEED";
		static inline const juce::String shape = "_AMPMOD_SHAPE";
		static inline const juce::String waveSlot = "_AMPMOD_WAVE_SLOT";
		static inline const juce::String fdsTable = "_AMPMOD_FDS_";
		static inline const juce::String waveSmooth = "_AMPMOD_WAVE_SMOOTH";
		static inline const juce::String min = "_AMPMOD_MIN";
		static inline const juce::String max = "_AMPMOD_MAX";
		// ホールドと部分再生。尻尾は CPK::WaveHold が持つ。
		static inline const juce::String holdPrefix = "_AMPMOD";

		// 変調波形の置き場所を引く鍵に付ける尻尾。
		// APVTS のパラメータ名ではなく、プロセッサが持つ表の鍵に使う。
		static inline const juce::String waveStoreSuffix = "_AMPMOD";
	};

	namespace SsgDuty
	{
		static inline const juce::String mode = "_DUTY_MODE";
		static inline const juce::String preset = "_DUTY_PRESET";
		static inline const juce::String var = "_DUTY_VAR";
		static inline const juce::String inv = "_DUTY_INV";
		static inline const juce::String fc = "_DUTY_FC_MODE";
		static inline const juce::String fcFluc = "_DUTY_FC_FLUC";

		// FC / NES (2A03) の鳴り方。FC と合わせて 3 つのうち 1 つだけ入る。
		static inline const juce::String moreFc = "_DUTY_MORE_FC";
		static inline const juce::String moreNes = "_DUTY_MORE_NES";

		// SSG (YM2203 / YM2608B) の鳴り方 (4.3.0)。上の 3 つとも排他
		static inline const juce::String moreSsg = "_DUTY_MORE_SSG";
	};

	namespace SsgTri
	{
		static inline const juce::String keyTrk = "_TRI_KEYTRK";
		static inline const juce::String peak = "_TRI_PEAK";
		static inline const juce::String freq = "_TRI_FREQ";

		// FC (2A03) の三角波の鳴り方 (4.3.0)
		static inline const juce::String moreFc = "_TRI_MORE_FC";
	};

	// SSG のノイズ (4.3.0)
	namespace SsgNoise
	{
		// FC (2A03) のノイズの鳴り方
		static inline const juce::String moreFc = "_NOISE_MORE_FC";
	};

	namespace SsgHwEnv
	{
		static inline const juce::String enable = "_SSGHWENV_ENABLE";
		static inline const juce::String shape = "_SSGHWENV_SHAPE";
		static inline const juce::String period = "_SSGHWENV_PERIOD";
		static inline const juce::String min = "_SSGHWENV_MIN";
		static inline const juce::String max = "_SSGHWENV_MAX";
		static inline const juce::String smooth = "_SSGHWENV_SMOOTH";

		// PERIOD の代わりに実機の設定値 Te で決める (SsgRegister)
		static inline const juce::String valueOn = "_SSGHWENV_VALUE_ON";
		static inline const juce::String value = "_SSGHWENV_VALUE";

		// ホールドと部分再生。尻尾は CPK::WaveHold が持つ。
		static inline const juce::String holdPrefix = "_SSGHWENV";
	};

	// SSG HW ENV の形をピッチへ当てるもの。音量版とは別のパラメータとして
	// 持たせ、同じチャンネル・オペレーターの中で共存できるようにする。
	namespace SsgHwPEnv
	{
		static inline const juce::String enable = "_SSGHWPENV_ENABLE";
		static inline const juce::String shape = "_SSGHWPENV_SHAPE";
		static inline const juce::String period = "_SSGHWPENV_PERIOD";
		static inline const juce::String min = "_SSGHWPENV_MIN";
		static inline const juce::String max = "_SSGHWPENV_MAX";
		static inline const juce::String smooth = "_SSGHWPENV_SMOOTH";

		// PERIOD の代わりに実機の設定値 Te で決める (SsgRegister)
		static inline const juce::String valueOn = "_SSGHWPENV_VALUE_ON";
		static inline const juce::String value = "_SSGHWPENV_VALUE";

		// ホールドと部分再生。尻尾は CPK::WaveHold が持つ。
		static inline const juce::String holdPrefix = "_SSGHWPENV";
	};
};

