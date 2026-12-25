#pragma once

#include <JuceHeader.h>

// ============================================================================
// 起動時に読む色 (4.5.0)
// ============================================================================
// プラグインのフォルダー (REL.PATH の「指定のディレクトリ」) 直下の init_colors.ccolor.json。
// 無ければ今の色をすべて書いて作り、あれば起動するたびに読む。
// 環境設定のファイルに色 (colors) が書かれていれば、そちらを後から当てて優先する。
namespace GuiColorFile
{
	// COLORS の書き出しと同じ形
	inline const juce::String format = "2686V color settings";
	inline constexpr int version = 1;
	inline const juce::String startupName = "init_colors.ccolor.json";

	// すべての色を書く
	bool saveAll(const juce::File& file);

	// 書かれている色だけを当てる。知らない名前は読み飛ばす。1 つでも当てたら true
	bool applyColours(const juce::var& colours);
	bool apply(const juce::File& file);

	// folder の init_colors を当て (無ければ作り)、settings に色があれば重ねる
	void applyAtStartup(const juce::File& folder, const juce::File& settings);

	// プラグインとして立ち上がったときだけ、プロセスで 1 回呼ぶ。色はプロセスで共有しているので、
	// 2 つめを挿したときに、画面で変えた色を戻さないため。
	void applyOnce(juce::AudioProcessor::WrapperType wrapper, const juce::File& folder, const juce::File& settings);
}
