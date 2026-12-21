#pragma once

#include <vector>

// ============================================================================
// 3D 波形表示 (4.5.0) の計算
// ============================================================================
// 窓 (GuiWave3D) は、鳴っている音から 1 段ぶんの線を作って奥へ送っていく。
// その 1 段を作るところをここへ分けておく。画面を持たないので、テストから
// 直に確かめられる。
//
//   detectPeriod  : 音の高さ (1 周期が何サンプルか) を見つける (YIN の考え方)
//   latestCycle   : 末尾から 1 周期を、上がりのゼロ交差で頭をそろえて切り出す
//   spectrumRow   : FFT の大きさを、対数の周波数の軸に並べた 0〜1 の列にする
//   resample      : 点の数をそろえる (WT+ のスロットを並べるとき)
namespace Wave3DMath
{
	// 周期を探す範囲。低いほうは 30Hz (B0 あたり)、高いほうは 2kHz
	inline constexpr double minPitchHz = 30.0;
	inline constexpr double maxPitchHz = 2000.0;

	// これより小さい音は「鳴っていない」とみなす (RMS)
	inline constexpr float silenceRms = 1.0e-4f;

	// スペクトルの軸
	inline constexpr double minFreqHz = 20.0;
	inline constexpr double maxFreqHz = 20000.0;
	inline constexpr float floorDb = -90.0f;

	// data (古い順に count 点) の 1 周期のサンプル数。見つからなければ 0
	double detectPeriod(const float* data, int count, double sampleRate);

	// data の末尾から 1 周期を切り出し、points 点にして返す。
	// 頭は上がりのゼロ交差にそろえるので、段を重ねても形が横へ流れない。
	// period が 0 以下、または data が 1 周期に足りなければ空を返す
	std::vector<float> latestCycle(const float* data, int count, double period, int points);

	// magnitudes は FFT の大きさ (0〜fftSize/2 の bin。正弦波の振幅が 1 で 1 になるもの)。
	// minFreqHz〜maxHz を対数で columns 等分し、それぞれの区間の最大を
	// floorDb〜0dB の 0〜1 にして返す。maxHz は、作った波形 (16kHz で持つ) のように
	// 20kHz まで届かない音で、軸の上を空けないために縮める
	std::vector<float> spectrumRow(const float* magnitudes, int numMagnitudes, double sampleRate, int fftSize, int columns, double maxHz = maxFreqHz);

	// spectrumRow の、周波数の軸を線形にしたもの (4.5.0。生成過程プレビューの「3D オシロ (周波数)」)。
	// 0Hz〜maxHz を columns 点に等間隔で並べる (列 c は maxHz × c / (columns - 1))。
	// それぞれの点のまわり (隣の点との真ん中まで) の最大を、floorDb〜0dB の 0〜1 にして返す
	std::vector<float> spectrumRowLinear(const float* magnitudes, int numMagnitudes, double sampleRate, int fftSize, int columns, double maxHz);

	// frequencyToPosition の逆。軸の 0〜1 の位置を周波数 (Hz) にする
	double positionToFrequency(double position, double maxHz = maxFreqHz);

	// 山の番号を、際立ち (両側の、もっと高いところまでの谷からの高さ) の大きい順に maxCount 個まで返す (4.5.0)。
	// 際立ちが minProminence に足りないものは拾わない。sign を -1 にすると谷を探す
	std::vector<int> findPeaks(const std::vector<float>& values, float minProminence, int maxCount, float sign = 1.0f);

	// spectrumRow の列 column の中でいちばん強い成分の周波数 (Hz)。bin の間まで詰める (4.5.0)
	double peakFrequency(const float* magnitudes, int numMagnitudes, double sampleRate, int fftSize, int columns, int column, double maxHz = maxFreqHz);

	// 0〜1 のレベル (spectrumRow の値) を dB にする
	inline float levelToDb(float level) { return floorDb + level * -floorDb; }

	// 1 周期ぶんの波形を points 点へ直線でつなぎ直す (周期の頭と尻はつながっているものとして扱う)
	std::vector<float> resample(const std::vector<float>& wave, int points);

	// 周波数 (Hz) を、スペクトルの軸 (minFreqHz〜maxHz) の 0〜1 の位置にする
	double frequencyToPosition(double hz, double maxHz = maxFreqHz);
}
