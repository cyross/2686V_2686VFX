#pragma once

#include <vector>

#include <JuceHeader.h>

// ============================================================================
// 3D 波形表示 (4.5.0) の描き方
// ============================================================================
// 線を奥へずらして重ね、手前の段の下を地の色で塗って奥を隠す (陰線消去)。
// 3D の窓 (GuiWave3D) と、生成過程プレビューの枠・ファイルブラウザーの行の
// 「描画」を 3D にしたときとで同じものを使う。
namespace Wave3DPaint
{
	// 奥行き depth (0 = 手前、1 = いちばん奥) の段を、横 0〜1・値の位置へ写す。
	// bipolar なら値は -1〜1、そうでなければ 0〜1
	struct Frame
	{
		juce::Rectangle<float> area;
		float depthDx = 0.0f;
		float depthDy = 0.0f;
		float rowWidth = 0.0f;
		float rowHeight = 0.0f;
		bool bipolar = true;

		juce::Point<float> at(float depth, float x, float value) const;
		float baseY(float depth) const;
	};

	// 面 (area) いっぱいに奥行きを取る。奥へずらす幅は横の 22%、高さの半分
	Frame makeFrame(juce::Rectangle<float> area, bool bipolar);

	// 段を 1 本描く。線の下を cover で塗って奥の段を隠す
	void drawRow(juce::Graphics& g, const Frame& frame, float depth, const std::vector<float>& values,
		juce::Colour colour, float thickness, juce::Colour cover);

	// 段を奥から順に描く。rows は手前が先頭で、capacity 段ぶんで奥行きいっぱいになる。
	// 奥ほど薄く (いちばん奥で backAlpha)、手前の段だけ太くする
	void drawRows(juce::Graphics& g, const Frame& frame, const std::vector<std::vector<float>>& rows, int capacity,
		juce::Colour line, juce::Colour cover, float thickness = 1.0f, float frontThickness = 1.6f);

	// 奥ほど薄くする。いちばん奥の濃さ
	inline constexpr float backAlpha = 0.3f;
}
