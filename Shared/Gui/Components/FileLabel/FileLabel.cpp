#include "./FileLabel.h"

#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Core/Gui/GuiValues.h"

namespace FileLabel
{
	juce::String baseNameOf(const juce::File& file)
	{
		auto name = file.getFileName();

		// 書き出す形 (.json / .yaml) のあとに、種類 (.ampEnv など) を落とす
		if (file.hasFileExtension("json;yaml;yml")) name = name.upToLastOccurrenceOf(".", false, false);

		const int param = name.toLowerCase().lastIndexOf(".param.");

		if (param > 0) return name.substring(0, param);

		const int kind = name.lastIndexOfChar('.');

		return kind > 0 ? name.substring(0, kind) : name;
	}

	juce::String get(const GuiContext& ctx, const NameLabel::Slot& slot)
	{
		return ctx.audioProcessor.nameLabels.find(slot.labelKey()).value_or(juce::String());
	}

	juce::String fileNameOf(const GuiContext& ctx, const NameLabel::Slot& slot)
	{
		return ctx.audioProcessor.nameLabels.find(slot.fileKey()).value_or(juce::String());
	}

	juce::String tipText(const GuiContext& ctx, const NameLabel::Slot& slot)
	{
		const auto file = fileNameOf(ctx, slot);

		return file.isEmpty() ? get(ctx, slot) : get(ctx, slot) + "(" + file + ")";
	}

	void setFile(const GuiContext& ctx, const NameLabel::Slot& slot, const juce::File& file)
	{
		if (fileNameOf(ctx, slot) == file.getFileName()) return;

		ctx.audioProcessor.nameLabels.set(slot.fileKey(), file.getFileName());

		ctx.apvts.processor.updateHostDisplay(
			juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
	}

	void afterLoad(const GuiContext& ctx, juce::Component& owner, const NameLabel::Slot& slot,
		const juce::File& file, const std::optional<juce::String>& written)
	{
		// ファイルブラウザーがプレビューを作るために当てているあいだは触らない
		if (ctx.audioProcessor.stagePreviewHold > 0) return;

		setFile(ctx, slot, file);

		NameLabel::switchTo(ctx, owner, slot.group(), written.value_or(baseNameOf(file)),
			I18n::pick(u8"ラベルの切り替え", u8"Change the label"));
	}

	void afterLoad(const GuiContext& ctx, juce::Component& owner, const NameLabel::Slot& slot,
		const juce::File& file, const Io::ParamReader& reader)
	{
		const auto key = slot.name + NameLabel::Slot::labelTail;

		afterLoad(ctx, owner, slot, file,
			reader.keys().contains(key) ? std::optional<juce::String>(reader.getString(key)) : std::nullopt);
	}

	void read(const GuiContext& ctx, const Io::ParamReader& reader, const NameLabel::Slot& slot)
	{
		if (ctx.audioProcessor.stagePreviewHold > 0) return;

		auto& store = ctx.audioProcessor.nameLabels;

		store.set(slot.labelKey(), reader.getString(slot.name + NameLabel::Slot::labelTail));
		store.set(slot.fileKey(), reader.getString(slot.name + NameLabel::Slot::fileTail));
	}

	void clear(const GuiContext& ctx, const NameLabel::Slot& slot)
	{
		if (ctx.audioProcessor.stagePreviewHold > 0) return;

		ctx.audioProcessor.nameLabels.reset(slot.labelKey());
		ctx.audioProcessor.nameLabels.reset(slot.fileKey());
	}

	void write(const GuiContext& ctx, Io::ParamWriter& writer, const NameLabel::Slot& slot)
	{
		writer.set(slot.name + NameLabel::Slot::labelTail, get(ctx, slot));
		writer.set(slot.name + NameLabel::Slot::fileTail, fileNameOf(ctx, slot));
	}
}

// ============================================================================
// ラベルの行
// ============================================================================
GuiLabelRow::GuiLabelRow(const GuiContext& context, const GuiColor::Entry& background) :
	ctx(context),
	m_edit(context),
	m_background(background)
{
	ctx.audioProcessor.nameLabels.addChangeListener(this);
}

GuiLabelRow::~GuiLabelRow()
{
	ctx.audioProcessor.nameLabels.removeChangeListener(this);
}

void GuiLabelRow::setupEdit(const NameLabel::Group& group, const juce::String& placeholder, int& tabOrder)
{
	m_edit.setup(*this, group, false, tabOrder);

	auto& editor = m_edit.editor();

	// 欄が低いので、オペレーターなどのラベルの欄より小さい字にする
	editor.applyFontToAllText(juce::Font(juce::FontOptions(CoreGuiValue::LabelRow::fontSize)));
	editor.setTextToShowWhenEmpty(placeholder, GuiColor::TextEditor::Text.get().withAlpha(0.4f));
}

void GuiLabelRow::setup(const NameLabel::Group& group, const juce::String& placeholder, int& tabOrder)
{
	setupEdit(group, placeholder, tabOrder);
}

void GuiLabelRow::setup(const NameLabel::Slot& slot, const juce::String& placeholder, int& tabOrder)
{
	setupEdit(slot.group(), placeholder, tabOrder);
	setSlot(slot);
}

void GuiLabelRow::setSlot(const NameLabel::Slot& slot)
{
	m_slot = slot;
	m_edit.setTarget(slot.group(), 0);

	updateTip();
}

void GuiLabelRow::updateTip()
{
	if (m_slot.has_value()) m_edit.editor().setTooltip(FileLabel::tipText(ctx, *m_slot));
}

void GuiLabelRow::place(juce::Rectangle<int>& rect, int gapBelow)
{
	setBounds(rect.removeFromTop(CoreGuiValue::LabelRow::totalHeight));
	rect.removeFromTop(gapBelow);
}

void GuiLabelRow::resized()
{
	namespace Row = CoreGuiValue::LabelRow;

	m_edit.setBounds(getLocalBounds().reduced(0, Row::padding).reduced(Row::margin));
}

// ============================================================================
// 区分のラベル
// ============================================================================
namespace CategoryLabel
{
	using NameLabel::categoryHead;

	static GuiLabelRow* rowOf(GuiCategoryLabel& category) { return dynamic_cast<GuiLabelRow*>(category.getLabelRow()); }

	juce::String nameOf(const juce::String& caption)
	{
		const auto upper = caption.toUpperCase(); // 文字を指すあいだ、持っておく
		juce::String name;

		for (auto p = upper.getCharPointer(); !p.isEmpty(); ++p)
		{
			const auto c = *p;

			if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) name += juce::String::charToString(c);
			else if (name.isNotEmpty() && !name.endsWithChar('_')) name += "_";
		}

		return categoryHead + name.trimCharactersAtEnd("_");
	}

	static void collect(juce::Component& at, std::vector<GuiCategoryLabel*>& categories, GuiNameLabelEdit*& target)
	{
		for (auto* child : at.getChildren())
		{
			if (auto* category = dynamic_cast<GuiCategoryLabel*>(child)) categories.push_back(category);
			else if (auto* edit = dynamic_cast<GuiNameLabelEdit*>(child))
			{
				// 波形スロットの欄ではなく、オペレーター・パッドの欄
				if (edit->group().numberAlways) target = edit;
			}
			else collect(*child, categories, target);
		}
	}

	void attachAll(const GuiContext& ctx, juce::Component& root, const juce::Component* mainArea, const juce::String& code)
	{
		std::vector<GuiCategoryLabel*> categories;
		GuiNameLabelEdit* target = nullptr;

		collect(root, categories, target);

		std::vector<juce::Component::SafePointer<GuiLabelRow>> followers;

		const auto scopeOfTarget = [](const GuiNameLabelEdit& edit) { return edit.group().key(edit.index()) + "_"; };

		for (auto* category : categories)
		{
			if (category->onImport == nullptr || category->getLabelRow() != nullptr) continue;

			const auto& own = category->getLabelScope();
			const bool follows = own.isEmpty() && target != nullptr && mainArea != nullptr && !mainArea->isParentOf(category);

			auto row = std::make_unique<GuiLabelRow>(ctx, GuiColor::CategoryLabel::Bg);

			int tabOrder = 0;

			row->setup(NameLabel::Slot{ own.isNotEmpty() ? own : follows ? scopeOfTarget(*target) : code, nameOf(category->getCaption()) },
				I18n::pick(u8"区分ラベル", u8"Section label"), tabOrder);

			if (follows) followers.push_back(row.get());

			category->setLabelRow(std::move(row));
		}

		if (target == nullptr || followers.empty()) return;

		target->onTargetChange = [target, followers, scopeOfTarget] {
			for (auto& row : followers)
			{
				if (row != nullptr) row->setSlot({ scopeOfTarget(*target), row->slot()->name });
			}
		};
	}

	void afterLoad(GuiCategoryLabel& category, const juce::File& file, const juce::String& format)
	{
		auto* row = rowOf(category);

		if (row == nullptr) return;

		std::optional<juce::String> written;

		// 3.0.0 より前の行だけのファイルには、ラベルが無い
		if (!Io::isLegacyFile(file))
		{
			const auto root = Io::readValueFrom(file);
			const auto* values = root[juce::Identifier(Io::ParamKey::values)].getDynamicObject();

			// 読めないファイルなら、中身も変わっていない
			if (values == nullptr) return;
			if (format.isNotEmpty() && root[juce::Identifier(Io::ParamKey::format)].toString() != format) return;

			const auto own = row->slot()->name + NameLabel::Slot::labelTail;

			// 同じ種類でも、書き出した区分の見出しが違うことがある (HW AMP ENV と AMP ENV など)
			for (const auto& property : values->getProperties())
			{
				const auto key = property.name.toString();

				if (!key.startsWith(categoryHead) || !key.endsWith(NameLabel::Slot::labelTail)) continue;
				if (written.has_value() && key != own) continue;

				written = property.value.toString();
			}
		}

		FileLabel::afterLoad(category.context(), category, *row->slot(), file, written);
	}

	void write(GuiCategoryLabel& category, Io::ParamWriter& writer, const juce::File& file)
	{
		auto* row = rowOf(category);

		if (row == nullptr) return;

		FileLabel::setFile(category.context(), *row->slot(), file);
		FileLabel::write(category.context(), writer, *row->slot());
	}

	void readAll(const GuiContext& ctx, const Io::ParamReader& reader, const juce::String& scope)
	{
		if (ctx.audioProcessor.stagePreviewHold > 0) return;

		NameLabelStore::Map labels;

		for (const auto& key : reader.keys())
		{
			if (key.startsWith(categoryHead)) labels[scope + key] = NameLabel::cleanFor(key, reader.getString(key));
		}

		ctx.audioProcessor.nameLabels.replaceHead(scope + categoryHead, labels);
	}

	void clearAll(const GuiContext& ctx, const juce::String& scope)
	{
		if (ctx.audioProcessor.stagePreviewHold > 0) return;

		auto labels = ctx.audioProcessor.nameLabels.withHead(scope);

		std::erase_if(labels, [](const auto& item) { return NameLabel::isFileLabelKey(item.first) && item.first.contains(categoryHead); });

		ctx.audioProcessor.nameLabels.replaceHead(scope, labels);
	}

	void writeAll(const GuiContext& ctx, Io::ParamWriter& writer, const juce::String& scope)
	{
		for (const auto& [key, label] : ctx.audioProcessor.nameLabels.withHead(scope + categoryHead))
		{
			writer.set(key.substring(scope.length()), label);
		}
	}
}
