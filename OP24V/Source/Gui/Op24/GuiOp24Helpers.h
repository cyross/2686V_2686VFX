#pragma once

#include <JuceHeader.h>
#include <vector>
#include "Shared/Gui/Const/GuiOp24Values.h"

struct RowConfigOp24File {
    juce::Rectangle<int>& rect;
    juce::Component* loadPcmBtn;
    juce::Component* pcmFileNameLabel;
    juce::Component* clearPcmBtn;
    int rowHeight = Op24GuiValue::ParamGroup::Row::height;
    int paddingTop = Op24GuiValue::ParamGroup::Row::paddingTop;
    int paddingBottom = Op24GuiValue::ParamGroup::Row::paddingBottom;
    int paddingRight = Op24GuiValue::ParamGroup::Row::paddingRight;
    int loadPcmBtnWidth = Op24GuiValue::ParamGroup::Op24File::LoadBtn::width;
    int pcmFileNameLabelWidth = Op24GuiValue::ParamGroup::Op24File::FileLabel::width;
    int clearPcmBtnWidth = Op24GuiValue::ParamGroup::Op24File::ClearBtn::width;
};

void layoutRowOp24File(const RowConfigOp24File& c);
