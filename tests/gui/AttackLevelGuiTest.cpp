// ============================================================================
// AL (4.5.0) と生成過程プレビューの、画面の側の確かめ
// ============================================================================
#include "doctest/doctest.h"

#include <JuceHeader.h>

#include <map>
#include <vector>

#include "Core/Processor/PluginProcessor.h"
#include "Core/Editor/PluginEditor.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "Shared/Gui/Components/StageWave/StageWaveRender.h"
#include "./EditorTestAccess.h"

namespace
{
	void collectAll(juce::Component* root, std::vector<juce::Component*>& out)
	{
		for (auto* c : root->getChildren())
		{
			out.push_back(c);
			collectAll(c, out);
		}
	}

	// 絵ごとの、アタックが登り着くレベル
	std::map<GuiEnvelopeGraph*, float> attackPeaks(juce::Component& root)
	{
		std::vector<juce::Component*> all;
		std::map<GuiEnvelopeGraph*, float> out;

		collectAll(&root, all);

		for (auto* c : all) {
			if (auto* g = dynamic_cast<GuiEnvelopeGraph*>(c); g != nullptr && !g->phases().empty())
				out[g] = g->phases().front().endLevel;
		}

		return out;
	}

	// アタックの行き先が下がった絵があるか
	bool anyPeakLowered(const std::map<GuiEnvelopeGraph*, float>& before, juce::Component& root)
	{
		for (auto& [g, level] : attackPeaks(root)) {
			auto it = before.find(g);

			if (it != before.end() && level < it->second - 0.05f) return true;
		}

		return false;
	}

	// アタックの行き先が下がった絵は、アタックとディケイに幅がある (AR・DR がいちばん速くても AL の角が見える)
	bool loweredHaveWidth(const std::map<GuiEnvelopeGraph*, float>& before, juce::Component& root)
	{
		bool any = false;

		for (auto& [g, level] : attackPeaks(root)) {
			auto it = before.find(g);

			if (it == before.end() || level >= it->second - 0.05f) continue;

			const auto& p = g->phases();

			if (p.size() < 2) return false;
			if (p[0].widthPx < GuiEnvelopeGraph::attackLevelMinWidthPx || p[1].widthPx < GuiEnvelopeGraph::attackLevelMinWidthPx) return false;

			any = true;
		}

		return any;
	}

	void setParam(juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float value)
	{
		auto* p = apvts.getParameter(id);

		REQUIRE(p != nullptr);

		p->setValueNotifyingHost(p->convertTo0to1(value));
	}
}

TEST_CASE("AL: USE AL・AL を動かしたら、ほかを動かさなくてもエンベロープの絵を描き直す")
{
	auto processor = std::make_unique<AudioPlugin2686V>();
	std::unique_ptr<juce::AudioProcessorEditor> editor(processor->createEditor());
	auto& ed = *static_cast<AudioPlugin2686VEditor*>(editor.get());

	EditorTestAccess::materializeAll(ed);

	auto& tabs = EditorTestAccess::tabs(ed);
	int checked = 0;

	for (int i = 0; i < tabs.getNumTabs(); ++i)
	{
		tabs.setCurrentTabIndex(i);
		ed.resized();

		std::vector<juce::Component*> all;

		collectAll(editor.get(), all);

		for (auto* c : all)
		{
			auto* toggle = dynamic_cast<juce::Button*>(c);

			if (toggle == nullptr || !c->getComponentID().endsWith("_AL_EN") || !c->isEnabled()) continue;

			const auto alId = c->getComponentID().dropLastCharacters(3);
			juce::Slider* slider = nullptr;

			for (auto* s : all) {
				if (s->getComponentID() == alId) slider = dynamic_cast<juce::Slider*>(s);
			}

			INFO("tab " << tabs.getTabNames()[i] << " " << c->getComponentID());

			REQUIRE(slider != nullptr);

			REQUIRE_FALSE(toggle->getToggleState());

			// AL を先に低くしておく (USE AL が切なので絵は変わらない)
			setParam(processor->apvts, alId, 0.3f);

			// USE AL を入れたら、アタックの行き先が AL まで下がる
			{
				const auto before = attackPeaks(*editor);

				toggle->setToggleState(true, juce::sendNotificationSync);

				CHECK(anyPeakLowered(before, *editor));
				CHECK(loweredHaveWidth(before, *editor));
			}

			// AL をさらに下げたら、ほかを動かさなくても下がる
			{
				const auto before = attackPeaks(*editor);

				slider->setValue(0.1, juce::sendNotificationSync);

				CHECK(anyPeakLowered(before, *editor));
			}

			toggle->setToggleState(false, juce::sendNotificationSync);
			setParam(processor->apvts, alId, 1.0f);

			++checked;
		}
	}

	CHECK(checked > 0);
}

namespace
{
	// OPZX7 で確かめる。setMatrix / setMode はその音源のマトリックスを決める
	template <typename Host, typename SetMatrix, typename SetMode>
	void checkStageUnusedOpsOf(Host& host, const juce::String& chip, SetMatrix setMatrix, SetMode setMode)
	{
		setParam(host.apvts, CPK::mode, (float)getModeFromString(chip));

		SUBCASE("マトリックス: OP1 → OP2 (キャリア) だけ。OP3〜8 は作らない")
		{
			FmAlgState s;

			s.isCarrier[1] = true;
			s.mod[0][1] = true;

			setMatrix(s);
			setMode(1);

			const auto info = StageWaveRender::inspect(host);

			REQUIRE(info.opCount == 8);
			CHECK_FALSE(info.opUnused[0]);
			CHECK_FALSE(info.opUnused[1]);

			for (int i = 2; i < 8; ++i) CHECK(info.opUnused[(size_t)i]);
		}

		SUBCASE("マトリックスを切れば、固定のアルゴリズム 00 (OP1〜4) で見分ける")
		{
			FmAlgState s;

			s.isCarrier[1] = true;
			s.mod[0][1] = true;

			setMatrix(s);
			setMode(0);
			setParam(host.apvts, chip + CPK::Fm::alg, 0.0f);

			const auto info = StageWaveRender::inspect(host);

			REQUIRE(info.opCount == 8);

			for (int i = 0; i < 4; ++i) CHECK_FALSE(info.opUnused[(size_t)i]);
			for (int i = 4; i < 8; ++i) CHECK(info.opUnused[(size_t)i]);
		}
	}

	// OP24 はマトリックスだけで組む (4.5.0)。窓に並ぶのは OP1〜8 まで
	template <typename Host>
	void checkStageUnusedOpsOfOp24(Host& host)
	{
		setParam(host.apvts, CPK::mode, (float)getModeFromString("OP24"));

		FmAlgState s;

		s.numOps = 24;
		s.isCarrier[1] = true;
		s.mod[0][1] = true;

		host.setOp24AlgMatrix(s);

		const auto info = StageWaveRender::inspect(host);

		REQUIRE(info.opCount == StageProbe::maxOps);
		CHECK_FALSE(info.opUnused[0]);
		CHECK_FALSE(info.opUnused[1]);

		for (int i = 2; i < info.opCount; ++i) CHECK(info.opUnused[(size_t)i]);
	}

	// OPZX7 も OP24 も持たない本では何もしない
	template <typename Host>
	void checkStageUnusedOps(Host& host)
	{
		if constexpr (requires { host.setOpzx7AlgMatrix(FmAlgState{}); host.setOpzx7AlgMode(1); })
			checkStageUnusedOpsOf(host, "OPZX7",
				[&](const FmAlgState& s) { host.setOpzx7AlgMatrix(s); }, [&](int m) { host.setOpzx7AlgMode(m); });

		if constexpr (requires { host.setOp24AlgMatrix(FmAlgState{}); })
			checkStageUnusedOpsOfOp24(host);
	}
}

TEST_CASE("生成過程プレビュー: マトリックスか固定のアルゴリズムかで、使っていない OP を見分ける")
{
	auto holder = std::make_unique<AudioPlugin2686V>();

	checkStageUnusedOps(*holder);
}
