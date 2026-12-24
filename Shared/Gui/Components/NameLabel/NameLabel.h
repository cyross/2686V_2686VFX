#pragma once

#include <JuceHeader.h>

#include <functional>

#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Io/ParamFile.h"
#include "Shared/Core/Processor/NameLabelStore.h"

// ============================================================================
// 識別用ラベルの画面側 (4.5.0)
// ============================================================================
namespace NameLabel
{
	// 切り替えてよいか尋ねる。答えが「はい」なら onYes を呼ぶ。
	// テストが差し替えられるようにしてある (空なら本物のダイアログ)
	using Confirm = std::function<void(const juce::String& message, std::function<void()> onYes)>;
	Confirm& confirmOverride();

	juce::String confirmMessage(const juce::String& oldLabel, const juce::String& newLabel);

	// ユーザーが付けた・切り替えると答えた名前を入れる。DAW へも変わったことを知らせる
	void set(const GuiContext& ctx, const Group& group, int index, const juce::String& label);

	// 新しい名前へ変える。ほかに同じ名前があるときだけ、先に尋ねる
	void request(const GuiContext& ctx, juce::Component& owner, const Group& group, int index, const juce::String& label);

	// ファイルを 1 つ読んだあとに呼ぶ。読み込みは名前もそのまま入れるので、ほかと
	// 重なったときだけ oldLabel へ戻して尋ねる
	void afterLoad(const GuiContext& ctx, juce::Component& owner, const Group& group, int index, const juce::String& oldLabel);

	juce::String get(const GuiContext& ctx, const Group& group, int index);

	// パラメータファイルの NAME_LABEL。書かれていなければ今のまま
	void read(const GuiContext& ctx, const Io::ParamReader& reader, const Group& group, int index);
	void write(const GuiContext& ctx, Io::ParamWriter& writer, const Group& group, int index);

	// 波形スロットのように、まとまりを 1 つの並びで持つもの
	void readAll(const GuiContext& ctx, const Io::ParamReader& reader, const Group& group);
	void writeAll(const GuiContext& ctx, Io::ParamWriter& writer, const Group& group);
}

// ============================================================================
// ラベルの編集欄
// ============================================================================
// Enter で確定。ESC かフォーカスを外すと元のラベルへ戻る。
//
// showNumber なら左に「N:」を置く (TARGET の右)。置かなければ欄だけになる
// (SLOT・TARGET の下の行)。
class GuiNameLabelEdit : public juce::Component, private juce::ChangeListener
{
	GuiContext ctx;

	NameLabel::Group m_group;
	int m_index = 0;
	bool m_showNumber = false;

	GuiLabel m_number;
	GuiTextEditor m_editor;

	void changeListenerCallback(juce::ChangeBroadcaster*) override { refresh(); }
public:
	GuiNameLabelEdit(const GuiContext& context);
	~GuiNameLabelEdit() override;

	void setup(juce::Component& parent, const NameLabel::Group& group, bool showNumber, int& tabOrder);

	// どのラベルを触るか。打ちかけの字は捨てる
	void setIndex(int index);
	void setTarget(const NameLabel::Group& group, int index);

	int index() const { return m_index; }
	const NameLabel::Group& group() const { return m_group; }

	void commit();
	void refresh();

	juce::TextEditor& editor() { return m_editor; }

	void resized() override;
};
