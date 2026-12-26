// プリセットに関する値を管理

#pragma once

#include <JuceHeader.h>

#include "Shared/Gui/Const/PresetCommonValues.h"
#include "Shared/Core/Io/ParamFile.h"

namespace PresetValue
{
	// ファイルに関する値
	namespace File
	{
		// 3.0.0 より前の XML も一覧に出す。読み込みだけは残してあるため。
		static inline const juce::String glob = "*.2686vl.json;*.2686vl.yaml;*.xml";

		// 書き出すときの拡張子。選ばれている形に合わせる。
		static inline juce::String extension()
		{
			return ".2686vl." + Io::fileFormatExtension();
		}

		namespace Name
		{
			static inline const juce::String initial = "init_preset_light.xml";

			// お気に入りと履歴の置き場。プラグインごとに分ける。
			// プリセットの置き場も拡張子もプラグインで違うため。
			static inline const juce::String library = "2686VLight.library";
		}
	}
};
