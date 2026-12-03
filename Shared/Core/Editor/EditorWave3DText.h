#pragma once

#include <JuceHeader.h>

#include "../Gui/GuiI18n.h"

// ============================================================================
// 3D 波形表示 (4.5.0) の文言
// ============================================================================
namespace EditorGuiText
{
	namespace Wave3D
	{
		static inline const I18n::Text windowTitle{ u8"3D 波形表示", u8"3D waveform view" };

		// エディタに置く、窓を開くボタン
		static inline const I18n::Text open{ u8"3D 波形表示を開く", u8"Open 3D waveform view" };
		// MIDI ランプの右に置いた写しのボタン (4.5.0)
		static inline const juce::String openShort = "3DV";

		static inline const I18n::Text close{ u8"3D 波形表示を閉じる", u8"Close 3D waveform view" };
		static inline const I18n::Text openTooltip{ u8"ウェーブテーブル・ウォーターフォール (3D スペクトル)・周期を重ねたオシロを、別の窓で立体的に見せます。", u8"Shows the wavetable, a waterfall (3D spectrum) and stacked cycles in 3D, in a separate window." };

		// 表示 (絵の選択)
		static inline const I18n::Text modeLabel{ u8"表示", u8"View" };
		static inline const I18n::Text modeWavetable{ u8"ウェーブテーブル", u8"Wavetable" };
		static inline const I18n::Text modeWaterfall{ u8"ウォーターフォール", u8"Waterfall" };
		static inline const I18n::Text modeCycles{ u8"3D オシロ", u8"3D scope" };
		static inline const I18n::Text modeWavetableTooltip{ u8"WT+ の 32 スロットの波形を奥へ並べます。スロットを動かしたら音色がどう移るかの地図です。いま鳴らしているスロットを差し色で描きます。", u8"Lines up the waveforms of WT+'s 32 slots front to back: a map of how the tone shifts as the slot moves. The slot in use is drawn in the accent colour." };
		// ウェーブテーブルを選んでいるあいだ、コンボボックスの右に添える (4.5.0)
		static inline const I18n::Text modeWavetableNote{ u8"WT+ のみ有効", u8"WT+ only" };
		static inline const I18n::Text modeWavetableMissing{ u8"WT+ なし", u8"no WT+" };
		static inline const I18n::Text modeWaterfallTooltip{ u8"鳴っている音 (FX の後) の周波数ごとの強さを、時間とともに奥へ送ります。手前が今です。", u8"Plots the strength per frequency of the output (after the FX), pushing it back over time. The front is now." };
		static inline const I18n::Text modeCyclesTooltip{ u8"鳴っている音 (FX の後) から音の高さに合わせて 1 周期を切り出し、時間とともに奥へ送ります。手前が今です。", u8"Cuts one cycle out of the output (after the FX), in step with its pitch, and pushes it back over time. The front is now." };

		static inline const I18n::Text pause{ u8"一時停止", u8"Pause" };
		static inline const I18n::Text resume{ u8"再開", u8"Resume" };

		// 軸の見出し
		static inline const I18n::Text axisPhase{ u8"位相 (1 周期)", u8"Phase (1 cycle)" };
		static inline const I18n::Text axisFrequency{ u8"周波数", u8"Frequency" };
		static inline const I18n::Text axisAmplitude{ u8"振幅", u8"Amplitude" };
		static inline const I18n::Text axisLevel{ u8"強さ", u8"Level" };
		static inline const I18n::Text axisSlot{ u8"奥行き: スロット", u8"Depth: slot" };
		static inline const I18n::Text axisTime{ u8"奥行き: 時間 (手前が今)", u8"Depth: time (front = now)" };
		static inline const I18n::Text slotPrefix{ u8"スロット ", u8"Slot " };
		static inline const I18n::Text seconds{ u8" 秒", u8" s" };

		// 状態
		static inline const I18n::Text pitchFound{ u8"検出した高さ: ", u8"Detected pitch: " };
		static inline const I18n::Text pitchMissing{ u8"音の高さを検出できません", u8"No pitch detected" };
		static inline const I18n::Text currentSlot{ u8"鳴らしているスロット: ", u8"Slot in use: " };
		static inline const I18n::Text emptySlots{ u8"波形を読み込んだスロットがありません", u8"No slot has a waveform loaded" };

		// 生成過程プレビュー・ファイルブラウザーの「描画」(描き方の選択)
		static inline const I18n::Text styleLabel{ u8"描画", u8"Draw" };
		static inline const I18n::Text style2D{ u8"2D", u8"2D" };
		static inline const I18n::Text styleTooltip{ u8"作った波形の描き方を選びます。2D はこれまでどおりの線です。ウォーターフォールは周波数ごとの強さを、3D オシロは 1 周期の形を、再生している位置から前へさかのぼって奥に並べます。",
			u8"Chooses how the made waveform is drawn. 2D is the usual line. Waterfall (strength per frequency) and 3D scope (the shape of one cycle) line up the moments before the play position, going back into the depth." };

		// 枠の中の 3D の奥行き。「奥: 0.8 秒前」
		static inline const I18n::Text depthBack{ u8"奥: ", u8"Back: " };
		static inline const I18n::Text secondsAgo{ u8" 秒前", u8" s ago" };
	}
}
