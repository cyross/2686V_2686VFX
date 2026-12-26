#include "./GuiOp24Load.h"

#include <vector>

#include "../../Core/Gui/GuiPluginContext.h"
#include "../../Core/Processor/PluginProcessor.h"
#include "Shared/Gui/Const/GuiSettingsValues.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Gui/GuiHelpers.h"

GuiOp24Load::GuiOp24Load(const GuiContext& context) :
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
	gpuStatusLabel(context),
	threadsSelector(context)
{
}

void GuiOp24Load::setup(juce::Component& parent, const juce::Font& toggleFont, int& tabOrder)
{
	majorCat.setupMajorCategory({ .parent = parent, .title = Op24LoadGuiText::major, .enableChangeDetailVisible = true });
	// 開閉は、SETTINGS を作り直しても (言語の切り替え) 引き継ぐ
	majorCat.rememberDetailVisible(pluginOf(ctx).settingsOpenCategories, "load");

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

	featuresLabel.setup({ .parent = parent, .title = Op24LoadGuiText::features });
	featuresLabel.setJustificationType(juce::Justification::centredLeft);
	featuresLabel.setWantsKeyboardFocus(false);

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
		plugin.syncOp24Gpu();
	};

	gpuStatusLabel.setup({ .parent = parent, .title = gpu.available
		? juce::String(Op24LoadGuiText::gpuReady) + gpu.deviceName
		: juce::String(Op24LoadGuiText::gpuUnavailable) + gpu.reason });
	gpuStatusLabel.setJustificationType(juce::Justification::centredLeft);
	gpuStatusLabel.setWantsKeyboardFocus(false);

	// CPU スレッド数 (4.5.0)。1 からこの PC の論理プロセッサーの数まで
	std::vector<SelectItem> threadItems;

	for (int n = 1; n <= std::min(VoiceThreads::hardwareThreads(), Op24CpuLoad::threadsMax); ++n)
		threadItems.push_back({ .name = juce::String(n), .value = n });

	threadsSelector.setup({ .parent = parent, .id = "", .title = Op24LoadGuiText::threads, .items = threadItems, .isReset = false });
	threadsSelector.setTooltip(Op24LoadGuiText::threadsTooltip);
	threadsSelector.label.setTooltip(Op24LoadGuiText::threadsTooltip);
	threadsSelector.setWantsKeyboardFocus(true);
	threadsSelector.setExplicitFocusOrder(++tabOrder);
	threadsSelector.onChange = [this] {
		auto& plugin = pluginOf(ctx);

		plugin.opzx7Load.threads = threadsSelector.getSelectedId();
		plugin.syncOp24Threads();
	};

	refresh();
}

void GuiOp24Load::layout(juce::Rectangle<int>& area)
{
	// [[負荷軽減設定]]。閉じているあいだは中の部品を出さず、場所も取らない
	const bool open = layoutMajorCategory(majorCat, area, true);

	for (auto* c : std::initializer_list<juce::Component*>{
		&lightToggle, &unisonSelector, &unisonSelector.label, &polyphonySelector, &polyphonySelector.label, &rateSelector, &rateSelector.label,
		&featuresLabel, &envelopesToggle, &sequencersToggle, &modulatorsToggle, &lfoToggle, &unisonToggle,
		&gpuToggle, &gpuStatusLabel, &threadsSelector, &threadsSelector.label })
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
			selector->label.setBounds(row.removeFromLeft(Op24LoadGuiValue::labelWidth));
			selector->setBounds(row.removeFromLeft(Op24LoadGuiValue::selectorWidth));
		}

		area.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

		// 2 行目: 使う機能。左に見出しを置く
		auto features = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

		featuresLabel.setBounds(features.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
		envelopesToggle.setBounds(features.removeFromLeft(Op24LoadGuiValue::envelopesWidth));

		for (auto [toggle, width] : std::initializer_list<std::pair<GuiToggleButton*, int>>{
			{ &sequencersToggle, Op24LoadGuiValue::featureWidth },
			{ &modulatorsToggle, Op24LoadGuiValue::featureWidth },
			{ &lfoToggle, Op24LoadGuiValue::lfoWidth },
			{ &unisonToggle, Op24LoadGuiValue::featureWidth } }) {
			features.removeFromLeft(SettingsGuiValue::Settings::PaddingWidth);
			toggle->setBounds(features.removeFromLeft(width));
		}

		area.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

		// 3 行目: GPU を利用と、見つけた GPU
		auto gpuRow = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

		gpuToggle.setBounds(gpuRow.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
		gpuStatusLabel.setBounds(gpuRow.removeFromLeft(Op24LoadGuiValue::gpuStatusWidth));

		area.removeFromTop(SettingsGuiValue::Settings::PaddingHeight);

		// 4 行目: CPU スレッド数。見出しは壁紙ファイルの行のラベルと同じ幅、選ぶ欄はその入力欄の左端から
		auto threadsRow = area.removeFromTop(SettingsGuiValue::Settings::RowHeight);

		threadsSelector.label.setBounds(threadsRow.removeFromLeft(SettingsGuiValue::Settings::LabelWidth));
		threadsSelector.setBounds(threadsRow.removeFromLeft(Op24LoadGuiValue::selectorWidth));
	}

	majorCat.endMajor(area);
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

	threadsSelector.setSelectedId(load.threads, juce::dontSendNotification);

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
