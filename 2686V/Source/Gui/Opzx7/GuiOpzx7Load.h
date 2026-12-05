// SETTINGS の、OPZX7 の処理の重さを抑える行 (4.5.0)
//
// OPZX7 を持つプラグインだけのもの。SETTINGS のページが持ち、ここが作って並べる。
// OPZX7 のディレクトリに置いておけば、tools/gen_plugin.py が OPZX7 を持たない
// プラグインを作るとき、ディレクトリごと消え、SETTINGS 側の呼び出しも一緒に消える。
#pragma once

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Gui/Components/Separator/NormalSeparator.h"

namespace Opzx7LoadGuiText
{
	static inline const I18n::Text light{ u8"OPZX7 を軽量モードで鳴らす", u8"Run OPZX7 in light mode" };
	static inline const I18n::Text lightTooltip{
		u8"処理の重さを抑えて鳴らす。パッチには入れず、このプラグインの設定として持つ (同じパッチを別の PC で開けば、その PC の設定で鳴る)。\n"
		u8"・AMP ENV 以外のエンベロープ・シーケンサー・モジュレーター・LFO を、下のトグルにかかわらず切る\n"
		u8"・ユニゾンの数・同時発音数・内部レートを、右で選んだ上限までに抑える",
		u8"Runs with a lighter load. This is a setting of this plugin, not part of the patch (the same patch opened on another PC plays with that PC's settings).\n"
		u8"- Envelopes other than AMP ENV, sequencers, modulators and LFOs are off, whatever the toggles below say\n"
		u8"- The unison count, polyphony and internal rate are held to the limits chosen on the right" };
	static inline const I18n::Text unisonMax{ u8"ユニゾン", u8"Unison" };
	static inline const I18n::Text polyphonyMax{ u8"同時発音", u8"Poly" };
	static inline const I18n::Text rateMax{ u8"レート", u8"Rate" };
	static inline const I18n::Text envelopes{ u8"AMP ENV 以外のエンベロープ", u8"Envelopes other than AMP ENV" };
	static inline const I18n::Text envelopesTooltip{
		u8"切ると、チャンネル・オペレーターを問わず、PITCH ENV・SSG SW ENV・SSG SW PITCH ENV・SSG HW ENV・SSG HW PITCH ENV・PARAM ENV[256]・ALG ENV・TL ENV を鳴らさない",
		u8"When off, PITCH ENV, SSG SW ENV, SSG SW PITCH ENV, SSG HW ENV, SSG HW PITCH ENV, PARAM ENV[256], ALG ENV and TL ENV are not played, on channels and operators alike" };
	static inline const I18n::Text sequencers{ u8"シーケンサー", u8"Sequencers" };
	static inline const I18n::Text sequencersTooltip{
		u8"切ると、TAP AMP / PITCH / PARAM SEQUENCER を鳴らさない",
		u8"When off, TAP AMP / PITCH / PARAM SEQUENCER are not played" };
	static inline const I18n::Text modulators{ u8"モジュレーター", u8"Modulators" };
	static inline const I18n::Text modulatorsTooltip{
		u8"切ると、チャンネル・オペレーターを問わず、WT MOD・WT AMP MOD を鳴らさない",
		u8"When off, WT MOD and WT AMP MOD are not played, on channels and operators alike" };
	static inline const I18n::Text lfo{ u8"LFO", u8"LFO" };
	static inline const I18n::Text lfoTooltip{
		u8"切ると、チャンネル・オペレーターを問わず、LFO の PM・AM を掛けない",
		u8"When off, LFO PM and AM are not applied, on channels and operators alike" };
	static inline const I18n::Text unison{ u8"ユニゾン", u8"Unison" };
	static inline const I18n::Text unisonTooltip{
		u8"切ると、ユニゾンの数にかかわらず 1 声で鳴らす",
		u8"When off, every note plays with a single voice whatever the unison count" };
}

namespace Opzx7LoadGuiValue
{
	inline constexpr int labelWidth = 64;
	inline constexpr int selectorWidth = 90;
	inline constexpr int envelopesWidth = 260;
	inline constexpr int featureWidth = 150;
	inline constexpr int lfoWidth = 80;
}

class GuiOpzx7Load
{
public:
	explicit GuiOpzx7Load(const GuiContext& context);

	// 部品を作って parent へ載せる
	void setup(juce::Component& parent, const juce::Font& toggleFont, int& tabOrder);

	// 1 行目に軽量モードとその上限、2 行目に使う機能。area の上から使う
	void layout(juce::Rectangle<int>& area);

	// プロセッサの値を映す
	void refresh();

private:
	GuiContext ctx;

	NormalSeparator separator;

	GuiToggleButton lightToggle;
	GuiComboBox unisonSelector;
	GuiComboBox polyphonySelector;
	GuiComboBox rateSelector;

	GuiToggleButton envelopesToggle;
	GuiToggleButton sequencersToggle;
	GuiToggleButton modulatorsToggle;
	GuiToggleButton lfoToggle;
	GuiToggleButton unisonToggle;

	// 軽量モードを入れているあいだは上限を選べ、ユニゾン以外の機能のトグルは選べない
	// (軽量モードが切るので)
	void enableRows();
};
