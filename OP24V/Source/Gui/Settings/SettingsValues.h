#pragma once

#include <JuceHeader.h>

#include "Shared/Gui/Const/SettingsCommonValues.h"

// プラグインごとに違うものだけ。ほかは SettingsCommonValues.h にある
namespace SettingsValue
{
	namespace File
	{
		namespace Name
		{
			static inline const juce::String def = "OP24.settings";
		}
	}
};
