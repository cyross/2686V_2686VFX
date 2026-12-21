#include "./Wave3DRows.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

#include "./Wave3DMath.h"
#include "./Wave3DPaint.h"
#include "Shared/Core/Editor/EditorWave3DText.h"
#include "Shared/Core/Gui/GuiColor.h"

// ---------------------------------------------------------------------------
// 「描画」の選択肢
// ---------------------------------------------------------------------------
void addWave3DStyleItems(juce::ComboBox& box)
{
	// 番号は保存する値、並びは見やすさで決める (2D どうしを隣に置く)
	box.addItem(EditorGuiText::Wave3D::styleFlatAmplitude, (int)Wave3DStyle::flat + 1);
	box.addItem(EditorGuiText::Wave3D::styleFlatFrequency, (int)Wave3DStyle::flatHarmonics + 1);
	box.addItem(EditorGuiText::Wave3D::modeWaterfall, (int)Wave3DStyle::waterfall + 1);
	box.addItem(EditorGuiText::Wave3D::styleCyclesAmplitude, (int)Wave3DStyle::cycles + 1);
	box.addItem(EditorGuiText::Wave3D::styleCyclesFrequency, (int)Wave3DStyle::harmonics + 1);
}

int wave3DStyleBoxWidth(juce::ComboBox& box, int minimum)
{
	const auto font = box.getLookAndFeel().getComboBoxFont(box);

	int widest = 0;

	for (int i = 0; i < box.getNumItems(); ++i)
		widest = juce::jmax(widest, juce::GlyphArrangement::getStringWidthInt(font, box.getItemText(i)));

	// 字の左の余白と、右の矢印のぶん
	return juce::jmax(minimum, widest + 44);
}

juce::Colour wave3DPreviewLine(Wave3DStyle style)
{
	return style == Wave3DStyle::harmonics ? GuiColor::Wave3D::PreviewFrequencyLine.get() : GuiColor::Wave3D::PreviewLine.get();
}

bool flatSpectrumAt(juce::Rectangle<int> area, const std::vector<float>& values, float x, float& y, float& value)
{
	const int count = (int)values.size();
	const float width = (float)(area.getWidth() - 1);
	const float at = x - (float)area.getX();

	if (count < 2 || width <= 0.0f || at < 0.0f || at > width) return false;

	const float index = at / width * (float)(count - 1);
	const int i0 = juce::jlimit(0, count - 2, (int)index);

	value = values[(size_t)i0] + (values[(size_t)i0 + 1] - values[(size_t)i0]) * (index - (float)i0);
	y = (float)area.getBottom() - value * (float)area.getHeight();

	return true;
}

void drawFlatSpectrum(juce::Graphics& g, juce::Rectangle<int> area, const std::vector<float>& values, juce::Colour colour, float thickness)
{
	juce::Path path;

	for (int i = 0; i < area.getWidth(); ++i)
	{
		const float x = (float)(area.getX() + i);
		float y = 0.0f;
		float value = 0.0f;

		if (!flatSpectrumAt(area, values, x, y, value)) return;

		if (i == 0) path.startNewSubPath(x, y);
		else path.lineTo(x, y);
	}

	g.setColour(colour);
	g.strokePath(path, juce::PathStrokeType(thickness));
}

// ---------------------------------------------------------------------------
// 1 段を作る
// ---------------------------------------------------------------------------
Wave3DRowMaker::Wave3DRowMaker()
{
	m_fftData.assign((size_t)fftSize * 2, 0.0f);

	juce::dsp::WindowingFunction<float>::fillWindowingTables(m_window.data(), (size_t)fftSize,
		juce::dsp::WindowingFunction<float>::hann, false);
}

void Wave3DRowMaker::gather(const GenWaveRender::Wave& wave, int end, int count, int channel)
{
	m_samples.resize((size_t)juce::jmax(0, count));

	const int first = end - count;

	for (int i = 0; i < count; ++i)
	{
		const int index = first + i;

		m_samples[(size_t)i] = (index >= 0 && index < (int)wave.size()) ? wave.at(channel, (size_t)index) : 0.0f;
	}
}

std::vector<float> Wave3DRowMaker::waterfall(const GenWaveRender::Wave& wave, double end, int columns)
{
	gather(wave, (int)std::lround(end), fftSize);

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
	gather(wave, last, pitchSamples);
	period = Wave3DMath::detectPeriod(m_samples.data(), pitchSamples, wave.sampleRate);

	if (period <= 1.0) return flat;

	const double span = period * (double)juce::jmax(1, cycleCount);

	// 上がりのゼロ交差は 2 周期ぶん遡って探すので、3 周期ぶんと少しを読む
	const int reach = juce::jmin(last, (int)std::ceil(span * 3.0) + 4);

	if (reach < (int)std::ceil(span) + 2) return flat;

	gather(wave, last, reach);

	auto row = Wave3DMath::latestCycle(m_samples.data(), reach, span, points);

	return row.empty() ? flat : row;
}

double Wave3DRowMaker::harmonicTopHz(const GenWaveRender::Wave& wave, int harmonicCount)
{
	const double nyquist = wave.sampleRate * 0.5;

	if (wave.noteHz <= 0.0) return nyquist;

	return juce::jmin(nyquist, wave.noteHz * (double)juce::jmax(1, harmonicCount));
}

std::vector<float> Wave3DRowMaker::harmonics(const GenWaveRender::Wave& wave, double end, int harmonicCount, int columns, int channel)
{
	gather(wave, (int)std::lround(end), fftSize, channel);

	for (int i = 0; i < fftSize; ++i) m_fftData[(size_t)i] = m_samples[(size_t)i] * m_window[(size_t)i];

	std::fill(m_fftData.begin() + fftSize, m_fftData.end(), 0.0f);

	m_fft.performFrequencyOnlyForwardTransform(m_fftData.data(), true);

	// 正弦波の振幅がそのまま読めるようにする (ウォーターフォールと同じ)
	const float scale = 4.0f / (float)fftSize;
	const int bins = fftSize / 2;

	for (int i = 0; i < bins; ++i) m_fftData[(size_t)i] *= scale;

	return Wave3DMath::spectrumRowLinear(m_fftData.data(), bins, wave.sampleRate, fftSize, columns, harmonicTopHz(wave, harmonicCount));
}

// ---------------------------------------------------------------------------
// 枠 1 つぶんの段
// ---------------------------------------------------------------------------
int Wave3DRows::harmonicsFor(int cycleCount)
{
	if (cycleCount <= 1) return 8;
	if (cycleCount <= 2) return 16;
	if (cycleCount <= 5) return 32;

	return 64;
}

bool Wave3DRows::hitTest(juce::Rectangle<int> area, int topInset, Wave3DStyle style, float zoom, juce::Point<float> point,
	float& position, float& value, float tolerance) const
{
	if (wave3DIsFlat(style) || m_rows.empty() || area.isEmpty()) return false;

	// paint と同じ面に写す
	const bool bipolar = isBipolar(style);
	const auto plot = area.toFloat().reduced(3.0f).withTrimmedTop((float)topInset);
	const auto frame = Wave3DPaint::makeCompactFrame(plot, bipolar);
	const float scale = bipolar ? zoom : 1.0f;
	const float last = (float)juce::jmax(1, rowCount - 1);

	// 手前の段から見ていく。それまでの段のいちばん上より下は、手前の段に隠れている
	float horizon = std::numeric_limits<float>::max();

	const int n = juce::jmin((int)m_rows.size(), rowCount);

	for (int k = 0; k < n; ++k)
	{
		const auto& values = m_rows[(size_t)k];
		const int count = (int)values.size();

		if (count < 2) continue;

		const float depth = (float)k / last;
		const float x0 = frame.at(depth, 0.0f, 0.0f).x;
		const float x1 = frame.at(depth, 1.0f, 0.0f).x;

		if (point.x < x0 || point.x > x1 || x1 <= x0) continue;

		const float at = (point.x - x0) / (x1 - x0);
		const float index = at * (float)(count - 1);
		const int i0 = juce::jlimit(0, count - 2, (int)index);
		const float t = index - (float)i0;
		const float raw = values[(size_t)i0] + (values[(size_t)i0 + 1] - values[(size_t)i0]) * t;
		const float y = frame.at(depth, 0.0f, raw * scale).y;

		if (y <= horizon + 0.5f && std::abs(y - point.y) <= tolerance)
		{
			position = at;
			value = raw;

			return true;
		}

		horizon = juce::jmin(horizon, y);
	}

	return false;
}

void Wave3DRows::clear()
{
	m_key = {};
	m_cache.clear();
	m_rows.clear();
	m_front = -1;
	++m_revision;
	m_hasImage = false;
	m_image = {};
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
		m_front = -1;
	}

	if (wave3DIsFlat(style) || wave.isEmpty() || wave.sampleRate <= 0.0)
	{
		if (!m_rows.empty() || m_front != -1) ++m_revision;

		m_rows.clear();
		m_front = -1;

		return m_rows;
	}

	const double step = wave.sampleRate / (double)rowsPerSecond;
	const int front = (int)std::floor((double)juce::jmin(end, wave.size()) / step);
	const int back = front - rowCount + 1;

	// 手前の段が同じなら、並べた段もそのまま (コマが進んでも段が送られるまでは同じ絵)
	if (front == m_front) return m_rows;

	m_rows.clear();
	m_front = front;
	++m_revision;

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
				: style == Wave3DStyle::harmonics ? maker.harmonics(wave, at, harmonicsFor(cycleCount), points)
				: maker.cycles(wave, at, cycleCount, points);

			found = m_cache.emplace(k, std::move(row)).first;
		}

		m_rows.push_back(found->second);
	}

	return m_rows;
}

void Wave3DRows::paint(juce::Graphics& g, juce::Rectangle<int> area, int topInset, Wave3DStyle style, float zoom,
	juce::Colour line, juce::Colour axis, juce::Colour text)
{
	if (area.isEmpty()) return;

	// 画面の細かさ (高 DPI) に合わせて作る。ぼやけないように
	const float scale = juce::jmax(1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
	const int width = juce::roundToInt((float)area.getWidth() * scale);
	const int height = juce::roundToInt((float)area.getHeight() * scale);
	const bool bipolar = isBipolar(style);

	// 動かない絵 (床と字)。変われば、段まで描いた絵も作り直す
	const StaticKey staticKey{ width, height, topInset, bipolar, axis.getARGB(), text.getARGB(), depthLabel() };

	if (m_static.isNull() || !(staticKey == m_staticKey))
	{
		m_static = juce::Image(juce::Image::ARGB, width, height, true);

		renderStatic(m_static, scale, area.withZeroOrigin(), topInset, bipolar, axis, text, staticKey.label);

		m_staticKey = staticKey;
		m_hasImage = false;
	}

	// 段まで描いた絵。段が送られたときだけ作り直す
	const ImageKey key{ m_revision, style, zoom, line.getARGB() };

	if (!m_hasImage || !(key == m_imageKey))
	{
		if (m_image.getWidth() != width || m_image.getHeight() != height)
			m_image = juce::Image(juce::Image::ARGB, width, height, false);

		// 動かない絵をそのまま写す
		{
			const juce::Image::BitmapData from(m_static, juce::Image::BitmapData::readOnly);
			juce::Image::BitmapData to(m_image, juce::Image::BitmapData::writeOnly);

			for (int y = 0; y < height; ++y)
				std::memcpy(to.getLinePointer(y), from.getLinePointer(y), (size_t)width * (size_t)from.pixelStride);
		}

		const auto plot = area.withZeroOrigin().toFloat().reduced(3.0f).withTrimmedTop((float)topInset);

		Wave3DPaint::rasterRows(m_image, Wave3DPaint::makeCompactFrame(plot * scale, bipolar), m_rows, rowCount, line,
			bipolar ? zoom : 1.0f);

		m_imageKey = key;
		m_hasImage = true;
		++m_renderCount;
	}

	// drawImage は今の色の透明度を掛けるので、前に枠の縁などで使った色の影響を外す
	juce::Graphics::ScopedSaveState state(g);

	g.setOpacity(1.0f);
	g.drawImage(m_image, area.toFloat());
}

juce::String Wave3DRows::depthLabel()
{
	return EditorGuiText::Wave3D::depthBack.get() + juce::String(depthSeconds(), 1) + EditorGuiText::Wave3D::secondsAgo.get();
}

void Wave3DRows::renderStatic(juce::Image& image, float scale, juce::Rectangle<int> area, int topInset, bool bipolar,
	juce::Colour axis, juce::Colour text, const juce::String& label)
{
	const auto plot = area.toFloat().reduced(3.0f).withTrimmedTop((float)topInset);
	const auto frame = Wave3DPaint::makeCompactFrame(plot, bipolar);
	const float low = bipolar ? -1.0f : 0.0f;

	juce::Graphics g(image);

	g.addTransform(juce::AffineTransform::scale(scale));

	// 床 (手前の段の下の辺と、奥へ向かう左右の辺)
	g.setColour(axis);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 0.0f, low), frame.at(0.0f, 1.0f, low)), 1.0f);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 0.0f, low), frame.at(1.0f, 0.0f, low)), 1.0f);
	g.drawLine(juce::Line<float>(frame.at(0.0f, 1.0f, low), frame.at(1.0f, 1.0f, low)), 1.0f);

	// 奥行きが何か (奥の端が何秒前か) を右上に添える
	g.setColour(text);
	g.setFont(juce::FontOptions(9.0f));
	g.drawText(label, area.reduced(4, 2).withHeight(11), juce::Justification::topRight, false);
}
