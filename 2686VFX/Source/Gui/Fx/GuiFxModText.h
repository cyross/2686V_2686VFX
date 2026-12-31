// 2686VFX だけの文言。ほかは Shared/Gui/Const/GuiFxText.h にある

#pragma once

#include <JuceHeader.h>

#include "Shared/Gui/Const/GuiFxText.h"

namespace FxGuiText
{
	// 出力へ掛ける変調。SSG のソフトウェアエンベロープは、
	// どれを止めるかの札を外から渡す作りなので、ここで文言を持つ。
	namespace Mod
	{
		namespace SsgSwEnv256
		{
			static inline const I18n::Text bypass{ u8"バイパス", u8"Bypass" };
		}

		namespace PitchEnv
		{
			static inline const I18n::Text bypass{ u8"バイパス", u8"Bypass" };
		}

		namespace SsgSwPEnv256
		{
			static inline const I18n::Text bypass{ u8"バイパス", u8"Bypass" };
		}

		// 実機の搬送波にあたる周波数。実機には無い、こちらで足したもの。
		namespace WtMod
		{
			static inline const I18n::Text baseFreq{ u8"基準周波数", u8"Base frequency" };
		}
	}

	namespace Fx
	{
		// 2686V PCM Bit Crusher。刻みは音源の QUALITY と同じもの。
		namespace Pcm
		{
			static inline const juce::String bit = "BIT";
			static inline const juce::String rate = "RATE";
			static inline const juce::String interp = "INTERP";

			// きれいな間引き。表記は音源の QUALITY (PCM) と同じ。
			static inline const juce::String nrResample = "NR: Resample";
		}

		// ノイズリダクション。GATE.LV は音源の QUALITY (PCM) と同じ表記。
		namespace Nr
		{
			static inline const juce::String rate = "RATE";
			static inline const juce::String rateBypass = "RATE: Bypass";
			static inline const juce::String gate = "GATE";
			static inline const juce::String gateLevel = "GATE.LV";
			static inline const juce::String lpf = "LPF";
		}
	}

	// 変調を動かす鍵盤の割り当て
	namespace KeyAssign
	{
		static inline const I18n::Text title{ u8"キーアサイン", u8"Key assign" };
		static inline const I18n::Text single{ u8"シングルキーアサイン", u8"Single key" };
		static inline const I18n::Text custom{ u8"キーアサインのカスタマイズ", u8"Customize" };
	}

	namespace Group
	{
		static inline const I18n::Text fxPcm{ u8"PCMビットクラッシャー", u8"PCM bit crusher" };
		static inline const I18n::Text fxNr{ u8"ノイズリダクション", u8"Noise reduction" };
	}
}
