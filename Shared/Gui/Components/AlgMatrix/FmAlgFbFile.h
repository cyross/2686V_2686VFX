#pragma once

#include <JuceHeader.h>

#include <functional>
#include <optional>

#include "Shared/Core/Gui/GuiContext.h"

class GuiFmAlgMatrix;

class GuiCategoryLabel;

// ============================================================================
// ALG/FB (マトリックス) のパラメータファイル (4.5.0)
// ============================================================================
// アルゴリズムマトリックスのつながり (OUT・ROUTING・FEEDBACK) と、OP ごとの
// FB の量を書く。UTILITY の IM/EX から読み書きする。
//
// 形は OPZX7 (8 オペレーター) と OP24 (24 オペレーター) で同じ。書いたときの
// オペレーターの数を numOps に残し、読むときは
//   ファイルのほうが多い (OP24 → OPZX7): OP9 以降を読み飛ばす
//   ファイルのほうが少ない (OPZX7 → OP24): 残りの OP はつながりを外し、
//     FB の量を初期値へ戻す
namespace FmAlgFbFile
{
	// FB の量を読み書きする。reset の値が空なら初期値へ戻す
	using GetFeedback = std::function<float(int op)>;
	using SetFeedback = std::function<void(int op, std::optional<float> value)>;

	// category を渡すと、その区分のラベルも書く
	void write(const juce::File& file, GuiFmAlgMatrix& matrix, const GetFeedback& feedback, GuiCategoryLabel* category = nullptr);

	// 読んで行列へ入れる。読めなければ false。行列の onMatrixChanged は呼ばないので、
	// 持ち主が反映する
	bool read(const juce::File& file, GuiFmAlgMatrix& matrix, const SetFeedback& setFeedback);

	// UTILITY のボタンから。一覧の画面で選び、読んだら onLoaded を呼ぶ
	void importWithBrowser(const GuiContext& ctx, GuiCategoryLabel& category, GuiFmAlgMatrix& matrix, const SetFeedback& setFeedback,
		std::function<void()> onLoaded);
	void exportWithBrowser(const GuiContext& ctx, GuiCategoryLabel& category, GuiFmAlgMatrix& matrix, const GetFeedback& feedback);
}
