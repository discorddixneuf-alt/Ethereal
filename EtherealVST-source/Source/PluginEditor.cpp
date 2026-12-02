#include "PluginEditor.h"

EtherealEditor::EtherealEditor (EtherealProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    struct Def { const char* id; const char* name; };
    const Def defs[] = {
        { "attack", "Bloom" },  { "release", "Fade" },   { "detune", "Drift" },
        { "shimmer", "Shimmer" }, { "bright", "Veil" },  { "motion", "Motion" },
        { "chorus", "Halo" },   { "space", "Space" },    { "volume", "Volume" }
    };

    for (auto& d : defs)
    {
        auto* k = knobs.add (new Knob());
        k->slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffb8c7ff));
        k->slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0x40ffffff));
        k->slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        k->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe8ecff));
        k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k->label.setText (d.name, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setColour (juce::Label::textColourId, juce::Colour (0xffcfd8ff));
        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);
        k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, d.id, k->slider);
    }

    setSize (520, 460);
}

void EtherealEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1040), 0.0f, 0.0f,
                                             juce::Colour (0xff3b6fa8), (float) getWidth(), (float) getHeight(), false));
    g.fillAll();

    g.setColour (juce::Colour (0xffeef1ff));
    g.setFont (juce::FontOptions (30.0f, juce::Font::plain));
    g.drawText ("E T H E R E A L", getLocalBounds().removeFromTop (70), juce::Justification::centred);
}

void EtherealEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (70).reduced (20);
    const int cols = 3, rows = 3;
    const int w = area.getWidth() / cols, h = area.getHeight() / rows;

    for (int i = 0; i < knobs.size(); ++i)
    {
        auto cell = juce::Rectangle<int> (area.getX() + (i % cols) * w, area.getY() + (i / cols) * h, w, h).reduced (6);
        knobs[i]->label.setBounds (cell.removeFromTop (20));
        knobs[i]->slider.setBounds (cell);
    }
}
