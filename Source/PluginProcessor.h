#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "DrumModel.h"

class ResonanzDrumsProcessor : public juce::AudioProcessor
{
public:
    ResonanzDrumsProcessor();
    ~ResonanzDrumsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Resonanz-Drums"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Called from the UI thread when a pad is clicked.
    void triggerPadFromUI (int piece, float velocity = 0.85f);
    // Bitmask of pieces hit since last call (for pad flashing).
    uint32_t fetchHitFlags() { return hitFlags.exchange (0); }

    static juce::String pid (int piece, const char* p) { return juce::String (rz::pieces()[(size_t) piece].id) + "_" + p; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void hit (int piece, float velocity);
    void updateVoiceParams();

    std::array<rz::DrumVoice, rz::numPieces> voices;
    std::array<std::atomic<float>*, rz::numPieces> pTune {}, pDecay {}, pTone {}, pLevel {};
    std::atomic<float>* pHardness = nullptr;
    std::atomic<float>* pPosition = nullptr;
    std::atomic<float>* pMaster = nullptr;

    std::atomic<uint32_t> uiTriggers { 0 };
    std::atomic<uint32_t> hitFlags { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzDrumsProcessor)
};
