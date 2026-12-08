// UI で使用するデータを管理

#pragma once

#include <JuceHeader.h>

namespace SettingsGuiValue
{
	namespace Group
	{
		static inline constexpr int TitlePaddingTop = 10;

		namespace Padding
		{
			static inline constexpr int width = 10;
			static inline constexpr int height = 10;
		}
	}

	namespace ParamGroup
	{
		namespace Row
		{
			static inline constexpr int width = 226;
			static inline constexpr int height = 12;
			static inline constexpr int paddingTop = 3;
			static inline constexpr int paddingBottom = 0;
			static inline constexpr int paddingRight = 0;
		}

		namespace Comps
		{
			namespace One
			{
				static inline constexpr int width = 226;
				static inline constexpr int paddingRight = 0;
			}

			namespace Two
			{
				static inline constexpr int width = 111;
				static inline constexpr int paddingRight = 4;
			}

			namespace Three
			{
				static inline constexpr int width = 74;
				static inline constexpr int paddingRight = 2;
			}

			namespace Four
			{
				static inline constexpr int width = 54;
				static inline constexpr int paddingRight = 3;
			}

			namespace Five
			{
				static inline constexpr int width = 42;
				static inline constexpr int paddingRight = 4;
			}
		}

		namespace Label
		{
			static inline constexpr int width = 50;
		}

		namespace LabelOnly
		{
			static inline constexpr int width = 240;
		}

		namespace Value
		{
			static inline constexpr int width = 190;
		}
	}

	namespace Settings
	{
		static inline constexpr int PaddingHeight = 4;

		// 同じ行にボタンを並べるときの間隔
		static inline constexpr int PaddingWidth = 8;
		static inline constexpr int RowHeight = 20;
		static inline constexpr int LabelWidth = 180;
		static inline constexpr int LongLabelWidth = 220;
		static inline constexpr int LanguageLabelWidth = 150;
		static inline constexpr int LanguageSelectorWidth = 140;
		static inline constexpr int UiScaleSelectorWidth = 320;
		static inline constexpr int FileFormatLabelWidth = 150;
		static inline constexpr int FileFormatSelectorWidth = 120;
		static inline constexpr int ToggleAlignLabelWidth = 150;
		static inline constexpr int ToggleAlignSelectorWidth = 120;
		// グラフの、鳴っている位置を動かす速さ (FPS)。入り切りのトグルと同じ行に置く
		static inline constexpr int LiveFpsLabelWidth = 50;
		static inline constexpr int LiveFpsSelectorWidth = 100;

		// 声を CPU スレッドで分けて鳴らす (4.5.0)
		static inline constexpr int VoiceThreadsToggleWidth = 300;
		static inline constexpr int VoiceThreadsLabelWidth = 80;
		static inline constexpr int VoiceThreadsSelectorWidth = 80;
		// レベルメーターの行 (4.4.0)
		static inline constexpr int LevelMeterLabelWidth = 60;
		static inline constexpr int LevelMeterStyleSelectorWidth = 100;
		static inline constexpr int LevelMeterBandsSelectorWidth = 70;
		static inline constexpr int LevelMeterPeakHoldWidth = 200;
		// 生成過程プレビューの自動生成の行 (4.4.1)
		static inline constexpr int StageAutoLabelWidth = 60;
		static inline constexpr int StageAutoSliderWidth = 200;
		// ファイルブラウザーの自動生成のトグル (4.4.1)。文言が長いので広く取る
		static inline constexpr int BrowserAutoToggleWidth = 700;
		// 相対パスの基準。選択肢の名前が長いので、トグルボタン配置より広く取る
		static inline constexpr int PathRootSelectorWidth = 200;
		static inline constexpr int ModeSelectorWidth = 320;
		static inline constexpr int BrowseButtonWidth = 80;
		static inline constexpr int ClearButtonWidth = 60;
		static inline constexpr int HeadroomGainSliderWidth = 200;
		static inline constexpr int ToggleWidth = 400;
		static inline constexpr int ButtonWidth = 200;
		static inline constexpr int ButtonPaddingRight = 4;
	}
}
