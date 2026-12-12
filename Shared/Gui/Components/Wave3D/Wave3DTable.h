#pragma once

#include <array>
#include <vector>

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiContext.h"

// ============================================================================
// 3D 波形表示のウェーブテーブルが並べるもの (4.5.0)
// ============================================================================
// 「対象」のコンボボックスで、スロットを奥へ並べる音源を選ぶ。
//
//   WT+            : 32 スロットの波形
//   WT / WT2 の PITCH MOD・AMP MOD : 8 スロットの変調波形 (32 点)
//   ADPCM+         : 32 スロットの素材を 1 周期にしたもの。P.OFFSET・P.RATIO で
//                    切り出した区間を、音色モードの端折り方が表を作るもの (平均値〜
//                    倍音抽出) ならその表に、ほかは区間全体を 1 周期へ間引いて描く
//
// プラグインが持たないものは選べない。
namespace Wave3DTable
{
	enum class Source { wtPlus = 0, wtPitchMod, wtAmpMod, wt2PitchMod, wt2AmpMod, adpcmPlus, count };

	inline constexpr int sourceCount = (int)Source::count;

	// コンボボックスに出す名前 (音源の綴りなので訳さない)
	juce::String name(Source source);

	// スロットを集めたもの。rows の空の段は、読み込んでいないスロット
	struct Slots
	{
		int current = 0;
		std::vector<std::vector<float>> rows;
	};
}

class GuiWave3DTable
{
public:
	using Source = Wave3DTable::Source;

	explicit GuiWave3DTable(const GuiContext& context) : ctx(context) {}

	// プラグインがこの音源を持つか
	bool available(Source source) const;

	// 選べるものが 1 つでもあるか。無ければ最初に選べるもの (無ければ WT+)
	bool anyAvailable() const;
	Source firstAvailable() const;

	// スロットの波形を points 点ずつ集める。ADPCM+ の段は、素材・区間・端折り方が
	// 変わったスロットだけ作り直す (長い素材では 1 つ作るのに数ミリ秒かかる)
	const Wave3DTable::Slots& collect(Source source, int points);

private:
	GuiContext ctx;

	Wave3DTable::Slots m_slots;

	struct PcmKey
	{
		const float* data = nullptr;
		size_t size = 0;
		size_t start = 0;
		size_t length = 0;
		int fit = -1;
		int points = 0;

		bool operator==(const PcmKey&) const = default;
	};

	std::vector<PcmKey> m_pcmKeys;
	std::vector<std::vector<float>> m_pcmRows;

	void collectWtPlus(int points);
	void collectMod(const juce::String& waveKey, const juce::String& slotParam, int points);
	void collectAdpcmPlus(int points);

	int currentFrom(const juce::String& paramId, int count) const;
};
