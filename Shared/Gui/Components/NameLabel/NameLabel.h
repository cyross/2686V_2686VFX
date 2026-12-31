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

	// 1 つだけのラベル (チャンネル・区分など) を next へ切り替えるかを尋ねる。今のラベルが空なら、
	// 消えて困るものが無いので、尋ねずに入れる
	void switchTo(const GuiContext& ctx, juce::Component& owner, const Group& group, const juce::String& next, const juce::String& title);

	juce::String get(const GuiContext& ctx, const Group& group, int index);

	// パラメータファイルの NAME_LABEL。書かれていなければ今のまま
	void read(const GuiContext& ctx, const Io::ParamReader& reader, const Group& group, int index);
	void write(const GuiContext& ctx, Io::ParamWriter& writer, const Group& group, int index);

	// 波形スロットのように、まとまりを 1 つの並びで持つもの
	void readAll(const GuiContext& ctx, const Io::ParamReader& reader, const Group& group);
	void writeAll(const GuiContext& ctx, Io::ParamWriter& writer, const Group& group);

	// アルゴリズムの図とマトリックスの吹き出しに出す、オペレーターの「N: ラベル」
	std::function<juce::String(int)> opTips(const GuiContext& ctx, const Group& ops);

	// 欄の外でマウスのボタンが押されているか。テストが差し替えられるようにしてある
	// (空なら本物のマウスを見る)
	std::function<bool()>& clickedOutsideOverride();
}

// ============================================================================
// チャンネル自体のラベル (4.5.0)
// ============================================================================
// code は "OPNA" のようなパラメータの頭。
namespace ChannelLabel
{
	// 種類と拡張子を落とした名前 ("Lead.param.opna.json" → "Lead")
	juce::String baseNameOf(const juce::File& file);

	// ファイルに書かれているラベル。無ければ空 (ファイルブラウザーの列)
	juce::String readFrom(const juce::File& file);

	// チャンネルのファイルを読んだあとに呼ぶ。書かれているラベル (無ければファイル名) へ
	// 切り替えるかを尋ねる。今のラベルが空なら、尋ねずに入れる。reader が nullptr なら、ラベルの無い古い形式
	void afterLoad(const GuiContext& ctx, juce::Component& owner, const juce::String& code,
		const juce::File& file, const Io::ParamReader* reader);

	void write(const GuiContext& ctx, Io::ParamWriter& writer, const juce::String& code);
}

// ============================================================================
// ラベルの編集欄
// ============================================================================
// Enter か、欄の外のクリックで確定。ESC か、クリックのほかでフォーカスが外れると
// 元のラベルへ戻る。
//
// showNumber なら左に「N:」を置く (TARGET の右)。置かなければ欄だけになる
// (SLOT・TARGET の下の行)。
class GuiNameLabelEdit : public juce::Component, private juce::ChangeListener
{
	// 打っているあいだの出入りをその場で知らせる (TextEditor::onFocusLost は後回しで届き、
	// クリックでほかの番号へ移ったあとになる)
	class Editor : public GuiTextEditor
	{
	public:
		using GuiTextEditor::GuiTextEditor;

		std::function<void(bool)> onFocusChange;

		void focusGained(FocusChangeType cause) override
		{
			GuiTextEditor::focusGained(cause);

			if (onFocusChange) onFocusChange(true);
		}

		void focusLost(FocusChangeType cause) override
		{
			if (onFocusChange) onFocusChange(false);

			GuiTextEditor::focusLost(cause);
		}
	};

	GuiContext ctx;

	NameLabel::Group m_group;
	int m_index = 0;
	bool m_showNumber = false;

	GuiLabel m_number;
	Editor m_editor;

	// 欄に焦点があるか。あるあいだだけ、画面のどこかが押されるのを見張る
	bool m_editing = false;

	// 空のときに薄く出す字。色は欄の側へ写るので、色が変わったら写し直す
	juce::String m_placeholder;
	void applyPlaceholder();
	GuiColor::Refresher m_colourRefresher{ [this] { applyPlaceholder(); } };

	void focusChanged(bool gained);
	bool clickedOutside() const;

	void changeListenerCallback(juce::ChangeBroadcaster*) override { refresh(); }
public:
	GuiNameLabelEdit(const GuiContext& context);
	~GuiNameLabelEdit() override;

	void setup(juce::Component& parent, const NameLabel::Group& group, bool showNumber, int& tabOrder);

	// どのラベルを触るか。打ちかけの字は捨てる
	void setIndex(int index);
	void setTarget(const NameLabel::Group& group, int index);

	// 触る先が変わったとき。オペレーター・パッドの区分のラベルが、これに合わせて移る
	std::function<void()> onTargetChange;

	int index() const { return m_index; }
	const NameLabel::Group& group() const { return m_group; }

	void commit();
	void refresh();

	juce::TextEditor& editor() { return m_editor; }

	void setPlaceholder(const juce::String& text);

	void resized() override;

	// 欄の外が押された (焦点を取らない部品のとき)
	void mouseDown(const juce::MouseEvent& event) override;
};
