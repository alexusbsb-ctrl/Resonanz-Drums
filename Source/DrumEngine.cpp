#include "DrumEngine.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace resonanz
{
namespace
{
constexpr double pi = 3.14159265358979323846;
// Circular membrane eigenfrequencies: roots of Bessel functions / first root.
constexpr std::array<double, modeCount> membraneRatios
    { 1.0, 1.5933, 2.1355, 2.2954, 2.6531, 2.9173, 3.1555, 3.5001, 3.5985, 3.6527, 4.0589, 4.2304 };
// Inharmonic plate modes approximate a bent metallic cymbal rather than a harmonic oscillator.
constexpr std::array<double, modeCount> plateRatios
    { 1.0, 1.342, 1.927, 2.381, 2.997, 3.614, 4.127, 4.893, 5.721, 6.437, 7.319, 8.173 };
struct Material { double fundamental, decaySeconds, noise, pan; bool metal; };
// Clap and shaker are excited noise sources (hand/bead collisions) without a resonant body.
// Crash 2: rises ~30 dB over crash2SwellSeconds, then a dark-ish crash with a ~1.5 s tail.
constexpr double crash2SwellSeconds = 1.2;
constexpr double crash2SwellStart = 0.03;
constexpr std::array<Material, instrumentCount> materials {{
    { 52.0, 0.62, 0.075, 0.0, false }, { 175.0, 0.32, 0.65, 0.0, false },
    { 104.0, 0.62, 0.075, 0.28, false }, { 155.0, 0.48, 0.075, -0.28, false },
    { 730.0, 0.075, 0.32, -0.25, true }, { 730.0, 0.72, 0.25, -0.25, true },
    { 310.0, 2.6, 0.35, -0.42, true }, { 490.0, 1.6, 0.13, 0.42, true },
    { 380.0, 1.5, 0.45, 0.55, true }, { 1100.0, 0.24, 1.6, 0.12, false }, { 6000.0, 0.13, 1.1, -0.5, false }
}};
float safeValue(float input, float fallback, float minimum, float maximum) noexcept
{
    return std::isfinite(input) ? std::clamp(input, minimum, maximum) : fallback;
}
}

double DrumEngine::Mode::next() noexcept
{
    const double value = current;
    const double updated = coefficient * current - radiusSquared * previous;
    previous = current;
    current = updated;
    return value;
}
float DrumEngine::Voice::noise() noexcept
{
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return static_cast<float>(static_cast<double>(randomState) / 2147483648.0 - 1.0);
}
void DrumEngine::prepare(double sampleRate) noexcept
{
    rate = std::isfinite(sampleRate) ? std::clamp(sampleRate, 8000.0, 192000.0) : 44100.0;
    reset();
}
void DrumEngine::reset() noexcept
{
    for (auto& voice : voices) { voice = Voice {}; }
    serial = 0;
}
void DrumEngine::setParameters(const Parameters& parameters) noexcept
{
    settings.tuning = safeValue(parameters.tuning, 1.0f, 0.5f, 2.0f);
    settings.decay = safeValue(parameters.decay, 1.0f, 0.15f, 2.5f);
    settings.strike = safeValue(parameters.strike, 0.5f, 0.0f, 1.0f);
    settings.sensitivity = safeValue(parameters.sensitivity, 0.5f, 0.0f, 1.0f);
    for (std::size_t i = 0; i < instrumentCount; ++i)
    { settings.levels[i] = safeValue(parameters.levels[i], 0.7f, 0.0f, 1.0f); }
}
int DrumEngine::instrumentForNote(int note) noexcept
{
    switch (note)
    {
        case 35: case 36: return 0;
        case 38: case 40: return 1;
        case 41: case 43: case 45: return 2;
        case 47: case 48: case 50: return 3;
        case 42: case 44: return 4;
        case 46: return 5;
        case 49: case 57: return 6;
        case 51: case 59: return 7;
        case 55: return 8;
        case 39: return 9;
        case 54: case 69: case 70: case 82: return 10;
        default: return -1;
    }
}
void DrumEngine::noteOn(int midiNote, float velocity) noexcept
{
    const int index = instrumentForNote(midiNote);
    if (index >= 0) { trigger(static_cast<Instrument>(index), velocity); }
}
void DrumEngine::trigger(Instrument instrument, float velocity) noexcept
{
    const auto index = static_cast<std::size_t>(instrument);
    if (index >= instrumentCount || !std::isfinite(velocity) || velocity <= 0.0f) { return; }
    if (instrument == Instrument::closedHat)
    {
        for (auto& voice : voices)
        {
            if (voice.active && voice.instrument == Instrument::openHat)
            { voice.chokeDecay = std::exp(-6.907755 / (0.025 * rate)); }
        }
    }
    auto* chosen = &voices.front();
    for (auto& voice : voices)
    {
        if (!voice.active) { chosen = &voice; break; }
        if (voice.energy < chosen->energy) { chosen = &voice; }
    }
    *chosen = Voice {};
    auto& voice = *chosen;
    const auto& material = materials[index];
    // Sensitivity bends the velocity curve (2.0 -> 0.7; 0.5 keeps the original 1.35)
    // so light hits speak immediately instead of fading in under the mix.
    const double curve = 2.0 - 1.3 * settings.sensitivity;
    const double amplitude = std::pow(static_cast<double>(std::min(velocity, 1.0f)), curve) * 0.62;
    const double lifetime = material.decaySeconds * settings.decay;
    const auto& ratios = material.metal ? plateRatios : membraneRatios;
    voice.instrument = instrument;
    voice.active = true;
    voice.energy = static_cast<float>(amplitude);
    voice.remainingSamples = static_cast<std::uint32_t>((lifetime + 0.1) * rate);
    ++serial;
    voice.randomState = (serial * 747796405u + 2891336453u) | 1u;
    voice.panLeft = std::sqrt(0.5 * (1.0 - material.pan));
    voice.panRight = std::sqrt(0.5 * (1.0 + material.pan));
    const bool isClap = instrument == Instrument::clap;
    const bool isShaker = instrument == Instrument::shaker;
    voice.noiseOnly = isClap || isShaker;
    double totalWeight = 0.0;
    std::array<double, modeCount> weights {};
    for (std::size_t i = 0; i < modeCount; ++i)
    {
        // Strike position / hardness changes the coupling into upper membrane/plate modes.
        weights[i] = std::pow(static_cast<double>(i + 1), -(1.7 - settings.strike * 0.9));
        totalWeight += weights[i];
    }
    for (std::size_t i = 0; i < modeCount; ++i)
    {
        if (voice.noiseOnly) { break; }
        auto& mode = voice.modes[i];
        const double frequency = material.fundamental * settings.tuning * ratios[i];
        // Never fold a high plate mode back through Nyquist; omit it instead.
        if (frequency >= rate * 0.45) { continue; }
        const double omega = 2.0 * pi * frequency / rate;
        const double modalLifetime = lifetime / (1.0 + static_cast<double>(i) * (material.metal ? 0.1 : 0.23));
        const double radius = std::exp(-6.907755 / (std::max(0.012, modalLifetime) * rate));
        mode.coefficient = 2.0 * radius * std::cos(omega);
        mode.radiusSquared = radius * radius;
        mode.current = amplitude * weights[i] / totalWeight * std::sin(omega);
    }
    const bool isCrash2 = instrument == Instrument::crash2;
    if (isCrash2)
    {
        for (std::size_t i = 0; i < modeCount; ++i)
        { voice.pendingModes[i] = voice.modes[i].current; voice.modes[i].current = 0.0; }
        voice.swellSamples = std::max<std::uint32_t>(1, static_cast<std::uint32_t>(crash2SwellSeconds * rate));
        voice.remainingSamples += voice.swellSamples;
    }
    const double noiseLifetime = isClap ? lifetime : isShaker ? lifetime :
                                instrument == Instrument::snare ? lifetime * 0.85 :
                                material.metal ? lifetime * 0.35 : 0.018;
    voice.noiseEnvelope = amplitude * material.noise * (0.5 + settings.strike);
    voice.noiseDecay = std::exp(-6.907755 / (std::max(0.01, noiseLifetime) * rate));
    // Sub-3 ms transient click: makes the onset perceptually sharper at high sensitivity.
    const double clickAmount = std::max(0.0, static_cast<double>(settings.sensitivity) - 0.5) * 2.0;
    voice.clickEnvelope = amplitude * clickAmount * (material.metal ? 0.35 : 0.9);
    voice.clickDecay = std::exp(-6.907755 / (0.003 * rate));
    if (isCrash2)
    {
        voice.swellPeak = voice.noiseEnvelope;
        voice.swellNoiseDecay = voice.noiseDecay;
        voice.noiseEnvelope = voice.swellPeak * crash2SwellStart;
        voice.swellGrowth = std::exp(std::log(1.0 / crash2SwellStart) / static_cast<double>(voice.swellSamples));
        voice.noiseDecay = voice.swellGrowth;
        voice.clickEnvelope = 0.0;
    }
    const double lowCut = isClap ? 750.0 : isShaker ? 4500.0 : material.metal ? 3000.0 : 950.0;
    const double highCut = isClap ? 2600.0 : isShaker ? 13000.0 : 10000.0;
    voice.lowPole = std::exp(-2.0 * pi * std::min(lowCut, rate * 0.2) / rate);
    voice.highPole = std::exp(-2.0 * pi * std::min(highCut, rate * 0.4) / rate);
    if (isClap)
    {
        // Several hands meet a few ms apart: three short bursts before the main slap.
        voice.burstLevel = voice.noiseEnvelope;
        voice.burstsLeft = 3;
        voice.burstInterval = std::max<std::uint32_t>(1, static_cast<std::uint32_t>(0.010 * rate));
        voice.burstCounter = voice.burstInterval;
        voice.noiseEnvelope = voice.burstLevel * 0.8;
        voice.noiseDecay = std::exp(-6.907755 / (0.007 * rate));
    }
}
StereoSample DrumEngine::nextSample() noexcept
{
    std::array<StereoSample, instrumentCount> unused {};
    return nextSample(unused);
}
StereoSample DrumEngine::nextSample(std::array<StereoSample, instrumentCount>& perInstrument) noexcept
{
    for (auto& bus : perInstrument) { bus = {}; }
    double left = 0.0, right = 0.0;
    for (auto& voice : voices)
    {
        if (!voice.active) { continue; }
        double value = 0.0;
        for (auto& mode : voice.modes) { value += mode.next(); }
        const double noise = voice.noise();
        voice.lowNoise = (1.0 - voice.lowPole) * noise + voice.lowPole * voice.lowNoise;
        voice.highNoise = (1.0 - voice.highPole) * noise + voice.highPole * voice.highNoise;
        value += (voice.highNoise - voice.lowNoise) * voice.noiseEnvelope;
        voice.noiseEnvelope *= voice.noiseDecay;
        if (voice.swellSamples > 0 && --voice.swellSamples == 0)
        {
            // Swell peak: the plate is struck and rings out with the normal crash decay.
            for (std::size_t i = 0; i < modeCount; ++i) { voice.modes[i].current = voice.pendingModes[i]; }
            voice.noiseEnvelope = voice.swellPeak;
            voice.noiseDecay = voice.swellNoiseDecay;
        }
        if (voice.burstsLeft > 0 && --voice.burstCounter == 0)
        {
            --voice.burstsLeft;
            voice.burstCounter = voice.burstInterval;
            voice.noiseEnvelope = voice.burstLevel * (voice.burstsLeft == 0 ? 1.0 : 0.8);
            const double lifetime = voice.burstsLeft == 0 ? materials[9].decaySeconds * settings.decay : 0.007;
            voice.noiseDecay = std::exp(-6.907755 / (std::max(0.007, lifetime) * rate));
        }
        if (voice.clickEnvelope > 1.0e-7)
        {
            voice.clickLow = 0.6 * voice.clickLow + 0.4 * noise;
            value += (noise - voice.clickLow) * voice.clickEnvelope;
            voice.clickEnvelope *= voice.clickDecay;
        }
        voice.choke *= voice.chokeDecay;
        value *= voice.choke * settings.levels[static_cast<std::size_t>(voice.instrument)];
        voice.energy = static_cast<float>(0.995 * voice.energy + 0.005 * std::abs(value));
        left += value * voice.panLeft;
        right += value * voice.panRight;
        auto& bus = perInstrument[static_cast<std::size_t>(voice.instrument)];
        bus.left += static_cast<float>(value * voice.panLeft);
        bus.right += static_cast<float>(value * voice.panRight);
        --voice.remainingSamples;
        if (voice.remainingSamples == 0 || voice.choke < 0.0001) { voice.active = false; }
    }
    return { static_cast<float>(left), static_cast<float>(right) };
}
std::size_t DrumEngine::activeVoices() const noexcept
{
    std::size_t count = 0;
    for (const auto& voice : voices) { if (voice.active) { ++count; } }
    return count;
}
}
