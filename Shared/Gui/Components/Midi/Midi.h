#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

#include "Shared/Core/Const/ConstGlobal.h"
#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"
#include "Shared/Core/Gui/GuiValues.h"
#include "Shared/Core/Gui/GuiEnvelopeGraph.h"
#include "Shared/Advanced/Curve/AdvancedCurve.h"
#include "../../../Gui/Components/Separator/NormalSeparator.h"
#include "../../../Gui/Components/Separator/ShortSeparator.h"

class GuiComponentMidi : public GuiBase {
    // UNISON/HARMONY
    GuiCategoryLabel cat;
    GuiToggleButton monoMode;
    NormalSeparator separator1;
    GuiToggleButton useVelocity;
    GuiSlider fixedVelocity;
    NormalSeparator separator2;
    GuiToggleButton pitchResetOnLegato;
    NormalSeparator resetSeparator;
    GuiTextButton monoButton;
    GuiTextButton polyButton;

    // ファイル (4.5.0)
    NormalSeparator fileSeparator;
    GuiTextButton importButton;
    GuiTextButton exportButton;
    GuiTextButton saveStandardButton;
    GuiTextButton loadStandardButton;

    void setupFileButtons(juce::Component& parent, int& tabOrder);
    void setFileButtonsVisible(bool visible);
public:
    // 区分の見出し。右クリックの IMPORT / EXPORT をつなぐのに使う
    GuiCategoryLabel& category() { return cat; }

    GuiComponentMidi(const GuiContext& context) :
        GuiBase(context),
        cat(context),
		monoMode(context),
        separator1(context),
        useVelocity(context),
        fixedVelocity(context),
        separator2(context),
        pitchResetOnLegato(context),
        resetSeparator(context),
        monoButton(context),
        polyButton(context),
        fileSeparator(context),
        importButton(context),
        exportButton(context),
        saveStandardButton(context),
        loadStandardButton(context)
    {
    }

    void setupComponent(juce::Component& parent, int& tabOrder);
    void layoutComponent(juce::Rectangle<int>& rect);
    void layoutComponentRow(juce::Rectangle<int>& rect);
    void setEnables(bool enabled);

    // MIDI 区分のファイル (*.midiParam) の読み書き (4.5.0)
    void importParams();
    void exportParams();
    void applyParamsFile(const juce::File& file);
    void writeParamsFile(const juce::File& file);

    // 標準設定ファイル (midi_std.params.json) の読み書き (4.5.0)
    void saveStandard();
    void loadStandard();
};
