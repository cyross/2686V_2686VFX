#pragma once

#include <JuceHeader.h>

#include <functional>

// ============================================================================
// 起動時に読む色と、色設定のひな形 (4.5.0)
// ============================================================================
// プラグインのフォルダー (REL.PATH の「指定のディレクトリ」) 直下の init_colors.ccolor.json。
// 無ければ今の色をすべて書いて作り、あれば起動するたびに読む。
// 環境設定のファイルに色 (colors) が書かれていれば、そちらを後から当てて優先する。
//
// 色設定ファイル・ディレクトリの直下には、既定の色 (default_colors) と配色のひな形
// (GuiColorTheme) を書く。COLORS タブの「読込」から選べる。
//
// こちらで書いたファイルには中身の印 (generated) を付ける。印と中身が合っていれば手を
// 付けられていないので、版が上がって色が変わったら書き直す。直してあるファイルには触らない。
namespace GuiColorFile
{
	// COLORS の書き出しと同じ形
	inline const juce::String format = "2686V color settings";
	inline constexpr int version = 1;
	inline const juce::String extension = ".ccolor.json";
	inline const juce::String startupName = "init_colors" + extension;

	// AARRGGBB を読む。Alpha の無い 6 桁までの値は、不透明 (0xFF) として読む
	juce::Colour parseColour(const juce::String& text);

	// すべての色を書く
	using ColourOf = std::function<juce::Colour(const juce::String& id, juce::Colour defaultColour)>;

	bool saveAll(const juce::File& file);
	bool saveAll(const juce::File& file, const ColourOf& colourOf);

	// こちらで書いたまま、手を付けられていないファイルか
	bool isUntouched(const juce::File& file);

	// 書かれている色だけを当てる。知らない名前は読み飛ばす。1 つでも当てたら true
	bool applyColours(const juce::var& colours);
	bool apply(const juce::File& file);

	// folder の init_colors を当て (無ければ作り)、settings に色があれば重ねる
	void applyAtStartup(const juce::File& folder, const juce::File& settings);

	// 既定の色と配色のひな形を、無いものだけ folder へ書く
	void writeThemes(const juce::File& folder);

	// プラグインとして立ち上がったときだけ、プロセスで 1 回呼ぶ。色はプロセスで共有しているので、
	// 2 つめを挿したときに、画面で変えた色を戻さないため。themes はひな形を書く先
	void applyOnce(juce::AudioProcessor::WrapperType wrapper, const juce::File& folder, const juce::File& settings, const juce::String& themes);
}
