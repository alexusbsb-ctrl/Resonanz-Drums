#pragma once
#include "PluginProcessor.h"
#include <array>
#include <memory>

namespace resonanz::ui
{
struct Palette
{
    static juce::Colour background() { return juce::Colour(0xff0d0b0a); }
    static juce::Colour panel() { return juce::Colour(0xc0141010); }
    static juce::Colour foreground() { return juce::Colour(0xffeef3ef); }
    static juce::Colour muted() { return juce::Colour(0xffc9b8a8); }
    static juce::Colour accent() { return juce::Colour(0xffff7a1a); }
    static juce::Colour track() { return juce::Colour(0xff4a3a30); }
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
    bool keyPressed(const juce::KeyPress&) override;
    bool keyStateChanged(bool isKeyDown) override;
    void mouseDown(const juce::MouseEvent&) override;
private:
    static constexpr std::array<char, resonanz::instrumentCount> keyMap {'A','S','D','F','G','H','J','K','Z','X','C'};
    std::array<bool, resonanz::instrumentCount> keyHeld {};
    void triggerFromKeyboard(std::size_t index);
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    ResonanzDrumsProcessor& processor;
    resonanz::ui::InstrumentLookAndFeel lookAndFeel;
    std::array<juce::TextButton, resonanz::instrumentCount> pads;
    std::array<juce::Slider, resonanz::instrumentCount> levels;
    std::array<juce::Label, resonanz::instrumentCount> midiLabels;
    std::array<std::unique_ptr<Attachment>, resonanz::instrumentCount> levelAttachments;
    std::array<juce::Slider, resonanz::instrumentCount> eqs;
    std::array<juce::Slider, resonanz::instrumentCount> comps;
    std::array<std::unique_ptr<Attachment>, resonanz::instrumentCount> eqAttachments;
    std::array<std::unique_ptr<Attachment>, resonanz::instrumentCount> compAttachments;
    class DrumKeyboard final : public juce::MidiKeyboardComponent
    {
    public:
        using juce::MidiKeyboardComponent::MidiKeyboardComponent;
        juce::String getWhiteNoteText(int note) override;
    };
    DrumKeyboard pianoKeyboard { processor.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard };
    juce::Image background;
    juce::ComboBox presetBox;
    juce::Label presetLabel;
    std::array<juce::Slider, 5> globalControls;
    std::array<juce::Label, 5> globalLabels;
    std::array<std::unique_ptr<Attachment>, 5> globalAttachments;
    void setupSlider(juce::Slider& slider);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzDrumsEditor)
};
