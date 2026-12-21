#include "./Wave3DPaint.h"

#include <cmath>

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
		f.depthDy = area.getHeight() * 0.422f;
		f.rowWidth = area.getWidth() - f.depthDx;
		f.rowHeight = area.getHeight() * (bipolar ? 0.507f : 0.57f);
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

	Frame makeCompactFrame(juce::Rectangle<float> area, bool bipolar)
	{
		auto f = makeFrame(area, bipolar);

		f.depthDx = area.getWidth() * 0.18f;
		f.rowWidth = area.getWidth() - f.depthDx;
		f.depthDy = area.getHeight() * 0.4f;
		f.rowHeight = area.getHeight() * 0.58f;

		return f;
	}

	void rasterRows(juce::Image& image, const Frame& frame, const std::vector<std::vector<float>>& rows, int capacity,
		juce::Colour line, float valueScale)
	{
		const int width = image.getWidth();
		const int height = image.getHeight();

		if (width <= 0 || height <= 0) return;

		// 列ごとの、それまでに描いたいちばん上の高さ。これより下は手前の段に隠れている
		std::vector<int> horizon((size_t)width, height);
		std::vector<int> tops((size_t)width, height);

		juce::Image::BitmapData data(image, juce::Image::BitmapData::readWrite);

		const int n = juce::jmin((int)rows.size(), capacity);
		const float last = (float)juce::jmax(1, capacity - 1);

		for (int k = 0; k < n; ++k)
		{
			const auto& values = rows[(size_t)k];
			const int count = (int)values.size();

			if (count < 2) continue;

			const float depth = (float)k / last;
			const auto pixel = line.withMultipliedAlpha(1.0f - depth * (1.0f - backAlpha)).getPixelARGB();
			const int thickness = (k == 0) ? 2 : 1;

			const float x0 = frame.at(depth, 0.0f, 0.0f).x;
			const float x1 = frame.at(depth, 1.0f, 0.0f).x;
			const int from = juce::jmax(0, (int)std::ceil(x0));
			const int to = juce::jmin(width - 1, (int)std::floor(x1));

			if (to < from || x1 <= x0) continue;

			int previous = 0;

			for (int x = from; x <= to; ++x)
			{
				const float position = (x - x0) / (x1 - x0) * (float)(count - 1);
				const int i0 = juce::jlimit(0, count - 2, (int)position);
				const float t = position - (float)i0;
				const float value = (values[(size_t)i0] + (values[(size_t)i0 + 1] - values[(size_t)i0]) * t) * valueScale;
				const int y = juce::roundToInt(frame.at(depth, 0.0f, value).y);

				if (x == from) previous = y;

				// 前の列の高さとのあいだを縦につなぐ (急な傾きでも線が切れないように)
				const int top = juce::jmin(y, previous);
				const int bottom = juce::jmax(y, previous) + thickness - 1;
				const int limit = juce::jmin(bottom, juce::jmin(height - 1, horizon[(size_t)x] - 1));

				for (int py = juce::jmax(0, top); py <= limit; ++py)
				{
					reinterpret_cast<juce::PixelARGB*>(data.getPixelPointer(x, py))->set(pixel);
				}

				tops[(size_t)x] = top;
				previous = y;
			}

			// この段を描き終えてから、地平線を上げる (段が自分を隠さないように)
			for (int x = from; x <= to; ++x)
			{
				horizon[(size_t)x] = juce::jmin(horizon[(size_t)x], tops[(size_t)x]);
			}
		}
	}
}
