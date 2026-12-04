#include "DrumEngine.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

namespace
{
void check(bool condition, const std::string& rule)
{
    if (!condition) { std::cerr << "FAIL: " << rule << '\n'; std::exit(EXIT_FAILURE); }
}
double energy(resonanz::DrumEngine& engine, int samples)
{
    double result = 0.0;
    for (int i = 0; i < samples; ++i)
    {
        const auto sample = engine.nextSample();
        check(std::isfinite(sample.left) && std::isfinite(sample.right), "finite audio");
        result += sample.left * sample.left + sample.right * sample.right;
    }
    return result;
}
double hitEnergy(float velocity)
{
    resonanz::DrumEngine engine;
    engine.prepare(48000);
    engine.noteOn(36, velocity);
    return energy(engine, 4800);
}
}
int main()
{
    using resonanz::DrumEngine;
    const int notes[] = {35,36,38,40,41,43,45,47,48,50,42,44,46,49,57,51,59,55,39,54,69,70,82};
    const int expected[] = {0,0,1,1,2,2,2,3,3,3,4,4,5,6,6,7,7,8,9,10,10,10,10};
    for (std::size_t i = 0; i < std::size(notes); ++i)
    { check(DrumEngine::instrumentForNote(notes[i]) == expected[i], "GM drum mapping " + std::to_string(notes[i])); }
    check(DrumEngine::instrumentForNote(60) == -1, "unmapped notes ignored");
    DrumEngine engine;
    engine.prepare(48000);
    check(energy(engine, 256) == 0.0, "silence before note on");
    engine.noteOn(60, 1.0f);
    engine.noteOn(36, 0.0f);
    check(engine.activeVoices() == 0, "unmapped and zero velocity do not allocate");
    for (int note : notes)
    {
        engine.reset();
        engine.noteOn(note, 0.8f);
        check(energy(engine, 9600) > 0.00001, "every GM instrument generates sound");
        energy(engine, 48000 * 7);
        check(engine.activeVoices() == 0, "all voices decay to inactive");
    }
    check(hitEnergy(1.0f) > hitEnergy(0.25f) * 10.0, "MIDI velocity controls excitation energy");
    engine.reset();
    for (int i = 0; i < 100; ++i) { engine.noteOn(49, 1.0f); }
    check(engine.activeVoices() == 32, "32 voice limit and voice stealing");
    engine.reset();
    engine.noteOn(46, 1.0f);
    energy(engine, 2400);
    engine.noteOn(42, 1.0f);
    energy(engine, 4800);
    check(engine.activeVoices() == 1, "closed hat chokes open hat within 100 ms, leaving only closed hat");
    energy(engine, 4800);
    check(engine.activeVoices() == 0, "closed hat also finishes its decay");
    for (const double rate : {8000.0, 44100.0, 48000.0, 96000.0, 192000.0})
    {
        engine.prepare(rate);
        resonanz::Parameters parameters;
        parameters.tuning = 2.0f;
        parameters.decay = 2.5f;
        parameters.strike = 1.0f;
        engine.setParameters(parameters);
        for (int note : notes) { engine.noteOn(note, 1.0f); }
        check(energy(engine, static_cast<int>(rate * 0.1)) > 0.01, "extreme parameters across sample rates");
        parameters.tuning = 0.5f;
        parameters.decay = 0.15f;
        engine.reset();
        engine.setParameters(parameters);
        engine.noteOn(36, 1.0f);
        check(energy(engine, static_cast<int>(rate * 0.1)) > 0.0001, "minimum tuning and decay");
    }
    engine.prepare(std::numeric_limits<double>::quiet_NaN());
    resonanz::Parameters invalid;
    invalid.tuning = std::numeric_limits<float>::infinity();
    invalid.decay = std::numeric_limits<float>::quiet_NaN();
    invalid.strike = -100.0f;
    engine.setParameters(invalid);
    engine.noteOn(38, std::numeric_limits<float>::quiet_NaN());
    check(engine.activeVoices() == 0, "invalid velocity ignored");
    engine.noteOn(38, 1.0f);
    check(energy(engine, 4410) > 0.0, "non-finite parameters replaced safely");
    engine.reset();
    check(energy(engine, 512) == 0.0 && engine.activeVoices() == 0, "panic clears all tails");
    {
        // Higher sensitivity: soft hits louder and a stronger first millisecond.
        const auto onset = [](float sensitivity, float velocity)
        {
            DrumEngine e; e.prepare(48000.0);
            resonanz::Parameters p; p.sensitivity = sensitivity; e.setParameters(p);
            e.noteOn(38, velocity);
            double sum = 0.0;
            for (int i = 0; i < 48; ++i) { const auto s = e.nextSample(); sum += std::abs(s.left) + std::abs(s.right); }
            return sum;
        };
        check(onset(1.0f, 0.3f) > onset(0.0f, 0.3f) * 1.5, "sensitivity boosts soft-hit onset");
        check(onset(1.0f, 1.0f) > onset(0.5f, 1.0f), "sensitivity sharpens full-velocity attack");
    }
    {
        // Crash 2 swells up to its hit about 1.2 s after the note, like the Shady Crash reference.
        DrumEngine e; e.prepare(48000.0);
        e.noteOn(55, 1.0f);
        const double early = energy(e, 4800);
        energy(e, 48000 - 4800);
        const double nearPeak = energy(e, 4800);
        check(nearPeak > early * 10.0, "crash 2 rises toward its peak instead of starting loud");
    }
    std::cout << "PASS: MIDI mapping, physical excitation, velocity, decay, polyphony, hat choke, sample rates and invalid inputs\n";
    return EXIT_SUCCESS;
}
