#include "./Wave3DPaint.h"

namespace Wave3DPaint
{
	juce::Point<float> Frame::at(float depth, float x, float value) const
	{
		return { area.getX() + depth * depthDx + x * rowWidth,
			baseY(depth) - value * (bipolar ? rowHeight * 0.5f : rowHeight) };
	}

	float Frame::baseY(float depth) const
	{
		const float front = bipolar ? area.getBottom() - rowHeight * 0.5f : area.getBottom();

		return front - depth * depthDy;
	}

	Frame makeFrame(juce::Rectangle<float> area, bool bipolar)
	{
		Frame f;

		f.area = area;
		f.depthDx = area.getWidth() * 0.22f;
		f.depthDy = area.getHeight() * 0.5f;
		f.rowWidth = area.getWidth() - f.depthDx;
		f.rowHeight = area.getHeight() * (bipolar ? 0.4f : 0.45f);
		f.bipolar = bipolar;

		return f;
	}

	void drawRow(juce::Graphics& g, const Frame& frame, float depth, const std::vector<float>& values,
		juce::Colour colour, float thickness, juce::Colour cover)
	{
		if (values.size() < 2) return;

		juce::Path line;
		const int n = (int)values.size();

		for (int i = 0; i < n; ++i)
		{
			const auto p = frame.at(depth, (float)i / (float)(n - 1), values[(size_t)i]);

			if (i == 0) line.startNewSubPath(p);
			else line.lineTo(p);
		}

		// 線の下を地で塗り、奥の段を隠す (手前の段が奥を覆って立体に見える)
		const float floorY = frame.bipolar ? frame.baseY(depth) + frame.rowHeight * 0.5f : frame.baseY(depth);

		juce::Path fill(line);

		fill.lineTo(frame.at(depth, 1.0f, 0.0f).withY(floorY));
		fill.lineTo(frame.at(depth, 0.0f, 0.0f).withY(floorY));
		fill.closeSubPath();

		g.setColour(cover);
		g.fillPath(fill);

		g.setColour(colour);
		g.strokePath(line, juce::PathStrokeType(thickness));
	}

	void drawRows(juce::Graphics& g, const Frame& frame, const std::vector<std::vector<float>>& rows, int capacity,
		juce::Colour line, juce::Colour cover, float thickness, float frontThickness)
	{
		const int n = juce::jmin((int)rows.size(), capacity);
		const float last = (float)juce::jmax(1, capacity - 1);

		for (int k = n - 1; k >= 0; --k)
		{
			const float depth = (float)k / last;

			drawRow(g, frame, depth, rows[(size_t)k], line.withMultipliedAlpha(1.0f - depth * (1.0f - backAlpha)),
				k == 0 ? frontThickness : thickness, cover);
		}
	}
}
