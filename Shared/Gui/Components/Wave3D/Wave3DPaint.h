#pragma once

#include <vector>

#include <JuceHeader.h>

// ============================================================================
// 3D 波形表示 (4.5.0) の描き方
// ============================================================================
// 線を奥へずらして重ね、手前の段に隠れるところは描かない (陰線消去)。
//
//   drawRow    : 3D の窓 (GuiWave3D) 用。なめらかな線で描き、線の下を地の色で塗って奥を隠す
//   rasterRows : 生成過程プレビューの枠・ファイルブラウザーの行用。画素へ直に 1 画素の線で
//                描く (浮動地平線法)。21 枠を 1 秒に 30 回描き直しても重くならないように、
//                なめらかな線の計算と、奥を隠す塗りを省く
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

	// 面 (area) いっぱいに奥行きを取る。奥へずらす幅は横の 22%、高さの 42%。残りの高さを段の振れ幅に使う
	Frame makeFrame(juce::Rectangle<float> area, bool bipolar);

	// 段を 1 本描く。線の下を cover で塗って奥の段を隠す
	void drawRow(juce::Graphics& g, const Frame& frame, float depth, const std::vector<float>& values,
		juce::Colour colour, float thickness, juce::Colour cover);

	// 枠の中の小さな 3D 用に、奥へのずらしを浅くして段の振れ幅を取った面
	Frame makeCompactFrame(juce::Rectangle<float> area, bool bipolar);

	// 段を画素へ直に描く。frame は image の画素で数える。rows は手前が先頭で、capacity 段ぶんで
	// 奥行きいっぱいになる。手前から順に、その列でそれまでに描いたいちばん上より上だけを描く
	// (手前の段の線より下は、その段に隠れている)。奥ほど薄く (いちばん奥で backAlpha)、
	// 手前の段だけ 2 画素の太さにする。値は valueScale 倍する (表示倍率)
	void rasterRows(juce::Image& image, const Frame& frame, const std::vector<std::vector<float>>& rows, int capacity,
		juce::Colour line, float valueScale);

	// 奥ほど薄くする。いちばん奥の濃さ
	inline constexpr float backAlpha = 0.3f;
}
