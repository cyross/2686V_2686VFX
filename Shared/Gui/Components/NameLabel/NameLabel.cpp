#include "./NameLabel.h"

#include <utility>

#include "Shared/Core/Gui/GuiI18n.h"

namespace NameLabel
{
	Confirm& confirmOverride()
	{
		static Confirm instance;

		return instance;
	}

	std::function<bool()>& clickedOutsideOverride()
	{
		static std::function<bool()> instance;

		return instance;
	}

	std::function<juce::String(int)> opTips(const GuiContext& ctx, const Group& ops)
	{
		return [ctx, ops](int op) { return ctx.audioProcessor.nameLabels.tipText(ops, op); };
	}

	juce::String confirmMessage(const juce::String& oldLabel, const juce::String& newLabel)
	{
		const auto none = I18n::pick(u8"(なし)", u8"(none)");
		const auto from = oldLabel.isEmpty() ? none : oldLabel;
		const auto to = newLabel.isEmpty() ? none : newLabel;

		// 差し込む名前の中に印の字があっても崩れないよう、つなげて作る
		return I18n::pick(u8"", u8"Change ") + from
			+ I18n::pick(u8"を", u8" to ") + to
			+ I18n::pick(u8"に切り替えますか?", u8"?");
	}

	// onYes は、答えたときに owner が残っていれば呼ぶ
	static void ask(juce::Component& owner, const juce::String& title, const juce::String& message, std::function<void()> onYes)
	{
		// 答えるころには画面が閉じられているかもしれない
		auto guarded = [safe = juce::Component::SafePointer<juce::Component>(&owner), onYes = std::move(onYes)] {
			if (safe != nullptr) onYes();
		};

		if (confirmOverride())
		{
			confirmOverride()(message, guarded);

			return;
		}

		juce::AlertWindow::showAsync(juce::MessageBoxOptions()
			.withIconType(juce::MessageBoxIconType::QuestionIcon)
			.withTitle(title)
			.withMessage(message)
			.withButton(I18n::pick(u8"はい", u8"Yes"), 1)
			.withButton(I18n::pick(u8"いいえ", u8"No"), 0)
			.withAssociatedComponent(&owner),
			[guarded](int result) { if (result == 1) guarded(); });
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

		ask(owner, I18n::pick(u8"同じラベルがあります", u8"Label already in use"), confirmMessage(old, next),
			[ctx, group, index, next] { set(ctx, group, index, next); });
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

	void switchTo(const GuiContext& ctx, juce::Component& owner, const Group& group, const juce::String& label, const juce::String& title)
	{
		const auto next = clean(label);
		const auto old = get(ctx, group, 0);

		if (next == old) return;

		if (old.isEmpty())
		{
			set(ctx, group, 0, next);

			return;
		}

		ask(owner, title, confirmMessage(old, next), [ctx, group, next] { set(ctx, group, 0, next); });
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

namespace ChannelLabel
{
	juce::String baseNameOf(const juce::File& file)
	{
		const auto name = file.getFileName();
		const int at = name.toLowerCase().lastIndexOf(".param.");

		return at > 0 ? name.substring(0, at) : file.getFileNameWithoutExtension();
	}

	juce::String readFrom(const juce::File& file)
	{
		// ラベルの無いファイルは、組み立てずに済ませる
		if (!file.loadFileAsString().contains(NameLabel::channelFileKey)) return {};

		const auto root = Io::readValueFrom(file);

		return NameLabel::clean(root[juce::Identifier(Io::ParamKey::values)][juce::Identifier(NameLabel::channelFileKey)].toString());
	}

	void afterLoad(const GuiContext& ctx, juce::Component& owner, const juce::String& code,
		const juce::File& file, const Io::ParamReader* reader)
	{
		// ファイルブラウザーがプレビューを作るために当てているあいだは尋ねない
		if (ctx.audioProcessor.stagePreviewHold > 0) return;

		const bool written = reader != nullptr && reader->keys().contains(NameLabel::channelFileKey);

		NameLabel::switchTo(ctx, owner, NameLabel::channel(code),
			written ? reader->getString(NameLabel::channelFileKey) : baseNameOf(file),
			I18n::pick(u8"チャンネルラベルの切り替え", u8"Change the channel label"));
	}

	void write(const GuiContext& ctx, Io::ParamWriter& writer, const juce::String& code)
	{
		writer.set(NameLabel::channelFileKey, NameLabel::get(ctx, NameLabel::channel(code), 0));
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
	m_editor.onFocusChange = nullptr;

	juce::Desktop::getInstance().removeGlobalMouseListener(this);
	ctx.audioProcessor.nameLabels.removeChangeListener(this);
}

void GuiNameLabelEdit::applyPlaceholder()
{
	m_editor.setTextToShowWhenEmpty(m_placeholder, GuiColor::TextEditor::Text.get().withAlpha(0.4f));
	m_editor.repaint();
}

void GuiNameLabelEdit::setPlaceholder(const juce::String& text)
{
	m_placeholder = text;
	applyPlaceholder();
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
	setPlaceholder(I18n::pick(u8"ラベル", u8"Label"));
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

	m_editor.onFocusChange = [this](bool gained) { focusChanged(gained); };
	m_editor.onFocusLost = [this] { refresh(); };

	refresh();
}

bool GuiNameLabelEdit::clickedOutside() const
{
	if (NameLabel::clickedOutsideOverride()) return NameLabel::clickedOutsideOverride()();
	if (!juce::ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown()) return false;

	// 右クリックのメニューなど、ほかの窓の中のクリックは数えない
	const auto* at = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();

	return at != nullptr && at != &m_editor && !m_editor.isParentOf(at)
		&& at->getTopLevelComponent() == getTopLevelComponent();
}

void GuiNameLabelEdit::focusChanged(bool gained)
{
	auto& desktop = juce::Desktop::getInstance();

	// 二重に登録しない
	desktop.removeGlobalMouseListener(this);

	if (gained)
	{
		m_editing = true;
		desktop.addGlobalMouseListener(this);

		return;
	}

	if (std::exchange(m_editing, false) && clickedOutside()) commit();
}

void GuiNameLabelEdit::mouseDown(const juce::MouseEvent&)
{
	if (!m_editing || !clickedOutside()) return;

	commit();

	// 確定したことが分かるよう、入力を終える
	juce::Component::unfocusAllComponents();
}

void GuiNameLabelEdit::setIndex(int index)
{
	setTarget(m_group, index);
}

void GuiNameLabelEdit::setTarget(const NameLabel::Group& group, int index)
{
	// 打っている途中に、番号を選ぶ部品が押された。移る前の番号へ付ける
	if (m_editing && clickedOutside()) commit();

	m_group = group;
	m_index = index;

	refresh();

	if (onTargetChange) onTargetChange();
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
