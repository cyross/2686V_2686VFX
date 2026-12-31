#pragma once

#include <JuceHeader.h>

#include <map>
#include <vector>

// ============================================================================
// 配色のひな形 (4.5.0)
// ============================================================================
// どれも既定の色から計算で作る。既定の色どうしの明るさの比を保つ (または広げる) ように
// 色相と濃さを変えるので、文字と地の読みやすさは既定と同じか、それより上になる。
// Palette.* は色の名前の一覧なので、どの配色でも変えない。
namespace GuiColorTheme
{
	struct Theme
	{
		juce::String name;

		// 色相をここへ寄せる (0〜1)。負なら元の色相のまま
		float hue = -1.0f;
		bool vivid = false;

		// 灰だけにする / 明暗を広げる
		bool grey = false;
		bool contrast = false;

		// 使う色を決め打ちするもの (OS や Web の色)。色みのある色は色相のいちばん近い accents、
		// 灰は明るさのいちばん近い neutrals へ寄せる
		std::vector<juce::Colour> accents = {};
		std::vector<juce::Colour> neutrals = {};
		bool webSafe = false;

		// 名指しで決める色
		std::map<juce::String, juce::Colour> fixed = {};
	};

	const std::vector<Theme>& all();

	juce::Colour colourFor(const Theme& theme, const juce::String& id, juce::Colour defaultColour);

	// 相対輝度 (0〜1)
	float luminance(juce::Colour colour);
}
