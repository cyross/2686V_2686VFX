#pragma once

#include <algorithm>
#include <array>
#include <cmath>

// ============================================================================
// オペレーター単位のステレオ化 (OP STEREO, 4.5.0)
// ============================================================================
// OPZX7 / OP24 のオペレーターを、左右 (PAN) と前後 (DEPTH) に置く。
//
// 効くのは、キャリアとして出力へ足すときだけ。変調とフィードバックは
// オペレーターの出力をそのまま読むので、これまでどおりモノラルのまま。
//
// 切のあいだは何も掛けず、前の版と同じ音になる。入れても、PAN と DEPTH が
// どちらも 0 なら同じ音になる (中央は左右とも 1.0 倍)。
//
// 式を変えたら、GPU の側 (Opzx7GpuKernel.h / Op24GpuKernel.h) も合わせること。
struct FmOpStereoParams
{
    float pan = 0.0f;   // -1.0 (左) 〜 1.0 (右)
    float depth = 0.0f; // 0.0 (手前) 〜 1.0 (奥)
};

template <int N>
struct FmOpStereo
{
    // DEPTH がいちばん奥のときの音量と、高域を削る周波数
    static constexpr float farGainDb = -12.0f;
    static constexpr float nearCutoffHz = 20000.0f;
    static constexpr float farCutoffHz = 1500.0f;

    bool enable = false;

    std::array<float, N> gainL = filled(1.0f);
    std::array<float, N> gainR = filled(1.0f);
    std::array<float, N> lpfCoef = filled(1.0f); // 1.0 は素通し
    std::array<float, N> lpfState{};

    void setEnable(bool on)
    {
        // 切っていたあいだの古い状態から始めない
        if (on && !enable) reset();

        enable = on;
    }

    void setOp(size_t i, const FmOpStereoParams& p, double rate)
    {
        // PARAM ENV が走っていると細かく呼ばれるので、変わったときだけ解く
        if (p.pan == m_pan[i] && p.depth == m_depth[i] && rate == m_rate[i]) return;

        m_pan[i] = p.pan;
        m_depth[i] = p.depth;
        m_rate[i] = rate;

        const float pan = std::clamp(p.pan, -1.0f, 1.0f);
        const float depth = std::clamp(p.depth, 0.0f, 1.0f);

        float gain = 1.0f;

        lpfCoef[i] = 1.0f;

        if (depth > 0.0f) {
            const float cutoff = nearCutoffHz * std::pow(farCutoffHz / nearCutoffHz, depth);

            gain = std::pow(10.0f, farGainDb * depth / 20.0f);
            lpfCoef[i] = 1.0f - std::exp(-6.28318530717958647692f * cutoff / (float)rate);
        }

        // 振った側はそのまま、反対側だけを下げる
        gainL[i] = gain * std::min(1.0f, 1.0f - pan);
        gainR[i] = gain * std::min(1.0f, 1.0f + pan);
    }

    void reset() { lpfState.fill(0.0f); }

    // キャリアの音を左右へ足す
    void add(size_t i, float carrier, float& outL, float& outR)
    {
        if (lpfCoef[i] < 1.0f) {
            lpfState[i] += lpfCoef[i] * (carrier - lpfState[i]);
            carrier = lpfState[i];
        }

        outL += carrier * gainL[i];
        outR += carrier * gainR[i];
    }

private:
    static std::array<float, N> filled(float v)
    {
        std::array<float, N> a;
        a.fill(v);
        return a;
    }

    std::array<float, N> m_pan{};
    std::array<float, N> m_depth{};
    std::array<double, N> m_rate{};
};
