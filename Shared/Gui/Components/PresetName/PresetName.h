#pragma once

#include <JuceHeader.h>

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiColor.h"
#include "../FileLabel/FileLabel.h"
#include "../NameLabel/NameLabel.h"
#include "../../../Gui/Components/Separator/NormalSeparator.h"
#include "../../../Gui/Components/Separator/ShortSeparator.h"

// プリセット名と、その下のチャンネルラベル。どのチャンネルのタブも頭に置く
// プリセット名の頭には、変更ありの印「*」が付く (EditMark。4.5.0)
class GuiComponentPresetName : public GuiBase, private juce::ChangeListener {
    // プリセット名ラベル
    GuiLabel presetNameLabel;
    GuiLabelRow channelLabel;
    NormalSeparator presetNameSeparator;

    // "OPNA" のような、チャンネルのパラメータの頭
    juce::String m_code;

    // 印を付ける前のプリセット名
    juce::String m_name;

    void changeListenerCallback(juce::ChangeBroadcaster*) override { updatePresetName(m_name); }
public:
    GuiComponentPresetName(const GuiContext& context) :
        GuiBase(context),
        presetNameLabel(context),
        channelLabel(context, GuiColor::ChannelLabel::Bg),
        presetNameSeparator(context)
    {
        ctx.audioProcessor.editMark.addChangeListener(this);
    }
    ~GuiComponentPresetName() override { ctx.audioProcessor.editMark.removeChangeListener(this); }
    void setupComponent(juce::Component& parent, int& tabOrder, const juce::String& name, const juce::String& code);
    void layoutComponent(juce::Rectangle<int>& rect);
    void updatePresetName(const juce::String& name);

    // チャンネルのファイルを読んだあとに呼ぶ。ラベルを切り替えるかを尋ねる。
    // 3.0.0 より前の形式は reader を持たない
    void loadChannelLabel(const juce::File& file, const Io::ParamReader* reader = nullptr);
    void writeChannelLabel(Io::ParamWriter& writer);

    // 区分のラベル (4.5.0)。ほかの音源のチャンネルのファイルを読むとき・古い形式から
    // 変換するときは、チャンネルラベルと分けて扱う
    void readCategoryLabels(const Io::ParamReader& reader);
    void clearCategoryLabels();
};
