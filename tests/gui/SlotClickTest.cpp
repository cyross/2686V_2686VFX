// ============================================================================
// 一覧を押して TARGET を選ぶ (4.5.0)
// - WT+・ADPCM+・WT AMP MOD・WT PITCH MOD のスロットの波形の一覧
// - 段のエンベロープ (SSG SW AMP / PITCH ENV[256] など) のレート・レベルの一覧
// - TAP PARAM SEQUENCER の組の一覧
// ============================================================================
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Gui/Components/StepValues/StepValues.h"
#include "Shared/Gui/Components/TapParam/TapParam.h"
#include "Shared/Gui/Components/WavePreview/WavePreviewGrid.h"
#include "./EditorTestAccess.h"

namespace
{
	template <typename T>
	std::vector<T*> findAll(juce::Component& root)
	{
		std::vector<T*> out;

		std::function<void(juce::Component&)> walk = [&](juce::Component& c) {
			for (auto* child : c.getChildren())
			{
				if (auto* t = dynamic_cast<T*>(child)) out.push_back(t);

				walk(*child);
			}

			if (auto* tabs = dynamic_cast<juce::TabbedComponent*>(&c))
			{
				for (int i = 0; i < tabs->getNumTabs(); ++i)
					if (auto* content = tabs->getTabContentComponent(i); content != nullptr && content->getParentComponent() != &c) walk(*content);
			}
		};

		walk(root);

		return out;
	}

	juce::MouseEvent mouseAt(juce::Component& c, juce::Point<float> at)
	{
		const auto now = juce::Time::getCurrentTime();

		return { juce::Desktop::getInstance().getMainMouseSource(), at, {},
			juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
			juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY,
			&c, &c, now, at, now, 0, false };
	}

	// 1 行 columns 個・行の高さ cellH の格子で、番号 index の升の中ほど
	juce::Point<float> cellCentre(int index, int columns, float cellW, float cellH)
	{
		return { cellW * ((float)(index % columns) + 0.5f), cellH * ((float)(index / columns) + 0.5f) };
	}
}

TEST_CASE("スロットの波形の一覧: 押したスロットが TARGET (枠で囲むスロット) になる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));

	int switched = 0;

	for (auto* grid : findAll<GuiWavePreviewGrid>(*editor))
	{
		// どの一覧も押せるようにしてある
		CHECK(grid->isClickable());

		const int rows = grid->getRowCount();

		REQUIRE(rows > 0);

		// 隠れている区分の一覧は大きさが 0 なので、ここで置き直す
		grid->setBounds(0, 0, 40 * grid->columns, rows * GuiWavePreviewGrid::cellHeight);

		const int count = rows * grid->columns;
		const int slot = juce::jmin(5, count - 1);
		const auto at = cellCentre(slot, grid->columns, 40.0f, (float)GuiWavePreviewGrid::cellHeight);

		CHECK(grid->slotAt(at.toInt()) == slot);
		CHECK(grid->slotAt({ -1, -1 }) == -1);

		const int before = grid->getSelected();

		grid->mouseDown(mouseAt(*grid, at));

		// TARGET を押せないとき (WT AMP / PITCH MOD で波形を使っていないとき) は変わらない
		if (grid->getSelected() == slot && before != slot) ++switched;
		else CHECK(grid->getSelected() == before);
	}

#if defined(GUI_TEST_REQUIRE_ALL)
	// 2686V には WT+ と ADPCM+ があり、どちらも TARGET はいつでも押せる
	CHECK(switched >= 2);
#endif
}

TEST_CASE("段のエンベロープ: レート・レベルの一覧を押すと、押した段が R.TARGET・L.TARGET になる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));

	// 区分は最初 Enable が切れていて、R.TARGET・L.TARGET も止まっている。
	// ここでは押したときの道筋を見たいので、つまみをすべて押せる状態にしておく
	for (auto* s : findAll<GuiSlider>(*editor)) s->setEnabled(true);

	int switched = 0;

	for (auto* list : findAll<GuiStepValues>(*editor))
	{
		// FEEDBACK や TAP SEQUENCER の一覧は押しても何もしない
		if (!list->isClickable()) continue;

		const int rows = list->getRowCount();

		if (rows <= 0) continue;

		list->setBounds(0, 0, 80 * GuiStepValues::columns, rows * GuiStepValues::rowHeight);

		// 段 1 (レートなら R2、レベルなら L1) を押す
		const auto at = cellCentre(1, GuiStepValues::columns, 80.0f, (float)GuiStepValues::rowHeight);

		REQUIRE(list->cellAt(at.toInt()) == 1);
		CHECK(list->cellAt({ 80 * GuiStepValues::columns + 5, 1 }) == -1);

		const int before = list->selected;

		list->mouseDown(mouseAt(*list, at));

		// STEP が 1 のときは R.TARGET が止まっているので変わらない
		if (list->selected == 1 && before != 1) ++switched;
		else CHECK(list->selected == before);
	}

	CHECK(switched > 0);
}

TEST_CASE("TAP PARAM SEQUENCER: 組の一覧の行を押すと、その段が S.TARGET になる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	EditorTestAccess::materializeAll(*static_cast<AudioPlugin2686VEditor*>(editor.get()));

	const auto lists = findAll<GuiTapPairList>(*editor);

#if defined(GUI_TEST_REQUIRE_ALL)
	CHECK(!lists.empty());
#endif

	for (auto* list : lists)
	{
		CHECK(list->isClickable());

		const int n = (int)list->lines.size();

		if (n <= 0) continue;

		list->setBounds(0, 0, 300, n * GuiTapPairList::rowHeight);

		const int row = n - 1;
		const juce::Point<float> at { 150.0f, (float)GuiTapPairList::rowHeight * ((float)row + 0.5f) };

		CHECK(list->rowAt(at.toInt()) == row);
		CHECK(list->rowAt({ 150, n * GuiTapPairList::rowHeight + 3 }) == -1);

		const int before = list->selected;

		list->mouseDown(mouseAt(*list, at));

		// STEPS が 1 なら S.TARGET は止まっていて、行も 1 つだけなので選んだままになる
		CHECK(list->selected == (n >= 2 ? row : before));
	}
}
