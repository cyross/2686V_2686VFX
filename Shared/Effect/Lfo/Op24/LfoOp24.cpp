#include <JuceHeader.h>
#include <algorithm>

#include "./LfoOp24.h"

Op24LfoCore::Op24LfoCore(): pm(), am() {
}

inline void Op24LfoCore::updatePhaseDelta()
{
    pm.updatePhaseDelta();
    am.updatePhaseDelta();
}

void Op24LfoCore::prepare(double sampleRate) {
    pm.prepare(sampleRate);
    am.prepare(sampleRate);
}

void Op24LfoCore::updateTargetSampleRate(double newSampleRate) {
    pm.updateTargetSampleRate(newSampleRate);
    am.updateTargetSampleRate(newSampleRate);
}

void Op24LfoCore::setParameters(const LfoOp24Params& params)
{
    pm.setParameters(params.pmSyncDelay, params.pmEnable, params.pmFreq, params.pgIndex, params.pms, params.pmd, 0.0f,
        params.pmHold);
    am.setParameters(params.amSyncDelay, params.amEnable, params.amFreq, params.egIndex, params.ams, params.amd, params.amSmoothRate,
        params.amHold);
}

void Op24LfoCore::noteOn()
{
    pm.noteOn();
    am.noteOn();
}

void Op24LfoCore::getSample()
{
    this->value.am = am.getSampleAm();
    this->value.pm = pm.getSamplePm();
}