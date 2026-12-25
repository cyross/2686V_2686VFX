// UI で使用するデータを管理

#pragma once

#include <JuceHeader.h>

namespace CoreGuiValue
{
	// スクロールバーの太さ。JUCE の既定 (8px) では細くてつかみにくいので、
	// 縦は 2px、横は 4px 太らせる。横は区分を送るのに使う回数が多いため
	// 縦より太い。
	//
	// 中身の幅はバーの太さを引いて決めている (GuiScrollGroup::getContentWidth)
	// ので、太らせたぶんだけ中身が細くなり、バーに隠れることはない。
	namespace ScrollBar
	{
		static inline constexpr int vertical = 10;
		static inline constexpr int horizontal = 12;
	}

	// 区分の中のまとまりを出し入れする SHOW / HIDE のボタン (4.5.0)。
	// 行 (15px) より 3px 低くし、文字もそのぶん小さくする。上は 2px 空ける
	namespace ShowHide
	{
		static inline constexpr int height = 12;
		static inline constexpr float fontSize = 10.5f;
		static inline constexpr int gapAbove = 2;
	}

	// 欄の中身を上から積むときの、仮の高さ。積み終えたところまでを中身の丈にする。
	// 区分をいくつも開くと 2000px などでは足りず、そこで打ち切られて下の区分へ
	// 送れなかった (4.5.0 で直した) ので、届かないほど大きくとる。
	namespace Canvas
	{
		static inline constexpr int layoutHeight = 1000000;
	}


	namespace MVol
	{
		static inline constexpr int paddingTop = 16;
	}

	namespace MonoMode
	{
		static inline constexpr int paddingTop = 8;
	}

	namespace PresetName
	{
		static inline constexpr int paddingBottom = 8;
	}

	// チャンネルラベルの欄。プリセット名の欄の 3/4 の高さで、上下を gap ずつ空ける
	namespace LabelRow
	{
		static inline constexpr int height = 18;
		static inline constexpr int padding = 3;    // 地の上下に足す
		static inline constexpr int totalHeight = height + padding * 2;
		static inline constexpr int gap = 2;
		static inline constexpr int margin = 3;     // 欄のまわり (地の余白を除いた内側から)
		static inline constexpr float fontSize = 10.0f;
	}

	namespace Category
	{
		static inline constexpr int paddingTop = 4;
		static inline constexpr int paddingBottom = 3;
		static inline constexpr int gapBelow = 6;
	}

	namespace ParamNameRow
	{
		static inline constexpr int width = 226;
		static inline constexpr int height = 24;
		static inline constexpr int paddingTop = 0;
		static inline constexpr int paddingBottom = 0;
		static inline constexpr int paddingRight = 0;
	}

	namespace PaddingTop
	{
		static inline constexpr int mask = 16;
		static inline constexpr int mmlBtn = 20;
	}

	namespace PaddingBottom
	{
		static inline constexpr int block = 6;
	}

	namespace Tab
	{
		namespace Padding
		{
			static inline constexpr int width = 20;
			static inline constexpr int height = 20;
		}
	}

	namespace Group
	{
		static inline constexpr int TitlePaddingTop = 10;

		namespace Padding
		{
			static inline constexpr int width = 10;
			static inline constexpr int height = 10;
		}
	}

	namespace MainGroup
	{
		static inline constexpr int width = 280;

		namespace Row
		{
			static inline constexpr int height = 15;
			static inline constexpr int paddingTop = 3;
			static inline constexpr int paddingBottom = 0;
			static inline constexpr int paddingRight = 0;

			namespace Padding
			{
				static inline constexpr int top = 2;
				static inline constexpr int bottom = 2;
				static inline constexpr int right = 0;
			}

			namespace MainVol
			{
				static inline constexpr int height = 28;
			}

			namespace Pcm
			{
				namespace LoadBtn
				{
					static constexpr int width = 50;
				}

				namespace FileLabel
				{
					static constexpr int width = 155;
				}

				namespace ClearBtn
				{
					static constexpr int width = 35;
				}
			}

			// QUALITY の DAC の行。PCM ファイルを読む行に倣い、右端にボタンを置く。
			// ラベルは他の行と揃え、コンボボックスは値の幅からボタンのぶんを削る。
			namespace Dac
			{
				namespace ApplyBtn
				{
					static constexpr int width = 35;
				}
			}
		}

		namespace LastRow
		{
			namespace Padding
			{
				static inline constexpr int bottom = 0;
			}
		}

		namespace Label
		{
			// 8 文字ぶん。短い名前ばかりだったので 50 で足りていたが、
			// 名前を長く付けられるようにするため広げてある。
			static inline constexpr int width = 80;
		}

		namespace LabelOnly
		{
			static inline constexpr int width = 280;
		}

		namespace Value
		{
			// ラベルへ回したぶんだけ削る。行の合計 (270) は変えない。
			static inline constexpr int width = 190;
		}

		namespace Comps
		{
			namespace One
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Two
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Three
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Four
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Five
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Six
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Seven
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}
		}

		namespace WtFiles
		{
			namespace LoadBtn
			{
				// 「WT2」が収まる幅。WT も同じ幅にそろえる。
				static constexpr int width = 38;
			}

			namespace FileLabel
			{
				static constexpr int width = 155;
			}

			namespace ClearBtn
			{
				static constexpr int width = 35;
			}
		}
	}

	namespace Label
	{
		static inline constexpr int width = 40;
		static inline constexpr int height = 20;
	}

	namespace Slider
	{
		static inline constexpr int width = 50;
		static inline constexpr int height = 20;

		namespace Value
		{
			static inline constexpr int width = 50;
			static inline constexpr int height = 20;
		}

		// 値を出す枠。
		//
		// 幅を決め打ちにすると、周波数のように桁の多い値が入らず
		// 省略されてしまう。実際に出る文字から決めるので、ここでは
		// 下限と上限だけを持つ。
		namespace ValueBox
		{
			static inline constexpr int minWidth = 42;
			static inline constexpr int maxWidth = 80;
			static inline constexpr int height = 20;

			// 文字の左右へ置く余白
			static inline constexpr int padding = 10;

			// 既定より少し小さくして、桁数を稼ぐ
			static inline constexpr float fontHeight = 12.0f;
		}

		// つまみの右端に置く N ボタンと、押すと開く値を動かすボタンの並び
		namespace Nudge
		{
			static inline constexpr int buttonWidth = 14;
			static inline constexpr int buttonGap = 1;

			// N ボタンを置いても帯がこれだけ残る幅のときだけ出す
			static inline constexpr int minBarWidth = 30;

			// 並びのボタン 1 個の大きさと文字
			static inline constexpr int popupButtonMinWidth = 30;
			static inline constexpr int popupButtonHeight = 18;
			static inline constexpr int popupButtonGap = 2;
			static inline constexpr int popupPadding = 4;
			static inline constexpr float popupFontHeight = 11.0f;
		}

		// ラベルを上下へドラッグして値を動かすときの感度
		namespace LabelDrag
		{
			// この距離 (px) で範囲の端から端まで動く
			static inline constexpr int pixelsForFullRange = 200;

			// 刻み (STEPS や Shift / Ctrl でそろえるもの) で動かすとき、
			// 1 刻みに使う距離の下限 (px)
			static inline constexpr int minPixelsPerStep = 2;
		}
	}

	namespace ComboBox
	{
		static inline constexpr int width = 50;
		static inline constexpr int height = 20;

	}

	namespace ToggleButton
	{
		static inline constexpr int width = 80;
		static inline constexpr int height = 20;

	}

	namespace TextButton
	{
		static inline constexpr int width = 80;
		static inline constexpr int height = 20;
	}

	namespace ParamGroup
	{
		namespace Row
		{
			static inline constexpr int width = 246;
			static inline constexpr int height = 14;
			static inline constexpr int paddingTop = 3;
			static inline constexpr int paddingBottom = 0;
			static inline constexpr int paddingRight = 0;
		}

		namespace Comps
		{
			namespace One
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingRight = 0;
			}

			namespace Two
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Three
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Four
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Five
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Six
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}

			namespace Seven
			{
				static inline constexpr int width = 0;
				static inline constexpr int paddingLeft = 0;
				static inline constexpr int paddingInner = 1;
				static inline constexpr int paddingRight = 0;
			}
		}

		namespace Opzx7Pcm
		{
			namespace LoadBtn
			{
				static constexpr int width = 50;
			}

			namespace FileLabel
			{
				static constexpr int width = 155;
			}

			namespace ClearBtn
			{
				static constexpr int width = 35;
			}
		}

		namespace Op24Pcm
		{
			namespace LoadBtn
			{
				static constexpr int width = 50;
			}

			namespace FileLabel
			{
				static constexpr int width = 155;
			}

			namespace ClearBtn
			{
				static constexpr int width = 35;
			}
		}

		namespace RhythmPcm
		{
			namespace LoadBtn
			{
				static constexpr int width = 50;
			}

			namespace FileLabel
			{
				static constexpr int width = 155;
			}

			namespace ClearBtn
			{
				static constexpr int width = 35;
			}
		}

		namespace RhythmPan
		{
			static inline constexpr int width = 74;
			static inline constexpr int paddingRight = 4;
		}

		namespace Label
		{
			// 8 文字ぶん。行が狭いので本体より少し詰めてある。
			static inline constexpr int width = 68;
		}

		namespace LabelOnly
		{
			static inline constexpr int width = 240;
		}

		namespace Value
		{
			// ラベルへ回したぶんだけ削る。行の合計 (230) は変えない。
			static inline constexpr int width = 162;
		}

		namespace WtFiles
		{
			namespace LoadBtn
			{
				// 「WT2」が収まる幅。WT も同じ幅にそろえる。
				static constexpr int width = 38;
			}

			namespace FileLabel
			{
				static constexpr int width = 155;
			}

			namespace ClearBtn
			{
				static constexpr int width = 35;
			}
		}
	}
}
