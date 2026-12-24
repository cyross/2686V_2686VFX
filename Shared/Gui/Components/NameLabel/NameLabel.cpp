#include "./NameLabel.h"

#include "Shared/Core/Gui/GuiI18n.h"

namespace NameLabel
{
	Confirm& confirmOverride()
	{
		static Confirm instance;

		return instance;
	}

	juce::String confirmMessage(const juce::String& oldLabel, const juce::String& newLabel)
	{
		const auto from = oldLabel.isEmpty() ? I18n::pick(u8"(なし)", u8"(none)") : oldLabel;

		// 差し込む名前の中に印の字があっても崩れないよう、つなげて作る
		return I18n::pick(u8"", u8"Change ") + from
			+ I18n::pick(u8"を", u8" to ") + newLabel
			+ I18n::pick(u8"に切り替えますか?", u8"?");
	}

	juce::String get(const GuiContext& ctx, const Group& group, int index)
	{
		return ctx.audioProcessor.nameLabels.get(group, index);
	}

	void set(const GuiContext& ctx, const Group& group, int index, const juce::String& label)
	{
		if (index < 0 || index >= group.count) return;
		if (get(ctx, group, index) == clean(label)) return;

		ctx.audioProcessor.nameLabels.set(group.key(index), label);

		// パラメータではないので、プロジェクトが変わったことを DAW へ自分で伝える
		ctx.apvts.processor.updateHostDisplay(
			juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
	}

	void request(const GuiContext& ctx, juce::Component& owner, const Group& group, int index, const juce::String& label)
	{
		if (index < 0 || index >= group.count) return;

		const auto next = clean(label);
		const auto old = get(ctx, group, index);

		if (next == old) return;

		if (!ctx.audioProcessor.nameLabels.isUsedByOther(group, index, next))
		{
			set(ctx, group, index, next);

			return;
		}

		// 答えるころには画面が閉じられているかもしれない
		juce::Component::SafePointer<juce::Component> safe(&owner);

		auto onYes = [ctx, safe, group, index, next] {
			if (safe != nullptr) set(ctx, group, index, next);
		};

		const auto message = confirmMessage(old, next);

		if (confirmOverride())
		{
			confirmOverride()(message, onYes);

			return;
		}

		juce::AlertWindow::showAsync(juce::MessageBoxOptions()
			.withIconType(juce::MessageBoxIconType::QuestionIcon)
			.withTitle(I18n::pick(u8"同じラベルがあります", u8"Label already in use"))
			.withMessage(message)
			.withButton(I18n::pick(u8"はい", u8"Yes"), 1)
			.withButton(I18n::pick(u8"いいえ", u8"No"), 0)
			.withAssociatedComponent(&owner),
			[onYes](int result) { if (result == 1) onYes(); });
	}

	void afterLoad(const GuiContext& ctx, juce::Component& owner, const Group& group, int index, const juce::String& oldLabel)
	{
		if (index < 0 || index >= group.count) return;

		// ファイルブラウザーがプレビューを作るために当てているあいだは尋ねない
		if (ctx.audioProcessor.stagePreviewHold > 0) return;

		auto& store = ctx.audioProcessor.nameLabels;
		const auto loaded = store.get(group, index);

		if (loaded == oldLabel || !store.isUsedByOther(group, index, loaded)) return;

		store.set(group.key(index), oldLabel);

		request(ctx, owner, group, index, loaded);
	}

	void read(const GuiContext& ctx, const Io::ParamReader& reader, const Group& group, int index)
	{
		if (!reader.keys().contains(fileKey)) return;

		ctx.audioProcessor.nameLabels.set(group.key(index), reader.getString(fileKey));
	}

	void write(const GuiContext& ctx, Io::ParamWriter& writer, const Group& group, int index)
	{
		writer.set(fileKey, get(ctx, group, index));
	}

	void readAll(const GuiContext& ctx, const Io::ParamReader& reader, const Group& group)
	{
		const auto labels = reader.getStringArray(fileKey);

		for (int i = 0; i < group.count && i < (int)labels.size(); ++i)
		{
			ctx.audioProcessor.nameLabels.set(group.key(i), labels[(size_t)i]);
		}
	}

	void writeAll(const GuiContext& ctx, Io::ParamWriter& writer, const Group& group)
	{
		std::vector<juce::String> labels;

		for (int i = 0; i < group.count; ++i) labels.push_back(get(ctx, group, i));

		writer.setArray(fileKey, labels);
	}
}

GuiNameLabelEdit::GuiNameLabelEdit(const GuiContext& context) :
	ctx(context),
	m_number(context),
	m_editor(context)
{
	ctx.audioProcessor.nameLabels.addChangeListener(this);
}

GuiNameLabelEdit::~GuiNameLabelEdit()
{
	ctx.audioProcessor.nameLabels.removeChangeListener(this);
}

void GuiNameLabelEdit::setup(juce::Component& parent, const NameLabel::Group& group, bool showNumber, int& tabOrder)
{
	parent.addAndMakeVisible(*this);

	m_group = group;
	m_showNumber = showNumber;

	m_number.setup({ .parent = *this, .title = {}, .justification = juce::Justification::centredRight });
	m_number.setVisible(showNumber);

	m_editor.setup({ .parent = *this, .title = {} });
	m_editor.label.setVisible(false);
	m_editor.setFont(juce::Font(juce::FontOptions(13.0f)));
	m_editor.setIndents(4, 0);
	m_editor.setJustification(juce::Justification::centredLeft);
	m_editor.setInputRestrictions(NameLabel::maxLength);
	m_editor.setSelectAllWhenFocused(true);
	m_editor.setTextToShowWhenEmpty(I18n::pick(u8"ラベル", u8"Label"), GuiColor::TextEditor::Text.get().withAlpha(0.4f));
	m_editor.setWantsKeyboardFocus(true);
	m_editor.setExplicitFocusOrder(++tabOrder);

	m_editor.onReturnKey = [this] {
		commit();

		// 確定したことが分かるよう、入力を終える
		juce::Component::unfocusAllComponents();
	};

	m_editor.onEscapeKey = [this] {
		refresh();
		juce::Component::unfocusAllComponents();
	};

	m_editor.onFocusLost = [this] { refresh(); };

	refresh();
}

void GuiNameLabelEdit::setIndex(int index)
{
	m_index = index;

	refresh();
}

void GuiNameLabelEdit::setTarget(const NameLabel::Group& group, int index)
{
	m_group = group;

	setIndex(index);
}

void GuiNameLabelEdit::commit()
{
	const auto text = m_editor.getText();

	NameLabel::request(ctx, *this, m_group, m_index, text);

	// 尋ねているあいだは元のラベルを出しておく
	refresh();
}

void GuiNameLabelEdit::refresh()
{
	const auto& store = ctx.audioProcessor.nameLabels;

	m_number.setText(juce::String(m_index + m_group.firstNumber) + ":", juce::dontSendNotification);
	m_editor.setText(store.get(m_group, m_index), juce::dontSendNotification);
}

void GuiNameLabelEdit::resized()
{
	auto area = getLocalBounds();

	if (m_showNumber) m_number.setBounds(area.removeFromLeft(28));

	m_editor.setBounds(area);
}
