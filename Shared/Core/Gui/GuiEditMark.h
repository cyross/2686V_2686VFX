#pragma once

#include <utility>

#include <JuceHeader.h>

#include "./GuiI18n.h"

// ============================================================================
// 変更ありの印 (4.5.0)
// ============================================================================
// パラメータを変えてから、プリセットかチャンネルのパラメータファイルへ書き出して
// いないあいだ、プリセット名の頭に「*」を付ける。
//
// 変わったかどうかは Undo の履歴で見る。履歴が動いたら「変更あり」、書き出したときと
// 履歴が空になったとき (全部戻した・プリセットを読んだ・履歴を消した) は「変更なし」。
//
// 画面を閉じても残るよう、プロセッサが持つ。画面は聞き手になって名前を出し直す。
class EditMark : public juce::ChangeBroadcaster, private juce::ChangeListener
{
public:
    explicit EditMark(juce::UndoManager& undo) : m_undo(undo) { m_undo.addChangeListener(this); }
    ~EditMark() override { m_undo.removeChangeListener(this); }

    bool isDirty() const { return m_dirty; }

    // 画面に出す名前。変更ありなら頭に「*」を付ける。
    // まだ保存していないと名前は空なので、代わりの文字を出す (「*」だけにならないように)
    juce::String titled(const juce::String& name) const
    {
        const auto shown = name.isEmpty() ? I18n::pick(u8"[名称未設定]", u8"[Untitled]") : name;

        return m_dirty ? "*" + shown : shown;
    }

    // 書き出した。メッセージスレッドから呼ぶ
    void markSaved(juce::AudioProcessorValueTreeState& apvts)
    {
        // 直前に触った値は、まだ履歴に載っていないことがある。載せ切ってから印を外さないと、
        // 書き出したあとで「変更あり」に戻ってしまう
        apvts.copyState();
        m_undo.dispatchPendingMessages();

        setDirty(false);
    }

    // 履歴が動くたびに進む数。前に見たときから動いたかを見るのに使う
    int revision()
    {
        m_undo.dispatchPendingMessages();

        return m_revision;
    }

private:
    juce::UndoManager& m_undo;
    bool m_dirty = false;
    int m_revision = 0;

    void changeListenerCallback(juce::ChangeBroadcaster*) override
    {
        ++m_revision;

        setDirty(m_undo.canUndo());
    }

    void setDirty(bool dirty)
    {
        if (std::exchange(m_dirty, dirty) != dirty) sendChangeMessage();
    }
};
