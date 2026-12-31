// プリセットのタブはこのプラグインには無い。
// DAW へ渡す状態の見出しに使うので、名前と初期値だけを残してある。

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
		static inline const juce::String glob = "*.2686vfx.json;*.2686vfx.yaml;*.xml";

		// 書き出すときの拡張子。選ばれている形に合わせる。
		static inline juce::String extension()
		{
			return ".2686vfx." + Io::fileFormatExtension();
		}

		namespace Name
		{
			static inline const juce::String initial = "init_preset_fx.xml";

			// お気に入りと履歴の置き場。プラグインごとに分ける。
			// プリセットの置き場も拡張子もプラグインで違うため。
			static inline const juce::String library = "2686VFX.library";
		}
	}
};
