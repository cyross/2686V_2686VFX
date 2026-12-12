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

namespace
{
	struct MatrixFixture
	{
		std::unique_ptr<AudioPlugin2686V> processor = std::make_unique<AudioPlugin2686V>();
		std::unique_ptr<juce::AudioProcessorEditor> editor{ processor->createEditor() };
		GuiContext context{ *processor, *dynamic_cast<GuiEditorHost*>(editor.get()), processor->apvts };
		GuiFmAlgMatrix matrix{ context, 8 };

		// OP1 → OP2 → OP4 (キャリア)、OP3 → OP4、OP5 (キャリア) に、自分・前へのフィードバックを入れる
		MatrixFixture()
		{
			FmAlgState s;
			s.numOps = 8;
			s.isCarrier[3] = true;
			s.isCarrier[4] = true;
			s.mod[0][1] = true;
			s.mod[1][3] = true;
			s.mod[2][3] = true;
			s.fbMod[1][1] = true;
			s.fbMod[3][0] = true;
			matrix.setState(s);
		}

		bool anyMod() const { for (auto& r : matrix.getState().mod) for (bool b : r) if (b) return true; return false; }
		bool anyFb() const { for (auto& r : matrix.getState().fbMod) for (bool b : r) if (b) return true; return false; }
		bool anyCarrier() const { for (bool b : matrix.getState().isCarrier) if (b) return true; return false; }
	};
}

TEST_CASE("アルゴリズムマトリックス: チェックをまとめて入切するボタン (4.5.0)")
{
	MatrixFixture f;

	REQUIRE(f.anyMod());
	REQUIRE(f.anyFb());

	SUBCASE("全てクリア")
	{
		f.matrix.applyBulk(GuiFmAlgMatrix::Bulk::ClearAll);
		CHECK_FALSE(f.anyMod());
		CHECK_FALSE(f.anyFb());
		CHECK_FALSE(f.anyCarrier());
	}

	SUBCASE("FEEDBACK をクリアしても、ROUTING はそのまま")
	{
		f.matrix.applyBulk(GuiFmAlgMatrix::Bulk::ClearFeedback);
		CHECK_FALSE(f.anyFb());
		CHECK(f.matrix.getState().mod[0][1]);
		CHECK(f.matrix.getState().isCarrier[3]);
	}

	SUBCASE("モジュレーターをクリアしても、OUT は残る")
	{
		f.matrix.applyBulk(GuiFmAlgMatrix::Bulk::ClearModulators);
		CHECK_FALSE(f.anyMod());
		CHECK(f.matrix.getState().isCarrier[3]);
		CHECK(f.matrix.getState().isCarrier[4]);
	}

	SUBCASE("キャリアーをクリアすると OUT が消える")
	{
		f.matrix.applyBulk(GuiFmAlgMatrix::Bulk::ClearCarriers);
		CHECK_FALSE(f.anyCarrier());
	}

	SUBCASE("ROUTING をクリアすると、変調も OUT も消える")
	{
		f.matrix.applyBulk(GuiFmAlgMatrix::Bulk::ClearRouting);
		CHECK_FALSE(f.anyMod());
		CHECK_FALSE(f.anyCarrier());
	}

	SUBCASE("自身に FB: 出力へ届く OP がどれも自分へ戻り、ほかのフィードバックは消える")
	{
		f.matrix.applyBulk(GuiFmAlgMatrix::Bulk::SelfFeedback);
		const auto s = f.matrix.getState();

		for (int i : { 0, 1, 2, 3, 4 }) CHECK(s.fbMod[(size_t)i][(size_t)i]);
		for (int i : { 5, 6, 7 }) CHECK_FALSE(s.fbMod[(size_t)i][(size_t)i]); // 出力へ届かない
		CHECK_FALSE(s.fbMod[3][0]);
		CHECK(s.mod[0][1]);
	}

	SUBCASE("MOD の先頭のみ FB: どこからも変調されずに変調している OP だけが自分へ戻る")
	{
		f.matrix.applyBulk(GuiFmAlgMatrix::Bulk::HeadFeedback);
		const auto s = f.matrix.getState();

		CHECK(s.fbMod[0][0]);        // OP1 → OP2 の先頭
		CHECK(s.fbMod[2][2]);        // OP3 → OP4 の先頭
		CHECK_FALSE(s.fbMod[1][1]);  // 途中の OP2
		CHECK_FALSE(s.fbMod[3][3]);  // キャリア
		CHECK_FALSE(s.fbMod[4][4]);  // 変調していないキャリア
		CHECK_FALSE(s.fbMod[3][0]);
		CHECK(s.mod[0][1]);
	}
}

TEST_CASE("アルゴリズムマトリックスのダイアログ: ボタンはマトリックスの下に同じ幅で並び、まとまりが上下の真ん中にある (4.5.0)")
{
	MatrixFixture f;

	juce::Component parent;
	parent.setSize(1200, 800);

	GuiFmAlgMatrixDialog dialog(f.matrix, 8);
	dialog.open(parent);

	std::vector<juce::Component*> buttons;

	for (auto* c : dialog.getChildren())
		if (dynamic_cast<GuiTextButton*>(c) != nullptr) buttons.push_back(c);

	REQUIRE(buttons.size() == (size_t)GuiFmAlgMatrixDialog::bulkButtonCount);

	CHECK(buttons.front()->getY() == f.matrix.getBottom() + GuiFmAlgMatrixDialog::bulkGap);

	for (size_t i = 0; i < buttons.size(); ++i)
	{
		CHECK(buttons[i]->getX() == f.matrix.getX());
		CHECK(buttons[i]->getWidth() == f.matrix.getWidth());
		if (i > 0) CHECK(buttons[i]->getY() > buttons[i - 1]->getBottom());
	}

	// 右の OP 図と同じ中心の高さに来る (まとまりの方が低いとき)
	juce::Component* graph = nullptr;
	for (auto* c : dialog.getChildren()) if (dynamic_cast<GuiFmAlgGraph*>(c) != nullptr) graph = c;
	REQUIRE(graph != nullptr);

	const int columnCentre = (f.matrix.getY() + buttons.back()->getBottom()) / 2;
	CHECK(std::abs(columnCentre - graph->getBounds().getCentreY()) <= 1);

	// 押すと行列に効く
	auto* clearAll = dynamic_cast<GuiTextButton*>(buttons.front());
	REQUIRE(clearAll->onClick != nullptr);
	clearAll->onClick();
	CHECK_FALSE(f.anyMod());

	dialog.removeChildComponent(&f.matrix);
}

TEST_CASE("OP 図: 高さはつながりの段の数に合わせ、決めた高さがあればそれを使う。入りきらなければスクロールする (4.5.0)")
{
	GuiFmAlgGraphView view;

	FmAlgState flat;
	flat.numOps = 8;
	for (int i = 0; i < 8; ++i) flat.isCarrier[(size_t)i] = true;

	FmAlgState chain;
	chain.numOps = 8;
	chain.isCarrier[7] = true;
	for (int i = 0; i < 7; ++i) chain.mod[(size_t)i][(size_t)i + 1] = true;

	int relayouts = 0;
	view.onLayoutHeightChanged = [&relayouts] { ++relayouts; };

	view.updateState(flat);
	const int flatHeight = view.getLayoutHeight();

	view.updateState(chain);
	const int chainHeight = view.getLayoutHeight();

	CHECK(chainHeight > flatHeight);
	CHECK(relayouts == 1);   // 並列は空の図と同じ 1 段なので、組み直すのは直列にしたときだけ
	CHECK(chainHeight == GuiFmAlgGraph::contentHeight(chain) + GuiFmAlgGraphView::gripHeight);

	// 決めた高さを使う。図より低ければスクロールバーを出す
	view.setUserHeight(60);
	CHECK(view.getLayoutHeight() == 60 + GuiFmAlgGraphView::gripHeight);

	view.setSize(300, view.getLayoutHeight());

	juce::Viewport* viewport = nullptr;
	for (auto* c : view.getChildren()) if (auto* v = dynamic_cast<juce::Viewport*>(c)) viewport = v;
	REQUIRE(viewport != nullptr);
	CHECK(viewport->getViewedComponent()->getHeight() == GuiFmAlgGraph::contentHeight(chain));
	CHECK(viewport->isVerticalScrollBarShown());

	// 構造に合わせた高さへ戻す
	view.setUserHeight(0);
	CHECK(view.getLayoutHeight() == chainHeight);

	// 下限より低くはしない
	view.setUserHeight(1);
	CHECK(view.getLayoutHeight() == GuiFmAlgGraphView::minViewHeight + GuiFmAlgGraphView::gripHeight);

	// 「高さの自動調整」: 構造に合わせた高さへ戻し、覚えている高さを消すよう知らせる
	int remembered = -1;
	view.onUserHeightChanged = [&remembered](int height) { remembered = height; };

	view.resetHeight();
	CHECK(view.getUserHeight() == 0);
	CHECK(view.getLayoutHeight() == chainHeight);
	CHECK(remembered == 0);
}
