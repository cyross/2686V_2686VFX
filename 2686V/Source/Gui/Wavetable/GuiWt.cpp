#include <vector>

#include "Shared/Core/Editor/EditorGuiValues.h"
#include "./GuiWt.h"

#include "Shared/Core/Gui/GuiRefresh.h"

#include "Shared/Core/Io/ParamFile.h"

namespace
{
	// 自分で描いた波形を表す選択肢の番号
	constexpr int customWaveIndex = 8;

	// ファイルの中身を見分ける印
	const Io::ParamFormat wtFormat{ "wt", 1 };
	const Io::ParamFormat qualityFormat{ "quality", 1 };
}

#include "../../Core/Processor/PluginProcessor.h"
#include "../../Core/Editor/PluginEditor.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Processor/ProcessorValues.h"
#include "Shared/Processor/Wavetable/ProcessorWtKeys.h"
#include "Shared/Processor/Wavetable/ProcessorWtValues.h"
#include "Shared/Core/Const/ConstFileValues.h"
#include "Shared/Core/Const/ConstGlobal.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Gui/Const/GuiWtValues.h"
#include "Shared/Gui/Const/GuiWtText.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "./GuiWtHelpers.h"
#include "../../Core/Gui/GuiPluginContext.h"

static std::vector<SelectItem> wtWsItems = {
    {.name = "0: Sine",          .value = 1 },
    {.name = "1: Triangle",      .value = 2 },
    {.name = "2: Saw Up",        .value = 3 },
    {.name = "3: Saw Down",      .value = 4 },
    {.name = "4: Square (50%)",  .value = 5 },
    {.name = "5: Pulse (25%)",   .value = 6 },
    {.name = "6: Pulse (12.5%)", .value = 7 },
    {.name = "7: Digital Noise", .value = 8 },
    {.name = "8: Custom(Draw)",  .value = 9 },
};

static std::vector<SelectItem> wtTsItems = {
    {.name = "0:  32 Samples",  .value = 1 },
    {.name = "1:  64 Samples",  .value = 2 },
    {.name = "2: 128 Samples",  .value = 3 },
    {.name = "3: 256 Samples",  .value = 4 },
};

// 言語で名前が変わるので、静的な置き場には持たない。プログラムが
// 始まる前に作ると、言語が決まる前の文字列で固まってしまう。
static std::vector<SelectItem> wtStepsItems()
{
    return {
        {.name = I18n::pick(u8"段階なし", u8"No steps"),   .value =  1 },
        {.name = I18n::pick(u8" 16段階(  7 /   8)", u8" 16 steps (  7 /   8)"),  .value =  2 },
        {.name = I18n::pick(u8" 32段階( 15 /  16)", u8" 32 steps ( 15 /  16)"),  .value =  3 },
        {.name = I18n::pick(u8" 64段階( 31 /  32)", u8" 64 steps ( 31 /  32)"),  .value =  4 },
        {.name = I18n::pick(u8"128段階( 63 /  64)", u8"128 steps ( 63 /  64)"), .value =  5 },
        {.name = I18n::pick(u8"256段階(127 / 128)", u8"256 steps (127 / 128)"), .value =  6 },
        {.name = I18n::pick(u8" 16段階(  8 /   7)", u8" 16 steps (  8 /   7)"),  .value =  7 },
        {.name = I18n::pick(u8" 32段階( 16 /  15)", u8" 32 steps ( 16 /  15)"),  .value =  8 },
        {.name = I18n::pick(u8" 64段階( 32 /  31)", u8" 64 steps ( 32 /  31)"),  .value =  9 },
        {.name = I18n::pick(u8"128段階( 64 /  63)", u8"128 steps ( 64 /  63)"), .value = 10 },
        {.name = I18n::pick(u8"256段階(128 / 127)", u8"256 steps (128 / 127)"), .value = 11 },
    };
}

// MODULATION の変調波形。実機 FDS は 32 段の階段状。
static std::vector<SelectItem> lfoPmShapeItems = {
    {.name = "0: Sine",                .value = 1 },
    {.name = "1: Saw Up",              .value = 2 },
    {.name = "2: Saw Down",            .value = 3 },
    {.name = "3: Square",              .value = 4 },
    {.name = "4: Triangle",            .value = 5 },
    {.name = "5: Sample & Hold",       .value = 6 },
    {.name = "6: Saw Down & One Shot", .value = 7 },
    {.name = "7: Triangle & One Shot", .value = 8 },
};

static std::vector<SelectItem> lfoAmShapeItems = {
    {.name = "0: Sine",                .value = 1 },
    {.name = "1: Saw Up",              .value = 2 },
    {.name = "2: Saw Down",            .value = 3 },
    {.name = "3: Square",              .value = 4 },
    {.name = "4: Triangle",            .value = 5 },
    {.name = "5: Sample & Hold",       .value = 6 },
    {.name = "6: Saw Down & One Shot", .value = 7 },
    {.name = "7: Triangle & One Shot", .value = 8 },
};

template <size_t tableSize>
WaveformContainer<tableSize>::WaveformContainer(const GuiContext& context) : ParamBarEditorBase(context)
{
    setFocusContainerType(FocusContainerType::keyboardFocusContainer);
}

template <size_t tableSize>
void WaveformContainer<tableSize>::setup(const Config& c)
{
    c.parent.addAndMakeVisible(this);

    attachParams(c.idPrefix, (int)tableSize);
}

template <size_t tableSize>
void WaveformContainer<tableSize>::applySmoothing()
{
    if (!isEnabledState || m_params.empty()) return;

    std::vector<float> temp(tableSize);

    // 1. 加重移動平均の計算
    for (size_t i = 0; i < tableSize; ++i)
    {
        size_t prev = (i == 0) ? tableSize - 1 : i - 1;
        size_t next = (i == tableSize - 1) ? 0 : i + 1;

        // APVTSは 0.0~1.0 の正規化値を持つため、本来の -1.0~1.0 の範囲に戻して計算する
        float valPrev = m_params[prev] ? m_params[prev]->convertFrom0to1(m_params[prev]->getValue()) : 0.0f;
        float valCurr = m_params[i] ? m_params[i]->convertFrom0to1(m_params[i]->getValue()) : 0.0f;
        float valNext = m_params[next] ? m_params[next]->convertFrom0to1(m_params[next]->getValue()) : 0.0f;

        temp[i] = (valPrev * 0.25f) + (valCurr * 0.5f) + (valNext * 0.25f);
    }

    // 2. ホスト(DAW)に通知を送りながらパラメータを更新
    for (size_t i = 0; i < tableSize; ++i)
    {
        if (m_params[i]) m_params[i]->setValueNotifyingHost(m_params[i]->convertTo0to1(temp[i]));
    }
    repaint();
}

template <size_t tableSize>
void WaveformContainer<tableSize>::setAllValues(float val)
{
    if (!isEnabledState || m_params.empty()) return;
    for (size_t i = 0; i < tableSize; ++i) {
        if (m_params[i]) m_params[i]->setValueNotifyingHost(m_params[i]->convertTo0to1(val));
    }
    repaint();
}

// =======================================================
// 外部から配列で値を一括セットする
// =======================================================
template <size_t tableSize>
void WaveformContainer<tableSize>::setValues(const std::vector<float>& values)
{
    if (m_params.empty()) return;
    for (size_t i = 0; i < tableSize && i < values.size(); ++i) {
        if (m_params[i]) m_params[i]->setValueNotifyingHost(m_params[i]->convertTo0to1(values[i]));
    }
    repaint();
}

// =======================================================
// 現在の値を配列として取得する
// =======================================================
template <size_t tableSize>
std::vector<float> WaveformContainer<tableSize>::getValues()
{
    std::vector<float> vals(tableSize, 0.0f);
    if (m_params.empty()) return vals;
    for (size_t i = 0; i < tableSize; ++i) {
        if (m_params[i]) vals[i] = m_params[i]->convertFrom0to1(m_params[i]->getValue());
    }
    return vals;
}

// =======================================================
// カスタム描画 (子コンポーネントを使わず一気に描く)
// =======================================================
template <size_t tableSize>
void WaveformContainer<tableSize>::paint(juce::Graphics& g)
{
    // 1. 背景の描画
    g.fillAll(isEnabledState ? GuiColor::WtCustom::Bg.get() : GuiColor::WtCustom::BgDisabled.get());

    if (!isEnabledState || m_params.empty()) return;

    float stepWidth = (float)getWidth() / tableSize;
    float halfHeight = getHeight() * 0.5f;

    // 2. 波形を一気に描画
    for (size_t i = 0; i < tableSize; ++i)
    {
        float x = i * stepWidth;

        // ホバーされている列の背景を黒にする
        if (i == hoveredIndex) {
            g.setColour(GuiColor::WtCustom::HoverColumn);
            g.fillRect(x, 0.0f, stepWidth, (float)getHeight());
        }

        // パラメータから現在の値 (-1.0 ~ 1.0) を取得
        float val = m_params[i] ? m_params[i]->convertFrom0to1(m_params[i]->getValue()) : 0.0f;

        // ホバーされている列の波形を赤色、それ以外は通常色
        g.setColour((i == hoveredIndex) ? GuiColor::WtCustom::HoverWave.get() : GuiColor::WaveformContainer::Thumb);

        float drawY = halfHeight - (val * halfHeight);
        float drawH = halfHeight - drawY;

        if (drawH < 0) {
            drawY += drawH;
            drawH = -drawH;
        }

        // バーが潰れないように、幅が十分ある場合は1pxの隙間を空ける
        float drawW = (stepWidth > 2.0f) ? stepWidth - 1.0f : stepWidth;
        g.fillRect(x, drawY, drawW, drawH);

        g.setColour((i == hoveredIndex) ? GuiColor::WtCustom::HoverBar.get() : GuiColor::WtCustom::Bar.get());

        g.fillRect(x, halfHeight, drawW, 1.0f);
    }
}

template <size_t tableSize>
void WaveformContainer<tableSize>::updateSliderValue(const juce::MouseEvent& e)
{
    if (!isEnabledState || m_params.empty()) return;

    float stepWidth = (float)getWidth() / tableSize;
    int index = (int)(e.position.x / stepWidth);
    index = std::clamp(index, 0, (int)tableSize - 1);

    float halfHeight = getHeight() * 0.5f;
    float val = 1.0f - (e.position.y / halfHeight);
    val = std::clamp(val, -1.0f, 1.0f);

    // 段階スナップ(+)が有効な場合
    if (steps > 0)
    {
        int maxIndex = steps - 1;        // 例: 16段階なら 15
        int zeroIndex = steps / 2 - 1;   // 例: 16段階なら 8 (8段階目)

        int step = 0;
        // 1. マウス位置(val)から現在のステップ(段階)を算出
        if (val < 0.0f) {
            step = (int)std::round(val * zeroIndex + zeroIndex);
        }
        else {
            step = (int)std::round(val * (maxIndex - zeroIndex) + zeroIndex);
        }
        step = std::clamp(step, 0, maxIndex);

        // 2. ステップから正確な値(-1.0 〜 1.0)を再計算
        if (step < zeroIndex) {
            val = (float)(step - zeroIndex) / (float)zeroIndex;
        }
        else if (step > zeroIndex) {
            val = (float)(step - zeroIndex) / (float)(maxIndex - zeroIndex);
        }
        else {
            val = 0.0f; // 完全に0.0に固定
        }
    }
    // 段階スナップ(-)が有効な場合
    else if (steps < 0)
    {
        steps = -steps;

        int maxIndex = steps - 1;        // 例: 16段階なら 15
        int zeroIndex = steps / 2 - 1;   // 例: 16段階なら 8 (8段階目)

        int step = 0;
        // 1. マウス位置(val)から現在のステップ(段階)を算出
        if (val < 0.0f) {
            step = (int)std::round(val * (maxIndex - zeroIndex) + zeroIndex);
        }
        else {
            step = (int)std::round(val * zeroIndex + zeroIndex);
        }
        step = std::clamp(step, 0, maxIndex);

        // 2. ステップから正確な値(-1.0 〜 1.0)を再計算
        if (step < zeroIndex) {
            val = (float)(step - zeroIndex) / (float)zeroIndex;
        }
        else if (step > zeroIndex) {
            val = (float)(step - zeroIndex) / (float)(maxIndex - zeroIndex);
        }
        else {
            val = 0.0f; // 完全に0.0に固定
        }
    }
    else
    {
        // 修飾キーによる高精度ドラッグ操作
        bool isAlt = e.mods.isAltDown();
        bool isShift = e.mods.isShiftDown();
        bool isCtrl = e.mods.isCtrlDown() || e.mods.isCommandDown();

        if (isAlt) {
            val = std::round(val / 0.1f) * 0.1f;
        }
        else if (isShift) {
            val = std::round(val / 0.01f) * 0.01f;
        }
        else if (isCtrl) {
            val = std::round(val / 0.05f) * 0.05f;
        }
    }

    if (m_params[index] != nullptr) {
        m_params[index]->setValueNotifyingHost(m_params[index]->convertTo0to1(val));
    }

    repaint();
}

template <size_t tableSize>
void WaveformContainer<tableSize>::updateHoverState(const juce::MouseEvent& e)
{
    if (!isEnabledState) return;

    float stepWidth = (float)getWidth() / tableSize;
    int index = (int)(e.position.x / stepWidth);
    index = std::clamp(index, 0, (int)tableSize - 1);

    if (hoveredIndex != index) {
        hoveredIndex = index;
    }

    lastMousePos = e.position.toInt();
    lastModifiers = e.mods; // ShiftやCtrlの押下状態を記録

    repaint();
}

template <size_t tableSize>
void WaveformContainer<tableSize>::paintOverChildren(juce::Graphics& g)
{
    if (hoveredIndex >= 0 && hoveredIndex < tableSize && isEnabledState && !m_params.empty())
    {
        float halfHeight = getHeight() * 0.5f;
        float potentialVal = 1.0f - ((float)lastMousePos.y / halfHeight);
        potentialVal = std::clamp(potentialVal, -1.0f, 1.0f);

        juce::String text;

        if (steps > 0)
        {
            int maxIndex = steps - 1;
            int zeroIndex = steps / 2 - 1;

            int stepValue = 0;

            // 1. プレビュー用ステップの算出
            if (potentialVal < 0.0f) {
                stepValue = (int)std::round(potentialVal * zeroIndex + zeroIndex);
            }
            else {
                stepValue = (int)std::round(potentialVal * (maxIndex - zeroIndex) + zeroIndex);
            }
            stepValue = std::clamp(stepValue, 0, maxIndex);

            // 2. ツールチップ表示用に正確な位置へスナップ
            if (stepValue < zeroIndex) {
                potentialVal = (float)(stepValue - zeroIndex) / (float)zeroIndex;
            }
            else if (stepValue > zeroIndex) {
                potentialVal = (float)(stepValue - zeroIndex) / (float)(maxIndex - zeroIndex);
            }
            else {
                potentialVal = 0.0f;
            }

            // [index] step/steps (value) でテキストを作成
            text = "[" + juce::String(hoveredIndex) + "] " + juce::String(stepValue + 1) + "/" + juce::String(steps) + "(" + juce::String(potentialVal, 3) + ")";
        }
        else if (steps < 0)
        {
            steps = -steps;

            int maxIndex = steps - 1;
            int zeroIndex = steps / 2 - 1;

            int stepValue = 0;

            // 1. プレビュー用ステップの算出
            if (potentialVal < 0.0f) {
                stepValue = (int)std::round(potentialVal * (maxIndex - zeroIndex) + zeroIndex);
            }
            else {
                stepValue = (int)std::round(potentialVal * zeroIndex + zeroIndex);
            }
            stepValue = std::clamp(stepValue, 0, maxIndex);

            // 2. ツールチップ表示用に正確な位置へスナップ
            if (stepValue < zeroIndex) {
                potentialVal = (float)(stepValue - zeroIndex) / (float)zeroIndex;
            }
            else if (stepValue > zeroIndex) {
                potentialVal = (float)(stepValue - zeroIndex) / (float)(maxIndex - zeroIndex);
            }
            else {
                potentialVal = 0.0f;
            }

            // [index] step/steps (value) でテキストを作成
            text = "[" + juce::String(hoveredIndex) + "] " + juce::String(stepValue + 1) + "/" + juce::String(steps) + "(" + juce::String(potentialVal, 3) + ")";
        }
        else
        {
            // 修飾キーが押されている場合は、そのスナップ値もプレビューに反映させる
            bool isAlt = lastModifiers.isAltDown();
            bool isShift = lastModifiers.isShiftDown();
            bool isCtrl = lastModifiers.isCtrlDown() || lastModifiers.isCommandDown();

            if (isAlt) {
                potentialVal = std::round(potentialVal / 0.1f) * 0.1f;
            }
            else if (isShift) {
                potentialVal = std::round(potentialVal / 0.01f) * 0.01f;
            }
            else if (isCtrl) {
                potentialVal = std::round(potentialVal / 0.05f) * 0.05f;
            }

            // [index] value でテキストを作成
            text = "[" + juce::String(hoveredIndex) + "] " + juce::String(potentialVal, 3);
        }

        paintHoverText(g, text);
    }
}

template class WaveformContainer<32>;
template class WaveformContainer<64>;
template class WaveformContainer<128>;
template class WaveformContainer<256>;

void GuiWt::setup()
{
    auto applySteps = [this] {
        int stepsIndex = stepsSelector.getSelectedId() - 1;
        int steps = 0;

        switch (stepsIndex)
        {
        case 1:
            steps = 16;
            break;
        case 2:
            steps = 32;
            break;
        case 3:
            steps = 64;
            break;
        case 4:
            steps = 128;
            break;
        case 5:
            steps = 256;
            break;
        case 6:
            steps = -16;
            break;
        case 7:
            steps = -32;
            break;
        case 8:
            steps = -64;
            break;
        case 9:
            steps = -128;
            break;
        case 10:
            steps = -256;
            break;
        }

        customSliders32.steps = steps;
        customSliders64.steps = steps;
        customSliders128.steps = steps;
        customSliders256.steps = steps;
        };
    const juce::String code = WtPrKey::prefix;
    int tabOrder = 1;

    p_curveCore = pluginOf(ctx).getCurveCore();

    mainGroup.setup(*this, WtGuiText::Group::mainGroup);

    presetName.setupComponent(*this, tabOrder, pluginOf(ctx).presetName, code);

    optionalCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = WtGuiText::Category::optional, .enableChangeDetailVisible = true });

    speedSlider.setup(GuiSlider::Config{ .parent = mainGroup.contentCanvas, .id = code + CPK::speed, .title = "SPEED", .isReset = true });
    speedSlider.setWantsKeyboardFocus(true);
    speedSlider.setExplicitFocusOrder(++tabOrder);

    // ホールドと部分再生。止まったときの値は音量の倍率。
    waveHold.setupComponent(mainGroup.contentCanvas, code, tabOrder, WaveHoldUnit::Level);

    optSpeedSeparator.setupComponent(mainGroup.contentCanvas);

    formCat.setupHwCategory({ .parent = mainGroup.contentCanvas, .title = WtGuiText::Category::form, .detailVisible = true, .enableChangeDetailVisible = true });

    qualityComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    fixComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, "-> 440", 440);

    ssgHwEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    ssgHwPEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    unisonComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    levelComponent.setupComponent(mainGroup.contentCanvas, tabOrder, code);

    // Waveform
    waveSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Wt::wave, .title = WtGuiText::Wt::form, .items = wtWsItems, .isReset = true, .isResized = true });
    waveSelector.setWantsKeyboardFocus(true);
    waveSelector.setExplicitFocusOrder(++tabOrder);
    waveSelector.onChange = [this] {
        editorOf(ctx).resized();
        };

    formSeparator.setupComponent(mainGroup.contentCanvas);

    // Custom Wave Size
    sizeSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Wt::sampleSize, .title = WtGuiText::Wt::size, .items = wtTsItems, .isReset = true, .isResized = true });
    sizeSelector.setWantsKeyboardFocus(true);
    sizeSelector.setExplicitFocusOrder(++tabOrder);

    // Steps
    stepsSelector.setup({ .parent = mainGroup.contentCanvas, .id = code + CPK::Wt::steps, .title = WtGuiText::Wt::steps, .items = wtStepsItems(), .isReset = true, .isResized = true });
    stepsSelector.setWantsKeyboardFocus(true);
    stepsSelector.setExplicitFocusOrder(++tabOrder);
    stepsSelector.onChange = [this] {
        auto applySteps = [this] {
            int stepsIndex = stepsSelector.getSelectedId() - 1;
            int steps = 0;

            switch (stepsIndex)
            {
            case 1:
                steps = 16;
                break;
            case 2:
                steps = 32;
                break;
            case 3:
                steps = 64;
                break;
            case 4:
                steps = 128;
                break;
            case 5:
                steps = 256;
                break;
            case 6:
                steps = -16;
                break;
            case 7:
                steps = -32;
                break;
            case 8:
                steps = -64;
                break;
            case 9:
                steps = -128;
                break;
            case 10:
                steps = -256;
                break;
            }

            customSliders32.steps = steps;
            customSliders64.steps = steps;
            customSliders128.steps = steps;
            customSliders256.steps = steps;
            };

        applySteps();

        editorOf(ctx).resized();
        };

    // 波形メモリのチャンネル自身の機能なのでハード扱いにする
    modComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, GuiColor::Category::HwBg);
    ampModComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    ampEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    pitchEnvComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::pitchAdsr + CPK::bypass, WtGuiText::PitchAdsr::bypass);


    ssgSwEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwEnv256 + CPK::bypass, WtGuiText::SsgSwEnv256::bypass);

    ssgSwPEnv256Component.setupComponent(mainGroup.contentCanvas, code, tabOrder, CPK::ssgSwPEnv256 + CPK::bypass, WtGuiText::SsgSwPEnv256::bypass);

    mulDetuneComponent.setupComponent(mainGroup.contentCanvas, code, tabOrder);

    lfo.setupComponent(
        mainGroup.contentCanvas,
        code,
        tabOrder
    );

    // 大区分。音量と音程にかかわる区分を、それぞれまとめて畳めるようにする。
    // 最初は閉じておく。
    ampMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::ampEnv, .enableChangeDetailVisible = true });
    pitchMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::pitchEnv, .enableChangeDetailVisible = true });

    // [[TAP SEQUENCER]]
    tapMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::tapSeq, .enableChangeDetailVisible = true });
    tapAmpSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapAmpSeq.category().onImport = [this] { tapAmpSeq.importParams(); };
    tapAmpSeq.category().onExport = [this] { tapAmpSeq.exportParams(); };
    tapPitchSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapPitchSeq.category().onImport = [this] { tapPitchSeq.importParams(); };
    tapPitchSeq.category().onExport = [this] { tapPitchSeq.exportParams(); };
    tapParamSeq.setupComponent(mainGroup.contentCanvas, code, tabOrder);
    tapParamSeq.category().onImport = [this] { tapParamSeq.importParams(); };
    tapParamSeq.category().onExport = [this] { tapParamSeq.exportParams(); };

    // [[PARAM ENV]] の大区分。チャンネルの PARAM ENV[256] (4.3.0)
    paramEnvMajorCat.setupMajorCategory({ .parent = mainGroup.contentCanvas, .title = CoreGuiText::MajorCategory::paramEnv, .enableChangeDetailVisible = true });
    paramEnv.setupComponent(mainGroup.contentCanvas, code, tabOrder, ParamEnv::keys().enable, "Enable", true);
    paramEnv.category().onImport = [this] { paramEnv.importParams(); };
    paramEnv.category().onExport = [this] { paramEnv.exportParams(); };

    utilityCat.setupOtherCategory({ .parent = mainGroup.contentCanvas, .title = WtGuiText::Category::util, .enableChangeDetailVisible = true });
    chIeToggle.setupComponent(mainGroup.contentCanvas, "CH IM/EX", tabOrder);

    // 音声・波形ファイルの場所をどこからの相対で書くか (環境設定)
    pathRoot.setupComponent(mainGroup.contentCanvas, tabOrder);

    broadcastLevelButton.setup({ .parent = mainGroup.contentCanvas, .title = WtGuiText::Utility::bcLevel, .textColor = GuiColor::Edit::ButtonText, .bgColor = GuiColor::Edit::MovedButtonBg });
    broadcastLevelButton.setWantsKeyboardFocus(true);
    broadcastLevelButton.setExplicitFocusOrder(++tabOrder);
    broadcastLevelButton.onClick = [this] {
        float level = levelComponent.getLevel();

        editorOf(ctx).breadcastLevel(level);
        };


    customWaveImportBtn.setup({ .parent = mainGroup.contentCanvas, .title = WtGuiText::Wt::fileImport, .bgColor = GuiColor::WaveFile::ImportBg, .isReset = false, .isResized = false });
    customWaveImportBtn.setWantsKeyboardFocus(true);
    customWaveImportBtn.setExplicitFocusOrder(++tabOrder);
    customWaveImportBtn.onClick = [this] { importWavetable(); };

    customWaveExportBtn.setup({ .parent = mainGroup.contentCanvas, .title = WtGuiText::Wt::fileExport, .bgColor = GuiColor::WaveFile::ExportBg, .isReset = false, .isResized = false });
    customWaveExportBtn.setWantsKeyboardFocus(true);
    customWaveExportBtn.setExplicitFocusOrder(++tabOrder);
    customWaveExportBtn.onClick = [this] { exportWavetable(); };

    uSep002.setupComponent(mainGroup.contentCanvas);

    ieLfo.setupComponentFor(mainGroup.contentCanvas, tabOrder, "LFO", lfo);

    ieDetune.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Detune", mulDetuneComponent);

    ieAmpEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Env", ampEnvComponent);

    iePitchEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Pitch Env", pitchEnvComponent);

    ieSsgHwEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW Env", ssgHwEnv);
    ieSsgHwPEnv.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG HW PEnv", ssgHwPEnv);
    ieWtMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Modulation", modComponent);
    ieWtAmpMod.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Amp Mod", ampModComponent);


    ieSsgSwEnv256.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW E256", ssgSwEnv256Component);

    ieSsgSwPEnv256.setupComponentFor(mainGroup.contentCanvas, tabOrder, "SSG SW P256", ssgSwPEnv256Component);

    ieUnison.setupComponentFor(mainGroup.contentCanvas, tabOrder, "Unison", unisonComponent);

    ieQuality.setupComponent(mainGroup.contentCanvas, tabOrder, "Quality");
    ieQuality.onClickImport = [this] { importQualityParam(); };
    ieQuality.onClickExport = [this] { exportQualityParam(); };

    ieChParam.setupComponent(mainGroup.contentCanvas, tabOrder, "CH Params");
    ieChParam.onClickImport = [this] { importChParam(); };
    ieChParam.onClickExport = [this] { exportChParam(); };

    // 区分の見出しの右クリックの IMPORT / EXPORT を、UTILITY の [IM] / [EX] とつなぐ。
    // 部品ごと渡したもの (setupComponentFor) は、そこでつないである。
    ieQuality.bindCategory(qualityComponent.category());

    midiComponent.setupComponent(mainGroup.contentCanvas, tabOrder);

    // EDIT。Level -> All Ch などは UTILITY からここへ移した
    editComponent.setupComponent({
        .parent = mainGroup.contentCanvas,
        .code = code,
        .setMovedVisible = [this](bool visible) {
            broadcastLevelButton.setVisible(visible);
            },
        .layoutMoved = [this](juce::Rectangle<int>& r) {
            layoutMain({ .mainRect = r, .component = &broadcastLevelButton });
            },
        }, tabOrder);

    // Custom Wave Group
	customWaveGroup.setup(*this, WtGuiText::Group::wtCustom);

    addAndMakeVisible(waveLabel);
    waveLabel.setup(NameLabel::waveMemory(code), I18n::pick(u8"波形メモリラベル", u8"Waveform label"), tabOrder);

    // Custom Wave Sliders
	customSliders32.setup({ .parent = *this, .idPrefix = code + CPK::custom32 });
    customSliders64.setup({ .parent = *this, .idPrefix = code + CPK::custom64 });
    customSliders128.setup({ .parent = *this, .idPrefix = code + CPK::custom128 });
    customSliders256.setup({ .parent = *this, .idPrefix = code + CPK::custom256 });

	customWaveResetTo0Btn.setup({ .parent = *this, .title = WtGuiText::Wt::Custom::to0, .font = labelFont, .bgColor = GuiColor::WaveformContainer::ResetBtn::To0, .isReset = false, .isResized = false });
    customWaveResetTo0Btn.setWantsKeyboardFocus(true);
    customWaveResetTo0Btn.setExplicitFocusOrder(++tabOrder);
    customWaveResetTo0Btn.onClick = [this] {
        customSliders32.setAllValues(0.0f);
        customSliders64.setAllValues(0.0f);
        customSliders128.setAllValues(0.0f);
        customSliders256.setAllValues(0.0f);
        editorOf(ctx).resized();
    };

    customWaveResetTo1Btn.setup({ .parent = *this, .title = WtGuiText::Wt::Custom::to1, .font = labelFont, .bgColor = GuiColor::WaveformContainer::ResetBtn::To1, .isReset = false, .isResized = false });
    customWaveResetTo1Btn.setWantsKeyboardFocus(true);
    customWaveResetTo1Btn.setExplicitFocusOrder(++tabOrder);
    customWaveResetTo1Btn.onClick = [this] {
        customSliders32.setAllValues(1.0f);
        customSliders64.setAllValues(1.0f);
        customSliders128.setAllValues(1.0f);
        customSliders256.setAllValues(1.0f);
        editorOf(ctx).resized();
        };

    customWaveResetToM1Btn.setup({ .parent = *this, .title = WtGuiText::Wt::Custom::toM1, .font = labelFont, .bgColor = GuiColor::WaveformContainer::ResetBtn::ToM1, .isReset = false, .isResized = false });
    customWaveResetToM1Btn.setWantsKeyboardFocus(true);
    customWaveResetToM1Btn.setExplicitFocusOrder(++tabOrder);
    customWaveResetToM1Btn.onClick = [this] {
        customSliders32.setAllValues(-1.0f);
        customSliders64.setAllValues(-1.0f);
        customSliders128.setAllValues(-1.0f);
        customSliders256.setAllValues(-1.0f);
        resized();
        };

    customWaveSmoothBtn.setup({ .parent = *this, .title = WtGuiText::Wt::Custom::smooth, .font = labelFont, .bgColor = GuiColor::WtCustom::SmoothBg, .isReset = false, .isResized = false });
    customWaveSmoothBtn.setWantsKeyboardFocus(true);
    customWaveSmoothBtn.setExplicitFocusOrder(++tabOrder);
    customWaveSmoothBtn.onClick = [this] {
        // 現在選択されている波形サイズに応じてスムージングを実行
        int sizeId = sizeSelector.getSelectedId();
        if (sizeId == 1) customSliders32.applySmoothing();
        else if (sizeId == 2) customSliders64.applySmoothing();
        else if (sizeId == 3) customSliders128.applySmoothing();
        else if (sizeId == 4) customSliders256.applySmoothing();
        };

    applySteps();

    setupGraph();
    updateGraph();

    // 区分のラベル (4.5.0)。読み込み・書き出しのつなぎが済んでから付ける
    CategoryLabel::attachAll(ctx, *this, &mainGroup, code + "_");
}

void GuiWt::layout(juce::Rectangle<int> content)
{
    auto pageArea = content.withZeroOrigin();

    // タブの下辺とグループの見出しが詰まって見えるので、少しだけ離す。
    // ここで取るのは、上の withZeroOrigin() が渡された位置を捨てるため。
    pageArea.removeFromTop(EditorGuiValue::Group::gapFromTabBar);

    auto mainArea = pageArea.removeFromLeft(WtGuiValue::MainGroup::width);
    mainArea.removeFromBottom(40);
    mainGroup.setBounds(mainArea);
    auto mmRect = mainArea.reduced(WtGuiValue::Group::Padding::width, WtGuiValue::Group::Padding::height);
    mmRect.removeFromTop(WtGuiValue::Group::TitlePaddingTop);

    presetName.layoutComponent(mmRect);

    // グラフ用の区画を確保
    layoutGraph(mmRect);
    updateGraph();

    // 固定ヘッダーを配置して残った「mmRect」を、Viewportの領域としてセットする
    // (mainArea の左上座標を引いて、グループ内での相対座標に変換しています)
    mainGroup.setViewportCustomBounds(mmRect.translated(-mainArea.getX(), -mainArea.getY()));

    // キャンバスの中身のレイアウトは常に Y=0 からスタートさせる
    juce::Rectangle<int> mRect(0, 0, mainGroup.getContentWidth(), CoreGuiValue::Canvas::layoutHeight);

    levelComponent.layoutComponent(mRect);

    layoutFormCat(mRect);

    layoutOptionalCat(mRect);

    // [[AMP ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool ampOpen = layoutMajorCategory(ampMajorCat, mRect,
        pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)
        || pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256));

    ampEnvComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv));
    ampEnvComponent.layoutComponent(mRect);
    ampModComponent.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod));
    ampModComponent.layoutComponent(mRect);
    ssgHwEnv.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv));
    ssgHwEnv.layoutComponent(mRect);
    ssgSwEnv256Component.setCategoryVisible(ampOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256));
    ssgSwEnv256Component.layoutComponent(mRect);

    ampMajorCat.endMajor(mRect);

    // [[PITCH ENV]] の大区分。閉じているあいだは、中の区分を見出しごと出さない。
    const bool pitchOpen = layoutMajorCategory(pitchMajorCat, mRect, true);

    modComponent.setCategoryVisible(pitchOpen);
    modComponent.layoutComponent(mRect);
    pitchEnvComponent.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv));
    pitchEnvComponent.layoutComponent(mRect);
    ssgHwPEnv.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv));
    ssgHwPEnv.layoutComponent(mRect);
    ssgSwPEnv256Component.setCategoryVisible(pitchOpen && pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256));
    ssgSwPEnv256Component.layoutComponent(mRect);

    pitchMajorCat.endMajor(mRect);

    // [[PARAM ENV]] の大区分。チャンネルの PARAM ENV[256] (4.3.0)
    const bool paramEnvOpen = layoutMajorCategory(paramEnvMajorCat, mRect, pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv));

    paramEnv.setCategoryVisible(paramEnvOpen && pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv));
    paramEnv.layoutComponent(mRect);

    paramEnvMajorCat.endMajor(mRect);

    // [[TAP SEQUENCER]] の大区分。鍵を押すたびに段を進めて音量・音程を補正する
    const bool tapOpen = layoutMajorCategory(tapMajorCat, mRect, pluginOf(ctx).isSimpleShown(SimpleView::TapSeq) || pluginOf(ctx).isSimpleShown(SimpleView::TapParam));

    tapAmpSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapSeq));
    tapAmpSeq.layoutComponent(mRect);
    tapPitchSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapSeq));
    tapPitchSeq.layoutComponent(mRect);
    tapParamSeq.setCategoryVisible(tapOpen && pluginOf(ctx).isSimpleShown(SimpleView::TapParam));
    tapParamSeq.layoutComponent(mRect);

    tapMajorCat.endMajor(mRect);

    lfo.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Lfo));
    lfo.layoutComponent(mRect);

    mulDetuneComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::MulDet));
    mulDetuneComponent.layoutComponent(mRect);

    fixComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Fix));
    fixComponent.layoutComponent(mRect);

    unisonComponent.setCategoryVisible(pluginOf(ctx).isSimpleShown(SimpleView::Unison));
    unisonComponent.layoutComponent(mRect);

    layoutQualityCat(mRect);

    midiComponent.layoutComponent(mRect);

    editComponent.layoutComponent(mRect);

    layoutUtilityCat(mRect);

    int usedHeight = CoreGuiValue::Canvas::layoutHeight - mRect.getHeight();

    // 下部の余白を足して、キャンバスの最終的な高さをセット
    mainGroup.setContentHeight(usedHeight + 20);

    // 波形がカスタム以外の時は波形精度選択を Disabled に
    bool isCustomWave = (waveSelector.getSelectedId() == 9);

    sizeSelector.setEnabledWithLabel(isCustomWave);
    customSliders32.setEnabled(isCustomWave);
    customSliders64.setEnabled(isCustomWave);
    customSliders128.setEnabled(isCustomWave);
    customSliders256.setEnabled(isCustomWave);
    customWaveResetTo0Btn.setEnabled(isCustomWave);
    customWaveResetTo1Btn.setEnabled(isCustomWave);
    customWaveResetToM1Btn.setEnabled(isCustomWave);
    customWaveSmoothBtn.setEnabled(isCustomWave);

    // Custom Wave
    // Custom Mode Layout
    // 中央に32/64本のスライダーを配置
    // 波形選択が Custom 以外の時は Disabled 表示
    auto rightArea = pageArea.removeFromLeft(WtGuiValue::RightWidth);

    customWaveGroup.setBounds(rightArea);

    auto cwRect = customWaveGroup.getBounds().reduced(WtGuiValue::Group::Padding::width, WtGuiValue::Group::Padding::height);
    cwRect.removeFromTop(WtGuiValue::Group::TitlePaddingTop);

    waveLabel.place(cwRect, CoreGuiValue::LabelRow::gap);

    auto containerArea = cwRect.removeFromTop(WtGuiValue::Custom::Slider::Height);

    customSliders32.setBounds(containerArea);
    customSliders64.setBounds(containerArea);
    customSliders128.setBounds(containerArea);
    customSliders256.setBounds(containerArea);

    // Check if Custom Mode is selected (Index 8 -> ID 9 based on addItem?)
    int waveSize = 0;

    switch (sizeSelector.getSelectedId())
    {
    case 1:
        waveSize = 32;
        break;
    case 2:
        waveSize = 64;
        break;
    case 3:
        waveSize = 128;
        break;
    case 4:
        waveSize = 256;
        break;
    }

    customWaveGroup.setEnabled(isCustomWave);

    customSliders32.setVisible(false);
    customSliders32.setCustomEnabled(false);
    customSliders64.setVisible(false);
    customSliders64.setCustomEnabled(false);
    customSliders128.setVisible(false);
    customSliders128.setCustomEnabled(false);
    customSliders256.setVisible(false);
    customSliders256.setCustomEnabled(false);

    if (isCustomWave) {
        if (waveSize == 32) {
            customSliders32.setVisible(true);
            customSliders32.setCustomEnabled(true);
        }
        else if (waveSize == 64) {
            customSliders64.setVisible(true);
            customSliders64.setCustomEnabled(true);
        }
        else if (waveSize == 128) {
            customSliders128.setVisible(true);
            customSliders128.setCustomEnabled(true);
        }
        else {
            customSliders256.setVisible(true);
            customSliders256.setCustomEnabled(true);
        }
    }
    else {
        if (waveSize == 32) {
            customSliders32.setVisible(true);
        }
        else if (waveSize == 64) {
            customSliders64.setVisible(true);
        }
        else if (waveSize == 128) {
            customSliders128.setVisible(true);
        }
        else {
            customSliders256.setVisible(true);
        }
    }

    cwRect.removeFromTop(WtGuiValue::Custom::ResetBtn::Padding::Top);
    
    auto resetRect = cwRect.removeFromTop(WtGuiValue::Custom::ResetBtn::height);
    
    layoutRowWtWaveValueUpdate({
        .rect = resetRect,
        .resetTo0Btn = &customWaveResetTo0Btn,
        .resetTo1Btn = &customWaveResetTo1Btn,
        .resetToM1Btn = &customWaveResetToM1Btn,
        .rowHeight = WtGuiValue::Custom::ResetBtn::height,
        .paddingRight = WtGuiValue::Custom::ResetBtn::Padding::Right
        });

    cwRect.removeFromTop(WtGuiValue::Custom::ResetBtn::Padding::Bottom + WtGuiValue::Custom::ResetBtn::Padding::Top);

    auto smoothRect = cwRect.removeFromTop(WtGuiValue::Custom::ResetBtn::height);

    customWaveSmoothBtn.setBounds(smoothRect.reduced(2, 0));
}

void GuiWt::updatePresetName(const juce::String& name)
{
    presetName.updatePresetName(name);
}

void GuiWt::importWavetable()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    editorOf(ctx).openWaveBrowser({ EditorGuiText::ParamBrowser::waveWt },
        [this](const juce::File& file) { applyWavetableFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 実際の読み書きを分けてある。
void GuiWt::applyWavetableFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    juce::StringArray lines;
    file.readLines(lines);

    if (lines.size() == 0) return;

    // 1行目のサンプル数を取得
    int sampleCount = lines[0].trim().getIntValue();

    // サンプル数の検証
    if (sampleCount != 32 && sampleCount != 64 && sampleCount != 128 && sampleCount != 256) {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,
            "Invalid WT File", "Sample count must be 32, 64, 128, or 256.");
        return;
    }

    // デフォルト0.0で配列を初期化（足りない部分は0.0で埋まる）
    std::vector<float> values(sampleCount, 0.0f);

    // 2行目以降の値を読み込み、-1.0 ~ 1.0 にクランプして格納
    for (int i = 0; i < sampleCount; ++i) {
        if (i + 1 < lines.size()) {
            float val = lines[i + 1].getFloatValue();
            values[i] = std::clamp(val, -1.0f, 1.0f);
        }
    }

    // --- UIの更新 ---
    // 波形を「8: Custom(Draw)」に変更 (ID: 9)
    waveSelector.setSelectedId(9, juce::sendNotification);

    // サンプルサイズを選択
    int sizeId = 1;
    if (sampleCount == 32) sizeId = 1;
    else if (sampleCount == 64) sizeId = 2;
    else if (sampleCount == 128) sizeId = 3;
    else if (sampleCount == 256) sizeId = 4;
    sizeSelector.setSelectedId(sizeId, juce::sendNotification);

    // --- 値をAPVTS(スライダー)に反映 ---
    if (sampleCount == 32) customSliders32.setValues(values);
    else if (sampleCount == 64) customSliders64.setValues(values);
    else if (sampleCount == 128) customSliders128.setValues(values);
    else if (sampleCount == 256) customSliders256.setValues(values);

    // 波形のファイルにラベルは無いので、ファイル名にする
    FileLabel::afterLoad(ctx, waveLabel, *waveLabel.slot(), file, std::nullopt);
}

void GuiWt::exportWavetable()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openWaveBrowserToSave({ EditorGuiText::ParamBrowser::waveWt },
        "custom_wave", ".wt",
        [this](const juce::File& file) { writeWavetableFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 実際の読み書きを分けてある。
void GuiWt::writeWavetableFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 現在のサイズIDを取得
    int sizeId = sizeSelector.getSelectedId();
    std::vector<float> values;

    if (sizeId == 1) values = customSliders32.getValues();
    else if (sizeId == 2) values = customSliders64.getValues();
    else if (sizeId == 3) values = customSliders128.getValues();
    else if (sizeId == 4) values = customSliders256.getValues();

    if (values.empty()) return;

    // 1行目にサンプル数
    juce::String content = juce::String(values.size()) + "\n";

    // 2行目以降に値を書き込む
    for (float v : values) {
        content += juce::String(v, Global::floatDecimalPlaces) + "\n"; // 小数点以下6桁まで保存
    }

    file.replaceWithText(content);

    FileLabel::setFile(ctx, *waveLabel.slot(), file);
}

void GuiWt::initParams()
{
    pluginOf(ctx).initParams("WT_");
}

// OPTIONAL。区分そのものを v3.3.0 で足した。
//
// いまは再生速度だけだが、この先もここへ足していく。
void GuiWt::layoutOptionalCat(juce::Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .component = &optionalCat });

    bool visible = optionalCat.isDetailVisible();

    speedSlider.setVisibleWithLabel(visible);
    waveHold.setVisibles(visible);
    waveHold.setEnables(visible);
    optSpeedSeparator.setVisible(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &speedSlider.label, .component = &speedSlider });

        // ホールドと部分再生
        waveHold.layoutComponent(rect);

        optSpeedSeparator.layoutComponent(rect);

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiWt::layoutFormCat(Rectangle<int>& rect) {
    layoutMainCategory({ .mainRect = rect, .component = &formCat });

    bool visible = formCat.isDetailVisible();

    int index = waveSelector.getSelectedId();
    bool visibleCustom = index == 9; // custom

    waveSelector.setVisibleWithLabel(visible);
    formSeparator.setVisible(visible && visibleCustom);
    sizeSelector.setVisibleWithLabel(visible && visibleCustom);
    stepsSelector.setVisibleWithLabel(visible && visibleCustom);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .label = &waveSelector.label, .component = &waveSelector });

        if (visibleCustom)
        {
            formSeparator.layoutComponent(rect);
            layoutMain({ .mainRect = rect, .label = &sizeSelector.label, .component = &sizeSelector, });
            layoutMain({ .mainRect = rect, .label = &stepsSelector.label, .component = &stepsSelector, });

            rect.removeFromTop(CoreGuiValue::Category::gapBelow);
        }
    }
}

void GuiWt::layoutQualityCat(juce::Rectangle<int>& rect) {
    qualityComponent.layoutComponent(rect);
}

void GuiWt::layoutUtilityCat(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .label = &utilityCat });

    bool visible = utilityCat.isDetailVisible();

    // IM/EX のまとまりの出し入れ (4.5.0)。隠しても、まとまりの上の区切り線は残す
    const bool chIeShown = visible && chIeToggle.isShown();
    chIeToggle.setVisible(visible);

    pathRoot.setVisible(visible);

    customWaveImportBtn.setVisible(visible);
    customWaveExportBtn.setVisible(visible);
    uSep002.setVisible(visible);
    ieLfo.setVisible(chIeShown);
    ieDetune.setVisible(chIeShown);
    ieAmpEnv.setVisible(chIeShown);
    iePitchEnv.setVisible(chIeShown);
    ieSsgHwEnv.setVisible(chIeShown);
    ieSsgHwPEnv.setVisible(chIeShown);
    ieWtMod.setVisible(chIeShown);
    ieWtAmpMod.setVisible(chIeShown);
    ieSsgSwEnv256.setVisible(chIeShown);
    ieSsgSwPEnv256.setVisible(chIeShown);
    ieUnison.setVisible(chIeShown);
    ieQuality.setVisible(chIeShown);
    ieChParam.setVisible(chIeShown);

    if (visible)
    {
        pathRoot.layoutComponent(rect);

        layoutMainTwoComps({ .rect = rect, .comp1 = &customWaveImportBtn, .comp2 = &customWaveExportBtn });
        // 出し入れのボタンは区切り線の下・中身の上
        uSep002.layoutComponent(rect);

        chIeToggle.layoutComponent(rect);

        if (chIeShown) {
            ieLfo.layoutComponent(rect);
            rect.removeFromTop(4);
            ieAmpEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            iePitchEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgHwEnv.layoutComponent(rect);
            ieSsgHwPEnv.layoutComponent(rect);
            rect.removeFromTop(4);
            ieWtMod.layoutComponent(rect);
            ieWtAmpMod.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieSsgSwPEnv256.layoutComponent(rect);
            rect.removeFromTop(4);
            ieDetune.layoutComponent(rect);
            rect.removeFromTop(4);
            ieUnison.layoutComponent(rect);
            rect.removeFromTop(4);
            ieQuality.layoutComponent(rect);
            rect.removeFromTop(4);
            ieChParam.layoutComponent(rect);
        }

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiWt::setupGraph()
{
    addAndMakeVisible(&graph); // グラフを追加

    // 4.0.0: 横方向の拡大 (x1〜x32、ホイール、右ボタンで送る)
    graph.setZoomable(true);

    graphBtnAmp.setup({ .parent = *this, .title = "AMP", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnAmp.setToggleState(true, juce::dontSendNotification); // デフォルトON
    graphBtnAmp.onClick = [this] { setGraphMode(GraphMode::Amp); };

    graphBtnPitch.setup({ .parent = *this, .title = "PIT", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnPitch.onClick = [this] { setGraphMode(GraphMode::Pitch); };


    graphBtnSsg256.setup({ .parent = *this, .title = "S256", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnSsg256.onClick = [this] { setGraphMode(GraphMode::SsgSw256); };

    graphBtnSsgP256.setup({ .parent = *this, .title = "P256", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnSsgP256.onClick = [this] { setGraphMode(GraphMode::SsgSwP256); };

    // PARAM ENV[256] (4.3.0)。鳴っている位置も出す
    graphBtnParam.setup({ .parent = *this, .title = "PRM", .isReset = false, .isResized = false, .isRadio = true });
    graphBtnParam.onClick = [this] { setGraphMode(GraphMode::ParamEnv256); };

    auto repaintGraph = [this]() {
        if (this->isUpdatingGraph) return; // 既に更新中なら無視

        // 旗は必ず下ろす。途中で抜けたときに立ちっぱなしになると、
        // 以後グラフの更新が全部素通りしてしまうため。
        const juce::ScopedValueSetter<bool> guard(this->isUpdatingGraph, true);

        this->updateGraph();
        };

    ampEnvComponent.setupGraph(repaintGraph);
    paramEnv.setupGraph(repaintGraph);

    pitchEnvComponent.setupGraph(repaintGraph);


    ssgSwEnv256Component.setupGraph(repaintGraph);

    ssgSwPEnv256Component.setupGraph(repaintGraph);

    graphSeparator.setupComponent(*this);
}

void GuiWt::setGraphMode(GraphMode mode)
{
    currentGraphMode = mode;

    // ラジオボタン的な排他制御
    graphBtnAmp.setToggleState(mode == GraphMode::Amp, juce::dontSendNotification);
    graphBtnPitch.setToggleState(mode == GraphMode::Pitch, juce::dontSendNotification);
    graphBtnSsg256.setToggleState(mode == GraphMode::SsgSw256, juce::dontSendNotification);
    graphBtnSsgP256.setToggleState(mode == GraphMode::SsgSwP256, juce::dontSendNotification);
    graphBtnParam.setToggleState(mode == GraphMode::ParamEnv256, juce::dontSendNotification);

    // モードが変わったらグラフを描画し直す
    updateGraph();
}

void GuiWt::layoutGraph(juce::Rectangle<int>& rect)
{
    auto mainArea = rect.removeFromTop(WtGuiValue::MainGroup::Graph::height + NormalSeparator::getHeight());

    graphSeparator.layoutComponentBottom(mainArea);

    // そのうち下部20pxをボタンエリアにする
    auto btnArea = mainArea.removeFromBottom(WtGuiValue::MainGroup::Graph::ButtonHeight);
    int btnWidth = btnArea.getWidth() / 5;

    graphBtnAmp.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnPitch.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnSsg256.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnSsgP256.setBounds(btnArea.removeFromLeft(btnWidth));
    graphBtnParam.setBounds(btnArea);

    // 残りをグラフエリアにする
    graph.setBounds(mainArea);
}

// グラフを再計算して描画
void GuiWt::updateGraph()
{
    GraphMode mode = currentGraphMode;

    // カーブモードが有効かどうかを判定
    // カーブを使うかどうかは処理側が持っている。画面から引くと、
    // どのタブを開いても Curve タブまで一緒に組み上がってしまう。
    bool isCurveMode = pluginOf(ctx).prCurve.getEnable();

    // =============================================================
    // Pitch Env
    // =============================================================
    if (mode == GraphMode::Pitch) {
        pitchEnvComponent.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // SSG SW Env 11
    // =============================================================
    else if (mode == GraphMode::SsgSw256) {
        ssgSwEnv256Component.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // SSG SW PEnv 11
    // =============================================================
    else if (mode == GraphMode::SsgSwP256) {
        ssgSwPEnv256Component.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // PARAM ENV[256] (4.3.0)
    // =============================================================
    else if (mode == GraphMode::ParamEnv256) {
        paramEnv.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
    // =============================================================
    // Amp Env
    // =============================================================
    else {
        ampEnvComponent.updateGraph(graph, p_curveCore, isCurveMode, 0);
    }
}

void GuiWt::setLevel(float level) {
    levelComponent.setLevel(level);
}

void GuiWt::importQualityParam()
{
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality },
        [this](const juce::File& file) { applyQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、ダイアログを出すところと
// 読んで反映するところを分けてある。
void GuiWt::applyQualityParamFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(qualityComponent.category(), file, qualityFormat.name);


    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingQualityParams(lines, index);
        }

        Io::ParamWriter writer(qualityFormat);

        writeQualityParams(writer);

        Io::writeConverted(file, writer);

        return;
    }

    auto reader = Io::ParamReader::open(file, qualityFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    qualityComponent.setBit(reader->getInt("bit", qualityComponent.getBit()));
    qualityComponent.setRate(reader->getInt("rate", qualityComponent.getRate()));
}

void GuiWt::exportQualityParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultQualityParamDir,
        { EditorGuiText::ParamBrowser::kindQuality }, Io::Extension::QualityParam,
        [this](const juce::File& file) { writeQualityParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiWt::writeQualityParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultQualityParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(qualityFormat);
    writeQualityParams(writer);

    CategoryLabel::write(qualityComponent.category(), writer, file);
    writer.writeTo(file);
}

void GuiWt::importChParam() {
    // ファイルを選ぶダイアログではなく、一覧から選ぶ画面を出す。
    // 読めるのはこの区分だけなので、ほかは選べない。
    editorOf(ctx).openParamBrowser({ "WT" },
        [this](const juce::File& file) { applyChParamFile(file); });
}

// パラメータファイルのブラウザからも同じ読み込みを使うので、
// ダイアログを出すところと、読んで反映するところを分けてある。
void GuiWt::applyChParamFile(const juce::File& file) {
    if (!file.existsAsFile()) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    // 次回のダイアログ用にディレクトリを保存
    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    // 3.0.0 より前のファイルは、当時の処理で読み込んでから
    // 新しい形式へ書き出す。並び順を写し直すと取り違えるので、
    // 読み込みは当時のものをそのまま使う。
    if (Io::isLegacyFile(file)) {
        juce::StringArray lines;

        file.readLines(lines);

        int index = 0;

        {
            // 読み終えてからまとめて描き直す
            GuiRefresh::Batch batch;

            setImportingChParams(lines, index);
        }

        Io::ParamWriter writer(wtFormat);

        presetName.clearCategoryLabels();
        FileLabel::clear(ctx, *waveLabel.slot());
        writeChParams(writer);

        // 今のラベルは読んだファイルのものではないので残さない (読むとファイル名になる)
        writer.remove(NameLabel::channelFileKey);

        Io::writeConverted(file, writer);

        presetName.loadChannelLabel(file);

        return;
    }

    auto reader = Io::ParamReader::open(file, wtFormat);

    if (!reader.has_value()) return;

    // 読み終えてからまとめて描き直す。値を 1 つ入れるたびに
    // 波形を作り直すと、項目の多いファイルでは目に見えて遅くなる。
    GuiRefresh::Batch batch;

    // Level
    levelComponent.readParams(*reader, "level");
    tapAmpSeq.readParams(*reader, "tapAmp");
    tapPitchSeq.readParams(*reader, "tapPitch");
    tapParamSeq.readParams(*reader, "tapParam");
    paramEnv.readParams(*reader, "paramEnv");
    speedSlider.setValue(reader->getFloat("speed", (float)speedSlider.getValue()), juce::sendNotification);
    waveHold.readParams(*reader);

    // Form
    sizeSelector.setSelectedItemIndex(reader->getInt("size", sizeSelector.getSelectedItemIndex()), juce::sendNotification);
    stepsSelector.setSelectedItemIndex(reader->getInt("steps", stepsSelector.getSelectedItemIndex()), juce::sendNotification);
    waveSelector.setSelectedItemIndex(reader->getInt("wave", waveSelector.getSelectedItemIndex()), juce::sendNotification);

    // Modulation
    modComponent.readParams(*reader, "wtMod");
    ampModComponent.readParams(*reader, "wtAmpMod");

    // Components
    fixComponent.readParams(*reader, "fix");
    ampEnvComponent.readParams(*reader, "ampEnv");
    pitchEnvComponent.readParams(*reader, "pitchEnv");
    ssgHwEnv.readParams(*reader, "ssgHwEnv");
    ssgHwPEnv.readParams(*reader, "ssgHwPEnv");
    ssgSwEnv256Component.readParams(*reader, "ssgSwEnv256");
    ssgSwPEnv256Component.readParams(*reader, "ssgSwPEnv256");
    mulDetuneComponent.readParams(*reader, "mulDetune");
    lfo.readParams(*reader, "lfo");
    qualityComponent.readParams(*reader, "quality");
    unisonComponent.readParams(*reader, "unison");

    // 自分で描いた波形。並びの長さがそのまま段数になるので、
    // どの入れ物へ入れるかを別の項目から導く必要は無い。
    auto customValues = reader->getFloatArray("customWave");

    for (auto& value : customValues) value = std::clamp(value, -1.0f, 1.0f);

    switch ((int)customValues.size())
    {
    case 32:  customSliders32.setValues(customValues); break;
    case 64:  customSliders64.setValues(customValues); break;
    case 128: customSliders128.setValues(customValues); break;
    case 256: customSliders256.setValues(customValues); break;
    default: break;
    }

    FileLabel::read(ctx, *reader, *waveLabel.slot());
    presetName.loadChannelLabel(file, &*reader);
}

void GuiWt::exportChParam()
{
    // 書き出す先も一覧から決める。名前は下の欄で直せる。
    editorOf(ctx).openParamBrowserToSave(pluginOf(ctx).defaultChannelParamDir,
        { "WT" }, Io::Extension::wtParam,
        [this](const juce::File& file) { writeChParamFile(file); });
}

// ブラウザから直に渡せるよう、書き出す先を決めるところと
// 実際に書くところを分けてある。
void GuiWt::writeChParamFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 中に書く音声・波形の場所は、このファイルを基準にできる
    PathDocumentScope pathScope(pluginOf(ctx), file);

    pluginOf(ctx).defaultChannelParamDir = file.getParentDirectory().getFullPathName();

    Io::ParamWriter writer(wtFormat);
    writeChParams(writer);

    if (writer.writeTo(file)) ctx.audioProcessor.editMark.markSaved(ctx.apvts);
}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。並び順を写し直すより確実で、
// 当時の互換の工夫もそのまま残る。
void GuiWt::setImportingChParams(juce::StringArray& lines, int& index) {
	// Level
	levelComponent.setImportingParams(lines, index);

	// Form
	int selectedSizeIdx = lines[index++].getIntValue();
	int selectedStepsIdx = lines[index++].getIntValue();
	int selectedWaveIdx = lines[index++].getIntValue();

	sizeSelector.setSelectedItemIndex(selectedSizeIdx, juce::sendNotification);
	stepsSelector.setSelectedItemIndex(selectedStepsIdx, juce::sendNotification);
	waveSelector.setSelectedItemIndex(selectedWaveIdx, juce::sendNotification);

	// Moduration
	modComponent.setImportingBaseParams(lines, index);

	// Components
	fixComponent.setImportingParams(lines, index);
	ampEnvComponent.setImportingParams(lines, index);
	pitchEnvComponent.setImportingParams(lines, index);
	ssgHwEnv.setImportingParams(lines, index);
	ssgSwEnv256Component.setImportingParamsWithSixStep(lines, index);
	ssgSwPEnv256Component.setImportingParams(lines, index);
	mulDetuneComponent.setImportingParams(lines, index);
	lfo.setImportingParams(lines, index);
	qualityComponent.setImportingParams(lines, index);
	unisonComponent.setImportingParams(lines, index);

	if (selectedWaveIdx == 8)
	{
	    int sampleCount = 32;
	    if (selectedSizeIdx == 1)      sampleCount = 64;
	    else if (selectedSizeIdx == 2) sampleCount = 128;
	    else if (selectedSizeIdx == 3) sampleCount = 256;

	    std::vector<float> customValues(sampleCount, 0.0f);
	    for (int i = 0; i < sampleCount; ++i)
	    {
	        if (index < lines.size()) {
	            customValues[i] = std::clamp(lines[index++].getFloatValue(), -1.0f, 1.0f);
	        }
	    }

	    // 適切なWaveformContainerへ値を一括反映
	    if (sampleCount == 32)       customSliders32.setValues(customValues);
	    else if (sampleCount == 64)  customSliders64.setValues(customValues);
	    else if (sampleCount == 128) customSliders128.setValues(customValues);
	    else if (sampleCount == 256) customSliders256.setValues(customValues);
	}

	// Modulation Shape は後から追加したパラメータなので、
	// 旧フォーマットとの互換のためファイル末尾から読む。
	modComponent.setImportingShapeParam(lines, index);


}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiWt::writeChParams(Io::ParamWriter& writer) {
	presetName.writeChannelLabel(writer);
	FileLabel::write(ctx, writer, *waveLabel.slot());

	// Level
	levelComponent.writeParams(writer, "level");
	tapAmpSeq.writeParams(writer, "tapAmp");
	tapPitchSeq.writeParams(writer, "tapPitch");
	tapParamSeq.writeParams(writer, "tapParam");
	paramEnv.writeParams(writer, "paramEnv");
	writer.set("speed", (float)speedSlider.getValue());
	waveHold.writeParams(writer);

	// Form
	writer.set("size", sizeSelector.getSelectedItemIndex());
	writer.set("steps", stepsSelector.getSelectedItemIndex());
	writer.set("wave", waveSelector.getSelectedItemIndex());

	// Modulation
	// 名前で持つので、後から足した項目を末尾へ置く必要はない。
	modComponent.writeParams(writer, "wtMod");
	ampModComponent.writeParams(writer, "wtAmpMod");

	// Components
	fixComponent.writeParams(writer, "fix");
	ampEnvComponent.writeParams(writer, "ampEnv");
	pitchEnvComponent.writeParams(writer, "pitchEnv");
	ssgHwEnv.writeParams(writer, "ssgHwEnv");
	ssgHwPEnv.writeParams(writer, "ssgHwPEnv");
	ssgSwEnv256Component.writeParams(writer, "ssgSwEnv256");
	ssgSwPEnv256Component.writeParams(writer, "ssgSwPEnv256");
	mulDetuneComponent.writeParams(writer, "mulDetune");
	lfo.writeParams(writer, "lfo");
	qualityComponent.writeParams(writer, "quality");
	unisonComponent.writeParams(writer, "unison");

	// 自分で描いた波形。使っている段数のものだけを書く。
	if (waveSelector.getSelectedItemIndex() == customWaveIndex)
	{
	    std::vector<float> customValues;

	    switch (sizeSelector.getSelectedItemIndex())
	    {
	    case 0: customValues = customSliders32.getValues(); break;
	    case 1: customValues = customSliders64.getValues(); break;
	    case 2: customValues = customSliders128.getValues(); break;
	    case 3: customValues = customSliders256.getValues(); break;
	    default: break;
	    }

	    writer.setArray("customWave", customValues);
	}


}

// 3.0.0 より前の形式を読む。移行のときに当時の読み手ごと書き換えて
// しまったので、履歴から戻したもの。
void GuiWt::setImportingQualityParams(juce::StringArray& lines, int& index) {
    // 当時の処理は行数を size で見ていることがある
    int size = lines.size();

    juce::ignoreUnused(index, size);

	if (size < 2) return;

	qualityComponent.setBit(lines[0].getIntValue());
	qualityComponent.setRate(lines[1].getIntValue());

}

// 書き出す中身。エクスポートと変換の両方から使う。
void GuiWt::writeQualityParams(Io::ParamWriter& writer) {
	writer.set("bit", qualityComponent.getBit());
	writer.set("rate", qualityComponent.getRate());


}

void GuiWt::bypassHiddenCategories()
{
    // いま隠れている区分だけを切る。出したままの区分は触らない。
    if (!pluginOf(ctx).isSimpleShown(SimpleView::AmpEnv)) ampEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwAmpEnv)) ssgHwEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwAmpEnv256)) ssgSwEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::WtAmpMod)) ampModComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::PitchEnv)) pitchEnvComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgHwPitchEnv)) ssgHwPEnv.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::SsgSwPitchEnv256)) ssgSwPEnv256Component.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Lfo)) lfo.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::MulDet)) mulDetuneComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Fix)) fixComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::Unison)) unisonComponent.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapSeq)) {
        tapAmpSeq.setCategoryBypassed(true);
        tapPitchSeq.setCategoryBypassed(true);
    }
    if (!pluginOf(ctx).isSimpleShown(SimpleView::TapParam)) tapParamSeq.setCategoryBypassed(true);
    if (!pluginOf(ctx).isSimpleShown(SimpleView::ParamEnv)) paramEnv.setCategoryBypassed(true);
}

void GuiWt::openEnabledCategories()
{
    // 効いている区分を開く。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && !ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(true);
    if (ssgHwEnv.hasBypassSwitch() && !ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(true);
    if (ssgSwEnv256Component.hasBypassSwitch() && !ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(true);
    if (ampModComponent.hasBypassSwitch() && !ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(true);
    if (pitchEnvComponent.hasBypassSwitch() && !pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(true);
    if (ssgHwPEnv.hasBypassSwitch() && !ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(true);
    if (ssgSwPEnv256Component.hasBypassSwitch() && !ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(true);
    if (lfo.hasBypassSwitch() && !lfo.isCategoryBypassed()) lfo.setCategoryOpen(true);
    if (mulDetuneComponent.hasBypassSwitch() && !mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(true);
    if (fixComponent.hasBypassSwitch() && !fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(true);
    if (unisonComponent.hasBypassSwitch() && !unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(true);

    // 大区分は中の区分に合わせる。効いている区分があれば開く。
    if (anyCategoryEnabled(ampEnvComponent, ampModComponent, ssgHwEnv, ssgSwEnv256Component)) ampMajorCat.setDetailVisible(true);
    if (anyCategoryEnabled(modComponent, pitchEnvComponent, ssgHwPEnv, ssgSwPEnv256Component)) pitchMajorCat.setDetailVisible(true);
}

void GuiWt::closeBypassedCategories()
{
    // 切ってある区分を閉じる。札を持たない区分は触らない。
    if (ampEnvComponent.hasBypassSwitch() && ampEnvComponent.isCategoryBypassed()) ampEnvComponent.setCategoryOpen(false);
    if (ssgHwEnv.hasBypassSwitch() && ssgHwEnv.isCategoryBypassed()) ssgHwEnv.setCategoryOpen(false);
    if (ssgSwEnv256Component.hasBypassSwitch() && ssgSwEnv256Component.isCategoryBypassed()) ssgSwEnv256Component.setCategoryOpen(false);
    if (ampModComponent.hasBypassSwitch() && ampModComponent.isCategoryBypassed()) ampModComponent.setCategoryOpen(false);
    if (pitchEnvComponent.hasBypassSwitch() && pitchEnvComponent.isCategoryBypassed()) pitchEnvComponent.setCategoryOpen(false);
    if (ssgHwPEnv.hasBypassSwitch() && ssgHwPEnv.isCategoryBypassed()) ssgHwPEnv.setCategoryOpen(false);
    if (ssgSwPEnv256Component.hasBypassSwitch() && ssgSwPEnv256Component.isCategoryBypassed()) ssgSwPEnv256Component.setCategoryOpen(false);
    if (lfo.hasBypassSwitch() && lfo.isCategoryBypassed()) lfo.setCategoryOpen(false);
    if (mulDetuneComponent.hasBypassSwitch() && mulDetuneComponent.isCategoryBypassed()) mulDetuneComponent.setCategoryOpen(false);
    if (fixComponent.hasBypassSwitch() && fixComponent.isCategoryBypassed()) fixComponent.setCategoryOpen(false);
    if (unisonComponent.hasBypassSwitch() && unisonComponent.isCategoryBypassed()) unisonComponent.setCategoryOpen(false);

    // 大区分は中の区分に合わせる。どれも切ってあれば閉じる。
    if (allCategoriesBypassed(ampEnvComponent, ampModComponent, ssgHwEnv, ssgSwEnv256Component)) ampMajorCat.setDetailVisible(false);
    if (allCategoriesBypassed(modComponent, pitchEnvComponent, ssgHwPEnv, ssgSwPEnv256Component)) pitchMajorCat.setDetailVisible(false);
}
