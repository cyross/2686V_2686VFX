// PCM の音色モードの表を、メッセージスレッドで先に作っておく (4.5.0)
//
// 表 (PcmToneTable) を作るのは重く、押したときに音のスレッドで作ると音が途切れる。
// 素材や P.OFFSET・P.RATIO・端折り方が変わっていないかをときどき見て、変わっていたら
// 作って置き場へ入れる。音のスレッドは置き場から受け取るだけになる。
#pragma once

#include <JuceHeader.h>

#include <functional>
#include <vector>

#include "Shared/Core/Processor/ProcessorHelper.h"
#include "Shared/Core/Processor/ProcessorStructs.h"
#include "Shared/Core/Synth/PcmToneSource.h"

class PcmTonePrebuild : private juce::Timer
{
public:
    using Scan = std::function<void(PcmTonePrebuild&)>;

    PcmTonePrebuild() = default;
    ~PcmTonePrebuild() override { stopTimer(); }

    // オペレーターの素材 (プロセッサが持つ配列) を差し替えるあいだ持つ鍵。
    // 状態の読み込みはメッセージスレッドから来るとは限らない
    juce::CriticalSection sourceLock;

    // 見て回るものを足す。scan は音源の素材ごとに addOperator・addShared を呼ぶ。
    // 呼ぶ順と数は毎回同じにする (前に見たときの値と、順番で突き合わせる)
    void add(Scan scan)
    {
        m_scans.push_back(std::move(scan));
        startTimerHz(30);
    }

    // 見て回り、足りない表を作る。1 回に作るのは budgetMs までで、残りは次に回す
    void run(double budgetMs)
    {
        const juce::ScopedTryLock lock(sourceLock);

        if (!lock.isLocked()) return;

        m_index = 0;
        m_built = 0;
        m_deadline = juce::Time::getMillisecondCounterHiRes() + budgetMs;

        for (auto& scan : m_scans) scan(*this);
    }

    // オペレーター (OPZX7・OP24) の素材
    void addOperator(PrPtrsPcm& ptrs, const std::vector<float>& buffer, double hostRate)
    {
        PcmParams pcm;
        PrHelper::applyPcm(ptrs, pcm);

        auto& last = nextSlot();

        if (!pcm.tone || !PcmToneTable::usesTable(pcm.toneFit)) return;

        PcmToneSource::withOperator(&buffer, pcm.offset, pcm.ratio, hostRate,
            [&](auto region) { prebuild(pcm.toneFit, region, last); });
    }

    // ADPCM・ADPCM+ の素材
    void addShared(PrPtrsPcm& ptrs, bool encoded, PcmSharedStore& store)
    {
        PcmParams pcm;
        PrHelper::applyPcm(ptrs, pcm);

        auto& last = nextSlot();

        if (!pcm.tone || !PcmToneTable::usesTable(pcm.toneFit)) return;

        store.readMaster([&](const PcmSharedData& master) {
            PcmToneSource::withShared(master, encoded, pcm.offset, pcm.ratio,
                [&](auto region) { prebuild(pcm.toneFit, region, last); });
        });
    }

private:
    std::vector<Scan> m_scans;

    // 素材ごとの、最後に置き場へ入れた表。同じなら何もしない。
    // 置き場からあふれても、ここでは作り直さない (入れ替え合いになり、作り続けてしまう)
    std::vector<PcmToneTable::Detail::Key> m_last;
    size_t m_index = 0;

    int m_built = 0;
    double m_deadline = 0.0;

    void timerCallback() override { run(15.0); }

    PcmToneTable::Detail::Key& nextSlot()
    {
        if (m_index >= m_last.size()) m_last.resize(m_index + 1);

        return m_last[m_index++];
    }

    template <typename Region>
    void prebuild(int fit, Region region, PcmToneTable::Detail::Key& last)
    {
        if (region.empty()) return;

        region.clamp();

        const auto key = region.key(fit);

        if (key == last) return;

        auto& store = PcmToneTable::Detail::store();

        if (store.find(key) == nullptr) {
            // 1 枚は必ず作る (長い素材は 1 枚で時間を使い切る)
            if (m_built > 0 && juce::Time::getMillisecondCounterHiRes() >= m_deadline) return;

            store.put(key, region.build(fit));
            ++m_built;
        }

        last = key;
    }
};
