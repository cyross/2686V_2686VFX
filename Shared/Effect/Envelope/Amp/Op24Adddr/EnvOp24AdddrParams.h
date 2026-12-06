#pragma once

#include "Shared/Core/Synth/LivePosition.h"

#include "../../../KeyScale/Ma7/KSMa7Params.h"
#include "../../../KeyScale/Opz/KSOpzParams.h"
#include "../../../KeyScale/Ops/KSOpsParams.h"

enum class Op24AdddrKeyScaleMode {
	MA7 = 0,
	OPZ = 1,
	OPS = 2
};

struct Op24RealAdssrParams
{
	float ar = 0.0f;
	float d1r = 0.0f;
	float d2r = 0.0f;
	float d1l = 0.0f;
	float rr = 0.0f;
	float tl = 0.0f;
};

struct Op24RgAdssrParams
{
	int ar = 0;
	int d1r = 0;
	int d2r = 0;
	int d1l = 0;
	int rr = 0;
	int tl = 0;
};

struct Op24AdddrParams
{
	// 鳴っている位置を書く先 (グラフの縦線。4.3.0)。nullptr なら書かない
	LivePosition* live = nullptr;

	bool rgEnable = false;
	Op24RealAdssrParams real;
	Op24RgAdssrParams rg;

	bool ksEn = false;

	Op24AdddrKeyScaleMode ksMode = Op24AdddrKeyScaleMode::MA7;
	KSMa7Params ksMA7;
	KSOpzParams ksOPZ;
	KSOpsParams ksOPS;

	bool sus = false;
	bool xof = false;
	bool kor = false;
	bool bypass = false;

	// アタックが登り着くレベル (AL。4.5.0)。USE AL が切のあいだは、これまでどおり 1.0。
	// TL とは別に掛かる (TL はそのまま、エンベロープの頂上だけを下げる)
	float al = 1.0f;
	bool alEnable = false;
};
