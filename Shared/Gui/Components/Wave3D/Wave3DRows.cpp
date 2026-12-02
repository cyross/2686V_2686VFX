#include "./Wave3DRows.h"

#include <algorithm>
#include <cmath>

#include "./Wave3DMath.h"
#include "./Wave3DPaint.h"
#include "Shared/Core/Editor/EditorWave3DText.h"

// ---------------------------------------------------------------------------
// 1 段を作る
// ---------------------------------------------------------------------------
Wave3DRowMaker::Wave3DRowMaker()
{
	m_fftData.assign((size_t)fftSize * 2, 0.0f);

	juce::dsp::WindowingFunction<float>::fillWindowingTables(m_window.data(), (size_t)fftSize,
		juce::dsp::WindowingFunction<float>::hann, false);
}

void Wave3DRowMaker::gatherMid(const GenWaveRender::Wave& wave, int end, int count)
{
	m_samples.resize((size_t)juce::jmax(0, count));

	const int first = end - count;

	for (int i = 0; i < count; ++i)
	{
		const int index = first + i;

		m_samples[(size_t)i] = (index >= 0 && index < (int)wave.size()) ? wave.at(1, (size_t)index) : 0.0f;
	}
}

std::vector<float> Wave3DRowMaker::waterfall(const GenWaveRender::Wave& wave, double end, int columns)
{
	gatherMid(wave, (int)std::lround(end), fftSize);

	for (int i = 0; i < fftSize; ++i) m_fftData[(size_t)i] = m_samples[(size_t)i] * m_window[(size_t)i];

	std::fill(m_fftData.begin() + fftSize, m_fftData.end(), 0.0f);

	m_fft.performFrequencyOnlyForwardTransform(m_fftData.data(), true);

	// 正弦波の振幅がそのまま読めるようにする (3D の窓と同じ)
	const float scale = 4.0f / (float)fftSize;
	const int bins = fftSize / 2;

	for (int i = 0; i < bins; ++i) m_fftData[(size_t)i] *= scale;

	// 軸の上は持っている音の上限 (16kHz なら 8kHz) まで
	return Wave3DMath::spectrumRow(m_fftData.data(), bins, wave.sampleRate, fftSize, columns, wave.sampleRate * 0.5);
}

std::vector<float> Wave3DRowMaker::cycles(const GenWaveRender::Wave& wave, double end, int cycleCount, int points)
{
	const std::vector<float> flat((size_t)juce::jmax(2, points), 0.0f);
	const int last = (int)std::lround(end);
	const int count = juce::jmax(2, points);

	double period = wave.samplesPerCycle();

	// 高さが分かっている音は、2D の窓と同じく波形の頭から数えた周期の切れ目を頭にする。
	// 倍音の多い波は 1 周期にゼロ交差がいくつもあり、交差でそろえると段ごとに頭が変わって揺れる
	if (period > 1.0)
	{
		const double span = period * (double)juce::jmax(1, cycleCount);
		const double start = std::floor(((double)last - span) / period) * period;

		if (start < 0.0) return flat;

		std::vector<float> row((size_t)count);

		for (int p = 0; p < count; ++p)
		{
			const double position = start + span * (double)p / (double)count;
			const size_t i0 = (size_t)position;
			const float t = (float)(position - (double)i0);

			row[(size_t)p] = wave.at(1, i0) + (wave.at(1, i0 + 1) - wave.at(1, i0)) * t;
		}

		return row;
	}

	// 高さの無い音 (RHYTHM) は推定し、上がりのゼロ交差でそろえる
	gatherMid(wave, last, pitchSamples);
	period = Wave3DMath::detectPeriod(m_samples.data(), pitchSamples, wave.sampleRate);

	if (period <= 1.0) return flat;

	const double span = period * (double)juce::jmax(1, cycleCount);

	// 上がりのゼロ交差は 2 周期ぶん遡って探すので、3 周期ぶんと少しを読む
	const int reach = juce::jmin(last, (int)std::ceil(span * 3.0) + 4);

	if (reach < (int)std::ceil(span) + 2) return flat;

	gatherMid(wave, last, reach);

	auto row = Wave3DMath::latestCycle(m_samples.data(), reach, span, points);

	return row.empty() ? flat : row;
}

// ---------------------------------------------------------------------------
// 枠 1 つぶんの段
// ---------------------------------------------------------------------------
void Wave3DRows::clear()
{
	m_key = {};
	m_cache.clear();
	m_rows.clear();
}

const std::vector<std::vector<float>>& Wave3DRows::update(Wave3DRowMaker& maker, const GenWaveRender::Wave& wave,
	Wave3DStyle style, size_t end, int cycleCount, int points)
{
	const Key key{ style, cycleCount, points, wave.left.data(), wave.size(), wave.sampleRate, wave.noteHz };

	// 描き方・波形・点の数が変われば、覚えた段は使えない
	if (!(key == m_key))
	{
		m_cache.clear();
		m_key = key;
	}

	m_rows.clear();

	if (style == Wave3DStyle::flat || wave.isEmpty() || wave.sampleRate <= 0.0) return m_rows;

	const double step = wave.sampleRate / (double)rowsPerSecond;
	const int front = (int)std::floor((double)juce::jmin(end, wave.size()) / step);
	const int back = front - rowCount + 1;

	// 範囲を外れた段は捨てる (戻したとき・送ったとき)
	for (auto it = m_cache.begin(); it != m_cache.end();)
	{
		if (it->first < back || it->first > front) it = m_cache.erase(it);
		else ++it;
	}

	for (int k = front; k >= juce::jmax(0, back); --k)
	{
		auto found = m_cache.find(k);

		if (found == m_cache.end())
		{
			const double at = (double)k * step;

			auto row = style == Wave3DStyle::waterfall ? maker.waterfall(wave, at, points)
				: maker.cycles(wave, at, cycleCount, points);

			found = m_cache.emplace(k, std::move(row)).first;
		}

		m_rows.push_back(found->second);
	}

	return m_rows;
}

void Wave3DRows::paint(juce::Graphics& g, juce::Rectangle<int> area, int topInset,
	const std::vector<std::vector<float>>& rows, Wave3DStyle style, float zoom,
	juce::Colour line, juce::Colour cover, juce::Colour axis, juce::Colour text)
{
	const bool bipolar = (style == Wave3DStyle::cycles);

	juce::Graphics::ScopedSaveState clip(g);

	g.reduceClipRegion(area);

	// 枠は小さいので、奥へのずらしを浅くして段の振れ幅を取る
	auto plot = area.toFloat().reduced(3.0f).withTrimmedTop((float)topInset);
	auto frame = Wave3DPaint::makeFrame(plot, bipolar);

	frame.depthDx = plot.getWidth() * 0.18f;
	frame.rowWidth = plot.getWidth() - frame.depthDx;
	frame.depthDy = plot.getHeight() * 0.4f;
	frame.rowHeight = plot.getHeight() * 0.58f;

	// 床 (手前の段の下の辺と、奥へ向かう左右の辺)
	const float low = bipolar ? -1.0f : 0.0f;

	g.setColour(axis);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 0.0f, low), frame.at(0.0f, 1.0f, low)), 1.0f);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 0.0f, low), frame.at(1.0f, 0.0f, low)), 1.0f);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 1.0f, low), frame.at(1.0f, 1.0f, low)), 1.0f);

	if (bipolar && zoom != 1.0f)
	{
		auto scaled = rows;

		for (auto& row : scaled)
			for (auto& v : row) v *= zoom;

		Wave3DPaint::drawRows(g, frame, scaled, rowCount, line, cover);
	}
	else
	{
		Wave3DPaint::drawRows(g, frame, rows, rowCount, line, cover);
	}

	// 奥行きが何か (奥の端が何秒前か) を右上に添える
	g.setColour(text);
	g.setFont(juce::FontOptions(9.0f));
	g.drawText(EditorGuiText::Wave3D::depthBack.get() + juce::String(depthSeconds(), 1) + EditorGuiText::Wave3D::secondsAgo.get(),
		area.reduced(4, 2).withHeight(11), juce::Justification::topRight, false);
}
