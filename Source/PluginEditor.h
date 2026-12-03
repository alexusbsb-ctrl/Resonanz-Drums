#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

namespace rzui
{
const juce::Colour bg       { 0xff0b0d12 };
const juce::Colour panel    { 0xff141821 };
const juce::Colour stroke   { 0xff262c3a };
const juce::Colour cyan     { 0xff35d6ff };
const juce::Colour amber    { 0xffffa53a };
const juce::Colour text     { 0xffe8ecf4 };
const juce::Colour textDim  { 0xff7d8699 };

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

class Pad : public juce::Component
{
public:
    std::function<void()> onHit;
    juce::String label, note;
    bool selected = false;
    float flash = 0.f;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onHit) onHit(); }
};

struct Knob
{
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label label;
};
} // namespace rzui

class ResonanzDrumsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ResonanzDrumsEditor (ResonanzDrumsProcessor&);
    ~ResonanzDrumsEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectPiece (int piece);
    void setupKnob (rzui::Knob&, const juce::String& name);

    ResonanzDrumsProcessor& proc;
    rzui::LookAndFeel lnf;
    juce::Image drumImage;
    juce::Rectangle<int> imageArea, controlArea;

    std::array<rzui::Pad, rz::numPieces> pads;
    int selected = 0;

    rzui::Knob tune, decay, tone, level, hardness, position, master;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> aTune, aDecay, aTone, aLevel, aHard, aPos, aMaster;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzDrumsEditor)
};
