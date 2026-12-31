#pragma once

#include <algorithm>
#include <array>
#include <cmath>

// ============================================================================
// オペレーター単位のステレオ化 (OP STEREO, 4.5.0)
// ============================================================================
// OPZX7 / OP24 のオペレーターを、左右 (PAN) と前後 (DEPTH) に置く。
// 聴く人を原点とした位置で、単位はメートル。
//
//   d = sqrt(PAN^2 + DEPTH^2 + nearM^2)
//   音量 = nearM / d、左右の寄り = PAN / d
//
// nearM は、耳元で値が跳ねないようにするための丸み。角度だけで左右を決めると、
// DEPTH が 0 のときに PAN がわずかでも真横になってしまう。
//
// 音量と左右だけでは前と後ろが同じ音になるので、後ろは高域を多めに削る。
// 音の届く遅れは付けない (発音がもたつき、キャリアどうしが濁るため)。
//
// 効くのは、キャリアとして出力へ足すときだけ。変調とフィードバックは
// オペレーターの出力をそのまま読むので、これまでどおりモノラルのまま。
//
// 切のあいだは何も掛けず、前の版と同じ音になる。入れても、PAN と DEPTH が
// どちらも 0 なら同じ音になる (左右とも 1.0 倍)。
//
// add の式を変えたら、GPU の側 (Opzx7GpuKernel.h / Op24GpuKernel.h) も合わせること。
// 左右の音量とフィルターの係数は、ここで求めたものを GPU へ渡している。
struct FmOpStereoParams
{
    float pan = 0.0f;   // メートル。正が右、負が左
    float depth = 0.0f; // メートル。正が前、負が後ろ
};

template <int N>
struct FmOpStereo
{
    static constexpr float nearM = 2.5f;

    // 高域を削る周波数。farM まで離れたときの値で、間は対数でつなぐ。
    // 実際の空気では 10m ほどではほとんど削れないので、演出として強めてある
    static constexpr float farM = 10.0f;
    static constexpr float nearCutoffHz = 20000.0f;
    static constexpr float frontCutoffHz = 6000.0f; // 前と真横
    static constexpr float backCutoffHz = 2500.0f;  // 真後ろ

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

        const float distance = std::sqrt(p.pan * p.pan + p.depth * p.depth);
        const float d = std::sqrt(distance * distance + nearM * nearM);
        const float gain = distance > 0.0f ? nearM / d : 1.0f;
        const float pan = p.pan / d;

        lpfCoef[i] = 1.0f;

        if (distance > 0.0f) {
            // 真横は 0、真後ろで 1
            const float back = std::max(0.0f, -p.depth / distance);
            const float farCutoff = frontCutoffHz * std::pow(backCutoffHz / frontCutoffHz, back);
            const float cutoff = nearCutoffHz * std::pow(farCutoff / nearCutoffHz, std::min(1.0f, distance / farM));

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
