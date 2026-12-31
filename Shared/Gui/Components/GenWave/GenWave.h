#pragma once

#include <memory>
#include <vector>

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiParamTouch.h"
#include "Shared/Gui/Components/StageWave/StageWave.h"
#include "Shared/Gui/Components/Wave3D/Wave3D.h"

// ============================================================================
// 生成中の波形の窓を開くボタン (4.4.0)
// ============================================================================
// リアルタイムのオシロスコープの下に置く。4.3.0 まではここに生成波形を
// 描いていたが、4.4.0 で段ごとの波形を見せる別の窓 (GuiStageWave) へ移した。
// ここに残るのは、その窓を開くボタンと、すべて閉じるボタン (4.5.0) だけ。
//
// 窓はこの部品が持つ。エディタを閉じる・作り直すときは窓も一緒に閉じる。
//
// 4.5.0 から、その下に 3D 波形表示 (GuiWave3D) の窓を開け閉めするボタンも置く。
//
// 窓の自動生成 (4.4.1) のために、エディタが開いているあいだパラメータを触った履歴を取る
// (ParamTouchWatch)。履歴はプロセッサ (paramTouches) に残るので、生成過程プレビューの窓を
// 閉じていても溜まる。ただし見張るのはこの部品 (エディタ) があるあいだだけで、エディタを
// 閉じているあいだの変更 (オートメーションなど) は数えない。
class GuiGenWave : public juce::Component
{
public:
    static constexpr int labelHeight = 30;
    static constexpr int buttonHeight = 26;
    static constexpr int gap = 6;

    // 見出しの上の横の区切り線 (4.4.1)。太さと、上下に空ける余裕
    static constexpr int separatorHeight = 2;
    static constexpr int separatorPad = 3;
    static constexpr int separatorGap = separatorPad * 2 + separatorHeight;

    // 置き場に要る高さ。エディタ側はこれを見て区画を取る。
    static constexpr int totalHeight = separatorGap + labelHeight + (gap + buttonHeight) * 3;

    explicit GuiGenWave(const GuiContext& context);
    ~GuiGenWave() override;

    // ボタンの写し (3DV・過程) も parent (エディタ) へ置く
    void setup(juce::Component& parent);

    // MIDI ランプの右に置く写しのボタン (4.5.0)。ランプの右端・上端・高さを渡す。
    // 左から「3DV」「過程」「全閉」の順に、ランプから shortcutGap 空けて並べる
    void layoutShortcuts(int lampRight, int y, int height);

    // 写しを出すか。ランプと同じく、音源のタブを開いているときだけ出す
    // (ADV・PRESET・SETTINGS・COLORS・ABOUT では隠す)
    void setShortcutsVisible(bool visible);

    static constexpr int shortcutGap = 4;
    static constexpr int shortcutWidth = 40;

    // 2 つめからの窓を、前の窓からずらす量 (4.5.0)
    static constexpr int windowStep = 32;

    // 左上の位置と幅を渡す。高さは totalHeight で決まっている。
    void layout(int x, int y, int width);

    void resized() override;
    void paint(juce::Graphics& g) override;

    // ショートカットキー (Ctrl+M) から。窓を開いて作る
    void requestGenerate();

    // true なら窓が無いときだけ 1 つ開く (あれば前へ出す)。false ならすべて閉じる
    void setWindowOpen(bool open);
    bool isWindowOpen() const { return !m_windows.empty(); }

    // もう 1 つ開く (4.5.0)。描き方を窓ごとに選べるので、音量と周波数を並べて見られる
    void openAnotherWindow();
    int windowCount() const { return (int)m_windows.size(); }

    // 窓のタイトル。無ければ空
    juce::String windowTitle(int index) const { return juce::isPositiveAndBelow(index, windowCount()) ? m_windows[(size_t)index]->getName() : juce::String(); }

    GuiStageWave* stageWave(int index = 0) { return juce::isPositiveAndBelow(index, windowCount()) ? &m_windows[(size_t)index]->content() : nullptr; }

    // 3D 波形表示 (4.5.0) の窓を開け閉めする
    void setWave3DOpen(bool open);
    bool isWave3DOpen() const { return m_wave3d != nullptr; }

    GuiWave3D* wave3D() { return m_wave3d != nullptr ? &m_wave3d->content() : nullptr; }

private:
    GuiContext ctx;

    juce::Label title;
    juce::TextButton openBtn;
    juce::TextButton closeAllBtn;
    juce::TextButton wave3dBtn;

    // MIDI ランプの右に置く写し (4.5.0)。押すと上の 2 つと同じく窓を開け閉めする
    juce::TextButton wave3dShortBtn;
    juce::TextButton stageShortBtn;
    juce::TextButton closeAllShortBtn;

    // 開いた順。設定 (打鍵の並び・加工の入れ切りなど) は全部の窓で揃える
    std::vector<std::unique_ptr<GuiStageWaveWindow>> m_windows;

    void closeWindow(const GuiStageWaveWindow* window);
    std::unique_ptr<GuiWave3DWindow> m_wave3d;

    // パラメータを触った履歴を取る (エディタが開いているあいだ)
    ParamTouchWatch m_touchWatch;

    void updateButton();
};
