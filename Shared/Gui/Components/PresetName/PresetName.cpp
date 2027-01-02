#include "./PresetName.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Core/Gui/GuiValues.h"

void GuiComponentPresetName::setupComponent(juce::Component& parent, int& tabOrder, const juce::String& name, const juce::String& code) {
    m_code = code;

    presetNameLabel.setup({ .parent = parent, .title = "" });
    updatePresetName(name);
    presetNameLabel.setFont(
        juce::Font(juce::FontOptions(18.0f))
    );
    GuiColor::bind(presetNameLabel, juce::Label::backgroundColourId, GuiColor::PresetName::Bg);

    parent.addAndMakeVisible(channelLabel);
    channelLabel.setup(NameLabel::channel(code), I18n::pick(u8"チャンネルラベル", u8"Channel label"), tabOrder);

	presetNameSeparator.setupComponent(parent);
}

void GuiComponentPresetName::layoutComponent(juce::Rectangle<int>& rect) {

    layoutMainParamName({ .mainRect = rect, .label = &presetNameLabel });

    // プリセット名と区切り線のあいだ。線までの空きも、上と同じにそろえる
    namespace Row = CoreGuiValue::LabelRow;

    rect.removeFromTop(Row::gap);
    channelLabel.place(rect, 0);
    rect.setTop(rect.getY() + Row::gap - NormalSeparator::paddingTop);

    presetNameSeparator.layoutComponent(rect);
}

void GuiComponentPresetName::loadChannelLabel(const juce::File& file, const Io::ParamReader* reader) {
    // 区分のラベルは、尋ねずにファイルのものへそろえる (4.5.0)
    if (reader != nullptr) readCategoryLabels(*reader);
    else clearCategoryLabels();

    ChannelLabel::afterLoad(ctx, channelLabel, m_code, file, reader);
}

void GuiComponentPresetName::readCategoryLabels(const Io::ParamReader& reader) {
    CategoryLabel::readAll(ctx, reader, m_code + "_");
}

void GuiComponentPresetName::clearCategoryLabels() {
    CategoryLabel::clearAll(ctx, m_code + "_");
}

void GuiComponentPresetName::writeChannelLabel(Io::ParamWriter& writer) {
    ChannelLabel::write(ctx, writer, m_code);
    CategoryLabel::writeAll(ctx, writer, m_code + "_");
}

void GuiComponentPresetName::updatePresetName(const juce::String& name) {
    m_name = name;
    presetNameLabel.setText(ctx.audioProcessor.editMark.titled(name), juce::NotificationType::dontSendNotification);
}
