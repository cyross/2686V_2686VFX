// OP24 を GPU で鳴らす OpenCL C (4.5.0)
//
// CPU の Op24Core::getSample / Op24Operator::getSample / Op24Adddr::advanceEnvelope /
// calcWaveform を、GPU で回せる範囲 (Op24GpuEngine::eligible が通したもの) だけ写したもの。
// 式は CPU と同じ順に書いてあるが、sin などの丸めが違うので、出力は 1 サンプルずつは一致しない。
//
// ■ 声 1 つを 32 本で鳴らす
// 声 1 つにワークグループ 1 つ (32 本) を当て、オペレーター 1 つを 1 本が受け持つ。
// 1 本で 24 個を順に回すと、ブロックの長さのうちに終わらない (24 OP にしたとき 1 ブロック 20ms ほど掛かった)。
// 互いの出力を使わないオペレーターは同じ段でいっしょに回し、使うものだけ段を分ける。
// 段の分け方は CPU が値の組を写すときに決める (Op24GpuEngine の fillParams)。
//
// 並び (struct) は Op24GpuTypes.h と同じ。片方を変えたら必ずもう片方も変えること。
#pragma once

namespace Op24Gpu
{
	// MSVC は 1 つの文字列の長さに上限があるので、いくつかに分けて書く
	inline constexpr const char* kernelSourceParts[] = {
R"CL(
#pragma OPENCL EXTENSION cl_khr_fp64 : enable
#pragma OPENCL FP_CONTRACT OFF

#define OPS 24
#define WIDE_STATE 21 // FmOpWide::stateSize
#define MAX_SEGMENTS 16

#define FLAG_START 1
#define FLAG_RELEASE 2

#define OP_BYPASS 1
#define OP_AL 2
#define OP_ZERO_DECAY 4
#define OP_KOR 8
#define OP_XOF 16
#define OP_CURVE_PATH 32
#define OP_RUN 64
#define OP_MASK 128
#define OP_CURVE_LINEAR 256
#define OP_PITCH 512
#define OP_PITCH_KEEP 1024
#define OP_PITCH_DR_ZERO 2048
#define OP_PITCH_CURVE_LINEAR 4096

#define ST_IDLE 0
#define ST_ATTACK 1
#define ST_DECAY 2
#define ST_SUSTAIN 3
#define ST_RELEASE 4

typedef struct {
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
	float ampConst;
	int wave;
	int flags;
	float pitchAttackDelta;
	float pitchDecayDelta;
	float pitchReleaseDelta;
	float pitchStl;
	float pitchAtl;
	float pitchSsl;
	float pitchRll;
	float pitchEnd;
} OpParams;

typedef struct {
	OpParams op[OPS];
	double stepSize;
	float modAmt[OPS][OPS];
	float fbAmt[OPS][OPS];
	float outLevel[OPS];
	uchar modSrc[OPS][OPS];
	uchar fbSrc[OPS][OPS];
	int modCount[OPS];
	int fbCount[OPS];
	int stage[OPS];
	int stageCount;
	int pad;
	float level;
	float quantSteps;
	float panL;
	float panR;
	float gainComp;
	float coreAmp;
	int interpMode;
	float tapGain;
	float opGainL[OPS];
	float opGainR[OPS];
	float opLpfCoef[OPS];
	float opWide[OPS];
	int opStereo;
	int stereoPad;
} VoiceParams;

typedef struct {
	double phase[OPS];
	double rateAcc;
	float level[OPS];
	float progress[OPS];
	float attackStart[OPS];
	float releaseStart[OPS];
	float fb1[OPS];
	float fb2[OPS];
	float pitchProgress[OPS];
	float pitchCents[OPS];
	float pitchReleaseStart[OPS];
	float interp[4];
	float interpR[4];
	float opLpf[OPS];
	float opWideState[OPS][WIDE_STATE];
	float lastSample;
	float prevSample;
	int envState[OPS];
	int pitchState[OPS];
	int alive;
	int pad;
} VoiceState;

// オペレーター 1 つの、鳴らしながら変わる状態 (受け持つ 1 本が手元に持つ)。
// fb1・fb2 はほかのオペレーターも読むので、ワークグループで分け合う (__local) 側に置く
typedef struct {
	double phase;
	float level;
	float progress;
	float attackStart;
	float releaseStart;
	float pitchProgress;
	float pitchCents;
	float pitchReleaseStart;
	int envState;
	int pitchState;
} OpState;

typedef struct {
	int start;
	int count;
	int flags;
	int paramSet;
	float bend;
	int initIndex;
} Segment;

// FmOpWide。同じ音から、位相が 90 度違う 2 本を作る
__constant float WIDE_COEF[2][4] = {
	{ 0.47940086558884f, 0.87621849353931f, 0.97659758950819f, 0.99749925593555f },
	{ 0.16175849836770f, 0.73302893234149f, 0.94534970032911f, 0.99059915668453f }
};

float widePass(float x, int path, float* h)
{
	for (int s = 0; s < 4; ++s) {
		const float y = WIDE_COEF[path][s] * (x + h[s * 2 + 3]) - h[s * 2 + 1];
		h[s * 2 + 1] = h[s * 2];
		h[s * 2] = x;
		x = y;
	}
	h[9] = h[8];
	h[8] = x;
	return x;
}

// CurveCore::processAudio。カーブが切なら進み具合をそのまま返す。
// 入っていて線形 (Linear) なら、両端のごく近くだけ 0・1 へ寄せる (CurveCore::processRawWith と同じ)
float curveY(float x, int flags)
{
	float s = clamp(x, 0.0f, 1.0f);
	if (isnan(s)) return 0.0f;
	if (flags & OP_CURVE_LINEAR) {
		if (s <= 1e-5f) return 0.0f;
		if (s >= 1.0f - 1e-5f) return 1.0f;
	}
	return s;
}

// Op24Adddr::advanceEnvelope
float advanceEnv(const OpParams* p, OpState* s, float cur)
{
	const int flags = p->flags;

	if (flags & OP_BYPASS) return 1.0f;

	const float peak = (flags & OP_AL) ? p->al : 1.0f;

	if (!(flags & OP_CURVE_PATH)) {
		float limitLevel = 0.0f;

		switch (s->envState) {
		case ST_IDLE:
			return cur;
		case ST_ATTACK:
			cur += p->attackInc;
			if (cur >= peak) {
				cur = peak;
				s->envState = ST_DECAY;
			}
			return cur;
		case ST_DECAY:
			limitLevel = p->sustain;
			if (flags & OP_ZERO_DECAY) {
				cur = (flags & OP_AL) ? p->al : 1.0f;
				s->envState = ST_SUSTAIN;
			}
			else if ((flags & OP_AL) && cur < limitLevel) {
				if (p->decayDec > 0.0f) {
					cur += p->decayDec;
					if (cur >= limitLevel) {
						cur = limitLevel;
						s->envState = ST_SUSTAIN;
					}
				}
			}
			else if (cur > limitLevel) {
				if (p->decayDec > 0.0f) {
					cur -= p->decayDec;
					if (cur <= limitLevel) {
						cur = limitLevel;
						s->envState = ST_SUSTAIN;
					}
				}
			}
			else {
				cur = limitLevel;
				s->envState = ST_SUSTAIN;
			}
			return cur;
		case ST_SUSTAIN:
			if (p->sustainRateDec > 0.0f) {
				cur -= p->sustainRateDec;
				if (cur <= 0.001f) {
					cur = 0.0f;
					s->envState = ST_IDLE;
				}
			}
			return cur;
		case ST_RELEASE:
			s->progress += p->releaseTimeInc;
			if (s->progress >= 1.0f) {
				s->progress = 0.0f;
				s->envState = ST_IDLE;
				return 0.0f;
			}
			cur -= p->currentReleaseDec;
			if (cur <= 0.001f) {
				cur = 0.0f;
				s->envState = ST_IDLE;
			}
			return cur;
		}

		return cur;
	}

	{
		float limitLevel = 0.0f;
		float y = 0.0f;
		float startLevel = 0.0f;
		float outLevel = 0.0f;
		float totalDecayRange = 0.0f;

		switch (s->envState) {
		case ST_IDLE:
			return cur;
		case ST_ATTACK:
			if (s->progress == 0.0f) s->attackStart = cur;
			s->progress += p->attackInc;
			y = curveY(s->progress, flags);
			outLevel = s->attackStart + (peak - s->attackStart) * y;
			if (s->progress >= 1.0f) {
				s->progress = 0.0f;
				s->envState = ST_DECAY;
				outLevel = peak;
			}
			return outLevel;
		case ST_DECAY:
			limitLevel = p->sustain;
			if (flags & OP_ZERO_DECAY) {
				s->envState = ST_SUSTAIN;
				s->progress = 0.0f;
				return peak;
			}
			totalDecayRange = peak - limitLevel;
			if ((flags & OP_AL) ? fabs(totalDecayRange) <= 0.001f : totalDecayRange <= 0.001f) {
				s->envState = ST_SUSTAIN;
				s->progress = 0.0f;
				return limitLevel;
			}
			s->progress += p->decayDec;
			if (s->progress >= 1.0f) {
				s->progress = 0.0f;
				s->envState = ST_SUSTAIN;
				return limitLevel;
			}
			y = curveY(s->progress, flags);
			return peak - (y * totalDecayRange);
		case ST_SUSTAIN:
			if (p->sustainRateDec <= 0.0f || p->sustain <= 0.0001f) return cur;
			startLevel = p->sustain;
			if (startLevel <= 0.001f) {
				s->envState = ST_IDLE;
				s->progress = 0.0f;
				return 0.0f;
			}
			s->progress += p->sustainRateDec;
			if (s->progress >= 1.0f) {
				s->progress = 0.0f;
				s->envState = ST_IDLE;
				return 0.0f;
			}
			y = curveY(s->progress, flags);
			return startLevel - (y * startLevel);
		case ST_RELEASE:
			if (s->progress == 0.0f) s->releaseStart = cur;
			if (s->releaseStart <= 0.001f) {
				s->envState = ST_IDLE;
				s->progress = 0.0f;
				return 0.0f;
			}
			s->progress += p->releaseDec;
			if (s->progress >= 1.0f) {
				s->progress = 0.0f;
				s->envState = ST_IDLE;
				return 0.0f;
			}
			if (flags & OP_KOR) return s->releaseStart;
			y = curveY(s->progress, flags);
			return s->releaseStart - (y * s->releaseStart);
		}
	}

	return cur;
}
)CL",
R"CL(
#define PI_F 3.14159265358979323846f

int isOddQuad(float phase) { return phase < 0.25f || (phase >= 0.5f && phase < 0.75f); }
float doubleSine(float p) { return sin(p * 2.0f); }
float halfLevelSign(float sine) { if (sine > 0.5f) return 0.5f; if (sine < -0.5f) return -0.5f; return sine; }
float triangleW(float phase) { float v = phase * 4.0f; if (phase < 0.25f) return v; if (phase < 0.75f) return 2.0f - v; return v - 4.0f; }
float dsTriangle(float phase) { float q = phase >= 0.5f ? phase - 0.5f : phase; float v = q * 8.0f; if (q < 0.125f) return v; if (q < 0.375f) return 2.0f - v; return v - 4.0f; }
float diagramW(float phase) { float v = phase * 2.0f; if (phase < 0.5f) return v; return v - 2.0f; }
float dsDiagram(float phase) { float q = phase >= 0.5f ? phase - 0.5f : phase; float v = q * 4.0f; if (q < 0.25f) return v; return v - 2.0f; }
float absHalfSawUp(float phase) { float v = phase * 2.0f; if (phase < 0.5f) return v; return v - 1.0f; }
float dsAbsHalfSawUp(float phase) { float q = phase >= 0.5f ? phase - 0.5f : phase; float v = q * 4.0f; if (q < 0.25f) return v; return v - 1.0f; }
float reverseSign(float phase, float nP)
{
	float s2 = sin(phase + 0.5f * PI_F);
	if (nP < 0.25f) return 1.0f - s2;
	if (nP < 0.5f) return 1.0f + s2;
	if (nP < 0.75f) return -1.0f - s2;
	return s2 - 1.0f;
}
float doubleReverseSine(float phase, float nP)
{
	float s2 = sin((phase + 0.75f * PI_F) * 2.0f);
	if (nP < 0.125f) return 1.0f + s2;
	if (nP < 0.25f) return 1.0f - s2;
	if (nP < 0.375f) return s2 - 1.0f;
	return -1.0f - s2;
}

// Op24Operator::calcWaveform (PCM・WT・WT2 を除く)
float waveform(double phase, int wave)
{
	float p = (float)((phase - floor(phase)) * 6.283185307179586476925286766559);
	float s = sin(p);
	float n = p / (2.0f * PI_F);
	float val = 0.0f;
	float sign = 0.0f;
	uchar pi = 0;

	switch (clamp(wave, 0, 72)) {
	case 0: return s;
	case 1: return n < 0.5f ? s : 0.0f;
	case 2: return fabs(s);
	case 3: return isOddQuad(n) ? fabs(s) : 0.0f;
	case 4: return n < 0.5f ? doubleSine(p) : 0.0f;
	case 5: return n < 0.5f ? fabs(doubleSine(p)) : 0.0f;
	case 6: return n < 0.5f ? 1.0f : -1.0f;
	case 7: val = 1.0f - n * 2.0f; return val * val * val;
	case 8: return halfLevelSign(s);
	case 9: return n < 0.5f ? halfLevelSign(s) : 0.0f;
	case 10: return fabs(halfLevelSign(s));
	case 11: return isOddQuad(n) ? fabs(halfLevelSign(s)) : 0.0f;
	case 12: return n < 0.5f ? sin(p * 2.0f) * 0.5f : 0.0f;
	case 13: return n < 0.5f ? fabs(sin(p * 2.0f)) * 0.5f : 0.0f;
	case 14: return n < 0.5f ? 1.0f : 0.0f;
	case 15: return 0.0f;
	case 16: return triangleW(n);
	case 17: return n < 0.5f ? triangleW(n) : 0.0f;
	case 18: return fabs(triangleW(n));
	case 19: return isOddQuad(n) ? fabs(triangleW(n)) : 0.0f;
	case 20: return n < 0.5f ? dsTriangle(n) : 0.0f;
	case 21: return n < 0.5f ? fabs(dsTriangle(n)) : 0.0f;
	case 22: return isOddQuad(n) ? 1.0f : 0.0f;
	case 23: return 0.0f;
	case 24: return diagramW(n);
	case 25: return n < 0.5f ? diagramW(n) : 0.0f;
	case 26: return absHalfSawUp(n);
	case 27: return isOddQuad(n) ? absHalfSawUp(n) : 0.0f;
	case 28: return n < 0.5f ? dsDiagram(n) : 0.0f;
	case 29: return n < 0.5f ? dsAbsHalfSawUp(n) : 0.0f;
	case 30: return n < 0.25f ? 1.0f : 0.0f;
	case 31: return 0.0f;
	case 32: return n < 0.5f ? fabs(sin(p * 2.0f)) : 0.0f;
	case 33:
		sign = (n < 0.5f) ? 1.0f : -1.0f;
		val = 1.0f - fabs(s);
		val *= val;
		val *= val;
		return sign * (1.0f - val);
	case 34: return 1.0f - n * 2.0f;
	case 35: return n * 2.0f - 1.0f;
	case 36: return (1.0f - n * 2.0f) * 0.5f + s * 0.5f;
	case 37: return n < 0.25f ? 1.0f : -1.0f;
	case 38: return n < 0.125f ? 1.0f : -1.0f;
	case 39: return n < 0.0625f ? 1.0f : -1.0f;
	case 40: return tanh(s * 5.0f);
	case 41: val = n - 0.5f; return exp(-100.0f * val * val) * 2.0f - 1.0f;
	case 42: return sin(p) + sin(p * 3.0f) * 0.5f + sin(p * 5.0f) * 0.25f;
	case 43: return (1.0f - n * 2.0f) * sin(p * 4.0f);
	case 44: return (1.0f - n * 2.0f) * sin(p * 8.0f);
	case 45: val = (n < 0.5f ? (4.0f * n - 1.0f) : (3.0f - 4.0f * n)); return val * sin(p * 3.0f);
	case 46: return s * s * s;
	case 47: return sin(p) * sin(p * 2.0f);
	case 48: return s + 0.5f * sin(p * 2.0f) + 0.25f * sin(p * 4.0f);
	case 49: return s * cos(p * 2.5f);
	case 50: return sin(p) * sin(p * 1.414f);
	case 51: return sin(p) * cos(p * 0.5f);
	case 52: return sin(p * 13.0f) * cos(p * 7.0f) * sin(p * 2.0f);
	case 53: return (1.0f - cos(p)) * sin(p * 5.0f) * 0.5f;
	case 54: return (1.0f - cos(p)) * sin(p * 9.0f) * 0.5f;
	case 55: return round(s * 2.0f) / 2.0f;
	case 56: return round(s * 4.0f) / 4.0f;
	case 57:
		val = s * 1.5f;
		if (val > 1.0f) return 2.0f - val;
		if (val < -1.0f) return -2.0f - val;
		return val;
	case 58: val = s * 2.5f; return sin(val * (PI_F * 0.5f));
	case 59: pi = (uchar)(n * 255.0f); pi = (uchar)(pi ^ (pi >> 1)); return ((float)pi / 255.0f) * 2.0f - 1.0f;
	case 60: pi = (uchar)(n * 255.0f); pi = (uchar)(pi & (pi << 1)); return ((float)pi / 255.0f) * 2.0f - 1.0f;
	case 61: return sin(p + 1.0f * sin(p));
	case 62: return sin(p + 2.0f * sin(p));
	case 63: return reverseSign(p, n);
	case 64: return n < 0.5f ? s : 0.0f;
	case 65: return n < 0.5f ? reverseSign(p, n) : 0.0f;
	case 66: return n < 0.5f ? doubleSine(p) : 0.0f;
	case 67: return n < 0.5f ? doubleReverseSine(p, n) : 0.0f;
	case 68: return n < 0.5f ? fabs(doubleSine(p)) : 0.0f;
	case 69: return n < 0.5f ? fabs(doubleReverseSine(p, n)) : 0.0f;
	case 70: val = triangleW(n); return val * val * val;
	case 71:
		val = triangleW(n);
		sign = (val >= 0.0f) ? 1.0f : -1.0f;
		val = fabs(val);
		return sign * (1.0f - sqrt(fmax(0.0f, 1.0f - val * val)));
	case 72:
		val = fmod(n * 2.0f, 1.0f);
		sign = (n < 0.5f) ? 1.0f : -1.0f;
		return sign * exp(-val * 8.0f);
	default:
		return s;
	}
}
)CL",
R"CL(
// Op24Operator::getSample (GPU で回せる範囲)
// セントを位相の速さへ掛ける (PitchAdsrEnv と同じく、0 セントなら掛けない)
float applyCents(float pd, float cents)
{
	if (cents != 0.0f) pd *= (float)pow(2.0, (double)(cents / 1200.0f));
	return pd;
}

// PitchAdsrEnv::advance (入っていてバイパスでないときだけ呼ぶ)
float advancePitch(const OpParams* p, OpState* s, float pd)
{
	const int flags = p->flags;
	const int keep = flags & OP_PITCH_KEEP;
	const int curve = (flags & OP_PITCH_CURVE_LINEAR) ? OP_CURVE_LINEAR : 0;

	switch (s->pitchState) {
	case ST_IDLE:
		return applyCents(pd, s->pitchCents);
	case ST_ATTACK:
		s->pitchProgress += p->pitchAttackDelta;
		if (s->pitchProgress >= 1.0f) {
			s->pitchProgress = 0.0f;
			s->pitchCents = p->pitchAtl;
			s->pitchState = ST_DECAY;
		}
		else if (!keep) {
			s->pitchCents = p->pitchStl + (p->pitchAtl - p->pitchStl) * curveY(s->pitchProgress, curve);
		}
		return applyCents(pd, s->pitchCents);
	case ST_DECAY:
		if (flags & OP_PITCH_DR_ZERO) {
			s->pitchCents = p->pitchAtl;
		}
		else {
			s->pitchProgress += p->pitchDecayDelta;
			if (s->pitchProgress >= 1.0f) {
				s->pitchProgress = 0.0f;
				s->pitchCents = p->pitchSsl;
				s->pitchState = ST_SUSTAIN;
			}
			else if (!keep) {
				s->pitchCents = p->pitchAtl + (p->pitchSsl - p->pitchAtl) * curveY(s->pitchProgress, curve);
			}
		}
		return applyCents(pd, s->pitchCents);
	case ST_SUSTAIN:
		s->pitchCents = p->pitchSsl;
		return applyCents(pd, s->pitchCents);
	case ST_RELEASE:
		s->pitchProgress += p->pitchReleaseDelta;
		if (s->pitchProgress >= 1.0f) {
			s->pitchProgress = 1.0f;
			s->pitchCents = p->pitchEnd;
			s->pitchState = ST_IDLE;
		}
		else if (!keep) {
			s->pitchCents = s->pitchReleaseStart + (p->pitchRll - s->pitchReleaseStart) * curveY(s->pitchProgress, curve);
		}
		return applyCents(pd, s->pitchCents);
	}

	return pd;
}

float opSample(const OpParams* p, OpState* s, __local float* fb1, __local float* fb2, int i, float modulator, float fbModulator, float bend)
{
	const int bypass = p->flags & OP_BYPASS;

	if (bypass) {
		if (s->envState == ST_RELEASE) {
			s->envState = ST_IDLE;
			s->pitchState = ST_IDLE;
			fb1[i] = 0.0f;
			fb2[i] = 0.0f;
			return 0.0f;
		}
	}
	else if (s->envState == ST_IDLE) {
		s->pitchState = ST_IDLE;
		fb1[i] = 0.0f;
		fb2[i] = 0.0f;
		return 0.0f;
	}

	float envVal = 1.0f;

	if (!bypass) {
		s->level = advanceEnv(p, s, s->level);
		envVal *= s->level;
	}

	float feedbackPhaseOffset = 0.0f;
	if (p->fbScale != 0.0f && fbModulator != 0.0f) feedbackPhaseOffset = fbModulator * p->fbScale;

	float currentPhaseDelta = (float)(p->phaseDelta * (double)bend);
	if (p->flags & OP_PITCH) currentPhaseDelta = advancePitch(p, s, currentPhaseDelta);

	envVal *= p->ampConst;

	const double modulatedPhase = s->phase + (double)(modulator * 2.0f) + (double)feedbackPhaseOffset;
	const float rawWave = waveform(modulatedPhase, p->wave);
	const float output = rawWave * envVal * p->targetLevel;

	fb2[i] = fb1[i];
	fb1[i] = output;

	s->phase += (double)(currentPhaseDelta * p->pcmSpeed);
	while (s->phase >= 1.0) s->phase -= 1.0;
	while (s->phase < 0.0) s->phase += 1.0;

	return output;
}

// SynthInterp::process
float interpProcess(int mode, float s_m1, float s_0, float s_1, float s_2, float frac)
{
	switch (mode) {
	case 0:
		return (frac < 0.5f) ? s_0 : s_1;
	case 2: {
		const float c0 = s_0;
		const float c1 = 0.5f * (s_1 - s_m1);
		const float c2 = s_m1 - 2.5f * s_0 + 2.0f * s_1 - 0.5f * s_2;
		const float c3 = 0.5f * (s_2 - s_m1) + 1.5f * (s_0 - s_1);
		return ((c3 * frac + c2) * frac + c1) * frac + c0;
	}
	case 3:
		return s_0;
	case 4: {
		const float mu2 = (1.0f - cos(frac * 3.14159265358979323846f)) * 0.5f;
		return s_0 * (1.0f - mu2) + s_1 * mu2;
	}
	case 5: {
		const float c0 = (s_m1 + 4.0f * s_0 + s_1) / 6.0f;
		const float c1 = (s_1 - s_m1) / 2.0f;
		const float c2 = (s_m1 - 2.0f * s_0 + s_1) / 2.0f;
		const float c3 = (s_2 - 3.0f * s_1 + 3.0f * s_0 - s_m1) / 6.0f;
		return ((c3 * frac + c2) * frac + c1) * frac + c0;
	}
	case 6: {
		const float l_m1 = -frac * (frac - 1.0f) * (frac - 2.0f) / 6.0f;
		const float l_0 = (frac + 1.0f) * (frac - 1.0f) * (frac - 2.0f) / 2.0f;
		const float l_1 = -(frac + 1.0f) * frac * (frac - 2.0f) / 2.0f;
		const float l_2 = (frac + 1.0f) * frac * (frac - 1.0f) / 6.0f;
		return s_m1 * l_m1 + s_0 * l_0 + s_1 * l_1 + s_2 * l_2;
	}
	case 1:
	default:
		return s_0 + (s_1 - s_0) * frac;
	}
}
)CL",
R"CL(
// 押したときの状態・続きの状態を、受け持つオペレーターの分だけ読む
void loadOp(__global const VoiceState* src, OpState* o, __local float* fb1, __local float* fb2, int i)
{
	o->phase = src->phase[i];
	o->level = src->level[i];
	o->progress = src->progress[i];
	o->attackStart = src->attackStart[i];
	o->releaseStart = src->releaseStart[i];
	o->pitchProgress = src->pitchProgress[i];
	o->pitchCents = src->pitchCents[i];
	o->pitchReleaseStart = src->pitchReleaseStart[i];
	o->envState = src->envState[i];
	o->pitchState = src->pitchState[i];
	fb1[i] = src->fb1[i];
	fb2[i] = src->fb2[i];
}

// 声 1 つにワークグループ 1 つ (LANES 本)。i 本目がオペレーター i を受け持つ。
// ブロックの区切りを順に回し、声ごとの出力 (L・R) を書く
#define LANES 32

__kernel __attribute__((reqd_work_group_size(LANES, 1, 1)))
void render(__global VoiceState* states,
            __global const VoiceParams* params,
            __global const VoiceState* inits,
            __global const Segment* segments,
            __global const int* segmentCounts,
            __global float* voiceOut,
            __global int* aliveOut,
            int voices, int n, int stride)
{
	const int v = get_group_id(0);
	const int lane = get_local_id(0);
	if (v >= voices) return;

	__local float cur[OPS];
	__local float carrier[OPS];  // OP STEREO の、フィルターを通したキャリアの音
	__local float side[OPS];     // OP STEREO の、左へ足して右から引く音
	__local float fb1[OPS];
	__local float fb2[OPS];
	__local int playing[2][LANES];

	__global float* outL = voiceOut + (size_t)v * 2 * stride;
	__global float* outR = outL + stride;

	for (int k = lane; k < n; k += LANES) {
		outL[k] = 0.0f;
		outR[k] = 0.0f;
	}

	const int count = segmentCounts[v];

	if (count == 0) {
		if (lane == 0) aliveOut[v] = states[v].alive;
		return;
	}

	const int mine = lane < OPS;
	const int i = mine ? lane : 0;

	// 受け持つオペレーターの状態と値。声全体の状態 (レート変換・補間) は、どの本も同じに持って同じに進める
	OpState o;
	OpParams P;
	int stage = -1;
	int pIndex = -1;

	if (mine) loadOp(&states[v], &o, fb1, fb2, i);

	double rateAcc = states[v].rateAcc;
	float interp0 = states[v].interp[0];
	float interp1 = states[v].interp[1];
	float interp2 = states[v].interp[2];
	float interp3 = states[v].interp[3];
	float interpR0 = states[v].interpR[0];
	float interpR1 = states[v].interpR[1];
	float interpR2 = states[v].interpR[2];
	float interpR3 = states[v].interpR[3];
	float opLpf = mine ? states[v].opLpf[i] : 0.0f;
	float opWide[WIDE_STATE];
	for (int h = 0; h < WIDE_STATE; ++h) opWide[h] = mine ? states[v].opWideState[i][h] : 0.0f;
	float lastSample = states[v].lastSample;
	float prevSample = states[v].prevSample;
	int alive = states[v].alive;

	// 書いた 0 を、出力を足す 0 本目が読む前に行き渡らせる
	barrier(CLK_GLOBAL_MEM_FENCE | CLK_LOCAL_MEM_FENCE);

	for (int r = 0; r < count; ++r) {
		const Segment g = segments[v * MAX_SEGMENTS + r];
		__global const VoiceParams* vp = params + g.paramSet;

		if (g.paramSet != pIndex) {
			pIndex = g.paramSet;
			if (mine) {
				P = vp->op[i];
				stage = vp->stage[i];
			}
		}

		if (g.flags & FLAG_START) {
			__global const VoiceState* init = &inits[g.initIndex];
			if (mine) loadOp(init, &o, fb1, fb2, i);
			rateAcc = init->rateAcc;
			interp0 = init->interp[0];
			interp1 = init->interp[1];
			interp2 = init->interp[2];
			interp3 = init->interp[3];
			interpR0 = init->interpR[0];
			interpR1 = init->interpR[1];
			interpR2 = init->interpR[2];
			interpR3 = init->interpR[3];
			if (mine) {
				opLpf = init->opLpf[i];
				for (int h = 0; h < WIDE_STATE; ++h) opWide[h] = init->opWideState[i][h];
			}
			lastSample = init->lastSample;
			prevSample = init->prevSample;
			alive = init->alive;
		}

		if ((g.flags & FLAG_RELEASE) && mine) {
			if (P.flags & OP_PITCH) {
				o.pitchState = ST_RELEASE;
				o.pitchProgress = 0.0f;
				o.pitchReleaseStart = o.pitchCents;
			}
			if (!(P.flags & (OP_XOF | OP_BYPASS))) {
				o.envState = ST_RELEASE;
				o.progress = 0.0f;
			}
		}

		// 読み直した fb1・fb2 を、ほかの本が読む前に行き渡らせる
		barrier(CLK_LOCAL_MEM_FENCE);

		const int stages = vp->stageCount;
		const int stereo = vp->opStereo;

		// 切のあいだは、フィルターの古い状態を残さない
		if (!stereo) opLpf = 0.0f;
		if (!stereo || vp->opWide[i] < 0.0f) {
			for (int h = 0; h < WIDE_STATE; ++h) opWide[h] = 0.0f;
		}

		const int end = min(g.start + g.count, n);

		for (int k = g.start; k < end; ++k) {
			if (!alive) break;

			rateAcc += vp->stepSize;

			while (rateAcc >= 1.0) {
				rateAcc -= 1.0;

				// Op24Core::getSample の、目標レートで 1 点作るところ。
				// 段ごとに、先に変調を読みそろえてから (読む側)、自分の音を作って書く (書く側)。
				// 同じ段にいる後ろのオペレーターの fb1・fb2 は書かれる前の値を読むので、1 本で順に回したときと同じになる
				for (int st = 0; st < stages; ++st) {
					const int go = mine && stage == st;
					float modulator = 0.0f;
					float fbModulator = 0.0f;

					if (go) {
						const int mc = vp->modCount[i];
						for (int m = 0; m < mc; ++m) modulator += cur[vp->modSrc[i][m]] * vp->modAmt[i][m];

						const int fc = vp->fbCount[i];
						for (int f = 0; f < fc; ++f) {
							const int src = vp->fbSrc[i][f];
							fbModulator += ((fb1[src] + fb2[src]) * 0.5f) * vp->fbAmt[i][f];
						}
					}

					barrier(CLK_LOCAL_MEM_FENCE);

					if (go) {
						const float out = opSample(&P, &o, fb1, fb2, i, modulator, fbModulator, g.bend);
						cur[i] = (P.flags & OP_MASK) ? 0.0f : out;

						// FmOpStereo::add の、左右へ分ける手前まで
						if (stereo) {
							float c = cur[i] * vp->outLevel[i];
							if (vp->outLevel[i] > 0.0f && vp->opLpfCoef[i] < 1.0f) {
								opLpf += vp->opLpfCoef[i] * (c - opLpf);
								c = opLpf;
							}
							float w = 0.0f;
							if (vp->outLevel[i] > 0.0f && vp->opWide[i] >= 0.0f) {
								const float m = widePass(c, 0, opWide);
								w = widePass(c, 1, opWide + 10) * vp->opWide[i];
								c = opWide[20];
								opWide[20] = m;
							}
							carrier[i] = c;
							side[i] = w;
						}
					}

					barrier(CLK_LOCAL_MEM_FENCE);
				}

				float finalOut = 0.0f;
				float finalR = 0.0f;

				if (stereo) {
					for (int d = 0; d < OPS; ++d) {
						if (vp->stage[d] < 0 || vp->outLevel[d] <= 0.0f) continue;
						finalOut += (carrier[d] + side[d]) * vp->opGainL[d];
						finalR += (carrier[d] - side[d]) * vp->opGainR[d];
					}
				}
				else {
					for (int d = 0; d < OPS; ++d) {
						if (vp->stage[d] >= 0) finalOut += cur[d] * vp->outLevel[d];
					}
				}

				finalOut *= vp->coreAmp;
				finalOut *= 2.0f;

				if (vp->quantSteps > 0.0f) finalOut = round(finalOut * vp->quantSteps) / vp->quantSteps;

				prevSample = lastSample;
				lastSample = finalOut;
				interp0 = interp1;
				interp1 = interp2;
				interp2 = interp3;
				interp3 = finalOut;

				// OP STEREO の右。切のあいだは左と同じ値を入れておく
				if (stereo) {
					finalR *= vp->coreAmp;
					finalR *= 2.0f;
					if (vp->quantSteps > 0.0f) finalR = round(finalR * vp->quantSteps) / vp->quantSteps;
				}
				else {
					finalR = finalOut;
				}

				interpR0 = interpR1;
				interpR1 = interpR2;
				interpR2 = interpR3;
				interpR3 = finalR;

				// 次の 1 点で cur を書き直す前に、どの本も読み終えている
				barrier(CLK_LOCAL_MEM_FENCE);
			}

			if (lane == 0) {
				const float frac = (float)rateAcc;
				const int mode = vp->interpMode;
				float sample = (mode == 2 || mode == 5 || mode == 6)
					? interpProcess(mode, interp0, interp1, interp2, interp3, frac)
					: interpProcess(mode, interp1, interp2, interp3, interp3, frac);

				sample *= vp->level;
				sample *= vp->gainComp;

				float sampleR = sample;

				if (stereo) {
					sampleR = (mode == 2 || mode == 5 || mode == 6)
						? interpProcess(mode, interpR0, interpR1, interpR2, interpR3, frac)
						: interpProcess(mode, interpR1, interpR2, interpR3, interpR3, frac);
					sampleR *= vp->level;
					sampleR *= vp->gainComp;
				}

				outL[k] += (sample * vp->panL) * vp->tapGain;
				outR[k] += (sampleR * vp->panR) * vp->tapGain;
			}

			// まだ鳴っているオペレーターがあるか。2 つの置き場を交互に使い、読み終える前に書き換えない
			playing[k & 1][lane] = (mine && stage >= 0 && o.envState != ST_IDLE) ? 1 : 0;

			barrier(CLK_LOCAL_MEM_FENCE);

			int any = 0;
			for (int l = 0; l < OPS; ++l) any |= playing[k & 1][l];
			alive = any;
		}
	}

	if (mine) {
		states[v].phase[i] = o.phase;
		states[v].level[i] = o.level;
		states[v].progress[i] = o.progress;
		states[v].attackStart[i] = o.attackStart;
		states[v].releaseStart[i] = o.releaseStart;
		states[v].pitchProgress[i] = o.pitchProgress;
		states[v].pitchCents[i] = o.pitchCents;
		states[v].pitchReleaseStart[i] = o.pitchReleaseStart;
		states[v].envState[i] = o.envState;
		states[v].pitchState[i] = o.pitchState;
		states[v].fb1[i] = fb1[i];
		states[v].fb2[i] = fb2[i];
		states[v].opLpf[i] = opLpf;
		for (int h = 0; h < WIDE_STATE; ++h) states[v].opWideState[i][h] = opWide[h];
	}

	if (lane == 0) {
		states[v].rateAcc = rateAcc;
		states[v].interp[0] = interp0;
		states[v].interp[1] = interp1;
		states[v].interp[2] = interp2;
		states[v].interp[3] = interp3;
		states[v].interpR[0] = interpR0;
		states[v].interpR[1] = interpR1;
		states[v].interpR[2] = interpR2;
		states[v].interpR[3] = interpR3;
		states[v].lastSample = lastSample;
		states[v].prevSample = prevSample;
		states[v].alive = alive;
		aliveOut[v] = alive;
	}
}

// 声ごとの出力を足して、L・R の 2 本にする
__kernel void mix(__global const float* voiceOut, __global float* out, int voices, int n, int stride)
{
	const int k = get_global_id(0);
	if (k >= n) return;

	float l = 0.0f;
	float r = 0.0f;

	for (int v = 0; v < voices; ++v) {
		l += voiceOut[(size_t)v * 2 * stride + k];
		r += voiceOut[(size_t)v * 2 * stride + stride + k];
	}

	out[k] = l;
	out[stride + k] = r;
}
)CL"
	};
}
