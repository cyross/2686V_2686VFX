#pragma once

#include <JuceHeader.h>
#include <vector>

#include "Shared/Core/Gui/GuiHost.h"
#include "Shared/Core/Synth/StepTableUndo.h"

// ============================================================================
// 段の表の書き換えを Undo に載せる見張り (4.3.0)
// ============================================================================
// エディタに 1 つ置く。決まった間隔で表の版 (StepTable::version) を見て、変わった
// 表の中身を前に載せた中身と比べ、違えば Undo の 1 手にして DAW へ知らせる。
//
// マウスのボタンを押しているあいだは載せない (グラフを引いている途中を 1 手ずつ
// 載せない)。離したあとに、押していたあいだの書き換えをまとめて 1 手にする。
//
// 区分の貼り付けなどでパラメータも一緒に変わったときは、その操作の手と同じ
// まとまりに入れる (Undo 1 回で両方が戻る)。前に見たときから Undo の履歴が
// 動いていれば、パラメータが変わったものとみなす。
//
// パラメータの変更を履歴へ早く載せるのもここでする (4.5.0)。APVTS は変わった値を
// 最大 0.5 秒おきにしか履歴へ移さないので、任せておくと、最初に値を変えた直後は
// Undo のボタンが押せず、続けて 2 つ変えたときは 1 手にまとまってしまう。
// つまみを離した・選んだところ (ジェスチャーの終わり) で移す。
//
// プリセットや DAW の状態を読んだとき (stateLoads が進んだとき) は載せずに、
// 読んだ中身を覚え直すだけにする。
class GuiStepTableUndo : private juce::Timer, private juce::AsyncUpdater,
    private juce::AudioProcessorParameter::Listener
{
public:
    GuiStepTableUndo(GuiProcessorHost& h, juce::AudioProcessorValueTreeState& state) : host(h), apvts(state)
    {
        auto& history = host.stepTableHistory;

        history.notify = [&processor = apvts.processor] {
            processor.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
        };

        const int loads = host.stateLoads.load(std::memory_order_acquire);

        // 初めて開いたときと、閉じているあいだに読み込んだときは覚え直す
        if (history.stateLoads != loads || history.entries.empty()) {
            history.resync(host.stepTables);
            history.stateLoads = loads;
        }

        history.undoRevision = host.editMark.revision();

        for (auto* p : apvts.processor.getParameters()) p->addListener(this);

        startTimer(pollMs);
    }

    ~GuiStepTableUndo() override
    {
        stopTimer();

        for (auto* p : apvts.processor.getParameters()) p->removeListener(this);

        cancelPendingUpdate();
    }

private:
    void parameterValueChanged(int, float) override {}

    void parameterGestureChanged(int, bool starting) override
    {
        // まとめて変えたとき (貼り付けなど) も、移すのは 1 度で済む
        if (!starting) triggerAsyncUpdate();
    }

    // copyState は、溜まっている値を履歴へ移してから写しを返す
    void handleAsyncUpdate() override { apvts.copyState(); }

    void timerCallback() override
    {
        // プレビューを作るために当てたファイルの表は載せない。終わると控えへ戻り、
        // stateLoads が進むので、そこで覚え直す
        if (host.stagePreviewHold > 0) return;

        auto& history = host.stepTableHistory;
        auto& undo = host.undoManager;

        const int loads = host.stateLoads.load(std::memory_order_acquire);

        if (history.stateLoads != loads) {
            history.resync(host.stepTables);
            history.stateLoads = loads;
            history.undoRevision = host.editMark.revision();
            return;
        }

        if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) return;

        std::vector<StepTableUndo::Action::Change> changes;

        host.stepTables.forEach([&](const juce::String& key, StepTable& table) {
            const auto version = table.version.load(std::memory_order_acquire);
            const auto found = history.entries.find(key);

            // 初めて見る表 (パターンの組を増やしたときなど) は、作られただけで、
            // 書き換えたのではない。載せると、何も起きない手が 1 つ挟まる
            if (found == history.entries.end()) {
                history.entries[key] = { version, StepTableUndo::Snapshot::take(table) };
                return;
            }

            auto& entry = found->second;

            if (entry.version == version) return;

            auto now = StepTableUndo::Snapshot::take(table);

            if (now != entry.snapshot) changes.push_back({ key, &table, entry.snapshot, now });

            entry = { version, std::move(now) };
        });

        const int revision = host.editMark.revision();

        if (!changes.empty()) {
            // 前に見たときから履歴が動いていなければ、表だけの操作なので新しいまとまりにする
            if (revision == history.undoRevision) undo.beginNewTransaction();

            undo.perform(new StepTableUndo::Action(history, std::move(changes)));

            if (history.notify) history.notify();
        }

        history.undoRevision = host.editMark.revision();
    }

    GuiProcessorHost& host;
    juce::AudioProcessorValueTreeState& apvts;

    // 表を見に行く間隔 (ms)
    static inline constexpr int pollMs = 100;
};
