#include "./Midi.h"

#include "../FileLabel/FileLabel.h"

#include "Shared/Core/Processor/ProcessorKeys.h"
#include "Shared/Core/Gui/GuiHelpers.h"
#include "Shared/Core/Gui/GuiStructs.h"
#include "Shared/Core/Gui/GuiRefresh.h"
#include "Shared/Core/Editor/EditorMidiText.h"
#include "Shared/Core/Editor/EditorParamBrowserText.h"
#include "Shared/Core/Io/IoMidiParam.h"

void GuiComponentMidi::setupComponent(juce::Component& parent, int &tabOrder)
{
    cat.setupOtherCategory({
        .parent = parent,
        .title = juce::String("") + "MIDI",
        .enableChangeDetailVisible = true
        });

    monoMode.setup({ .parent = parent, .id = CPK::Midi::monoMode, .title = "MonoPhonic", .isReset = true });
    monoMode.setWantsKeyboardFocus(true);
    monoMode.setExplicitFocusOrder(++tabOrder);

	separator1.setupComponent(parent);

    useVelocity.setup({ .parent = parent, .id = CPK::Midi::useVelocity, .title = "Use Velocity", .isReset = true });
    useVelocity.setWantsKeyboardFocus(true);
    useVelocity.setExplicitFocusOrder(++tabOrder);

    fixedVelocity.setup({ .parent = parent, .id = CPK::Midi::fixedVelocity, .title = "Fixed Velocity", .isReset = true });
    fixedVelocity.setWantsKeyboardFocus(true);
    fixedVelocity.setExplicitFocusOrder(++tabOrder);

	separator2.setupComponent(parent);

    pitchResetOnLegato.setup({ .parent = parent, .id = CPK::Midi::pitchResetOnLegato, .title = "PitchEnv Reset On Legato", .isReset = true });
    pitchResetOnLegato.setWantsKeyboardFocus(true);
    pitchResetOnLegato.setExplicitFocusOrder(++tabOrder);

	resetSeparator.setupComponent(parent);

    monoButton.setup(GuiTextButton::Config{
        .parent = parent,
        .title = "-> Monophonic",
        .textColor = GuiColor::MidiButtons::MonoText,
        .bgColor = GuiColor::MidiButtons::MonoBg,
        .borderColor = GuiColor::MidiButtons::MonoBorder,
        .isReset = false
        });
    monoButton.setWantsKeyboardFocus(true);
    monoButton.setExplicitFocusOrder(++tabOrder);
    monoButton.onClick = [this] {
        monoMode.setToggleState(true, juce::NotificationType::sendNotification);
        useVelocity.setToggleState(true, juce::NotificationType::sendNotification);
        fixedVelocity.setValue(1.0f, juce::NotificationType::sendNotification);
        pitchResetOnLegato.setToggleState(true, juce::NotificationType::sendNotification);
        };

    polyButton.setup(GuiTextButton::Config{
        .parent = parent,
        .title = "-> Polyphonic",
        .textColor = GuiColor::MidiButtons::PolyText,
        .bgColor = GuiColor::MidiButtons::PolyBg,
        .borderColor = GuiColor::MidiButtons::PolyBorder,
        .isReset = false
        });
    polyButton.setWantsKeyboardFocus(true);
    polyButton.setExplicitFocusOrder(++tabOrder);
    polyButton.onClick = [this] {
        monoMode.setToggleState(false, juce::NotificationType::sendNotification);
        useVelocity.setToggleState(false, juce::NotificationType::sendNotification);
        fixedVelocity.setValue(0.5f, juce::NotificationType::sendNotification);
        pitchResetOnLegato.setToggleState(false, juce::NotificationType::sendNotification);
        };

    setupFileButtons(parent, tabOrder);
}

// ----------------------------------------------------------------------------
// ファイル (4.5.0)
// ----------------------------------------------------------------------------
void GuiComponentMidi::setupFileButtons(juce::Component& parent, int& tabOrder)
{
    fileSeparator.setupComponent(parent);

    const auto setupButton = [&](GuiTextButton& button, const juce::String& title,
        GuiColor::Ref text, GuiColor::Ref bg, GuiColor::Ref border, std::function<void()> onClick)
    {
        button.setup(GuiTextButton::Config{
            .parent = parent,
            .title = title,
            .textColor = text,
            .bgColor = bg,
            .borderColor = border,
            .isReset = false
            });
        button.setWantsKeyboardFocus(true);
        button.setExplicitFocusOrder(++tabOrder);
        button.onClick = std::move(onClick);
    };

    using namespace GuiColor::MidiButtons;

    setupButton(importButton, EditorGuiText::Midi::importFile, ImportText, ImportBg, ImportBorder, [this] { importParams(); });
    setupButton(exportButton, EditorGuiText::Midi::exportFile, ExportText, ExportBg, ExportBorder, [this] { exportParams(); });
    setupButton(saveStandardButton, EditorGuiText::Midi::saveStandard, SaveStandardText, SaveStandardBg, SaveStandardBorder, [this] { saveStandard(); });
    setupButton(loadStandardButton, EditorGuiText::Midi::loadStandard, LoadStandardText, LoadStandardBg, LoadStandardBorder, [this] { loadStandard(); });

    // 見出しの右クリックの IMPORT / EXPORT も同じ働きにする
    // MIDI の設定はどのチャンネルのタブでも同じものなので、ラベルも 1 つにする
    cat.setLabelScope("MIDI_");
    cat.onImport = [this] { importParams(); };
    cat.onExport = [this] { exportParams(); };
}

void GuiComponentMidi::setFileButtonsVisible(bool visible)
{
    fileSeparator.setVisible(visible);
    importButton.setVisible(visible);
    exportButton.setVisible(visible);
    saveStandardButton.setVisible(visible);
    loadStandardButton.setVisible(visible);
}

void GuiComponentMidi::importParams()
{
    ctx.editor.openParamBrowser(ctx.audioProcessor.defaultMidiParamDir,
        { EditorGuiText::ParamBrowser::kindMidi },
        [this](const juce::File& file) { applyParamsFile(file); });
}

void GuiComponentMidi::exportParams()
{
    ctx.editor.openParamBrowserToSave(ctx.audioProcessor.defaultMidiParamDir,
        { EditorGuiText::ParamBrowser::kindMidi }, Io::Extension::MidiParam,
        [this](const juce::File& file) { writeParamsFile(file); });
}

void GuiComponentMidi::applyParamsFile(const juce::File& file)
{
    if (!file.existsAsFile()) return;

    CategoryLabel::LoadScope label(cat, file, MidiParamFile::format.name);

    // 次回のためにディレクトリを保存
    ctx.audioProcessor.defaultMidiParamDir = file.getParentDirectory().getFullPathName();

    // 読み終えてからまとめて描き直す
    GuiRefresh::Batch batch;

    MidiParamFile::load(file, ctx.apvts, true);
}

void GuiComponentMidi::writeParamsFile(const juce::File& file)
{
    if (file == juce::File{}) return;

    // 次回のためにディレクトリを保存
    ctx.audioProcessor.defaultMidiParamDir = file.getParentDirectory().getFullPathName();

    auto writer = MidiParamFile::writerFor(ctx.apvts);

    CategoryLabel::write(cat, writer, file);
    writer.writeTo(file);
}

namespace
{
    // SETTINGS の「標準設定として保存」と同じ形。長いパスは折り返らないので、場所と名前を分けて出す
    void showStandardFileMessage(juce::MessageBoxIconType icon, const juce::String& title, const juce::String& body,
        const juce::File& file, juce::Component* owner)
    {
        juce::AlertWindow::showMessageBoxAsync(icon, title,
            body + "\n\n"
            + EditorGuiText::Midi::place.get() + file.getParentDirectory().getFullPathName() + "\n"
            + EditorGuiText::Midi::fileName.get() + file.getFileName(),
            juce::String(), owner);
    }
}

void GuiComponentMidi::saveStandard()
{
    const auto dir = ctx.audioProcessor.getPluginDirectory();
    const bool saved = MidiParamFile::saveStandard(dir, ctx.apvts);

    if (saved) showStandardFileMessage(juce::MessageBoxIconType::InfoIcon,
        EditorGuiText::Midi::saveOkTitle, EditorGuiText::Midi::saveOkBody, MidiParamFile::standardFile(dir), &saveStandardButton);
    else showStandardFileMessage(juce::MessageBoxIconType::WarningIcon,
        EditorGuiText::Midi::saveNgTitle, EditorGuiText::Midi::saveNgBody, MidiParamFile::standardFile(dir), &saveStandardButton);
}

void GuiComponentMidi::loadStandard()
{
    const auto dir = ctx.audioProcessor.getPluginDirectory();

    GuiRefresh::Batch batch;

    // まだ保存していないときも、押して何も起きないままにはしない
    if (!MidiParamFile::loadStandard(dir, ctx.apvts, false)) showStandardFileMessage(juce::MessageBoxIconType::WarningIcon,
        EditorGuiText::Midi::loadNgTitle, EditorGuiText::Midi::loadNgBody, MidiParamFile::standardFile(dir), &loadStandardButton);
}

void GuiComponentMidi::layoutComponent(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .component = &cat });

    bool visible = cat.isDetailVisible();

	monoMode.setVisible(visible);
	separator1.setVisible(visible);
    useVelocity.setVisible(visible);
    fixedVelocity.setVisibleWithLabel(visible);
	separator2.setVisible(visible);
    pitchResetOnLegato.setVisible(visible);
    resetSeparator.setVisible(visible);
    monoButton.setVisible(visible);
    polyButton.setVisible(visible);
    setFileButtonsVisible(visible);

    if (visible)
    {
        layoutMain({ .mainRect = rect, .component = &monoMode });
        
		separator1.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &useVelocity });
        layoutMain({ .mainRect = rect, .label = &fixedVelocity.label, .component = &fixedVelocity });

		separator2.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &pitchResetOnLegato });

		resetSeparator.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &monoButton });
        layoutMain({ .mainRect = rect, .component = &polyButton });

        fileSeparator.layoutComponent(rect);

        layoutMain({ .mainRect = rect, .component = &importButton });
        layoutMain({ .mainRect = rect, .component = &exportButton });
        layoutMain({ .mainRect = rect, .component = &saveStandardButton });
        layoutMain({ .mainRect = rect, .component = &loadStandardButton });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiComponentMidi::layoutComponentRow(juce::Rectangle<int>& rect)
{
    layoutMainCategory({ .mainRect = rect, .component = &cat });

    bool visible = cat.isDetailVisible();

    monoMode.setVisible(visible);
    useVelocity.setVisible(visible);
    fixedVelocity.setVisibleWithLabel(visible);
    pitchResetOnLegato.setVisible(visible);
    resetSeparator.setVisible(visible);
    monoButton.setVisible(visible);
    polyButton.setVisible(visible);
    setFileButtonsVisible(visible);

    if (visible)
    {
        layoutRow({ .rowRect = rect, .component = &monoMode });
        layoutRow({ .rowRect = rect, .component = &useVelocity });
        layoutRow({ .rowRect = rect, .label = &fixedVelocity.label, .component = &fixedVelocity });
        layoutRow({ .rowRect = rect, .component = &pitchResetOnLegato });

        resetSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &monoButton });
        layoutRow({ .rowRect = rect, .component = &polyButton });

        fileSeparator.layoutComponent(rect);

        layoutRow({ .rowRect = rect, .component = &importButton });
        layoutRow({ .rowRect = rect, .component = &exportButton });
        layoutRow({ .rowRect = rect, .component = &saveStandardButton });
        layoutRow({ .rowRect = rect, .component = &loadStandardButton });

        rect.removeFromTop(CoreGuiValue::Category::gapBelow);
    }
}

void GuiComponentMidi::setEnables(bool enabled)
{
    monoMode.setEnabled(enabled);
    useVelocity.setEnabled(enabled);
    fixedVelocity.setEnabled(enabled);
    fixedVelocity.label.setEnabled(enabled);
    pitchResetOnLegato.setEnabled(enabled);
    monoButton.setEnabled(enabled);
    polyButton.setEnabled(enabled);
    importButton.setEnabled(enabled);
    exportButton.setEnabled(enabled);
    saveStandardButton.setEnabled(enabled);
    loadStandardButton.setEnabled(enabled);
}
