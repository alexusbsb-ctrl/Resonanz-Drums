#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace resonanz
{
constexpr std::size_t instrumentCount = 11;
constexpr std::size_t voiceCount = 32;
constexpr std::size_t modeCount = 12;
// Slot 8 was the splash; it is now a second crash modelled on a swelling (reverse-style) crash.
enum class Instrument : std::size_t { kick, snare, lowTom, highTom, closedHat, openHat, crash, ride, crash2, clap, shaker };
struct Parameters
{
    float tuning = 1.0f;
    float decay = 1.0f;
    float strike = 0.5f;
    float sensitivity = 0.5f; // 0 = soft response, 1 = instant, hard-hitting attack
    std::array<float, instrumentCount> levels { 0.8f, 0.7f, 0.7f, 0.7f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.6f, 0.45f };
};
struct StereoSample { float left = 0.0f; float right = 0.0f; };
class DrumEngine
{
public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void setParameters(const Parameters& parameters) noexcept;
    void noteOn(int midiNote, float velocity) noexcept;
    void trigger(Instrument instrument, float velocity) noexcept;
    StereoSample nextSample() noexcept;
    // Same as nextSample, but also writes each instrument's own stereo signal (for per-instrument EQ/compression).
    StereoSample nextSample(std::array<StereoSample, instrumentCount>& perInstrument) noexcept;
    std::size_t activeVoices() const noexcept;
    static int instrumentForNote(int note) noexcept;
private:
    struct Mode
    {
        double coefficient = 0.0, radiusSquared = 0.0;
        double current = 0.0, previous = 0.0;
        double next() noexcept;
    };
    struct Voice
    {
        std::array<Mode, modeCount> modes {};
        Instrument instrument = Instrument::kick;
        std::uint32_t randomState = 1;
        double noiseEnvelope = 0.0, noiseDecay = 0.0, lowNoise = 0.0, highNoise = 0.0;
        double lowPole = 0.0, highPole = 0.0;
        double burstLevel = 0.0;
        std::uint32_t burstsLeft = 0, burstInterval = 0, burstCounter = 0;
        bool noiseOnly = false;
        // Swell: noise rises before the plate is struck; modes wait in pendingModes until then.
        std::uint32_t swellSamples = 0;
        double swellGrowth = 1.0, swellPeak = 0.0, swellNoiseDecay = 0.0;
        std::array<double, modeCount> pendingModes {};
        double clickEnvelope = 0.0, clickDecay = 0.0, clickLow = 0.0;
        double panLeft = 0.707, panRight = 0.707;
        double choke = 1.0, chokeDecay = 1.0;
        float energy = 0.0f;
        std::uint32_t remainingSamples = 0;
        bool active = false;
        float noise() noexcept;
    };
    std::array<Voice, voiceCount> voices {};
    Parameters settings {};
    double rate = 44100.0;
    std::uint32_t serial = 0;
};
}
