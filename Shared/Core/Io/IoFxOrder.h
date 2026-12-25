#pragma once

#include <JuceHeader.h>

#include "../Const/ConstFileValues.h"
#include "../Gui/GuiI18n.h"
#include "./ParamFile.h"

// ============================================================================
// FX の順番のファイル (4.5.0 から .2fx も読む)
// ============================================================================
// .2fx はエフェクトの設定を書き出す拡張子でもある。選んだものがどちらかは中身で見分ける。
namespace FxOrderFile
{
	inline bool isOrder(const juce::File& file)
	{
		if (!Io::isLegacyFile(file))
			return Io::readValueFrom(file)[juce::Identifier(Io::ParamKey::format)].toString() == "fxOrder";

		// 3.0.0 より前の形は数の並び。順番のファイルは、1 行目の数だけ番号が続いて終わる
		juce::StringArray lines;

		file.readLines(lines);
		lines.trim();
		lines.removeEmptyStrings();

		return lines.size() >= 3 && lines[0].containsOnly("0123456789") && lines.size() == lines[0].getIntValue() + 1;
	}

	// 順番のファイルでなければ、知らせて false を返す
	inline bool check(const juce::File& file)
	{
		if (isOrder(file)) return true;

		juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
			I18n::pick(u8"FX の順番のファイルではありません", u8"Not an FX order file"),
			I18n::pick(u8"エフェクトの順番が書かれていないため、読み込みませんでした。\n\n", u8"It holds no effect order, so nothing was changed.\n\n")
			+ file.getFullPathName());

		return false;
	}
}
