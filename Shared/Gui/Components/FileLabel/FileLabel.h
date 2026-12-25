#pragma once

#include <JuceHeader.h>

#include <functional>

#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Io/ParamFile.h"
#include "Shared/Core/Processor/NameLabelStore.h"
#include "../NameLabel/NameLabel.h"

// ============================================================================
// ファイルの名前を持つラベル (4.5.0)
// ============================================================================
// 波形メモリ・エフェクト・FX の順番・区分に付ける名前。ラベルのほかに、最後に
// 読み書きしたファイルの名前も持ち、欄の吹き出しに「ラベル(ファイル名)」で出す。
//
// どれもファイルを 1 つ読んだときは、書かれているラベル (無ければファイル名) へ
// 切り替えるかを尋ねる。今のラベルが空なら、尋ねずに入れる。
namespace FileLabel
{
	// 種類と拡張子を落とした名前 ("Lead.ampEnv.json" → "Lead")
	juce::String baseNameOf(const juce::File& file);

	juce::String get(const GuiContext& ctx, const NameLabel::Slot& slot);
	juce::String fileNameOf(const GuiContext& ctx, const NameLabel::Slot& slot);

	// 欄の吹き出し
	juce::String tipText(const GuiContext& ctx, const NameLabel::Slot& slot);

	// ファイルを 1 つ読んだあとに呼ぶ。written はファイルに書かれていたラベル
	void afterLoad(const GuiContext& ctx, juce::Component& owner, const NameLabel::Slot& slot,
		const juce::File& file, const std::optional<juce::String>& written);
	void afterLoad(const GuiContext& ctx, juce::Component& owner, const NameLabel::Slot& slot,
		const juce::File& file, const Io::ParamReader& reader);

	// ファイルへ書き出すときに呼ぶ。書き出す先の名前を覚える
	void setFile(const GuiContext& ctx, const NameLabel::Slot& slot, const juce::File& file);

	// チャンネルのファイルの中の受け渡し。尋ねない。書かれていなければ空にする
	void read(const GuiContext& ctx, const Io::ParamReader& reader, const NameLabel::Slot& slot);
	void write(const GuiContext& ctx, Io::ParamWriter& writer, const NameLabel::Slot& slot);
	void clear(const GuiContext& ctx, const NameLabel::Slot& slot);
}

// ============================================================================
// ラベルの行
// ============================================================================
// 色の付いた地の内側に、編集欄を置く。地は欄いっぱい (上下の余白も含む) に塗る。
class GuiLabelRow : public juce::Component, private juce::ChangeListener
{
	GuiContext ctx;
	GuiNameLabelEdit m_edit;

	const GuiColor::Entry& m_background;
	GuiColor::Refresher m_colourRefresher{ [this] { repaint(); } };

	// ファイルの名前を持つラベルのときだけ使う
	std::optional<NameLabel::Slot> m_slot;

	void setupEdit(const NameLabel::Group& group, const juce::String& placeholder, int& tabOrder);
	void updateTip();

	void changeListenerCallback(juce::ChangeBroadcaster*) override { updateTip(); }
public:
	GuiLabelRow(const GuiContext& context, const GuiColor::Entry& background);
	~GuiLabelRow() override;

	// ファイルの名前を持たないもの (チャンネルラベル)
	void setup(const NameLabel::Group& group, const juce::String& placeholder, int& tabOrder);

	void setup(const NameLabel::Slot& slot, const juce::String& placeholder, int& tabOrder);
	void setSlot(const NameLabel::Slot& slot);
	const std::optional<NameLabel::Slot>& slot() const { return m_slot; }

	// 上から 1 行ぶんを取って置く。gapBelow は下に空ける幅
	void place(juce::Rectangle<int>& rect, int gapBelow);

	GuiNameLabelEdit& edit() { return m_edit; }

	void paint(juce::Graphics& g) override { g.fillAll(m_background); }
	void resized() override;
};

// ============================================================================
// 区分のラベル (4.5.0)
// ============================================================================
// 読み込み・書き出しのできる区分の見出し (GuiCategoryLabel の onImport がある) に付ける。
// 行は見出しが持ち、区分を開いたときにだけ、見出しのすぐ下へ出る。
namespace CategoryLabel
{
	// format を渡すと、ほかの種類のファイル (読まれずに終わったもの) では何もしない
	void afterLoad(GuiCategoryLabel& category, const juce::File& file, const juce::String& format = {});

	// 区分の名前。見出しの字を英大文字・数字と _ だけにする ("SSG SW AMP ENV[256]" →
	// CATEGORY_SSG_SW_AMP_ENV_256)
	juce::String nameOf(const juce::String& caption);

	// root の下の区分へ、まとめて行を付ける。mainArea の中の区分はチャンネルのもの (code)、
	// ほかの区分は、root の中のオペレーター・パッドのラベルの欄が選んでいる番号のものにする。
	// mainArea が nullptr なら、全部を code のものにする。付いている区分は飛ばす
	void attachAll(const GuiContext& ctx, juce::Component& root, const juce::Component* mainArea, const juce::String& code);

	// 区分のファイルを読む関数の頭に置く。抜けるとき (読み終えたとき) に、ラベルを切り替えるかを
	// 尋ねる。途中で return する道が多いので、置くだけで済むようにしてある
	class LoadScope
	{
		GuiCategoryLabel& m_category;
		juce::File m_file;
		juce::String m_format;
	public:
		// 読める形式がいくつもある区分は format を渡さない
		LoadScope(GuiCategoryLabel& category, const juce::File& file, const juce::String& format = {})
			: m_category(category), m_file(file), m_format(format) {}
		~LoadScope() { afterLoad(m_category, m_file, m_format); }

		LoadScope(const LoadScope&) = delete;
		LoadScope& operator=(const LoadScope&) = delete;
	};

	// 区分のファイルを書き出す手前に呼ぶ
	void write(GuiCategoryLabel& category, Io::ParamWriter& writer, const juce::File& file);

	// チャンネル・オペレーターのファイルの中の受け渡し。scope ("OPNA_" など) の区分を全部
	void readAll(const GuiContext& ctx, const Io::ParamReader& reader, const juce::String& scope);

	// ラベルの無い古い形式のチャンネルのファイルを読んだとき。scope で始まる区分のものを全部外す
	void clearAll(const GuiContext& ctx, const juce::String& scope);
	void writeAll(const GuiContext& ctx, Io::ParamWriter& writer, const juce::String& scope);
}
