#include "./GuiOp24Load.h"

#include <vector>

#include "../../Core/Gui/GuiPluginContext.h"
#include "../../Core/Processor/PluginProcessor.h"
#include "../Settings/GuiSettingsValues.h"
#include "Shared/Core/Gui/GuiStructs.h"

GuiOp24Load::GuiOp24Load(const GuiContext& context) :
	ctx(context),
	separator(context),
	lightToggle(context),
	unisonSelector(context),
	polyphonySelector(context),
	rateSelector(context),
	envelopesToggle(context),
	sequencersToggle(context),
	modulatorsToggle(context),
	lfoToggle(context),
	unisonToggle(context),
	gpuToggle(context),
	gpuStatusLabel(context)
{
}

void GuiOp24Load::setup(juce::Component& parent, const juce::Font& toggleFont, int& tabOrder)
{
	separator.setupComponent(parent);

	lightToggle.setup({ .parent = parent, .title = Op24LoadGuiText::light, .font = toggleFont, .isReset = false });
	lightToggle.setTooltip(Op24LoadGuiText::lightTooltip);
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

	for (int r : Op24CpuLoad::rateChoices) rateItems.push_back({ .name = rateName(r), .value = r });

	unisonSelector.setup({ .parent = parent, .id = "", .title = Op24LoadGuiText::unisonMax, .items = numberItems(Op24CpuLoad::unisonChoices), .isReset = false });
	unisonSelector.setWantsKeyboardFocus(true);
	unisonSelector.setExplicitFocusOrder(++tabOrder);
	unisonSelector.onChange = [this] { pluginOf(ctx).opzx7Load.lightUnison = unisonSelector.getSelectedId(); };

	polyphonySelector.setup({ .parent = parent, .id = "", .title = Op24LoadGuiText::polyphonyMax, .items = numberItems(Op24CpuLoad::polyphonyChoices), .isReset = false });
	polyphonySelector.setWantsKeyboardFocus(true);
	polyphonySelector.setExplicitFocusOrder(++tabOrder);
	polyphonySelector.onChange = [this] { pluginOf(ctx).opzx7Load.lightPolyphony = polyphonySelector.getSelectedId(); };

	rateSelector.setup({ .parent = parent, .id = "", .title = Op24LoadGuiText::rateMax, .items = rateItems, .isReset = false });
	rateSelector.setWantsKeyboardFocus(true);
	rateSelector.setExplicitFocusOrder(++tabOrder);
	rateSelector.onChange = [this] { pluginOf(ctx).opzx7Load.lightRate = rateSelector.getSelectedId(); };

	struct Feature
	{
		GuiToggleButton* toggle;
		const I18n::Text* title;
		const I18n::Text* tooltip;
		bool Op24CpuLoad::* field;
	};

	const Feature features[] = {
		{ &envelopesToggle, &Op24LoadGuiText::envelopes, &Op24LoadGuiText::envelopesTooltip, &Op24CpuLoad::envelopes },
		{ &sequencersToggle, &Op24LoadGuiText::sequencers, &Op24LoadGuiText::sequencersTooltip, &Op24CpuLoad::sequencers },
		{ &modulatorsToggle, &Op24LoadGuiText::modulators, &Op24LoadGuiText::modulatorsTooltip, &Op24CpuLoad::modulators },
		{ &lfoToggle, &Op24LoadGuiText::lfo, &Op24LoadGuiText::lfoTooltip, &Op24CpuLoad::lfo },
		{ &unisonToggle, &Op24LoadGuiText::unison, &Op24LoadGuiText::unisonTooltip, &Op24CpuLoad::unison },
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

	gpuToggle.setup({ .parent = parent, .title = Op24LoadGuiText::gpu, .font = toggleFont, .isReset = false });
	gpuToggle.setTooltip(Op24LoadGuiText::gpuTooltip);
	gpuToggle.setWantsKeyboardFocus(true);
	gpuToggle.setExplicitFocusOrder(++tabOrder);
	gpuToggle.onClick = [this] {
		auto& plugin = pluginOf(ctx);

		plugin.opzx7Load.gpu = gpuToggle.getToggleState();
		plugin.syncOpzx7Gpu();
	};

	gpuStatusLabel.setup({ .parent = parent, .title = gpu.available
		? juce::String(Op24LoadGuiText::gpuReady) + gpu.deviceName
		: juce::String(Op24LoadGuiText::gpuUnavailable) + gpu.reason });
	gpuStatusLabel.setJustificationType(juce::Justification::centredLeft);
	gpuStatusLabel.setWantsKeyboardFocus(false);

	refresh();
}

void GuiOp24Load::layout(juce::Rectangle<int>& area)
{
	separator.layoutComponent(area);

	auto row = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

	lightToggle.setBounds(row.removeFromLeft(SettingsGuiValue::Settings::ToggleWidth));

	for (auto* selector : { &unisonSelector, &polyphonySelector, &rateSelector }) {
		row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
		selector->label.setBounds(row.removeFromLeft(Op24LoadGuiValue::labelWidth));
		selector->setBounds(row.removeFromLeft(Op24LoadGuiValue::selectorWidth));
	}

	row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth * 4);
	gpuToggle.setBounds(row.removeFromLeft(Op24LoadGuiValue::gpuWidth));
	row.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
	gpuStatusLabel.setBounds(row.removeFromLeft(Op24LoadGuiValue::gpuStatusWidth));

	area.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

	auto features = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

	envelopesToggle.setBounds(features.removeFromLeft(Op24LoadGuiValue::envelopesWidth));

	for (auto [toggle, width] : std::initializer_list<std::pair<GuiToggleButton*, int>>{
		{ &sequencersToggle, Op24LoadGuiValue::featureWidth },
		{ &modulatorsToggle, Op24LoadGuiValue::featureWidth },
		{ &lfoToggle, Op24LoadGuiValue::lfoWidth },
		{ &unisonToggle, Op24LoadGuiValue::featureWidth } }) {
		features.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
		toggle->setBounds(features.removeFromLeft(width));
	}
}

void GuiOp24Load::refresh()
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

void GuiOp24Load::enableRows()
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
