#pragma once

#include <JuceHeader.h>

#include "VstLogoForAbout.h"
#include "AppIconForAbout.h"

#include "Shared/Core/Gui/GuiComponents.h"
#include "Shared/Core/Gui/GuiBase.h"
#include "Shared/Core/Gui/GuiContext.h"

class GuiAbout : public GuiBase
{
    GuiImage iconImage;

    // Labels
    GuiLabel familyLabel;
    GuiLabel pluginNameLabel;
    GuiLabel versionLabel;
    GuiLabel copyrightLabel;

    // マニュアルへの行き先
    GuiHyperLink manualLinkButton;

    // VST Guideline
    GuiLabel vstGuidelineLabel;

    // Logos
    GuiImage vst3Logo;

    // GPL Licese View
    GuiLabel gplNoticeLabel;
    GuiHyperLink gplLinkButton;
public:
    GuiAbout(const GuiContext& context) :
        GuiBase(context),
        iconImage(context),
        familyLabel(context),
        pluginNameLabel(context),
        versionLabel(context),
		copyrightLabel(context),
		manualLinkButton(context),
		vstGuidelineLabel(context),
        gplNoticeLabel(context),
		vst3Logo(context),
		gplLinkButton(context)
    {
        setFocusContainerType(FocusContainerType::keyboardFocusContainer);
    }

    void setup() override;
    void layout(juce::Rectangle<int> content) override;
    void paint(juce::Graphics& g) override;
};
