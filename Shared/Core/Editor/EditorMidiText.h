#pragma once

#include <JuceHeader.h>

#include "../Gui/GuiI18n.h"

// ============================================================================
// MIDI 区分のファイルのボタン (4.5.0) の文言
// ============================================================================
namespace EditorGuiText
{
	namespace Midi
	{
		static inline const I18n::Text importFile{ u8"インポート", u8"Import" };
		static inline const I18n::Text exportFile{ u8"エクスポート", u8"Export" };
		static inline const I18n::Text saveStandard{ u8"標準設定保存", u8"Save as Default" };
		static inline const I18n::Text loadStandard{ u8"標準設定読込", u8"Load Default" };

		static inline const I18n::Text saveOkTitle{ u8"成功", u8"Saved" };
		static inline const I18n::Text saveOkBody{ u8"現在の MIDI 設定を標準設定として保存しました。", u8"The current MIDI settings were saved as the default." };
		static inline const I18n::Text saveNgTitle{ u8"失敗", u8"Not saved" };
		static inline const I18n::Text saveNgBody{ u8"MIDI の標準設定を保存できませんでした。", u8"The default MIDI settings could not be saved." };
		static inline const I18n::Text loadNgTitle{ u8"失敗", u8"Not loaded" };
		static inline const I18n::Text loadNgBody{ u8"MIDI の標準設定を読み込めませんでした。", u8"The default MIDI settings could not be loaded." };
		static inline const I18n::Text place{ u8"場所: ", u8"Folder: " };
		static inline const I18n::Text fileName{ u8"ファイル名: ", u8"File name: " };
	}
}
