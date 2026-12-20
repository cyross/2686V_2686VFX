#include "./Wave3DMath.h"

#include <algorithm>
#include <cmath>

namespace Wave3DMath
{
	double detectPeriod(const float* data, int count, double sampleRate)
	{
		if (data == nullptr || count <= 0 || sampleRate <= 0.0) return 0.0;

		const int minLag = std::max(2, (int)std::floor(sampleRate / maxPitchHz));
		const int maxLag = (int)std::ceil(sampleRate / minPitchHz);

		// 比べる幅。いちばん長い周期 2 つぶんが入らなければ、入るだけで探す
		const int window = std::min(maxLag, count / 2);
		const int lagLimit = std::min(maxLag, count - window - 1);

		if (window < minLag * 2 || lagLimit <= minLag) return 0.0;

		// 新しいほう (末尾) を使う
		const float* x = data + (count - window - lagLimit - 1);

		double energy = 0.0;

		for (int i = 0; i < window + lagLimit; ++i) energy += (double)x[i] * x[i];

		if (std::sqrt(energy / (window + lagLimit)) < silenceRms) return 0.0;

		// 差の 2 乗の和 d(τ) と、それを τ までの平均で割ったもの (YIN の cmnd)
		std::vector<double> cmnd((size_t)lagLimit + 1, 1.0);
		double running = 0.0;

		for (int tau = 1; tau <= lagLimit; ++tau)
		{
			double d = 0.0;

			for (int j = 0; j < window; ++j)
			{
				const double diff = (double)x[j] - x[j + tau];
				d += diff * diff;
			}

			running += d;
			cmnd[(size_t)tau] = running > 0.0 ? d * tau / running : 1.0;
		}

		// 閾値を下回った最初の谷を取る。無ければいちばん深い谷 (浅すぎれば諦める)
		constexpr double threshold = 0.15;
		constexpr double giveUp = 0.45;

		int best = -1;

		for (int tau = minLag; tau <= lagLimit; ++tau)
		{
			if (cmnd[(size_t)tau] < threshold)
			{
				while (tau + 1 <= lagLimit && cmnd[(size_t)tau + 1] < cmnd[(size_t)tau]) ++tau;

				best = tau;
				break;
			}
		}

		if (best < 0)
		{
			int deepest = minLag;

			for (int tau = minLag; tau <= lagLimit; ++tau)
			{
				if (cmnd[(size_t)tau] < cmnd[(size_t)deepest]) deepest = tau;
			}

			if (cmnd[(size_t)deepest] > giveUp) return 0.0;

			best = deepest;
		}

		// 谷の前後 3 点で放物線を当て、サンプルの間まで詰める
		double refined = (double)best;

		if (best > 1 && best < lagLimit)
		{
			const double a = cmnd[(size_t)best - 1];
			const double b = cmnd[(size_t)best];
			const double c = cmnd[(size_t)best + 1];
			const double denom = a - 2.0 * b + c;

			if (std::abs(denom) > 1.0e-12) refined += 0.5 * (a - c) / denom;
		}

		return refined;
	}

	namespace
	{
		float readAt(const float* data, int count, double position)
		{
			const int i0 = std::clamp((int)std::floor(position), 0, count - 1);
			const int i1 = std::min(i0 + 1, count - 1);
			const float t = (float)(position - std::floor(position));

			return data[i0] + (data[i1] - data[i0]) * t;
		}
	}

	std::vector<float> latestCycle(const float* data, int count, double period, int points)
	{
		std::vector<float> out;

		if (data == nullptr || period <= 1.0 || points < 2 || count < (int)std::ceil(period) + 2) return out;

		const int span = (int)std::ceil(period);

		// 1 周期がまるごと入る、いちばん新しい上がりのゼロ交差を探す。
		// 2 周期ぶん遡っても無ければ、末尾の 1 周期をそのまま使う
		double start = (double)(count - 1 - span);
		const int last = count - 2 - span;
		const int first = std::max(0, last - span * 2);

		for (int i = last; i >= first; --i)
		{
			if (data[i] <= 0.0f && data[i + 1] > 0.0f)
			{
				const float a = data[i];
				const float b = data[i + 1];

				start = (double)i + (double)(-a / (b - a));
				break;
			}
		}

		out.resize((size_t)points);

		for (int p = 0; p < points; ++p)
		{
			out[(size_t)p] = readAt(data, count, start + period * (double)p / (double)points);
		}

		return out;
	}

	double frequencyToPosition(double hz, double maxHz)
	{
		const double top = std::max(minFreqHz * 2.0, maxHz);
		const double clamped = std::clamp(hz, minFreqHz, top);

		return std::log(clamped / minFreqHz) / std::log(top / minFreqHz);
	}

	std::vector<float> spectrumRow(const float* magnitudes, int numMagnitudes, double sampleRate, int fftSize, int columns, double maxHz)
	{
		std::vector<float> out((size_t)std::max(0, columns), 0.0f);

		if (magnitudes == nullptr || numMagnitudes <= 1 || sampleRate <= 0.0 || fftSize <= 0 || columns <= 0) return out;

		const double binHz = sampleRate / (double)fftSize;
		const double ratio = std::log(std::max(minFreqHz * 2.0, maxHz) / minFreqHz);

		for (int c = 0; c < columns; ++c)
		{
			const double f0 = minFreqHz * std::exp(ratio * (double)c / columns);
			const double f1 = minFreqHz * std::exp(ratio * (double)(c + 1) / columns);

			const double b0 = f0 / binHz;
			const double b1 = f1 / binHz;

			float magnitude = 0.0f;

			if (b1 - b0 < 1.0)
			{
				// 区間が 1 bin より狭い (低いところ)。真ん中の周波数で bin の間を読む
				const double centre = 0.5 * (b0 + b1);

				if (centre < numMagnitudes - 1) magnitude = readAt(magnitudes, numMagnitudes, centre);
			}
			else
			{
				const int from = std::max(1, (int)std::floor(b0));
				const int to = std::min(numMagnitudes - 1, (int)std::ceil(b1));

				for (int b = from; b <= to; ++b) magnitude = std::max(magnitude, magnitudes[b]);
			}

			if (magnitude <= 0.0f) continue;

			const float db = 20.0f * std::log10(magnitude);

			out[(size_t)c] = std::clamp((db - floorDb) / -floorDb, 0.0f, 1.0f);
		}

		return out;
	}

	std::vector<float> spectrumRowLinear(const float* magnitudes, int numMagnitudes, double sampleRate, int fftSize, int columns, double maxHz)
	{
		std::vector<float> out((size_t)std::max(0, columns), 0.0f);

		if (magnitudes == nullptr || numMagnitudes <= 1 || sampleRate <= 0.0 || fftSize <= 0 || columns < 2 || maxHz <= 0.0) return out;

		const double binHz = sampleRate / (double)fftSize;
		const double stepHz = maxHz / (double)(columns - 1);

		for (int c = 0; c < columns; ++c)
		{
			const double centre = stepHz * (double)c;
			const double b0 = std::max(0.0, centre - stepHz * 0.5) / binHz;
			const double b1 = (centre + stepHz * 0.5) / binHz;

			float magnitude = 0.0f;

			if (b1 - b0 < 1.0)
			{
				// 点のまわりが 1 bin より狭い。点の周波数で bin の間を読む
				const double at = centre / binHz;

				if (at < numMagnitudes - 1) magnitude = readAt(magnitudes, numMagnitudes, at);
			}
			else
			{
				// 0Hz (直流) の bin は読まない。音の形とは関係ないずれなので
				const int from = std::max(1, (int)std::ceil(b0));
				const int to = std::min(numMagnitudes - 1, (int)std::floor(b1));

				for (int b = from; b <= to; ++b) magnitude = std::max(magnitude, magnitudes[b]);
			}

			if (magnitude <= 0.0f) continue;

			const float db = 20.0f * std::log10(magnitude);

			out[(size_t)c] = std::clamp((db - floorDb) / -floorDb, 0.0f, 1.0f);
		}

		return out;
	}

	double positionToFrequency(double position, double maxHz)
	{
		const double top = std::max(minFreqHz * 2.0, maxHz);

		return minFreqHz * std::exp(std::log(top / minFreqHz) * std::clamp(position, 0.0, 1.0));
	}

	std::vector<float> resample(const std::vector<float>& wave, int points)
	{
		std::vector<float> out;

		if (wave.empty() || points < 2) return out;

		const int n = (int)wave.size();

		out.resize((size_t)points);

		for (int p = 0; p < points; ++p)
		{
			const double position = (double)n * p / points;
			const int i0 = (int)std::floor(position) % n;
			const int i1 = (i0 + 1) % n;
			const float t = (float)(position - std::floor(position));

			out[(size_t)p] = wave[(size_t)i0] + (wave[(size_t)i1] - wave[(size_t)i0]) * t;
		}

		return out;
	}
}
