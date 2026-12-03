#pragma once

#include <array>

#include "./DetuneOpnParams.h"

class OpnDetune
{
public:
	// 表は FmToOpzx7Tables.h の写しと突き合わせるテストでも読む
	static const std::array<float, 8> dtScales;
	static const std::array<float, 16> mulScales;
private:

	int detune;

	// SETTINGS の「FM のレートと DT を実機の値にする」(4.5.0)。入っていれば DT を実機の向きと Hz で足す
	bool hardwareDt = false;
	float realDetune;
	int multiple;
	float realMultiple;
public:
	void setParameters(const OpnDetuneParams& params);
	void setHardwareDt(bool on) { hardwareDt = on; }
	float noteOn(float baseFreq) const;
};
