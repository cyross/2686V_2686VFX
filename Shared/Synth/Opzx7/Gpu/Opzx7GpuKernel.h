// OPZX7 を GPU で鳴らす OpenCL C (4.5.0)
//
// CPU の Opzx7Core::getSample / Opzx7Operator::getSample / Opzx7Adddr::advanceEnvelope /
// calcWaveform を、GPU で回せる範囲 (Opzx7GpuEngine::eligible が通したもの) だけ写したもの。
// 式は CPU と同じ順に書いてあるが、sin などの丸めが違うので、出力は 1 サンプルずつは一致しない。
//
// 並び (struct) は Opzx7GpuTypes.h と同じ。片方を変えたら必ずもう片方も変えること。
#pragma once

namespace Opzx7Gpu
{
	// MSVC は 1 つの文字列の長さに上限があるので、いくつかに分けて書く
	inline constexpr const char* kernelSourceParts[] = {
R"CL(
#pragma OPENCL EXTENSION cl_khr_fp64 : enable
#pragma OPENCL FP_CONTRACT OFF

#define OPS 8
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
	float mod[OPS][OPS];
	float fbMod[OPS][OPS];
	float outLevel[OPS];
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

// Opzx7Adddr::advanceEnvelope
float advanceEnv(__global const OpParams* p, VoiceState* s, int i, float cur)
{
	const int flags = p->flags;

	if (flags & OP_BYPASS) return 1.0f;

	const float peak = (flags & OP_AL) ? p->al : 1.0f;

	if (!(flags & OP_CURVE_PATH)) {
		float limitLevel = 0.0f;

		switch (s->envState[i]) {
		case ST_IDLE:
			return cur;
		case ST_ATTACK:
			cur += p->attackInc;
			if (cur >= peak) {
				cur = peak;
				s->envState[i] = ST_DECAY;
			}
			return cur;
		case ST_DECAY:
			limitLevel = p->sustain;
			if (flags & OP_ZERO_DECAY) {
				cur = (flags & OP_AL) ? p->al : 1.0f;
				s->envState[i] = ST_SUSTAIN;
			}
			else if ((flags & OP_AL) && cur < limitLevel) {
				if (p->decayDec > 0.0f) {
					cur += p->decayDec;
					if (cur >= limitLevel) {
						cur = limitLevel;
						s->envState[i] = ST_SUSTAIN;
					}
				}
			}
			else if (cur > limitLevel) {
				if (p->decayDec > 0.0f) {
					cur -= p->decayDec;
					if (cur <= limitLevel) {
						cur = limitLevel;
						s->envState[i] = ST_SUSTAIN;
					}
				}
			}
			else {
				cur = limitLevel;
				s->envState[i] = ST_SUSTAIN;
			}
			return cur;
		case ST_SUSTAIN:
			if (p->sustainRateDec > 0.0f) {
				cur -= p->sustainRateDec;
				if (cur <= 0.001f) {
					cur = 0.0f;
					s->envState[i] = ST_IDLE;
				}
			}
			return cur;
		case ST_RELEASE:
			s->progress[i] += p->releaseTimeInc;
			if (s->progress[i] >= 1.0f) {
				s->progress[i] = 0.0f;
				s->envState[i] = ST_IDLE;
				return 0.0f;
			}
			cur -= p->currentReleaseDec;
			if (cur <= 0.001f) {
				cur = 0.0f;
				s->envState[i] = ST_IDLE;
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

		switch (s->envState[i]) {
		case ST_IDLE:
			return cur;
		case ST_ATTACK:
			if (s->progress[i] == 0.0f) s->attackStart[i] = cur;
			s->progress[i] += p->attackInc;
			y = curveY(s->progress[i], flags);
			outLevel = s->attackStart[i] + (peak - s->attackStart[i]) * y;
			if (s->progress[i] >= 1.0f) {
				s->progress[i] = 0.0f;
				s->envState[i] = ST_DECAY;
				outLevel = peak;
			}
			return outLevel;
		case ST_DECAY:
			limitLevel = p->sustain;
			if (flags & OP_ZERO_DECAY) {
				s->envState[i] = ST_SUSTAIN;
				s->progress[i] = 0.0f;
				return peak;
			}
			totalDecayRange = peak - limitLevel;
			if ((flags & OP_AL) ? fabs(totalDecayRange) <= 0.001f : totalDecayRange <= 0.001f) {
				s->envState[i] = ST_SUSTAIN;
				s->progress[i] = 0.0f;
				return limitLevel;
			}
			s->progress[i] += p->decayDec;
			if (s->progress[i] >= 1.0f) {
				s->progress[i] = 0.0f;
				s->envState[i] = ST_SUSTAIN;
				return limitLevel;
			}
			y = curveY(s->progress[i], flags);
			return peak - (y * totalDecayRange);
		case ST_SUSTAIN:
			if (p->sustainRateDec <= 0.0f || p->sustain <= 0.0001f) return cur;
			startLevel = p->sustain;
			if (startLevel <= 0.001f) {
				s->envState[i] = ST_IDLE;
				s->progress[i] = 0.0f;
				return 0.0f;
			}
			s->progress[i] += p->sustainRateDec;
			if (s->progress[i] >= 1.0f) {
				s->progress[i] = 0.0f;
				s->envState[i] = ST_IDLE;
				return 0.0f;
			}
			y = curveY(s->progress[i], flags);
			return startLevel - (y * startLevel);
		case ST_RELEASE:
			if (s->progress[i] == 0.0f) s->releaseStart[i] = cur;
			if (s->releaseStart[i] <= 0.001f) {
				s->envState[i] = ST_IDLE;
				s->progress[i] = 0.0f;
				return 0.0f;
			}
			s->progress[i] += p->releaseDec;
			if (s->progress[i] >= 1.0f) {
				s->progress[i] = 0.0f;
				s->envState[i] = ST_IDLE;
				return 0.0f;
			}
			if (flags & OP_KOR) return s->releaseStart[i];
			y = curveY(s->progress[i], flags);
			return s->releaseStart[i] - (y * s->releaseStart[i]);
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

// Opzx7Operator::calcWaveform (PCM・WT・WT2 を除く)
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
// Opzx7Operator::getSample (GPU で回せる範囲)
// セントを位相の速さへ掛ける (PitchAdsrEnv と同じく、0 セントなら掛けない)
float applyCents(float pd, float cents)
{
	if (cents != 0.0f) pd *= (float)pow(2.0, (double)(cents / 1200.0f));
	return pd;
}

// PitchAdsrEnv::advance (入っていてバイパスでないときだけ呼ぶ)
float advancePitch(__global const OpParams* p, VoiceState* s, int i, float pd)
{
	const int flags = p->flags;
	const int keep = flags & OP_PITCH_KEEP;
	const int curve = (flags & OP_PITCH_CURVE_LINEAR) ? OP_CURVE_LINEAR : 0;

	switch (s->pitchState[i]) {
	case ST_IDLE:
		return applyCents(pd, s->pitchCents[i]);
	case ST_ATTACK:
		s->pitchProgress[i] += p->pitchAttackDelta;
		if (s->pitchProgress[i] >= 1.0f) {
			s->pitchProgress[i] = 0.0f;
			s->pitchCents[i] = p->pitchAtl;
			s->pitchState[i] = ST_DECAY;
		}
		else if (!keep) {
			s->pitchCents[i] = p->pitchStl + (p->pitchAtl - p->pitchStl) * curveY(s->pitchProgress[i], curve);
		}
		return applyCents(pd, s->pitchCents[i]);
	case ST_DECAY:
		if (flags & OP_PITCH_DR_ZERO) {
			s->pitchCents[i] = p->pitchAtl;
		}
		else {
			s->pitchProgress[i] += p->pitchDecayDelta;
			if (s->pitchProgress[i] >= 1.0f) {
				s->pitchProgress[i] = 0.0f;
				s->pitchCents[i] = p->pitchSsl;
				s->pitchState[i] = ST_SUSTAIN;
			}
			else if (!keep) {
				s->pitchCents[i] = p->pitchAtl + (p->pitchSsl - p->pitchAtl) * curveY(s->pitchProgress[i], curve);
			}
		}
		return applyCents(pd, s->pitchCents[i]);
	case ST_SUSTAIN:
		s->pitchCents[i] = p->pitchSsl;
		return applyCents(pd, s->pitchCents[i]);
	case ST_RELEASE:
		s->pitchProgress[i] += p->pitchReleaseDelta;
		if (s->pitchProgress[i] >= 1.0f) {
			s->pitchProgress[i] = 1.0f;
			s->pitchCents[i] = p->pitchEnd;
			s->pitchState[i] = ST_IDLE;
		}
		else if (!keep) {
			s->pitchCents[i] = s->pitchReleaseStart[i] + (p->pitchRll - s->pitchReleaseStart[i]) * curveY(s->pitchProgress[i], curve);
		}
		return applyCents(pd, s->pitchCents[i]);
	}

	return pd;
}

float opSample(__global const OpParams* p, VoiceState* s, int i, float modulator, float fbModulator, float bend)
{
	const int bypass = p->flags & OP_BYPASS;

	if (bypass) {
		if (s->envState[i] == ST_RELEASE) {
			s->envState[i] = ST_IDLE;
			s->pitchState[i] = ST_IDLE;
			s->fb1[i] = 0.0f;
			s->fb2[i] = 0.0f;
			return 0.0f;
		}
	}
	else if (s->envState[i] == ST_IDLE) {
		s->pitchState[i] = ST_IDLE;
		s->fb1[i] = 0.0f;
		s->fb2[i] = 0.0f;
		return 0.0f;
	}

	float envVal = 1.0f;

	if (!bypass) {
		s->level[i] = advanceEnv(p, s, i, s->level[i]);
		envVal *= s->level[i];
	}

	float feedbackPhaseOffset = 0.0f;
	if (p->fbScale != 0.0f && fbModulator != 0.0f) feedbackPhaseOffset = fbModulator * p->fbScale;

	float currentPhaseDelta = (float)(p->phaseDelta * (double)bend);
	if (p->flags & OP_PITCH) currentPhaseDelta = advancePitch(p, s, i, currentPhaseDelta);

	envVal *= p->ampConst;

	const double modulatedPhase = s->phase[i] + (double)(modulator * 2.0f) + (double)feedbackPhaseOffset;
	const float rawWave = waveform(modulatedPhase, p->wave);
	const float output = rawWave * envVal * p->targetLevel;

	s->fb2[i] = s->fb1[i];
	s->fb1[i] = output;

	s->phase[i] += (double)(currentPhaseDelta * p->pcmSpeed);
	while (s->phase[i] >= 1.0) s->phase[i] -= 1.0;
	while (s->phase[i] < 0.0) s->phase[i] += 1.0;

	return output;
}

// Opzx7Core::getSample の、目標レートで 1 点作るところ
void coreTick(__global const VoiceParams* vp, VoiceState* s, float bend)
{
	s->prevSample = s->lastSample;

	float cur[OPS];
	for (int i = 0; i < OPS; ++i) cur[i] = 0.0f;

	float finalOut = 0.0f;
	float finalR = 0.0f;

	for (int d = 0; d < OPS; ++d) {
		__global const OpParams* p = &vp->op[d];

		if (!(p->flags & OP_RUN)) continue;

		float modulator = 0.0f;
		float fbModulator = 0.0f;

		for (int src = 0; src < OPS; ++src) {
			const float a = vp->mod[d][src];
			if (a > 0.0f) modulator += cur[src] * a;
		}

		for (int src = 0; src < OPS; ++src) {
			const float a = vp->fbMod[d][src];
			if (a > 0.0f) fbModulator += ((s->fb1[src] + s->fb2[src]) * 0.5f) * a;
		}

		cur[d] = opSample(p, s, d, modulator, fbModulator, bend);

		if (p->flags & OP_MASK) cur[d] = 0.0f;

		if (!vp->opStereo) {
			finalOut += cur[d] * vp->outLevel[d];
		}
		else if (vp->outLevel[d] > 0.0f) {
			// FmOpStereo::add
			float carrier = cur[d] * vp->outLevel[d];
			if (vp->opLpfCoef[d] < 1.0f) {
				s->opLpf[d] += vp->opLpfCoef[d] * (carrier - s->opLpf[d]);
				carrier = s->opLpf[d];
			}
			float side = 0.0f;
			if (vp->opWide[d] >= 0.0f) {
				float* h = s->opWideState[d];
				const float m = widePass(carrier, 0, h);
				side = widePass(carrier, 1, h + 10) * vp->opWide[d];
				carrier = h[20];
				h[20] = m;
			}
			finalOut += (carrier + side) * vp->opGainL[d];
			finalR += (carrier - side) * vp->opGainR[d];
		}
	}

	finalOut *= vp->coreAmp;
	finalOut *= 2.0f;

	if (vp->quantSteps > 0.0f) finalOut = round(finalOut * vp->quantSteps) / vp->quantSteps;

	s->lastSample = finalOut;
	s->interp[0] = s->interp[1];
	s->interp[1] = s->interp[2];
	s->interp[2] = s->interp[3];
	s->interp[3] = finalOut;

	// OP STEREO の右。切のあいだは左と同じ値を入れておく
	if (vp->opStereo) {
		finalR *= vp->coreAmp;
		finalR *= 2.0f;
		if (vp->quantSteps > 0.0f) finalR = round(finalR * vp->quantSteps) / vp->quantSteps;
	}
	else {
		finalR = finalOut;
	}

	s->interpR[0] = s->interpR[1];
	s->interpR[1] = s->interpR[2];
	s->interpR[2] = s->interpR[3];
	s->interpR[3] = finalR;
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

float interpRead(int mode, const float* h, float frac)
{
	if (mode == 2 || mode == 5 || mode == 6) return interpProcess(mode, h[0], h[1], h[2], h[3], frac);
	return interpProcess(mode, h[1], h[2], h[3], h[3], frac);
}

int anyPlaying(__global const VoiceParams* vp, const VoiceState* s)
{
	for (int i = 0; i < OPS; ++i) {
		if ((vp->op[i].flags & OP_RUN) && s->envState[i] != ST_IDLE) return 1;
	}
	return 0;
}

// 声 1 つにつき 1 本。ブロックの区切りを順に回し、声ごとの出力 (L・R) を書く
__kernel void render(__global VoiceState* states,
                     __global const VoiceParams* params,
                     __global const VoiceState* inits,
                     __global const Segment* segments,
                     __global const int* segmentCounts,
                     __global float* voiceOut,
                     __global int* aliveOut,
                     int voices, int n, int stride)
{
	const int v = get_global_id(0);
	if (v >= voices) return;

	__global float* outL = voiceOut + (size_t)v * 2 * stride;
	__global float* outR = outL + stride;

	for (int k = 0; k < n; ++k) {
		outL[k] = 0.0f;
		outR[k] = 0.0f;
	}

	const int count = segmentCounts[v];

	if (count == 0) {
		aliveOut[v] = states[v].alive;
		return;
	}

	VoiceState s = states[v];

	for (int r = 0; r < count; ++r) {
		const Segment g = segments[v * MAX_SEGMENTS + r];
		__global const VoiceParams* vp = params + g.paramSet;

		if (g.flags & FLAG_START) s = inits[g.initIndex];

		// 切のあいだは、フィルターの古い状態を残さない
		if (!vp->opStereo) {
			for (int i = 0; i < OPS; ++i) s.opLpf[i] = 0.0f;
		}

		for (int i = 0; i < OPS; ++i) {
			if (vp->opStereo && vp->opWide[i] >= 0.0f) continue;
			for (int h = 0; h < WIDE_STATE; ++h) s.opWideState[i][h] = 0.0f;
		}

		if (g.flags & FLAG_RELEASE) {
			for (int i = 0; i < OPS; ++i) {
				const int f = vp->op[i].flags;
				if (f & OP_PITCH) {
					s.pitchState[i] = ST_RELEASE;
					s.pitchProgress[i] = 0.0f;
					s.pitchReleaseStart[i] = s.pitchCents[i];
				}
				if (f & (OP_XOF | OP_BYPASS)) continue;
				s.envState[i] = ST_RELEASE;
				s.progress[i] = 0.0f;
			}
		}

		const int end = min(g.start + g.count, n);

		for (int k = g.start; k < end; ++k) {
			if (!s.alive) break;

			s.rateAcc += vp->stepSize;

			while (s.rateAcc >= 1.0) {
				s.rateAcc -= 1.0;
				coreTick(vp, &s, g.bend);
			}

			const float frac = (float)s.rateAcc;
			float sample = interpRead(vp->interpMode, s.interp, frac) * vp->level;

			sample *= vp->gainComp;

			float sampleR = sample;

			if (vp->opStereo) {
				sampleR = interpRead(vp->interpMode, s.interpR, frac) * vp->level;
				sampleR *= vp->gainComp;
			}

			outL[k] += (sample * vp->panL) * vp->tapGain;
			outR[k] += (sampleR * vp->panR) * vp->tapGain;

			s.alive = anyPlaying(vp, &s);
		}
	}

	states[v] = s;
	aliveOut[v] = s.alive;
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
