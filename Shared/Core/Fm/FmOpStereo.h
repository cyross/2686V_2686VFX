#pragma once

#include <algorithm>
#include <array>
#include <cmath>

// ============================================================================
// オペレーター単位のステレオ化 (OP STEREO, 4.5.0)
// ============================================================================
// OPZX7 / OP24 のオペレーターを、左右 (PAN) と前後 (DEPTH) に置き、横幅 (WIDTH) を付ける。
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
// WIDTH は音源そのものの横幅。オペレーターの音は 1 本なので、位相を 90 度ずらした音を
// 作り、左へ足して右から引く。左右の大きさは同じまま、位相だけがずれて広がって聞こえる。
// モノラルに足すと、ずらした音は打ち消し合って消える。
//
//   広がり = (WIDTH / 2) / sqrt(d^2 + (WIDTH / 2)^2)    同じ幅でも、遠いほど狭い
//
// 90 度ずらすには、元の音も全域通過フィルターに通す (大きさは変わらず、位相は変わる)。
// WIDTH を 0 まで動かしたときに音が跳ねないよう、通すかどうかは値ではなくスイッチで決める。
//
// 切のあいだは何も掛けず、前の版と同じ音になる。入れても、PAN と DEPTH が
// どちらも 0 で USE WIDTH が切なら同じ音になる (左右とも 1.0 倍)。
//
// add の式を変えたら、GPU の側 (Opzx7GpuKernel.h / Op24GpuKernel.h) も合わせること。
// 左右の音量・フィルターの係数・広がりは、ここで求めたものを GPU へ渡している。
struct FmOpStereoParams
{
    float pan = 0.0f;   // メートル。正が右、負が左
    float depth = 0.0f; // メートル。正が前、負が後ろ
    float width = 0.0f; // メートル。音源の横幅
    bool useWidth = false;
};

// 同じ音から、位相が 90 度違う 2 本を作る。2 次の全域通過を 4 段ずつ通す
// (Olli Niemitalo の係数。標本化周波数 48kHz で、およそ 20Hz から上がほぼ 90 度になる)
struct FmOpWide
{
    static constexpr int sections = 4;
    static constexpr int stateSize = 2 * (sections + 1) * 2 + 1;

    // a^2 の値
    static constexpr float coefMid[sections] = { 0.47940086558884f, 0.87621849353931f, 0.97659758950819f, 0.99749925593555f };
    static constexpr float coefSide[sections] = { 0.16175849836770f, 0.73302893234149f, 0.94534970032911f, 0.99059915668453f };

    // [列][段の境目][1 つ前・2 つ前]。最後の 1 つは mid を 1 点遅らせるため。並びは GPU の側と同じ
    std::array<float, stateSize> state{};

    static float pass(float x, const float* coef, float* h)
    {
        for (int s = 0; s < sections; ++s) {
            const float y = coef[s] * (x + h[s * 2 + 3]) - h[s * 2 + 1];

            h[s * 2 + 1] = h[s * 2];
            h[s * 2] = x;
            x = y;
        }

        h[sections * 2 + 1] = h[sections * 2];
        h[sections * 2] = x;

        return x;
    }

    void process(float x, float& mid, float& side)
    {
        constexpr int half = (sections + 1) * 2;
        const float m = pass(x, coefMid, state.data());

        side = pass(x, coefSide, state.data() + half);
        mid = state[half * 2];
        state[half * 2] = m;
    }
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

    static constexpr float wideOff = -1.0f;

    std::array<float, N> wide = filled(wideOff); // 広がり (0〜1)。負は切
    std::array<FmOpWide, N> wideState{};

    void setEnable(bool on)
    {
        // 切っていたあいだの古い状態から始めない
        if (on && !enable) reset();

        enable = on;
    }

    void setOp(size_t i, const FmOpStereoParams& p, double rate)
    {
        // PARAM ENV が走っていると細かく呼ばれるので、変わったときだけ解く
        if (p.pan == m_pan[i] && p.depth == m_depth[i] && p.width == m_width[i] && p.useWidth == (wide[i] >= 0.0f) && rate == m_rate[i]) return;

        m_pan[i] = p.pan;
        m_depth[i] = p.depth;
        m_width[i] = p.width;
        m_rate[i] = rate;

        const float distance = std::sqrt(p.pan * p.pan + p.depth * p.depth);
        const float d = std::sqrt(distance * distance + nearM * nearM);
        const float gain = distance > 0.0f ? nearM / d : 1.0f;
        const float pan = p.pan / d;

        if (p.useWidth) {
            const float half = p.width * 0.5f;

            // 切っていたあいだの古い状態から始めない
            if (wide[i] < 0.0f) wideState[i] = {};

            wide[i] = half / std::sqrt(d * d + half * half);
        }
        else {
            wide[i] = wideOff;
        }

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

    void reset()
    {
        lpfState.fill(0.0f);
        wideState.fill({});
    }

    // キャリアの音を左右へ足す
    void add(size_t i, float carrier, float& outL, float& outR)
    {
        if (lpfCoef[i] < 1.0f) {
            lpfState[i] += lpfCoef[i] * (carrier - lpfState[i]);
            carrier = lpfState[i];
        }

        if (wide[i] >= 0.0f) {
            float mid = 0.0f;
            float side = 0.0f;

            wideState[i].process(carrier, mid, side);
            side *= wide[i];

            outL += (mid + side) * gainL[i];
            outR += (mid - side) * gainR[i];
            return;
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
    std::array<float, N> m_width{};
    std::array<double, N> m_rate{};
};
