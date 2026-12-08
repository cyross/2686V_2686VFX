#pragma once

#include <JuceHeader.h>

#include <memory>
#include <vector>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiParamEdit.h"

// ============================================================================
// オペレーターの複写ダイアログ (FM 音源のチャンネル)
// ============================================================================
// 送信元と送信先のコンボボックスの組を「オペレーターの数 - 1」行並べ、
// 「実行」で選んだ組をまとめて写す。同じ送信元を何行にも選べば、1 つの
// オペレーターを何か所へも写せる。
//
//   EDIT の「複写ダイアログ表示」: オペレーター単位のパラメータすべて
//   区分の見出しの右クリック「複写ダイアログ表示」: その区分のパラメータだけ
//
// 写し終えたら「複写が完了しました」と出し、ダイアログは閉じない。
// 「閉じる」・ダイアログの外のクリック・ESC で閉じる。
//
// 窓 (エディタ) 全体へ重ね、外側は薄く暗くする。自分で自分を持ち、閉じたら
// 片付く。出した先が先に消えるときも一緒に消える。
class GuiOpCopyDialog : public juce::Component, public GuiBaseComponent, private juce::ComponentListener
{
public:
	// オペレーターの単位の頭
	static inline const juce::String head = "OP";

	// source のチャンネルに、写し合えるオペレーターがあるか (2 つ以上)
	static bool available(const GuiContext& ctx, const juce::String& channel);

	// EDIT のボタンと、区分の右クリックのメニューの文字 (「複写ダイアログ表示」)
	static juce::String showText();

	// anchor の窓の上へ出す。source は写す範囲 (Unit ならオペレーターまるごと、
	// Category なら区分)。source.unit があれば 1 行目の送信元に選んでおく。
	// 出せなかったときは nullptr。
	static GuiOpCopyDialog* open(const GuiContext& ctx, juce::Component& anchor, const ParamEdit::Target& source);

	~GuiOpCopyDialog() override;

	void close();

	bool keyPressed(const juce::KeyPress& key) override;
	void mouseDown(const juce::MouseEvent& e) override;
	void paint(juce::Graphics& g) override;
	void resized() override;

	// テストから触る口
	int rowCount() const { return (int)rows.size(); }
	GuiComboBox& fromBox(int row) { return *rows[(size_t)row]->from; }
	GuiComboBox& toBox(int row) { return *rows[(size_t)row]->to; }
	GuiTextButton& runButton() { return runBtn; }
	GuiTextButton& closeButton() { return closeBtn; }
	juce::String message() const { return messageLabel.getText(); }
	juce::Rectangle<int> panelBounds() const { return panel.getBounds(); }
	const ParamEdit::Target& sourceTarget() const { return source; }
	const GuiContext& context() const { return ctx; }

	// 選んでいる組 (送信元・送信先の単位の名前)。どちらかが「-」の行と、
	// 送信元と送信先が同じ行は入れない
	std::vector<std::pair<juce::String, juce::String>> selectedPairs() const;

	// 「実行」を押したときと同じ。写した組の数を返す
	int run();
private:
	GuiOpCopyDialog(const GuiContext& ctx, juce::Component& owner, const ParamEdit::Target& source, const std::vector<int>& numbers);

	void componentBeingDeleted(juce::Component& c) override;

	int preferredPanelHeight() const;

	// 区分の板 (中身を並べる。外側のクリックと見分けるため別の部品にする)
	struct Panel : public juce::Component
	{
		void paint(juce::Graphics& g) override;
	};

	struct Row
	{
		std::unique_ptr<GuiComboBox> from, to;
		std::unique_ptr<GuiLabel> arrow;
	};

	ParamEdit::Target source;

	// 単位の名前 (OP0 など、パラメータ ID のもの)。コンボボックスの値 2 から順に並ぶ
	std::vector<juce::String> units;

	Panel panel;
	juce::Viewport viewport;
	juce::Component rowsHolder;

	GuiLabel title, fromHeader, toHeader, messageLabel;
	std::vector<std::unique_ptr<Row>> rows;
	GuiTextButton runBtn, closeBtn;

	juce::Component::SafePointer<juce::Component> m_owner;
	bool closing = false;
};
