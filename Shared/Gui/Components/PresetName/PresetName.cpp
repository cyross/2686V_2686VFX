#include "./PresetName.h"

#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiI18n.h"
#include "Shared/Core/Gui/GuiValues.h"

void GuiChannelLabelRow::setup(juce::Component& parent, const juce::String& code, int& tabOrder) {
    parent.addAndMakeVisible(*this);

    m_edit.setup(*this, NameLabel::channel(code), false, tabOrder);

    auto& editor = m_edit.editor();

    // 欄が低いので、ほかのラベルの欄より小さい字にする
    editor.applyFontToAllText(juce::Font(juce::FontOptions(CoreGuiValue::ChannelLabelRow::fontSize)));
    editor.setTextToShowWhenEmpty(I18n::pick(u8"チャンネルラベル", u8"Channel label"), GuiColor::TextEditor::Text.get().withAlpha(0.4f));
}

void GuiChannelLabelRow::resized() {
    m_edit.setBounds(getLocalBounds().reduced(CoreGuiValue::ChannelLabelRow::margin));
}

void GuiComponentPresetName::setupComponent(juce::Component& parent, int& tabOrder, const juce::String& name, const juce::String& code) {
    m_code = code;

    presetNameLabel.setup({ .parent = parent, .title = "" });
    presetNameLabel.setText(name, juce::NotificationType::dontSendNotification);
    presetNameLabel.setFont(
        juce::Font(juce::FontOptions(18.0f))
    );
    presetNameLabel.setColour(juce::Label::backgroundColourId, GuiColor::PresetName::Bg);

    channelLabel.setup(parent, code, tabOrder);

	presetNameSeparator.setupComponent(parent);
}

void GuiComponentPresetName::layoutComponent(juce::Rectangle<int>& rect) {

    layoutMainParamName({ .mainRect = rect, .label = &presetNameLabel });

    // プリセット名と区切り線のあいだ。線までの空きも、上と同じにそろえる
    namespace Row = CoreGuiValue::ChannelLabelRow;

    rect.removeFromTop(Row::gap);
    channelLabel.setBounds(rect.removeFromTop(Row::height));
    rect.setTop(rect.getY() + Row::gap - NormalSeparator::paddingTop);

    presetNameSeparator.layoutComponent(rect);
}

void GuiComponentPresetName::loadChannelLabel(const juce::File& file, const Io::ParamReader* reader) {
    ChannelLabel::afterLoad(ctx, channelLabel, m_code, file, reader);
}

void GuiComponentPresetName::writeChannelLabel(Io::ParamWriter& writer) {
    ChannelLabel::write(ctx, writer, m_code);
}

void GuiComponentPresetName::updatePresetName(const juce::String& name) {
    presetNameLabel.setText(name, juce::NotificationType::dontSendNotification);
}
