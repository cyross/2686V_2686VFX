#pragma once

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "../NameLabel/NameLabel.h"
#include "../../../Gui/Components/Separator/NormalSeparator.h"
#include "../../../Gui/Components/Separator/ShortSeparator.h"

// チャンネルラベルの欄 (4.5.0)。色の付いた地の内側に、編集欄を置く
class GuiChannelLabelRow : public juce::Component {
    GuiNameLabelEdit m_edit;
    GuiColor::Refresher m_colourRefresher{ [this] { repaint(); } };
public:
    GuiChannelLabelRow(const GuiContext& context) : m_edit(context) {}

    void setup(juce::Component& parent, const juce::String& code, int& tabOrder);

    void paint(juce::Graphics& g) override { g.fillAll(GuiColor::ChannelLabel::Bg); }
    void resized() override;
};

// プリセット名と、その下のチャンネルラベル。どのチャンネルのタブも頭に置く
class GuiComponentPresetName : public GuiBase {
    // プリセット名ラベル
    GuiLabel presetNameLabel;
    GuiChannelLabelRow channelLabel;
    NormalSeparator presetNameSeparator;

    // "OPNA" のような、チャンネルのパラメータの頭
    juce::String m_code;
public:
    GuiComponentPresetName(const GuiContext& context) :
        GuiBase(context),
        presetNameLabel(context),
        channelLabel(context),
        presetNameSeparator(context)
    {
    }
    void setupComponent(juce::Component& parent, int& tabOrder, const juce::String& name, const juce::String& code);
    void layoutComponent(juce::Rectangle<int>& rect);
    void updatePresetName(const juce::String& name);

    // チャンネルのファイルを読んだあとに呼ぶ。ラベルを切り替えるかを尋ねる。
    // 3.0.0 より前の形式は reader を持たない
    void loadChannelLabel(const juce::File& file, const Io::ParamReader* reader = nullptr);
    void writeChannelLabel(Io::ParamWriter& writer);
};
