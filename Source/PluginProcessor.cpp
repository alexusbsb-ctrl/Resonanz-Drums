#include "PluginProcessor.h"
#include "PluginEditor.h"

ResonanzProcessor::ResonanzProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzProcessor::createLayout()
{
    using P = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<P> (juce::ParameterID { "tension", 1 },  "Tension",  0.0f, 1.0f, 0.5f));
    l.add (std::make_unique<P> (juce::ParameterID { "damping", 1 },  "Damping",  0.0f, 1.0f, 0.45f));
    l.add (std::make_unique<P> (juce::ParameterID { "position", 1 }, "Strike Position", 0.0f, 1.0f, 0.3f));
    l.add (std::make_unique<P> (juce::ParameterID { "material", 1 }, "Mallet Hardness", 0.0f, 1.0f, 0.5f));
    l.add (std::make_unique<P> (juce::ParameterID { "snares", 1 },   "Snare Wires", 0.0f, 1.0f, 0.6f));
    l.add (std::make_unique<P> (juce::ParameterID { "gain", 1 },     "Master", -24.0f, 6.0f, 0.0f));
    return l;
}

void ResonanzProcessor::prepareToPlay (double sr, int) { for (auto& v : voices) v.prepare (sr); }

int ResonanzProcessor::noteFor (DrumType t)
{
    switch (t) { case DrumType::Kick: return 36; case DrumType::Snare: return 38; case DrumType::TomLow: return 43;
        case DrumType::TomMid: return 47; case DrumType::TomHigh: return 50; case DrumType::HatClosed: return 42;
        case DrumType::HatOpen: return 46; case DrumType::Crash: return 49; case DrumType::Ride: return 51; }
    return 36;
}

static bool typeForNote (int n, DrumType& t, float& pan)
{
    switch (n)
    {
        case 35: case 36: t = DrumType::Kick; pan = 0.0f; return true;
        case 37: case 38: case 40: t = DrumType::Snare; pan = -0.1f; return true;
        case 41: case 43: t = DrumType::TomLow; pan = 0.35f; return true;
        case 45: case 47: t = DrumType::TomMid; pan = 0.1f; return true;
        case 48: case 50: t = DrumType::TomHigh; pan = -0.2f; return true;
        case 42: case 44: t = DrumType::HatClosed; pan = -0.4f; return true;
        case 46: t = DrumType::HatOpen; pan = -0.4f; return true;
        case 49: case 57: t = DrumType::Crash; pan = -0.5f; return true;
        case 51: case 53: case 59: t = DrumType::Ride; pan = 0.5f; return true;
        default: return false;
    }
}

void ResonanzProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, buffer.getNumSamples(), true);
    DrumParams p { apvts.getRawParameterValue ("tension")->load(), apvts.getRawParameterValue ("damping")->load(),
                   apvts.getRawParameterValue ("position")->load(), apvts.getRawParameterValue ("material")->load(),
                   apvts.getRawParameterValue ("snares")->load() };
    const float gain = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gain")->load()) * 0.5f;
    auto* L = buffer.getWritePointer (0); auto* R = buffer.getWritePointer (1);
    int pos = 0;
    auto renderTo = [&] (int end)
    {
        for (; pos < end; ++pos)
        {
            float l = 0, r = 0;
            for (int i = 0; i < numVoices; ++i)
                if (voices[i].active()) { const float s = voices[i].render(); l += s * (1.0f - pans[i]); r += s * (1.0f + pans[i]); }
            L[pos] = l * gain; R[pos] = r * gain;
        }
    };
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        renderTo (juce::jmin (m.samplePosition, buffer.getNumSamples()));
        DrumType t; float pan;
        if (msg.isNoteOn() && typeForNote (msg.getNoteNumber(), t, pan))
        {
            if (t == DrumType::HatClosed) // choke open hi-hat
                for (auto& v : voices) if (v.type == DrumType::HatOpen && v.active()) v.trigger (DrumType::HatClosed, 0.0001f, p);
            voices[nextVoice].trigger (t, msg.getFloatVelocity(), p);
            pans[nextVoice] = pan;
            nextVoice = (nextVoice + 1) % numVoices;
            lastHit = (int) t;
        }
    }
    renderTo (buffer.getNumSamples());
}

void ResonanzProcessor::getStateInformation (juce::MemoryBlock& d)
{ if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d); }
void ResonanzProcessor::setStateInformation (const void* data, int size)
{ if (auto x = getXmlFromBinary (data, size)) apvts.replaceState (juce::ValueTree::fromXml (*x)); }

juce::AudioProcessorEditor* ResonanzProcessor::createEditor() { return new ResonanzEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzProcessor(); }
