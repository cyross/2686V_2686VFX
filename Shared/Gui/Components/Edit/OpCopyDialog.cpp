#include "./OpCopyDialog.h"

#include "Shared/Core/Gui/GuiColor.h"
#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Core/Gui/GuiStructs.h"

namespace
{
	constexpr int padding = 10;
	constexpr int rowHeight = 24;
	constexpr int rowGap = 4;
	constexpr int gap = 6;
	constexpr int arrowWidth = 24;
	constexpr int panelWidth = 320;

	// コンボボックスの値。1 は「選ばない」、単位は 2 から
	constexpr int noneId = 1;
	constexpr int firstUnitId = 2;

	namespace Text
	{
		inline juce::String title() { return I18n::pick(u8"オペレーターの複写", u8"Copy Operators"); }
		inline juce::String from() { return I18n::pick(u8"送信元", u8"Source"); }
		inline juce::String to() { return I18n::pick(u8"送信先", u8"Destination"); }
		inline juce::String run() { return I18n::pick(u8"実行", u8"Run"); }
		inline juce::String close() { return I18n::pick(u8"閉じる", u8"Close"); }
		inline juce::String done() { return I18n::pick(u8"複写が完了しました", u8"Copy completed"); }
		inline juce::String nothing() { return I18n::pick(u8"送信元と送信先を選んでください", u8"Choose a source and a destination"); }
		inline const juce::String none = "-";
		inline const juce::String arrow = juce::String(juce::CharPointer_UTF8("→"));
	}
}

juce::String GuiOpCopyDialog::showText()
{
	return I18n::pick(u8"複写ダイアログ表示", u8"Show Copy Dialog");
}

bool GuiOpCopyDialog::available(const GuiContext& ctx, const juce::String& channel)
{
	return channel.isNotEmpty() && ParamEdit::unitNumbers(ctx, channel, head).size() >= 2;
}

GuiOpCopyDialog* GuiOpCopyDialog::open(const GuiContext& ctx, juce::Component& anchor, const ParamEdit::Target& source)
{
	auto* top = anchor.getTopLevelComponent();

	if (top == nullptr || source.channel.isEmpty()) return nullptr;

	const auto numbers = ParamEdit::unitNumbers(ctx, source.channel, head);

	if (numbers.size() < 2) return nullptr;

	auto* dialog = new GuiOpCopyDialog(ctx, *top, source, numbers);

	top->addAndMakeVisible(dialog);
	dialog->setBounds(top->getLocalBounds());
	dialog->resized();

	// ESC を受けるため、キーボードの行き先をこちらへ移す
	dialog->setWantsKeyboardFocus(true);
	dialog->toFront(true);
	dialog->grabKeyboardFocus();

	return dialog;
}

GuiOpCopyDialog::GuiOpCopyDialog(const GuiContext& ctx, juce::Component& owner, const ParamEdit::Target& src, const std::vector<int>& numbers) :
	GuiBaseComponent(ctx),
	source(src),
	title(ctx),
	fromHeader(ctx),
	toHeader(ctx),
	messageLabel(ctx),
	runBtn(ctx),
	closeBtn(ctx),
	m_owner(&owner)
{
	owner.addComponentListener(this);

	// 区分から開いたときは、写す範囲として区分の名前を見出しに添える
	const juce::String heading = source.scope == ParamEdit::Scope::Category && source.category.isNotEmpty()
		? Text::title() + ": " + source.category : Text::title();

	addAndMakeVisible(panel);

	title.setup({ .parent = panel, .title = heading, .font = juce::Font(juce::FontOptions(16.0f, juce::Font::bold)) });
	fromHeader.setup({ .parent = panel, .title = Text::from() });
	toHeader.setup({ .parent = panel, .title = Text::to() });

	panel.addAndMakeVisible(viewport);
	viewport.setViewedComponent(&rowsHolder, false);
	viewport.setScrollBarsShown(true, false);

	// 番号は画面のオペレーターと同じく 1 から
	std::vector<SelectItem> items;

	items.push_back({ .name = Text::none, .value = noneId });

	for (int i = 0; i < (int)numbers.size(); ++i)
	{
		units.push_back(head + juce::String(numbers[(size_t)i]));
		items.push_back({ .name = head + juce::String(numbers[(size_t)i] + 1), .value = firstUnitId + i });
	}

	// 行はオペレーターの数 - 1 (1 つから残りすべてへ写せる数)
	for (int i = 0; i < (int)numbers.size() - 1; ++i)
	{
		auto row = std::make_unique<Row>();

		row->from = std::make_unique<GuiComboBox>(ctx);
		row->to = std::make_unique<GuiComboBox>(ctx);
		row->arrow = std::make_unique<GuiLabel>(ctx);

		row->from->setup({ .parent = rowsHolder, .title = Text::from(), .items = items, .isReset = false });
		row->to->setup({ .parent = rowsHolder, .title = Text::to(), .items = items, .isReset = false });
		row->arrow->setup({ .parent = rowsHolder, .title = Text::arrow });

		// 見出しは列の上に 1 つだけ出す
		row->from->label.setVisible(false);
		row->to->label.setVisible(false);

		row->from->setSelectedId(noneId, juce::dontSendNotification);
		row->to->setSelectedId(noneId, juce::dontSendNotification);

		// 選び直したら、前の知らせは消す
		row->from->onChange = [this] { messageLabel.setText({}, juce::dontSendNotification); };
		row->to->onChange = [this] { messageLabel.setText({}, juce::dontSendNotification); };

		rows.push_back(std::move(row));
	}

	// 区分 (やオペレーターの EDIT) から開いたときは、そのオペレーターを送信元にしておく
	if (!rows.empty() && source.unit.isNotEmpty())
	{
		for (int i = 0; i < (int)units.size(); ++i)
		{
			if (units[(size_t)i] == source.unit) rows.front()->from->setSelectedId(firstUnitId + i, juce::dontSendNotification);
		}
	}

	messageLabel.setup({ .parent = panel, .title = {} });

	runBtn.setup({ .parent = panel, .title = Text::run(),
		.textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::DuplicateOpsBg });
	runBtn.onClick = [this] { run(); };

	closeBtn.setup({ .parent = panel, .title = Text::close() });
	closeBtn.onClick = [this] { close(); };
}

GuiOpCopyDialog::~GuiOpCopyDialog()
{
	if (auto* owner = m_owner.getComponent()) owner->removeComponentListener(this);
}

std::vector<std::pair<juce::String, juce::String>> GuiOpCopyDialog::selectedPairs() const
{
	std::vector<std::pair<juce::String, juce::String>> out;

	auto unitOf = [this](const GuiComboBox& box) -> juce::String {
		const int index = box.getSelectedId() - firstUnitId;

		return index >= 0 && index < (int)units.size() ? units[(size_t)index] : juce::String();
	};

	for (const auto& row : rows)
	{
		const auto from = unitOf(*row->from);
		const auto to = unitOf(*row->to);

		if (from.isEmpty() || to.isEmpty() || from == to) continue;

		out.emplace_back(from, to);
	}

	return out;
}

int GuiOpCopyDialog::run()
{
	const auto pairs = selectedPairs();

	if (pairs.empty())
	{
		messageLabel.setText(Text::nothing(), juce::dontSendNotification);
		return 0;
	}

	// 写す範囲の単位を、組の単位へ置き換えて写す。Unit で単位が空なら、
	// 置き換えの元として最初の単位を入れておく
	auto src = source;

	if (src.unit.isEmpty()) src.unit = units.front();

	const int done = ParamEdit::duplicatePairs(ctx, src, pairs);

	messageLabel.setText(Text::done(), juce::dontSendNotification);

	return done;
}

void GuiOpCopyDialog::close()
{
	if (closing) return;

	closing = true;

	setVisible(false);

	if (auto* owner = m_owner.getComponent())
	{
		owner->removeComponentListener(this);
		owner->removeChildComponent(this);
	}

	m_owner = nullptr;

	juce::MessageManager::callAsync([self = this] { delete self; });
}

void GuiOpCopyDialog::componentBeingDeleted(juce::Component& c)
{
	if (&c != m_owner.getComponent()) return;

	c.removeComponentListener(this);
	m_owner = nullptr;

	if (!closing) delete this;
}

bool GuiOpCopyDialog::keyPressed(const juce::KeyPress& key)
{
	if (key == juce::KeyPress::escapeKey)
	{
		close();
		return true;
	}

	return false;
}

// 板の外 (暗くしたところ) を押したら閉じる。板の中のクリックは板が受ける
void GuiOpCopyDialog::mouseDown(const juce::MouseEvent& e)
{
	if (e.eventComponent == this) close();
}

int GuiOpCopyDialog::preferredPanelHeight() const
{
	const int n = (int)rows.size();

	return padding
		+ rowHeight + gap                     // 見出し
		+ rowHeight + rowGap                  // 送信元・送信先
		+ n * rowHeight + (n - 1) * rowGap    // 行
		+ gap + rowHeight                     // 知らせ
		+ gap + rowHeight                     // 実行・閉じる
		+ padding;
}

void GuiOpCopyDialog::resized()
{
	auto bounds = getLocalBounds();

	const int w = juce::jmin(panelWidth, bounds.getWidth() - 20);
	const int h = juce::jmin(preferredPanelHeight(), bounds.getHeight() - 40);

	panel.setBounds(bounds.withSizeKeepingCentre(juce::jmax(0, w), juce::jmax(0, h)));

	auto area = panel.getLocalBounds().reduced(padding);

	title.setBounds(area.removeFromTop(rowHeight));
	area.removeFromTop(gap);

	const int colW = (area.getWidth() - arrowWidth) / 2;

	{
		auto header = area.removeFromTop(rowHeight);

		fromHeader.setBounds(header.removeFromLeft(colW));
		header.removeFromLeft(arrowWidth);
		toHeader.setBounds(header.removeFromLeft(colW));
	}

	area.removeFromTop(rowGap);

	auto buttons = area.removeFromBottom(rowHeight);
	area.removeFromBottom(gap);
	messageLabel.setBounds(area.removeFromBottom(rowHeight));
	area.removeFromBottom(gap);

	// 行は入りきらなければスクロールする
	viewport.setBounds(area);

	const int n = (int)rows.size();
	const int contentH = n * rowHeight + juce::jmax(0, n - 1) * rowGap;
	const bool scrolls = contentH > area.getHeight();
	const int contentW = area.getWidth() - (scrolls ? viewport.getScrollBarThickness() : 0);
	const int rowColW = (contentW - arrowWidth) / 2;

	rowsHolder.setSize(contentW, contentH);

	for (int i = 0; i < n; ++i)
	{
		auto& row = *rows[(size_t)i];
		juce::Rectangle<int> r(0, i * (rowHeight + rowGap), contentW, rowHeight);

		row.from->setBounds(r.removeFromLeft(rowColW));
		row.arrow->setBounds(r.removeFromLeft(arrowWidth));
		row.to->setBounds(r.removeFromLeft(rowColW));
	}

	{
		const int half = (buttons.getWidth() - gap) / 2;

		runBtn.setBounds(buttons.removeFromLeft(half));
		buttons.removeFromLeft(gap);
		closeBtn.setBounds(buttons);
	}
}

void GuiOpCopyDialog::paint(juce::Graphics& g)
{
	g.fillAll(GuiColor::Edit::DialogBackdrop);
}

void GuiOpCopyDialog::Panel::paint(juce::Graphics& g)
{
	auto b = getLocalBounds().toFloat();

	g.setColour(GuiColor::Edit::DialogBg);
	g.fillRoundedRectangle(b, 6.0f);

	g.setColour(GuiColor::Edit::DialogBorder);
	g.drawRoundedRectangle(b.reduced(1.0f), 6.0f, 2.0f);
}
