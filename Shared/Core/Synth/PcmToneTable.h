#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>

#include "Shared/Core/Processor/ProcessorValues.h"

// ============================================================================
// PCM の音色モードで、再生区間を 1 周期の表へ縮める (4.5.0)
// ============================================================================
// 端折り方のうち「間引き」「スライス」は素材をそのまま読む。ここで扱う 5 つは、
// 区間を決まった長さ (size 点) の 1 周期へ作り直し、その表をキーの周波数で回す。
//
//   平均値   : 1 周期の 1 点ぶんに入る素材の標本を平均する。丸い音
//   中央値   : 同じく中央値をとる。平均より芯が残り、とがった雑音に強い
//   ピーク   : 同じく絶対値が最も大きい標本を符号ごと採る。アタックが潰れない
//   周期平均 : 素材そのものの周期を見つけ、全周期を重ねて平均する。素材の音色そのもの
//   倍音抽出 : 区間のスペクトルを倍音の強さへ写し、足し合わせる。折り返しも継ぎ目も出ない
//
// 周期平均で周期が見つからない素材 (ノイズ・ドラムなど) は、平均値で作る。
// 倍音抽出で周期が見つからない素材は、スペクトルの外形を倍音へ割り振る。
//
// 区間が size 点より短いとき、平均値・中央値・ピークは区間全体を引き伸ばす
// (間引き・スライスで区間が 1 周期より短いときと同じ)。
//
// 倍音抽出のほかは、作ったあとで継ぎ目を合わせ (終わりから頭へ段差なくつながる
// ように傾きを足し)、直流分を取り除く。1 秒に周波数の回数だけ継ぎ目を通るので、
// 段差が残るとそれがそのまま雑音になる。
//
// 表は押したときに受け取る (acquire)。同じ区間・素材・端折り方の表はスレッドごとに
// 取っておき、ボイスどうしで使い回す。
//
// 作る手間は 1 枚で数ミリ秒から数十ミリ秒かかり、オペレーターの数だけ重なるので、音の
// スレッドで作ると音が途切れる。素材を読んだとき・設定を変えたときに、メッセージスレッドが
// 先に作って置いておき (PcmTonePrebuild → Store)、音のスレッドは受け取るだけにする。
// まだ置いていないとき (変えた直後や書き出しなど) は、その場で作る。
// 鳴らしている最中に P.OFFSET などを動かしても、その音の表は変わらない (次に押したときから)。
namespace PcmToneTable
{
    // 1 周期の点の数
    inline constexpr int size = 2048;

    // 周期平均で重ねる周期の数の上限。長い素材でも作る手間を抑える
    inline constexpr int maxCycles = 256;

    // 倍音抽出で足す倍音の数の上限
    inline constexpr int maxHarmonics = 256;

    // 周期が見つからないときに、倍音抽出でスペクトルを割り振る倍音の数
    inline constexpr int envelopeHarmonics = 64;

    // この端折り方は表を作るか
    inline bool usesTable(int fit) noexcept
    {
        return fit >= CPV::Pcm::ToneFit::mean && fit <= CPV::Pcm::ToneFit::max;
    }

    namespace Detail
    {
        inline constexpr double pi = 3.14159265358979323846;

        // 基数 2 の FFT。その場で変換する (a.size() は 2 のべき)。逆変換は 1/n を掛けない
        inline void fft(std::vector<std::complex<double>>& a, bool inverse)
        {
            const size_t n = a.size();

            for (size_t i = 1, j = 0; i < n; ++i) {
                size_t bit = n >> 1;

                for (; (j & bit) != 0; bit >>= 1) j ^= bit;

                j ^= bit;

                if (i < j) std::swap(a[i], a[j]);
            }

            for (size_t len = 2; len <= n; len <<= 1) {
                const double angle = 2.0 * pi / (double)len * (inverse ? 1.0 : -1.0);
                const std::complex<double> step(std::cos(angle), std::sin(angle));

                for (size_t i = 0; i < n; i += len) {
                    std::complex<double> w(1.0, 0.0);

                    for (size_t k = 0; k < len / 2; ++k) {
                        const auto u = a[i + k];
                        const auto v = a[i + k + len / 2] * w;

                        a[i + k] = u + v;
                        a[i + k + len / 2] = u - v;
                        w *= step;
                    }
                }
            }
        }

        // 頭と終わりがつながっているとみなして、間を線形補間で読む
        inline float readCyclic(const std::vector<float>& src, double pos)
        {
            const double n = (double)src.size();

            pos = std::fmod(pos, n);

            if (pos < 0.0) pos += n;

            const size_t i0 = std::min((size_t)pos, src.size() - 1);
            const size_t i1 = (i0 + 1) % src.size();
            const float frac = (float)(pos - (double)i0);

            return src[i0] * (1.0f - frac) + src[i1] * frac;
        }

        // 終わりの先は終わりの値のまま、間を線形補間で読む
        inline float readClamped(const std::vector<float>& src, double pos)
        {
            if (pos <= 0.0) return src.front();

            const size_t i0 = (size_t)pos;

            if (i0 + 1 >= src.size()) return src.back();

            const float frac = (float)(pos - (double)i0);

            return src[i0] * (1.0f - frac) + src[i0 + 1] * frac;
        }

        // 区間全体を size 点へ引き伸ばす (区間が size 点より短いとき)
        inline void stretch(const std::vector<float>& src, std::vector<float>& out)
        {
            const double step = (double)src.size() / (double)size;

            for (int k = 0; k < size; ++k) out[(size_t)k] = readCyclic(src, k * step);
        }

        // 平均値・中央値・ピーク: 1 点ぶんに入る標本をまとめる
        inline void reduceBins(const std::vector<float>& src, int fit, std::vector<float>& out)
        {
            const size_t len = src.size();

            if (len < (size_t)size) {
                stretch(src, out);
                return;
            }

            std::vector<float> bin;

            for (int k = 0; k < size; ++k) {
                const size_t begin = (size_t)((double)k * (double)len / (double)size);
                const size_t end = std::max(begin + 1, (size_t)((double)(k + 1) * (double)len / (double)size));
                const auto first = src.begin() + (std::ptrdiff_t)begin;
                const auto last = src.begin() + (std::ptrdiff_t)std::min(end, len);

                float value = 0.0f;

                if (fit == CPV::Pcm::ToneFit::median) {
                    bin.assign(first, last);

                    const size_t mid = bin.size() / 2;

                    std::nth_element(bin.begin(), bin.begin() + (std::ptrdiff_t)mid, bin.end());

                    value = bin[mid];

                    // 偶数個なら、真ん中の 2 つの平均
                    if (bin.size() % 2 == 0) value = 0.5f * (value + *std::max_element(bin.begin(), bin.begin() + (std::ptrdiff_t)mid));
                }
                else if (fit == CPV::Pcm::ToneFit::peak) {
                    for (auto it = first; it != last; ++it)
                        if (std::abs(*it) > std::abs(value)) value = *it;
                }
                else {
                    double sum = 0.0;

                    for (auto it = first; it != last; ++it) sum += *it;

                    value = (float)(sum / (double)(last - first));
                }

                out[(size_t)k] = value;
            }
        }

        // 区間の頭の w 標本と、lag 標本先の w 標本がどれだけ似ているか (-1〜1)
        inline double similarity(const std::vector<float>& src, int lag, int w)
        {
            double ab = 0.0, aa = 0.0, bb = 0.0;

            for (int i = 0; i < w; ++i) {
                const double a = src[(size_t)i];
                const double b = src[(size_t)(lag + i)];

                ab += a * b;
                aa += a * a;
                bb += b * b;
            }

            return aa > 0.0 && bb > 0.0 ? ab / std::sqrt(aa * bb) : 0.0;
        }

        // 周期を、何周も先の山の位置から詰め直す。1 周ぶんの山からでは小数の誤差が
        // 残り、何百周も重ねる周期平均ではそれが積もって形がぼやける。
        // 8 周先・64 周先… と遠くへ延ばし、そのたびに前の見積もりの近く (±3 標本) だけを探す
        inline double refinePeriod(const std::vector<float>& src, double period)
        {
            const int len = (int)src.size();
            const int w = std::min(len / 4, std::max(256, (int)(period * 2.0)));

            for (int m = 8; ; m *= 8) {
                const int center = (int)std::lround(m * period);

                if (center + 4 + w >= len || w < 16) break;

                double c[7];
                int best = 0;

                for (int d = -3; d <= 3; ++d) {
                    c[d + 3] = similarity(src, center + d, w);

                    if (c[d + 3] > c[best]) best = d + 3;
                }

                // 探した幅の端が山なら、見積もりが外れている。そこで止める
                if (best == 0 || best == 6) break;

                const double denom = c[best - 1] - 2.0 * c[best] + c[best + 1];
                const double delta = denom != 0.0 ? std::clamp(0.5 * (c[best - 1] - c[best + 1]) / denom, -0.5, 0.5) : 0.0;

                period = (double)(center + best - 3 + delta) / (double)m;
            }

            return period;
        }

        // 素材の周期 (標本の数。小数を含む) を自己相関で見つける。見つからなければ 0
        inline double detectPeriod(const std::vector<float>& src)
        {
            const int len = (int)src.size();
            const int window = std::min(len, 8192);

            if (window < 64) return 0.0;

            // 区間の真ん中を調べる (頭のアタックは周期が乱れやすい)
            const int start = (len - window) / 2;

            // 循環しないよう、調べる長さの 2 倍以上の FFT で自己相関をとる
            size_t fftSize = 1;

            while (fftSize < (size_t)window * 2) fftSize <<= 1;

            std::vector<std::complex<double>> buf(fftSize);

            double mean = 0.0;

            for (int i = 0; i < window; ++i) mean += src[(size_t)(start + i)];

            mean /= window;

            for (int i = 0; i < window; ++i) buf[(size_t)i] = src[(size_t)(start + i)] - mean;

            // 自己相関 = パワースペクトルの逆変換
            fft(buf, false);

            for (auto& v : buf) v = std::norm(v);

            fft(buf, true);

            const double r0 = buf[0].real();

            if (r0 <= 0.0) return 0.0;

            // 重なりが少ない遅れほど小さく出るので、重なった標本の数で割り戻す
            const int minLag = 8;
            const int maxLag = std::min(window / 2, len / 2);

            if (maxLag <= minLag + 2) return 0.0;

            std::vector<float> r((size_t)maxLag + 2, 0.0f);

            for (int lag = 0; lag <= maxLag + 1; ++lag)
                r[(size_t)lag] = (float)(buf[(size_t)lag].real() / r0 * (double)window / (double)(window - lag));

            // 遅れ 0 の山を越えるまで (最初に負になるまで) は見ない
            int from = minLag;

            while (from < maxLag && r[(size_t)from] > 0.0f) ++from;

            float best = 0.0f;

            for (int lag = from; lag <= maxLag; ++lag) best = std::max(best, r[(size_t)lag]);

            // 似た形がくり返していなければ、周期は無いとみなす
            if (best < 0.5f) return 0.0;

            // 倍の周期を拾わないよう、いちばん高い山に近い最初の山を採る
            for (int lag = from; lag <= maxLag; ++lag) {
                const float c = r[(size_t)lag];

                if (c >= best * 0.9f && c >= r[(size_t)lag - 1] && c >= r[(size_t)lag + 1]) {
                    // 放物線で山の頂きを小数まで詰める
                    const float a = r[(size_t)lag - 1];
                    const float b = r[(size_t)lag + 1];
                    const float denom = a - 2.0f * c + b;
                    const double delta = denom != 0.0f ? std::clamp(0.5 * (a - b) / denom, -0.5, 0.5) : 0.0;

                    return refinePeriod(src, (double)lag + delta);
                }
            }

            return 0.0;
        }

        // 周期平均: 見つけた周期ごとに区間を切り、重ねて平均する
        inline void periodAverage(const std::vector<float>& src, std::vector<float>& out)
        {
            const double period = detectPeriod(src);
            const int cycles = period > 0.0 ? (int)((double)src.size() / period) : 0;

            if (cycles < 1) {
                reduceBins(src, CPV::Pcm::ToneFit::mean, out);
                return;
            }

            const int count = std::min(cycles, maxCycles);

            std::fill(out.begin(), out.end(), 0.0f);

            for (int j = 0; j < count; ++j) {
                // 長い素材は、区間全体から同じ間隔で選んだ周期だけを重ねる
                const int cycle = (int)((long long)j * cycles / count);
                const double head = cycle * period;

                for (int k = 0; k < size; ++k) out[(size_t)k] += readClamped(src, head + k * period / size);
            }

            for (auto& v : out) v /= (float)count;
        }

        // 倍音抽出: 区間の平均のスペクトルを倍音の強さへ写し、足し合わせる
        inline void harmonics(const std::vector<float>& src, std::vector<float>& out)
        {
            constexpr int frame = 4096;
            constexpr int half = frame / 2;
            constexpr int maxFrames = 64;

            const int len = (int)src.size();

            std::vector<std::complex<double>> buf((size_t)frame);
            std::vector<double> mag((size_t)half + 1, 0.0);

            // 区間が 1 枠より短ければ 1 枠だけ (足りないところは 0)。長ければ同じ間隔で最大 maxFrames 枠
            const int frames = len <= frame ? 1 : std::min(maxFrames, 1 + (len - frame) / (frame / 2));

            std::vector<double> hann((size_t)frame);

            for (int i = 0; i < frame; ++i) hann[(size_t)i] = 0.5 - 0.5 * std::cos(2.0 * pi * (double)i / (double)frame);

            for (int f = 0; f < frames; ++f) {
                const int head = frames > 1 ? (int)((long long)f * (len - frame) / (frames - 1)) : 0;

                std::fill(buf.begin(), buf.end(), std::complex<double>{});

                for (int i = 0; i < frame && head + i < len; ++i) buf[(size_t)i] = src[(size_t)(head + i)] * hann[(size_t)i];

                fft(buf, false);

                for (int b = 0; b <= half; ++b) mag[(size_t)b] += std::abs(buf[(size_t)b]);
            }

            std::vector<double> amp;

            const double period = detectPeriod(src);
            const double f0Bin = period > 0.0 ? (double)frame / period : 0.0;

            if (f0Bin >= 1.0) {
                // 周期があれば、基音の倍数のところの強さを拾う (近くの山を探す)
                const int count = std::min({ maxHarmonics, size / 2 - 1, (int)((half - 1) / f0Bin) });
                const int reach = std::max(1, std::min(2, (int)(f0Bin / 2.0)));

                for (int h = 1; h <= count; ++h) {
                    const int center = (int)std::lround(h * f0Bin);

                    double peak = 0.0;

                    for (int b = std::max(1, center - reach); b <= std::min(half, center + reach); ++b)
                        peak = std::max(peak, mag[(size_t)b]);

                    amp.push_back(peak);
                }
            }

            if (amp.empty()) {
                // 周期が無ければ、スペクトルの外形を低いほうから倍音へ割り振る
                for (int h = 1; h <= envelopeHarmonics; ++h) {
                    const int lo = 1 + (h - 1) * half / envelopeHarmonics;
                    const int hi = std::max(lo + 1, 1 + h * half / envelopeHarmonics);

                    double sum = 0.0;

                    for (int b = lo; b < hi && b <= half; ++b) sum += mag[(size_t)b];

                    amp.push_back(sum / (double)(hi - lo));
                }
            }

            // 正弦の表を引いて足す (h * k を size で割った余りが位相)
            std::vector<float> sine((size_t)size);

            for (int k = 0; k < size; ++k) sine[(size_t)k] = (float)std::sin(2.0 * pi * (double)k / (double)size);

            for (int k = 0; k < size; ++k) {
                double sum = 0.0;

                for (size_t h = 0; h < amp.size(); ++h) sum += amp[h] * sine[(size_t)(((long long)(h + 1) * k) % size)];

                out[(size_t)k] = (float)sum;
            }

            // 大きさは素材の区間の実効値にそろえる。±1 を超えるなら縮める
            double srcPower = 0.0;
            double outPower = 0.0;
            float outPeak = 0.0f;

            for (float v : src) srcPower += (double)v * v;
            for (float v : out) { outPower += (double)v * v; outPeak = std::max(outPeak, std::abs(v)); }

            const double srcRms = std::sqrt(srcPower / (double)len);
            const double outRms = std::sqrt(outPower / (double)size);

            if (outRms <= 0.0) return;

            float gain = (float)(srcRms / outRms);

            if (outPeak * gain > 1.0f) gain = 1.0f / outPeak;

            for (auto& v : out) v *= gain;
        }

        // 継ぎ目を合わせ、直流分を取り除く
        inline void smoothSeam(std::vector<float>& out)
        {
            // 終わりの 2 点から次に来るはずの値を見積もり、頭とのずれを傾きで打ち消す
            const float predicted = out[(size_t)size - 1] + (out[(size_t)size - 1] - out[(size_t)size - 2]);
            const float jump = predicted - out[0];

            for (int k = 0; k < size; ++k) out[(size_t)k] -= jump * (float)k / (float)size;

            double mean = 0.0;

            for (float v : out) mean += v;

            mean /= size;

            for (auto& v : out) v -= (float)mean;
        }
    }

    // 区間 (region) から 1 周期の表 (size 点) を作る
    inline void build(int fit, const std::vector<float>& region, std::vector<float>& out)
    {
        out.assign((size_t)size, 0.0f);

        if (region.empty()) return;

        switch (fit) {
        case CPV::Pcm::ToneFit::periodAverage:
            Detail::periodAverage(region, out);
            break;

        case CPV::Pcm::ToneFit::harmonics:
            Detail::harmonics(region, out);
            return; // 足し合わせた正弦なので継ぎ目も直流分も無い

        default:
            Detail::reduceBins(region, fit, out);
            break;
        }

        Detail::smoothSeam(out);
    }

    using TablePtr = std::shared_ptr<const std::vector<float>>;

    namespace Detail
    {
        struct Key
        {
            // 素材の見分け。標本の置き場所か、素材に付けた番号 (PcmSharedData::id)
            uint64_t source = 0;
            size_t total = 0;
            size_t start = 0;
            size_t length = 0;
            int fit = -1;
            uint32_t print = 0;

            bool operator==(const Key& o) const noexcept
            {
                return source == o.source && total == o.total && start == o.start && length == o.length
                    && fit == o.fit && print == o.print;
            }
        };

        // 同じ場所に別の素材が入ったときに気づけるよう、区間から 32 点を拾って混ぜる
        template <typename Sample, typename ToFloat>
        uint32_t fingerprint(const Sample* data, size_t start, size_t length, ToFloat toFloat)
        {
            uint32_t h = 2166136261u;

            for (size_t i = 0; i < 32; ++i) {
                const float v = toFloat(data[start + i * (length - 1) / 31]);

                uint32_t bits = 0;

                std::memcpy(&bits, &v, sizeof(bits));

                h = (h ^ bits) * 16777619u;
            }

            return h;
        }

        // スレッドごとに取っておく表の数。いっぱいになったら、いちばん長く使っていないものと入れ替える。
        // 1 音で使う数 (OP24 の 24) より少ないと、押すたびに全部を作り直すことになる
        inline constexpr size_t cacheEntries = 64;

        // メッセージスレッドが作って置いておく表の数。プラグインをいくつ立てても分け合う (1 枚 8KB)
        inline constexpr size_t storeEntries = 512;

        struct Entry
        {
            Key key;
            TablePtr table;
            uint64_t used = 0;
        };

        // 空きがあれば足し、無ければいちばん長く使っていないものと入れ替える。追い出した表を返す
        inline TablePtr insert(std::vector<Entry>& entries, size_t limit, Entry entry)
        {
            if (entries.size() < limit) {
                if (entries.capacity() < limit) entries.reserve(limit);

                entries.push_back(std::move(entry));

                return nullptr;
            }

            auto oldest = std::min_element(entries.begin(), entries.end(),
                [](const Entry& a, const Entry& b) { return a.used < b.used; });

            std::swap(*oldest, entry);

            return entry.table;
        }

        // メッセージスレッドが作り、音のスレッドが受け取る表の置き場。
        // 鍵を持つのは探すあいだだけで、表を作るのも、追い出した表を捨てるのも鍵の外で行う
        class Store
        {
        public:
            TablePtr find(const Key& key)
            {
                const Guard guard(m_lock);

                ++m_clock;

                for (auto& e : m_entries) {
                    if (e.key == key) {
                        e.used = m_clock;
                        return e.table;
                    }
                }

                return nullptr;
            }

            void put(const Key& key, TablePtr table)
            {
                // 番人より先に宣言しておく (鍵を放してから捨てられる)
                TablePtr dropped;

                const Guard guard(m_lock);

                for (const auto& e : m_entries) if (e.key == key) return;

                dropped = insert(m_entries, storeEntries, { key, std::move(table), ++m_clock });
            }

        private:
            struct Guard
            {
                explicit Guard(std::atomic_flag& f) : flag(f)
                {
                    while (flag.test_and_set(std::memory_order_acquire)) std::this_thread::yield();
                }

                ~Guard() { flag.clear(std::memory_order_release); }

                Guard(const Guard&) = delete;
                Guard& operator=(const Guard&) = delete;

                std::atomic_flag& flag;
            };

            std::atomic_flag m_lock;
            std::vector<Entry> m_entries;
            uint64_t m_clock = 0;
        };

        inline Store& store()
        {
            static Store shared;

            return shared;
        }

        struct ThreadCache
        {
            std::vector<Entry> entries;
            uint64_t clock = 0;
        };

        inline ThreadCache& threadCache()
        {
            thread_local ThreadCache cache;

            return cache;
        }
    }

    // 素材の区間。[start, start + length) を 1 周期の表へ縮める。
    // source は素材の見分け。0 なら標本の置き場所で見分ける
    template <typename Sample, typename ToFloat>
    struct Region
    {
        const Sample* data = nullptr;
        size_t total = 0;
        size_t start = 0;
        size_t length = 0;
        ToFloat toFloat;
        uint64_t source = 0;

        bool empty() const noexcept { return data == nullptr || total == 0; }

        void clamp()
        {
            start = std::min(start, total - 1);
            length = std::clamp<size_t>(length, 1, total - start);
        }

        Detail::Key key(int fit) const
        {
            return { source != 0 ? source : (uint64_t)(uintptr_t)data, total, start, length, fit,
                Detail::fingerprint(data, start, length, toFloat) };
        }

        TablePtr build(int fit) const
        {
            std::vector<float> region(length);

            for (size_t i = 0; i < length; ++i) region[i] = toFloat(data[start + i]);

            auto table = std::make_shared<std::vector<float>>();

            PcmToneTable::build(fit, region, *table);

            return table;
        }
    };

    // 区間から作った表を返す。素材が無ければ無音の表
    template <typename Sample, typename ToFloat>
    TablePtr acquire(int fit, Region<Sample, ToFloat> region)
    {
        if (region.empty()) {
            static const TablePtr silent = std::make_shared<const std::vector<float>>((size_t)size, 0.0f);

            return silent;
        }

        region.clamp();

        const auto key = region.key(fit);

        auto& cache = Detail::threadCache();

        ++cache.clock;

        for (auto& e : cache.entries) {
            if (e.key == key) {
                e.used = cache.clock;
                return e.table;
            }
        }

        auto table = Detail::store().find(key);

        if (table == nullptr) table = region.build(fit);

        Detail::insert(cache.entries, Detail::cacheEntries, { key, table, cache.clock });

        return table;
    }

    // data[start, start + length) の区間から作った表を返す。toFloat は標本を -1〜1 へ直す
    template <typename Sample, typename ToFloat>
    TablePtr acquire(int fit, const Sample* data, size_t total, size_t start, size_t length, ToFloat toFloat)
    {
        return acquire(fit, Region<Sample, ToFloat>{ data, total, start, length, toFloat });
    }
}
