#include "./GuiOpzx7Load.h"

#include <vector>

#include "../../Core/Gui/GuiPluginContext.h"
#include "../../Core/Processor/PluginProcessor.h"
#include "Shared/Gui/Const/GuiSettingsValues.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Gui/GuiHelpers.h"

GuiOpzx7Load::GuiOpzx7Load(const GuiContext& context) :
	ctx(context),
	majorCat(context),
	lightToggle(context),
	unisonSelector(context),
	polyphonySelector(context),
	rateSelector(context),
	featuresLabel(context),
	envelopesToggle(context),
	sequencersToggle(context),
	modulatorsToggle(context),
	lfoToggle(context),
	unisonToggle(context),
	gpuToggle(context),
	gpuStatusLabel(context)
{
}

void GuiOpzx7Load::setup(juce::Component& parent, const juce::Font& toggleFont, int& tabOrder)
{
	majorCat.setupMajorCategory({ .parent = parent, .title = Opzx7LoadGuiText::major, .enableChangeDetailVisible = true });
	// 開閉は、SETTINGS を作り直しても (言語の切り替え) 引き継ぐ
	majorCat.rememberDetailVisible(pluginOf(ctx).settingsOpenCategories, "load");

	lightToggle.setup({ .parent = parent, .title = Opzx7LoadGuiText::light, .font = toggleFont, .isReset = false });
	lightToggle.setTooltip(Opzx7LoadGuiText::lightTooltip);
	lightToggle.setWantsKeyboardFocus(true);
	lightToggle.setExplicitFocusOrder(++tabOrder);
	lightToggle.onClick = [this] {
		pluginOf(ctx).opzx7Load.light = lightToggle.getToggleState();
		enableRows();
		};

	auto numberItems = [](const auto& choices) {
		std::vector<SelectItem> items;

		for (int v : choices) items.push_back({ .name = juce::String(v), .value = v });

		return items;
		};

	// 番号は RATE と同じ。1: 96k、2: 55.5k、4: 48k、5: 44.1k、7: 32k、8: 22.05k
	auto rateName = [](int index) -> juce::String {
		switch (index) {
		case 2: return "55.5kHz";
		case 4: return "48kHz";
		case 5: return "44.1kHz";
		case 7: return "32kHz";
		case 8: return "22.05kHz";
		default: return juce::String(index);
		}
		};

	std::vector<SelectItem> rateItems;

	for (int r : Opzx7CpuLoad::rateChoices) rateItems.push_back({ .name = rateName(r), .value = r });

	unisonSelector.setup({ .parent = parent, .id = "", .title = Opzx7LoadGuiText::unisonMax, .items = numberItems(Opzx7CpuLoad::unisonChoices), .isReset = false });
	unisonSelector.setWantsKeyboardFocus(true);
	unisonSelector.setExplicitFocusOrder(++tabOrder);
	unisonSelector.onChange = [this] { pluginOf(ctx).opzx7Load.lightUnison = unisonSelector.getSelectedId(); };

	polyphonySelector.setup({ .parent = parent, .id = "", .title = Opzx7LoadGuiText::polyphonyMax, .items = numberItems(Opzx7CpuLoad::polyphonyChoices), .isReset = false });
	polyphonySelector.setWantsKeyboardFocus(true);
	polyphonySelector.setExplicitFocusOrder(++tabOrder);
	polyphonySelector.onChange = [this] { pluginOf(ctx).opzx7Load.lightPolyphony = polyphonySelector.getSelectedId(); };

	rateSelector.setup({ .parent = parent, .id = "", .title = Opzx7LoadGuiText::rateMax, .items = rateItems, .isReset = false });
	rateSelector.setWantsKeyboardFocus(true);
	rateSelector.setExplicitFocusOrder(++tabOrder);
	rateSelector.onChange = [this] { pluginOf(ctx).opzx7Load.lightRate = rateSelector.getSelectedId(); };

	featuresLabel.setup({ .parent = parent, .title = Opzx7LoadGuiText::features });
	featuresLabel.setJustificationType(juce::Justification::centredLeft);
	featuresLabel.setWantsKeyboardFocus(false);

	struct Feature
	{
		GuiToggleButton* toggle;
		const I18n::Text* title;
		const I18n::Text* tooltip;
		bool Opzx7CpuLoad::* field;
	};

	const Feature features[] = {
		{ &envelopesToggle, &Opzx7LoadGuiText::envelopes, &Opzx7LoadGuiText::envelopesTooltip, &Opzx7CpuLoad::envelopes },
		{ &sequencersToggle, &Opzx7LoadGuiText::sequencers, &Opzx7LoadGuiText::sequencersTooltip, &Opzx7CpuLoad::sequencers },
		{ &modulatorsToggle, &Opzx7LoadGuiText::modulators, &Opzx7LoadGuiText::modulatorsTooltip, &Opzx7CpuLoad::modulators },
		{ &lfoToggle, &Opzx7LoadGuiText::lfo, &Opzx7LoadGuiText::lfoTooltip, &Opzx7CpuLoad::lfo },
		{ &unisonToggle, &Opzx7LoadGuiText::unison, &Opzx7LoadGuiText::unisonTooltip, &Opzx7CpuLoad::unison },
	};

	for (const auto& f : features) {
		auto* toggle = f.toggle;
		auto field = f.field;

		toggle->setup({ .parent = parent, .title = *f.title, .font = toggleFont, .isReset = false });
		toggle->setTooltip(*f.tooltip);
		toggle->setWantsKeyboardFocus(true);
		toggle->setExplicitFocusOrder(++tabOrder);
		toggle->onClick = [this, toggle, field] { pluginOf(ctx).opzx7Load.*field = toggle->getToggleState(); };
	}

	// GPU (4.5.0)。使えるかはマシンで決まるので、起動したときに 1 回だけ調べたものを出す
	const auto& gpu = GpuCl::status();

	gpuToggle.setup({ .parent = parent, .title = Opzx7LoadGuiText::gpu, .font = toggleFont, .isReset = false });
	gpuToggle.setTooltip(Opzx7LoadGuiText::gpuTooltip);
	gpuToggle.setWantsKeyboardFocus(true);
	gpuToggle.setExplicitFocusOrder(++tabOrder);
	gpuToggle.onClick = [this] {
		auto& plugin = pluginOf(ctx);

		plugin.opzx7Load.gpu = gpuToggle.getToggleState();
		plugin.syncOpzx7Gpu();
	};

	gpuStatusLabel.setup({ .parent = parent, .title = gpu.available
		? juce::String(Opzx7LoadGuiText::gpuReady) + gpu.deviceName
		: juce::String(Opzx7LoadGuiText::gpuUnavailable) + gpu.reason });
	gpuStatusLabel.setJustificationType(juce::Justification::centredLeft);
	gpuStatusLabel.setWantsKeyboardFocus(false);

	refresh();
}

void GuiOpzx7Load::layout(juce::Rectangle<int>& area)
{
	// [[負荷軽減設定]]。閉じているあいだは中の部品を出さず、場所も取らない
	const bool open = layoutMajorCategory(majorCat, area, true);

	for (auto* c : std::initializer_list<juce::Component*>{
		&lightToggle, &unisonSelector, &unisonSelector.label, &polyphonySelector, &polyphonySelector.label, &rateSelector, &rateSelector.label,
		&featuresLabel, &envelopesToggle, &sequencersToggle, &modulatorsToggle, &lfoToggle, &unisonToggle,
		&gpuToggle, &gpuStatusLabel })
		c->setVisible(open);

	if (open)
	{
		// 1 行目: 負荷軽減モードと、そのときの上限
		auto row = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

		// 見出しにあたる左端の部品は、壁紙ファイルの行のラベルと同じ幅
		lightToggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));

		// 2 つ目からの部品の左端は、壁紙ファイルの入力欄にそろえる (最初の上限はすぐ右に置く)
		for (auto* selector : { &unisonSelector, &polyphonySelector, &rateSelector }) {
			if (selector != &unisonSelector) row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
			selector->label.setBounds(row.removeFromLeft(Opzx7LoadGuiValue::labelWidth));
			selector->setBounds(row.removeFromLeft(Opzx7LoadGuiValue::selectorWidth));
		}

		area.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

		// 2 行目: 使う機能。左に見出しを置く
		auto features = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

		featuresLabel.setBounds(features.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
		envelopesToggle.setBounds(features.removeFromLeft(Opzx7LoadGuiValue::envelopesWidth));

		for (auto [toggle, width] : std::initializer_list<std::pair<GuiToggleButton*, int>>{
			{ &sequencersToggle, Opzx7LoadGuiValue::featureWidth },
			{ &modulatorsToggle, Opzx7LoadGuiValue::featureWidth },
			{ &lfoToggle, Opzx7LoadGuiValue::lfoWidth },
			{ &unisonToggle, Opzx7LoadGuiValue::featureWidth } }) {
			features.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
			toggle->setBounds(features.removeFromLeft(width));
		}

		area.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

		// 3 行目: GPU を利用と、見つけた GPU
		auto gpuRow = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

		gpuToggle.setBounds(gpuRow.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
		gpuStatusLabel.setBounds(gpuRow.removeFromLeft(Opzx7LoadGuiValue::gpuStatusWidth));
	}

	majorCat.endMajor(area);
}

void GuiOpzx7Load::refresh()
{
	const auto& load = pluginOf(ctx).opzx7Load;

	lightToggle.setToggleState(load.light, juce::dontSendNotification);
	unisonSelector.setSelectedId(load.lightUnison, juce::dontSendNotification);
	polyphonySelector.setSelectedId(load.lightPolyphony, juce::dontSendNotification);
	rateSelector.setSelectedId(load.lightRate, juce::dontSendNotification);
	envelopesToggle.setToggleState(load.envelopes, juce::dontSendNotification);
	sequencersToggle.setToggleState(load.sequencers, juce::dontSendNotification);
	modulatorsToggle.setToggleState(load.modulators, juce::dontSendNotification);
	lfoToggle.setToggleState(load.lfo, juce::dontSendNotification);
	unisonToggle.setToggleState(load.unison, juce::dontSendNotification);

	// GPU が無ければ、入れてあっても切って見せ、押せなくする
	const bool gpuAvailable = GpuCl::status().available;

	gpuToggle.setToggleState(load.gpu && gpuAvailable, juce::dontSendNotification);
	gpuToggle.setEnabled(gpuAvailable);

	enableRows();
}

void GuiOpzx7Load::enableRows()
{
	const bool light = pluginOf(ctx).opzx7Load.light;

	unisonSelector.setEnabledWithLabel(light);
	polyphonySelector.setEnabledWithLabel(light);
	rateSelector.setEnabledWithLabel(light);
	envelopesToggle.setEnabled(!light);
	sequencersToggle.setEnabled(!light);
	modulatorsToggle.setEnabled(!light);
	lfoToggle.setEnabled(!light);
}
