#pragma once
#include "PluginProcessor.h"

class EtherealEditor : public juce::AudioProcessorEditor
{
public:
    explicit EtherealEditor (EtherealProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    juce::OwnedArray<Knob> knobs;
    EtherealProcessor& proc;
};
