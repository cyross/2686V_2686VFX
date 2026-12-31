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
		static inline const I18n::Text windowTitle{ u8"3D 波形プレビュー", u8"3D waveform preview" };

		// エディタに置く、窓を開くボタン
		static inline const I18n::Text open{ u8"3D 波形プレビューを開く", u8"Open 3D waveform preview" };
		// MIDI ランプの右に置いた写しのボタン (4.5.0)
		static inline const juce::String openShort = "3DV";

		static inline const I18n::Text close{ u8"3D 波形プレビューを閉じる", u8"Close 3D waveform preview" };
		static inline const I18n::Text openTooltip{ u8"ウェーブテーブル・ウォーターフォール (3D スペクトル)・周期を重ねたオシロを、別の窓で立体的に見せます。", u8"Shows the wavetable, a waterfall (3D spectrum) and stacked cycles in 3D, in a separate window." };

		// 表示 (絵の選択)
		static inline const I18n::Text modeLabel{ u8"表示", u8"View" };
		static inline const I18n::Text modeWavetable{ u8"ウェーブテーブル", u8"Wavetable" };
		static inline const I18n::Text modeWaterfall{ u8"ウォーターフォール", u8"Waterfall" };
		static inline const I18n::Text modeCycles{ u8"3D オシロ", u8"3D scope" };
		static inline const I18n::Text modeWavetableTooltip{ u8"右の「対象」で選んだ音源のスロットの波形を奥へ並べます。スロットを動かしたら音色がどう移るかの地図です。いま鳴らしているスロットを差し色で描きます。", u8"Lines up the waveforms of the slots of the source chosen on the right, front to back: a map of how the tone shifts as the slot moves. The slot in use is drawn in the accent colour." };
		static inline const I18n::Text modeWavetableMissing{ u8"対象なし", u8"no source" };

		// ウェーブテーブルを選んでいるあいだ、コンボボックスの右に出す「対象」(4.5.0)
		static inline const I18n::Text sourceTooltip{ u8"スロットを奥へ並べる音源を選びます。WT+ は 32 スロットの波形、WT・WT2 の PITCH MOD・AMP MOD は 8 スロットの変調波形、ADPCM+ は 32 スロットの素材です。ADPCM+ は P.OFFSET・P.RATIO で切り出した区間を、音色モードの端折り方が表を作るもの (圧縮〜倍音抽出) ならその表で、ほかは区間全体を 1 周期へ間引いて描きます。このプラグインに無い音源は選べません。",
			u8"Chooses whose slots are lined up into the depth. WT+ shows the waveforms of its 32 slots, the PITCH MOD and AMP MOD of WT and WT2 their 8 modulation-wave slots, and ADPCM+ the samples of its 32 slots. For ADPCM+, the region cut by P.OFFSET and P.RATIO is drawn as the tone-mode table when the fit builds one (Compress to Harmonics), and otherwise squeezed whole into one cycle. Sources this plugin lacks cannot be chosen." };
		static inline const I18n::Text modeWaterfallTooltip{ u8"鳴っている音 (FX の後) の周波数ごとのレベルを、時間とともに奥へ送ります。手前が今です。", u8"Plots the level per frequency of the output (after the FX), pushing it back over time. The front is now." };
		static inline const I18n::Text modeCyclesTooltip{ u8"鳴っている音 (FX の後) から音の高さに合わせて 1 周期を切り出し、時間とともに奥へ送ります。手前が今です。", u8"Cuts one cycle out of the output (after the FX), in step with its pitch, and pushes it back over time. The front is now." };

		static inline const I18n::Text pause{ u8"一時停止", u8"Pause" };
		static inline const I18n::Text resume{ u8"再開", u8"Resume" };
		static inline const I18n::Text pauseTooltip{ u8"止める・動かすを切り替えます。スペースキーでも切り替えられます。", u8"Pauses and resumes. The space bar does the same." };

		// 縦の倍率 (4.5.0)。リアルタイムのオシロのつまみと同じ
		static inline const I18n::Text zoomLabel{ u8"縦の倍率", u8"V zoom" };
		static inline const I18n::Text zoomTooltip{ u8"縦軸の拡大率 (0.1〜16 倍)。絵の上でホイールを回すか、Ctrl + ↑・↓ (0.1 ずつ)、Ctrl + ←・→ (1.0 ずつ) でも変えられます。ダブルクリックか Ctrl + Q で 1 倍に戻ります。", u8"Magnification of the vertical axis (0.1x to 16x). The mouse wheel over the picture, Ctrl + up / down (by 0.1) and Ctrl + left / right (by 1.0) change it too. Double-click or Ctrl + Q returns to 1x." };

		// 山と谷の値 (4.5.0)
		static inline const I18n::Text peakValues{ u8"ピーク値表示", u8"Peak values" };
		static inline const I18n::Text peakValuesTooltip{ u8"いちばん手前の線 (ウェーブテーブルでは鳴らしているスロット) の山と谷に、値を添えます。ウォーターフォールは周波数とレベル、ほかは振幅です。値は縦の倍率を掛ける前のものです。大きい順に 8 つまで出します。", u8"Labels the peaks and dips of the front line (the slot in use, for Wavetable). Waterfall shows frequency and level, the others amplitude, before the vertical zoom. Up to the 8 largest are shown." };

		// 軸の見出し
		static inline const I18n::Text axisPhase{ u8"位相 (1 周期)", u8"Phase (1 cycle)" };
		static inline const I18n::Text axisFrequency{ u8"周波数", u8"Frequency" };
		static inline const I18n::Text axisAmplitude{ u8"振幅", u8"Amplitude" };
		static inline const I18n::Text axisLevel{ u8"レベル", u8"Level" };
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
		static inline const I18n::Text styleFlatAmplitude{ u8"2D (振幅)", u8"2D (amplitude)" };
		static inline const I18n::Text styleFlatFrequency{ u8"2D (周波数)", u8"2D (frequency)" };
		// 3D の窓の「3D オシロ」と同じ絵。周波数の描き方 (4.5.0) と見分けるため、こちらは振幅と添える
		static inline const I18n::Text styleCyclesAmplitude{ u8"3D オシロ (振幅)", u8"3D scope (amplitude)" };
		static inline const I18n::Text styleCyclesFrequency{ u8"3D オシロ (周波数)", u8"3D scope (frequency)" };
		static inline const I18n::Text styleTooltip{ u8"作った波形の描き方を選びます。2D (振幅) は音の形の線です。2D (周波数) は、再生している位置の音の周波数ごとのレベルの線です。ウォーターフォールは周波数ごとのレベル (横軸は対数) を、3D オシロ (振幅) は 1 周期の形を、3D オシロ (周波数) は周波数ごとのレベルを、再生している位置から前へさかのぼって奥に並べます。2D と 3D オシロの (周波数) は、横軸が線形で倍音が等間隔に並び、基音の何倍までかは表示周期の 1・2・5・10 で 8・16・32・64 倍になります。",
			u8"Chooses how the made waveform is drawn. 2D (amplitude) is the line of the sound's shape. 2D (frequency) is the line of the level per frequency at the play position. Waterfall (level per frequency, log axis), 3D scope (amplitude) (the shape of one cycle) and 3D scope (frequency) (level per frequency) line up the moments before the play position, going back into the depth. The (frequency) views of 2D and the 3D scope use a linear axis, so the harmonics are evenly spaced; View cycles 1, 2, 5 and 10 show up to the 8th, 16th, 32nd and 64th." };

		// 生成過程プレビューで、線の上にカーソルを置いたときに出す値 (4.5.0)
		static inline const I18n::Text hoverAmplitude{ u8"振幅 ", u8"Amplitude " };
		static inline const I18n::Text hoverFrequency{ u8"周波数 ", u8"Frequency " };
		static inline const I18n::Text hoverLevel{ u8"レベル ", u8"Level " };
		static inline const I18n::Text hoverMultiple{ u8" 倍", u8"x" };

		// 枠の中の 3D の奥行き。「奥: 0.8 秒前」
		static inline const I18n::Text depthBack{ u8"奥: ", u8"Back: " };
		static inline const I18n::Text secondsAgo{ u8" 秒前", u8" s ago" };
	}
}
