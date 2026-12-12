// SETTINGS の、OP24 の処理の重さを抑える行 (4.5.0)
//
// OP24 を持つプラグインだけのもの。SETTINGS のページが持ち、ここが作って並べる。
// OP24 のディレクトリに置いておけば、tools/gen_plugin.py が OP24 を持たない
// プラグインを作るとき、ディレクトリごと消え、SETTINGS 側の呼び出しも一緒に消える。
#pragma once

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Core/Gpu/GpuOpenCl.h"

namespace Op24LoadGuiText
{
	static inline const I18n::Text major{ u8"負荷軽減設定", u8"Load reduction" };
	static inline const I18n::Text light{ u8"負荷軽減モード", u8"Load reduction mode" };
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
	static inline const I18n::Text features{ u8"各種機能の有効/無効", u8"Features on/off" };
	static inline const I18n::Text envelopes{ u8"AMP ENV 以外のエンベロープ", u8"Envelopes other than AMP ENV" };
	static inline const I18n::Text envelopesTooltip{
		u8"切ると、チャンネル・オペレーターを問わず、PITCH ENV・SSG SW ENV・SSG SW PITCH ENV・SSG HW ENV・SSG HW PITCH ENV・PARAM ENV[256]・TL ENV を鳴らさない",
		u8"When off, PITCH ENV, SSG SW ENV, SSG SW PITCH ENV, SSG HW ENV, SSG HW PITCH ENV, PARAM ENV[256] and TL ENV are not played, on channels and operators alike" };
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
	static inline const I18n::Text gpu{ u8"GPUを利用", u8"Use GPU" };
	static inline const I18n::Text gpuTooltip{
		u8"NVIDIA の RTX があるときだけ使える。GPU で鳴らせる声を GPU で鳴らし、CPU の負荷を減らす。\n"
		u8"・出力が 1 ブロック (短いときは 256 サンプル) 遅れる。遅れはホストへ知らせるので、再生では DAW が補正する\n"
		u8"・GPU で鳴らすのは、AMP ENV・PITCH ENV・波形 (PCM・WT・WT2 を除く)・アルゴリズム・フィードバック・ユニゾン・ピッチベンドだけを使う声。"
		u8"LFO・AMP ENV と PITCH ENV 以外のエンベロープ・モジュレーター・PARAM ENV・ARP・線形でないカーブ・モノ・再生遅延・PCM・WT を使う声は、これまでどおり CPU で鳴らす\n"
		u8"・GPU の sin などは CPU と丸めが違うので、CPU で鳴らしたときと 1 サンプルずつは一致しない\n"
		u8"・入り切りすると、鳴っている音を止める",
		u8"Available only with an NVIDIA RTX GPU. Voices that the GPU can play are played on the GPU to lower the CPU load.\n"
		u8"- Output is delayed by one block (256 samples when blocks are shorter). The delay is reported to the host, so the DAW compensates on playback\n"
		u8"- The GPU plays voices that use only AMP ENV, PITCH ENV, waveforms (except PCM, WT and WT2), algorithms, feedback, unison and pitch bend. "
		u8"Voices using LFOs, envelopes other than AMP ENV and PITCH ENV, modulators, PARAM ENV, ARP, non-linear curves, mono, play delay, PCM or WT play on the CPU as before\n"
		u8"- GPU maths (sin and so on) rounds differently from the CPU, so the output does not match the CPU sample for sample\n"
		u8"- Turning it on or off stops the notes that are sounding" };
	static inline const I18n::Text threads{ u8"CPUスレッド数", u8"CPU threads" };
	static inline const I18n::Text threadsTooltip{
		u8"声を、いくつの CPU スレッドで分けて鳴らすか。1 はこれまでと同じ (オーディオスレッドだけで鳴らす)。\n"
		u8"・パッチには入れず、このプラグインの設定として持つ。選べるのは、この PC の論理プロセッサーの数まで\n"
		u8"・同時に鳴っている声が多いほど効く。1 声だけのときは変わらない\n"
		u8"・GPU で鳴らす声は分けない\n"
		u8"・声を足す順が変わるので、1 のときと 1 サンプルずつは一致しない",
		u8"How many CPU threads share the work of playing voices. 1 is the same as before (only the audio thread plays them).\n"
		u8"- This is a setting of this plugin, not part of the patch. You can choose up to the number of logical processors on this PC\n"
		u8"- The more voices sound at once, the more it helps. A single voice plays the same\n"
		u8"- Voices played on the GPU are not shared out\n"
		u8"- Voices are summed in a different order, so the output does not match 1 thread sample for sample" };
	static inline const I18n::Text gpuReady{ u8"検出GPU: ", u8"Detected GPU: " };
	static inline const I18n::Text gpuUnavailable{ u8"GPU は使えない: ", u8"GPU unavailable: " };
}

namespace Op24LoadGuiValue
{
	inline constexpr int labelWidth = 64;
	inline constexpr int selectorWidth = 90;
	inline constexpr int envelopesWidth = 260;
	inline constexpr int featureWidth = 150;
	inline constexpr int lfoWidth = 80;
	inline constexpr int gpuStatusWidth = 520;
}

class GuiOp24Load
{
public:
	explicit GuiOp24Load(const GuiContext& context);

	// 部品を作って parent へ載せる
	void setup(juce::Component& parent, const juce::Font& toggleFont, int& tabOrder);

	// 大区分「負荷軽減設定」(閉じた状態で始める) の中に、1 行目に負荷軽減モードとその上限、
	// 2 行目に使う機能、3 行目に GPU、4 行目に CPU スレッド数を並べる。area の上から使う
	void layout(juce::Rectangle<int>& area);

	// プロセッサの値を映す
	void refresh();

private:
	GuiContext ctx;

	// 大区分。閉じた状態で始める
	GuiCategoryLabel majorCat;

	GuiToggleButton lightToggle;
	GuiComboBox unisonSelector;
	GuiComboBox polyphonySelector;
	GuiComboBox rateSelector;

	GuiLabel featuresLabel;
	GuiToggleButton envelopesToggle;
	GuiToggleButton sequencersToggle;
	GuiToggleButton modulatorsToggle;
	GuiToggleButton lfoToggle;
	GuiToggleButton unisonToggle;

	// GPU を利用 (4.5.0)。NVIDIA の RTX が無ければ切ったまま押せない
	GuiToggleButton gpuToggle;
	GuiLabel gpuStatusLabel;

	// CPU スレッド数 (4.5.0)。この PC の論理プロセッサーの数まで選べる
	GuiComboBox threadsSelector;

	// 負荷軽減モードを入れているあいだは上限を選べ、ユニゾン以外の機能のトグルは選べない
	// (負荷軽減モードが切るので)
	void enableRows();
};
