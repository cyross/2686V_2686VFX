#pragma once

#include <JuceHeader.h>

// ============================================================================
// 画面からパラメータの今の値を読む (4.5.0)
// ============================================================================
// apvts.getRawParameterValue は使わない。Undo・Redo・オートメーションで値が変わると、
// つまみへの知らせが先に届き、getRawParameterValue が差し替わるのはそのあとになる。
// つまみの知らせでグラフを描き直すところから読むと、1 つ前の値で描いてしまう。
// パラメータそのものの値は、知らせより先に変わっている。
namespace GuiParamValue
{
    inline float get(const juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float fallback = 0.0f)
    {
        const auto* p = apvts.getParameter(id);

        return p != nullptr ? p->convertFrom0to1(p->getValue()) : fallback;
    }
}
