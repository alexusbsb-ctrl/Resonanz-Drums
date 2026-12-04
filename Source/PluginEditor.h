#pragma once
#include "PluginProcessor.h"
#include <array>
#include <memory>

namespace resonanz::ui
{
struct Palette
{
    static juce::Colour background() { return juce::Colour(0xff141817); }
    static juce::Colour panel() { return juce::Colour(0xff202724); }
    static juce::Colour foreground() { return juce::Colour(0xffeef3ef); }
    static juce::Colour muted() { return juce::Colour(0xff9dafA4); }
    static juce::Colour accent() { return juce::Colour(0xffb8ed71); }
    static juce::Colour track() { return juce::Colour(0xff39463e); }
};
class InstrumentLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    InstrumentLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
};
}
class ResonanzDrumsEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ResonanzDrumsEditor(ResonanzDrumsProcessor&);
    ~ResonanzDrumsEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    ResonanzDrumsProcessor& processor;
    resonanz::ui::InstrumentLookAndFeel lookAndFeel;
    std::array<juce::TextButton, resonanz::instrumentCount> pads;
    std::array<juce::Slider, resonanz::instrumentCount> levels;
    std::array<juce::Label, resonanz::instrumentCount> midiLabels;
    std::array<std::unique_ptr<Attachment>, resonanz::instrumentCount> levelAttachments;
    std::array<juce::Slider, 4> globalControls;
    std::array<juce::Label, 4> globalLabels;
    std::array<std::unique_ptr<Attachment>, 4> globalAttachments;
    void setupSlider(juce::Slider& slider);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzDrumsEditor)
};
