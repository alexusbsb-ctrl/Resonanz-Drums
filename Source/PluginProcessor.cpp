#include "PluginProcessor.h"
#include "PluginEditor.h"

ResonanzDrumsProcessor::ResonanzDrumsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < rz::numPieces; ++i)
    {
        pTune[(size_t) i]  = apvts.getRawParameterValue (pid (i, "tune"));
        pDecay[(size_t) i] = apvts.getRawParameterValue (pid (i, "decay"));
        pTone[(size_t) i]  = apvts.getRawParameterValue (pid (i, "tone"));
        pLevel[(size_t) i] = apvts.getRawParameterValue (pid (i, "level"));
    }
    pHardness = apvts.getRawParameterValue ("hardness");
    pPosition = apvts.getRawParameterValue ("position");
    pMaster   = apvts.getRawParameterValue ("master");
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzDrumsProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < rz::numPieces; ++i)
    {
        const juce::String name (rz::pieces()[(size_t) i].name);
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid (i, "tune"), 1 }, name + " Tune",
                                                                 juce::NormalisableRange<float> (-12.f, 12.f, 0.01f), 0.f, "st"));
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid (i, "decay"), 1 }, name + " Decay",
                                                                 juce::NormalisableRange<float> (0.1f, 3.f, 0.001f, 0.5f), 1.f, "x"));
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid (i, "tone"), 1 }, name + " Tone",
                                                                 juce::NormalisableRange<float> (0.f, 1.f), 0.5f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid (i, "level"), 1 }, name + " Level",
                                                                 juce::NormalisableRange<float> (0.f, 1.5f), 0.8f));
    }
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "hardness", 1 }, "Mallet Hardness",
                                                             juce::NormalisableRange<float> (0.f, 1.f), 0.6f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "position", 1 }, "Strike Position",
                                                             juce::NormalisableRange<float> (0.f, 1.f), 0.3f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "master", 1 }, "Master",
                                                             juce::NormalisableRange<float> (-36.f, 6.f, 0.1f), -3.f, "dB"));
    return layout;
}

bool ResonanzDrumsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ResonanzDrumsProcessor::prepareToPlay (double sampleRate, int)
{
    for (int i = 0; i < rz::numPieces; ++i)
        voices[(size_t) i].prepare (sampleRate, rz::pieces()[(size_t) i], 1234u + (unsigned) i * 97u);
    updateVoiceParams();
}

void ResonanzDrumsProcessor::updateVoiceParams()
{
    for (size_t i = 0; i < (size_t) rz::numPieces; ++i)
        voices[i].setParams (pTune[i]->load(), pDecay[i]->load(), pTone[i]->load(), pLevel[i]->load());
}

void ResonanzDrumsProcessor::triggerPadFromUI (int piece, float)
{
    if (piece >= 0 && piece < rz::numPieces)
        uiTriggers.fetch_or (1u << piece);
}

void ResonanzDrumsProcessor::hit (int piece, float velocity)
{
    const auto& d = rz::pieces()[(size_t) piece];
    if (d.chokeGroup != 0)
        for (int j = 0; j < rz::numPieces; ++j)
            if (j != piece && rz::pieces()[(size_t) j].chokeGroup == d.chokeGroup)
                voices[(size_t) j].choke();

    voices[(size_t) piece].trigger (velocity, pHardness->load(), pPosition->load());
    hitFlags.fetch_or (1u << piece);
}

void ResonanzDrumsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    updateVoiceParams();

    const uint32_t pads = uiTriggers.exchange (0);
    for (int i = 0; i < rz::numPieces; ++i)
        if (pads & (1u << i))
            hit (i, 0.85f);

    const float master = juce::Decibels::decibelsToGain (pMaster->load());
    const int numCh = buffer.getNumChannels();
    auto* left = buffer.getWritePointer (0);
    auto* right = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    std::array<float, rz::numPieces> gl {}, gr {};
    for (size_t i = 0; i < (size_t) rz::numPieces; ++i)
    {
        const float a = (rz::pieces()[i].pan + 1.f) * juce::MathConstants<float>::pi * 0.25f;
        gl[i] = std::cos (a);
        gr[i] = std::sin (a);
    }

    auto render = [&] (int start, int end)
    {
        for (int s = start; s < end; ++s)
        {
            float l = 0.f, r = 0.f;
            for (size_t i = 0; i < (size_t) rz::numPieces; ++i)
            {
                if (! voices[i].isActive()) continue;
                const float v = voices[i].process();
                l += v * gl[i];
                r += v * gr[i];
            }
            l = std::tanh (l * master);
            r = std::tanh (r * master);
            if (right != nullptr) { left[s] = l; right[s] = r; }
            else left[s] = 0.5f * (l + r);
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int t = juce::jlimit (0, buffer.getNumSamples(), meta.samplePosition);
        render (pos, t);
        pos = t;
        if (msg.isNoteOn())
        {
            const int piece = rz::pieceForNote (msg.getNoteNumber());
            if (piece >= 0) hit (piece, msg.getFloatVelocity());
        }
    }
    render (pos, buffer.getNumSamples());
}

void ResonanzDrumsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ResonanzDrumsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* ResonanzDrumsProcessor::createEditor() { return new ResonanzDrumsEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzDrumsProcessor(); }
