// PCM の音色モードで、素材のどこを 1 周期の表 (PcmToneTable) へ縮めるか (4.5.0)
//
// 鳴らす側 (音のスレッド) と、先に作っておく側 (PcmTonePrebuild, メッセージスレッド) が
// 同じ区間を指さないと、作っておいた表が使われない。区間の求め方はここだけに置く。
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

#include "./PcmToneTable.h"
#include "Shared/Generator/Pcm/Helper/GenPcmShared.h"

namespace PcmToneSource
{
    // OPZX7・OP24 のオペレーターの素材。use(region) へ渡す
    template <typename Use>
    auto withOperator(const std::vector<float>* buffer, float offsetMs, float ratio, double hostRate, Use&& use)
    {
        const auto same = [](float v) { return v; };

        PcmToneTable::Region<float, decltype(same)> region{ nullptr, 0, 0, 0, same };

        if (buffer != nullptr && !buffer->empty()) {
            region.data = buffer->data();
            region.total = buffer->size();
            region.start = std::min((size_t)((offsetMs / 1000.0f) * hostRate), region.total - 1);
            region.length = std::max<size_t>(1, (size_t)((region.total - region.start) * ratio));
        }

        return use(region);
    }

    // ADPCM・ADPCM+ の素材。encoded は符号化したものを鳴らすとき
    template <typename Use>
    auto withShared(const PcmSharedData& pcm, bool encoded, float offsetMs, float ratio, Use&& use)
    {
        const auto run = [&](const auto& samples, double rate, auto toFloat, uint64_t kind) {
            using Sample = typename std::decay_t<decltype(samples)>::value_type;

            PcmToneTable::Region<Sample, decltype(toFloat)> region{ nullptr, 0, 0, 0, toFloat };

            if (!samples.empty()) {
                region.data = samples.data();
                region.total = samples.size();
                region.start = std::min((size_t)std::max(0.0, (offsetMs / 1000.0) * rate), region.total - 1);
                region.length = (size_t)std::max(1.0, (double)(region.total - region.start) * ratio);

                // 枠を 3 枚回すので、置き場所は同じ素材でも変わる。素材の番号で見分ける。
                // いちばん上の桁を立てて、標本の置き場所 (オペレーター) と重ならないようにする
                if (pcm.id != 0) region.source = (uint64_t{ 1 } << 63) | (pcm.id << 1) | kind;
            }

            return use(region);
        };

        return encoded
            ? run(pcm.encoded, pcm.encodedRate, [](int16_t v) { return v / 32768.0f; }, 1)
            : run(pcm.raw, pcm.sourceRate, [](float v) { return v; }, 0);
    }
}
