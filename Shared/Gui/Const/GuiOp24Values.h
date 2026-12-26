// UI で使用するデータを管理

#pragma once

namespace Op24GuiValue
{
	// 上に並ぶオペレーターの小さな枠の列の数。24 オペレーターを 8 列 × 3 段に並べる (4.5.0)
	static inline constexpr int cellColumns = 8;

	namespace Category
	{
		static inline constexpr int paddingTop = 4;
		static inline constexpr int paddingBottom = 3;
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
		static inline constexpr int width = 312;

		namespace Separator
		{
			static inline constexpr int height = 20;
		}
		// チップ全体のエンベロープを見るグラフ
		namespace Graph
		{
			static inline constexpr int height = 120;
			static inline constexpr int ButtonHeight = 16;
		}
	}

	namespace ParamGroup
	{
		namespace Graph
		{
			static inline constexpr int height = 120;
			static inline constexpr int ButtonHeight = 16;

			// どのエンベロープを映すかを選ぶ札 1 枚ぶんの幅
			static inline constexpr int ModeButtonWidth = 56;
		}

		namespace Separator
		{
			static inline constexpr int height = 16;
		}

		namespace Row
		{
			static inline constexpr int width = 226;
			static inline constexpr int height = 12;
			static inline constexpr int paddingTop = 3;
			static inline constexpr int paddingBottom = 0;
			static inline constexpr int paddingRight = 0;
		}

		namespace Op24File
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
	}

	namespace Fm
	{
		namespace Op
		{
			static inline constexpr int width = 256;
			static inline constexpr int height = 640;

			// 区分を横へ並べるときの、1 列ぶんの幅と隙間
			namespace Col
			{
				static inline constexpr int width = 336;
				static inline constexpr int gap = 10;

				// TARGET のつまみの幅 (見出し 80 + つまみ 190) と、名前までの余白
				static inline constexpr int targetWidth = 270;
				static inline constexpr int targetGap = 9;

				// TARGET の右へ出す「オペレーター1」などの名前と、その右の余白
				static inline constexpr int nameWidth = 324;    // 番号 28 + 欄 296
				static inline constexpr int nameGap = 8;
			}

			namespace Padding
			{
				static inline constexpr int width = 12;
				static inline constexpr int height = 8;
			}
		}
	}
}
