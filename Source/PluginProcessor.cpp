#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

const std::array<const char*, resonanz::instrumentCount> ResonanzDrumsProcessor::levelIds
    { "kickLevel", "snareLevel", "lowTomLevel", "highTomLevel", "closedHatLevel", "openHatLevel", "crashLevel", "rideLevel" };

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzDrumsProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID {"tuning", 1}, "Tuning",
               juce::NormalisableRange<float>(-12.0f, 12.0f, 0.01f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID {"decay", 1}, "Decay",
               juce::NormalisableRange<float>(0.15f, 2.5f, 0.01f), 1.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID {"strike", 1}, "Strike hardness",
               juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID {"master", 1}, "Master dB",
               juce::NormalisableRange<float>(-60.0f, 6.0f, 0.01f), -3.0f));
    constexpr std::array<float, resonanz::instrumentCount> defaults {0.8f,0.7f,0.7f,0.7f,0.5f,0.5f,0.5f,0.5f};
    constexpr std::array<const char*, resonanz::instrumentCount> names
        { "Kick level", "Snare level", "Low tom level", "High tom level", "Closed hat level", "Open hat level", "Crash level", "Ride level" };
    for (std::size_t i = 0; i < levelIds.size(); ++i)
    {
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID {levelIds[i], 1}, names[i],
                   juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), defaults[i]));
    }
    return layout;
}
ResonanzDrumsProcessor::ResonanzDrumsProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "ResonanzDrumsState", createParameters())
{
    tuneValue = parameters.getRawParameterValue("tuning");
    decayValue = parameters.getRawParameterValue("decay");
    strikeValue = parameters.getRawParameterValue("strike");
    masterValue = parameters.getRawParameterValue("master");
    for (std::size_t i = 0; i < levelValues.size(); ++i)
    { levelValues[i] = parameters.getRawParameterValue(levelIds[i]); }
}
void ResonanzDrumsProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);
    engine.prepare(sampleRate);
    pendingPads.store(0, std::memory_order_relaxed);
    masterGain.reset(sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(masterValue->load()));
}
void ResonanzDrumsProcessor::releaseResources()
{
    engine.reset();
    pendingPads.store(0, std::memory_order_relaxed);
}
bool ResonanzDrumsProcessor::isBusesLayoutSupported(const BusesLayout& layout) const
{
    return layout.getMainInputChannelSet().isDisabled()
        && layout.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}
void ResonanzDrumsProcessor::queuePad(std::size_t index) noexcept
{
    if (index < resonanz::instrumentCount)
    { pendingPads.fetch_or(1u << static_cast<unsigned int>(index), std::memory_order_relaxed); }
}
void ResonanzDrumsProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    resonanz::Parameters values;
    values.tuning = std::pow(2.0f, tuneValue->load() / 12.0f);
    values.decay = decayValue->load();
    values.strike = strikeValue->load();
    for (std::size_t i = 0; i < levelValues.size(); ++i) { values.levels[i] = levelValues[i]->load(); }
    engine.setParameters(values);
    masterGain.setTargetValue(juce::Decibels::decibelsToGain(masterValue->load()));
    const auto pads = pendingPads.exchange(0, std::memory_order_relaxed);
    for (std::size_t i = 0; i < resonanz::instrumentCount; ++i)
    {
        if ((pads & (1u << static_cast<unsigned int>(i))) != 0)
        { engine.trigger(static_cast<resonanz::Instrument>(i), 0.85f); }
    }
    const int sampleCount = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2) { midi.clear(); return; }
    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getWritePointer(1);
    int rendered = 0;
    const auto renderUntil = [&](int end)
    {
        for (; rendered < end; ++rendered)
        {
            const auto sample = engine.nextSample();
            const float gain = masterGain.getNextValue();
            // Smooth saturation is a bounded safety stage, not an output normalization AGC.
            left[rendered] = std::tanh(sample.left * gain);
            right[rendered] = std::tanh(sample.right * gain);
        }
    };
    for (const auto metadata : midi)
    {
        renderUntil(std::clamp(metadata.samplePosition, rendered, sampleCount));
        const auto message = metadata.getMessage();
        if (message.isNoteOn()) { engine.noteOn(message.getNoteNumber(), message.getFloatVelocity()); }
        else if (message.isAllSoundOff() || message.isAllNotesOff()) { engine.reset(); }
    }
    renderUntil(sampleCount);
    midi.clear();
}
juce::AudioProcessorEditor* ResonanzDrumsProcessor::createEditor()
{ return new ResonanzDrumsEditor(*this); }
void ResonanzDrumsProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    const auto xml = parameters.copyState().createXml();
    if (xml != nullptr) { copyXmlToBinary(*xml, destination); }
}
void ResonanzDrumsProcessor::setStateInformation(const void* data, int size)
{
    const auto xml = getXmlFromBinary(data, size);
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
    { parameters.replaceState(juce::ValueTree::fromXml(*xml)); }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{ return new ResonanzDrumsProcessor(); }
