#pragma once
#include <JuceHeader.h>
#include "DrumEngine.h"
#include "ChannelStrip.h"
#include <array>
#include <atomic>

class ResonanzDrumsProcessor final : public juce::AudioProcessor
{
public:
    ResonanzDrumsProcessor();
    ~ResonanzDrumsProcessor() override = default;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 7.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    void queuePad(std::size_t index) noexcept;
    juce::MidiKeyboardState keyboardState; // on-screen piano keyboard
    juce::AudioProcessorValueTreeState parameters;
    static const std::array<const char*, resonanz::instrumentCount> levelIds;
    static const std::array<const char*, resonanz::instrumentCount> eqIds;
    static const std::array<const char*, resonanz::instrumentCount> compIds;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    resonanz::DrumEngine engine;
    std::array<std::atomic<float>*, resonanz::instrumentCount> levelValues {};
    std::array<std::atomic<float>*, resonanz::instrumentCount> eqValues {};
    std::array<std::atomic<float>*, resonanz::instrumentCount> compValues {};
    std::array<resonanz::ChannelStrip, resonanz::instrumentCount> strips {};
    std::array<resonanz::StereoSample, resonanz::instrumentCount> buses {};
    std::atomic<float>* tuneValue = nullptr;
    std::atomic<float>* decayValue = nullptr;
    std::atomic<float>* strikeValue = nullptr;
    std::atomic<float>* sensitivityValue = nullptr;
    std::atomic<float>* masterValue = nullptr;
    std::atomic<unsigned int> pendingPads {0};
    int currentPreset = 0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGain;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzDrumsProcessor)
};
