#pragma once

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiI18n.h"

// ============================================================================
// アルゴリズムマトリックスのダイアログの文言 (4.5.0)
// ============================================================================
// ダイアログは OP24V・OPZX7S・2686V・2686VLight で共有するので、文言もここで共有する
namespace FmAlgMatrixText
{
	// メイングループの「編集」の上に置く、OP 図の高さをつながり方に合わせ直すボタン
	static inline const I18n::Text autoHeight{ u8"高さの自動調整", u8"Auto Height" };

	// 行列の下に並べる、チェックをまとめて入切するボタン
	namespace Bulk
	{
		static inline const I18n::Text clearAll{ u8"全てクリア", u8"Clear All" };
		static inline const I18n::Text clearRouting{ u8"ROUTINGをクリア", u8"Clear ROUTING" };
		static inline const I18n::Text clearFeedback{ u8"FEEDBACKをクリア", u8"Clear FEEDBACK" };
		static inline const I18n::Text clearCarriers{ u8"キャリアーをクリア", u8"Clear Carriers" };
		static inline const I18n::Text clearModulators{ u8"モジュレーターをクリア", u8"Clear Modulators" };
		static inline const I18n::Text selfFeedback{ u8"自身にFB", u8"FB to Self" };
		static inline const I18n::Text headFeedback{ u8"MODの先頭のみFB", u8"FB on MOD Heads Only" };
	}
}
