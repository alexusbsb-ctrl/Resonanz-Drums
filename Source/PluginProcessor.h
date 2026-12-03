#pragma once
#include "JuceHeader.h"
#include "DrumModel.h"

class ResonanzProcessor : public juce::AudioProcessor
{
public:
    ResonanzProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Resonanz Drums"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState; // pads in the UI inject notes here
    std::atomic<int> lastHit { -1 };
    static int noteFor (DrumType t);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static constexpr int numVoices = 24;
    std::array<DrumVoice, numVoices> voices;
    std::array<float, numVoices> pans {};
    int nextVoice = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzProcessor)
};
