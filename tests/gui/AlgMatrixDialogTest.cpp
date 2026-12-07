// アルゴリズムマトリックスのダイアログ (4.5.0)
//
// 左にマトリックス、右に OP 図。ESC か枠の外を押すと閉じ、閉じたことを知らせる。
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <memory>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Gui/Components/AlgMatrix/GuiFmAlgMatrixDialog.h"
#include "Shared/Core/Gui/GuiBase.h"

namespace
{
	juce::MouseEvent mouseAt(juce::Component& c, juce::Point<float> at)
	{
		const auto now = juce::Time::getCurrentTime();

		return { juce::Desktop::getInstance().getMainMouseSource(), at, {},
			juce::MouseInputSource::defaultPressure, juce::MouseInputSource::defaultOrientation,
			juce::MouseInputSource::defaultRotation, juce::MouseInputSource::defaultTiltX, juce::MouseInputSource::defaultTiltY,
			&c, &c, now, at, now, 0, false };
	}
}

TEST_CASE("アルゴリズムマトリックスのダイアログ: 左にマトリックス、右に OP 図。ESC と枠の外で閉じる (4.5.0)")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	auto& host = *processor;

	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());

	auto* editorHost = dynamic_cast<GuiEditorHost*>(editor.get());

	REQUIRE(editorHost != nullptr);

	GuiContext context(host, *editorHost, host.apvts);

	juce::Component parent;
	parent.setSize(1200, 800);

	GuiFmAlgMatrix matrix(context, 8);
	GuiFmAlgMatrixDialog dialog(matrix, 8);

	int closed = 0;
	dialog.onClosed = [&closed] { ++closed; };

	// 開くまでは出さない。マトリックスはダイアログが預かっている
	CHECK_FALSE(dialog.isVisible());
	CHECK(matrix.getParentComponent() == &dialog);

	dialog.open(parent);

	CHECK(dialog.isVisible());
	CHECK(dialog.getParentComponent() == &parent);
	CHECK(dialog.getBounds() == parent.getLocalBounds());

	// マトリックスは固定寸法のまま、左に置く。OP 図はその右
	CHECK(matrix.getWidth() == matrix.getNaturalWidth());
	CHECK(matrix.getHeight() == matrix.getNaturalHeight());

	juce::Component* graph = nullptr;

	for (auto* c : dialog.getChildren()) {
		if (dynamic_cast<GuiFmAlgGraph*>(c) != nullptr) graph = c;
	}

	REQUIRE(graph != nullptr);
	CHECK(graph->getWidth() > 0);
	CHECK(graph->getHeight() > 0);
	CHECK(graph->getX() >= matrix.getRight());

	SUBCASE("ESC で閉じ、閉じたことを知らせる")
	{
		CHECK(dialog.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)));
		CHECK_FALSE(dialog.isVisible());
		CHECK(closed == 1);

		// ほかのキーは受け取らない
		dialog.open(parent);
		CHECK_FALSE(dialog.keyPressed(juce::KeyPress('a')));
		CHECK(dialog.isVisible());
	}

	SUBCASE("枠の中を押しても閉じず、外を押すと閉じる")
	{
		dialog.mouseDown(mouseAt(dialog, matrix.getBounds().getCentre().toFloat()));
		CHECK(dialog.isVisible());
		CHECK(closed == 0);

		dialog.mouseDown(mouseAt(dialog, { 2.0f, 2.0f }));
		CHECK_FALSE(dialog.isVisible());
		CHECK(closed == 1);
	}

	SUBCASE("エディタの大きさが変わったら、全面を覆い直す")
	{
		parent.setSize(1000, 700);
		CHECK(dialog.getBounds() == parent.getLocalBounds());
	}

	// 先に消えるダイアログから、マトリックスを外しておく
	dialog.removeChildComponent(&matrix);
	editor.reset();
}
