#pragma once
#include "PluginProcessor.h"

class ModernLook : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
};

class ResonanzEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ResonanzEditor (ResonanzProcessor&);
    ~ResonanzEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    ResonanzProcessor& proc;
    ModernLook look;
    juce::Image drum;
    juce::MidiKeyboardComponent keyboard;
    juce::Rectangle<int> drumArea;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    std::array<Knob, 6> knobs;
    juce::OwnedArray<juce::TextButton> pads;
    float flash = 0; int flashPad = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzEditor)
};
