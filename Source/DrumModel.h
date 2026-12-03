#pragma once
#include "JuceHeader.h"
#include <array>
#include <cmath>

// Physical Modeling: modal synthesis (bank of damped resonators = vibrating membrane/plate modes)
// excited by a mallet model (impulse + filtered noise burst), plus snare-wire and pitch-glide models.
enum class DrumType { Kick, Snare, TomLow, TomMid, TomHigh, HatClosed, HatOpen, Crash, Ride };

struct Mode
{
    float freq = 100, amp = 0, decay = 0.5f;
    float y1 = 0, y2 = 0, a1 = 0, a2 = 0, gain = 0;
    void setCoeffs (float f, float sr)
    {
        f = juce::jlimit (20.0f, sr * 0.45f, f);
        const float r = std::exp (-1.0f / (decay * sr));
        a1 = 2.0f * r * std::cos (juce::MathConstants<float>::twoPi * f / sr);
        a2 = -r * r;
        gain = (1.0f - r);
    }
    float process (float x) { const float y = gain * x + a1 * y1 + a2 * y2; y2 = y1; y1 = y; return y; }
};

struct DrumParams { float tension = 0.5f, damping = 0.5f, position = 0.3f, material = 0.5f, snares = 0.6f; };

class DrumVoice
{
public:
    static constexpr int N = 16;
    void prepare (double sampleRate) { sr = (float) sampleRate; }
    bool active() const { return env > 1.0e-5f || excite > 0 || bodyEnv > 1.0e-5f; }

    void trigger (DrumType t, float velocity, const DrumParams& p)
    {
        type = t; vel = velocity; params = p;
        // Bessel-function zeros ratios for circular membrane (0,1),(1,1),(2,1),(0,2),(3,1)...
        static const float membrane[N] = { 1.0f, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f,
                                           3.600f, 3.652f, 4.060f, 4.154f, 4.601f, 4.832f, 4.903f, 5.131f };
        // Inharmonic plate ratios for cymbals
        static const float plate[N] = { 1.0f, 1.47f, 1.83f, 2.31f, 2.74f, 3.17f, 3.56f, 4.03f,
                                        4.41f, 4.97f, 5.43f, 5.89f, 6.37f, 6.92f, 7.48f, 8.11f };
        float base = 60, dec = 0.4f; bool cym = false;
        switch (t)
        {
            case DrumType::Kick:      base = 48;  dec = 0.45f; break;
            case DrumType::Snare:     base = 185; dec = 0.18f; break;
            case DrumType::TomLow:    base = 90;  dec = 0.55f; break;
            case DrumType::TomMid:    base = 125; dec = 0.45f; break;
            case DrumType::TomHigh:   base = 170; dec = 0.38f; break;
            case DrumType::HatClosed: base = 3200; dec = 0.05f; cym = true; break;
            case DrumType::HatOpen:   base = 3200; dec = 0.45f; cym = true; break;
            case DrumType::Crash:     base = 900;  dec = 1.6f;  cym = true; break;
            case DrumType::Ride:      base = 1400; dec = 2.2f;  cym = true; break;
        }
        base *= std::pow (2.0f, (p.tension - 0.5f) * 1.5f);
        dec  *= juce::jmap (1.0f - p.damping, 0.3f, 2.0f);
        baseFreq = base;
        // A dedicated low-frequency resonator gives kick and toms a recognizable drum body.
        bodyPhase = 0.0f;
        bodyFreq = (t == DrumType::Kick ? 92.0f : base * 1.12f);
        bodyTargetFreq = (t == DrumType::Kick ? 48.0f : base);
        bodyEnv = (cym ? 0.0f : 1.0f);
        bodyDecay = std::exp (-1.0f / ((t == DrumType::Kick ? 0.34f : (t == DrumType::Snare ? 0.13f : dec * 0.78f)) * sr));
        noiseLP = 0.0f;
        for (int k = 0; k < N; ++k)
        {
            auto& m = modes[k];
            m.freq = base * (cym ? plate[k] : membrane[k]);
            // strike position: centre favours fundamental, edge excites higher modes
            const float pos = std::abs (std::sin (juce::MathConstants<float>::pi * (k + 1) * (0.05f + p.position * 0.45f)));
            const float bright = std::pow (juce::jmap (p.material, 0.35f, 0.9f), (float) k);
            m.amp = (k == 0 ? 1.0f : pos * bright) * (cym ? 0.8f : 1.0f);
            m.decay = dec / (1.0f + k * (cym ? 0.08f : 0.35f));
            m.y1 = m.y2 = 0;
            m.setCoeffs (m.freq, sr);
        }
        glide = (t == DrumType::Kick) ? 1.8f : (cym ? 0.0f : 0.25f);
        excite = (int) (sr * (cym ? 0.004f : 0.002f));
        exciteLen = excite;
        env = 1.0f;
        noiseEnv = (t == DrumType::Snare) ? p.snares : (cym ? 0.6f : 0.05f);
        noiseDecay = std::exp (-1.0f / ((cym ? dec * 0.5f : 0.12f) * sr));
        lp = bp1 = bp2 = 0;
        counter = 0;
    }

    float render()
    {
        // pitch glide (membrane tension drop after impact)
        if ((counter++ & 15) == 0 && glide > 0.001f)
        {
            glide *= 0.92f;
            const float ratio = 1.0f + glide;
            for (auto& m : modes) m.setCoeffs (m.freq * ratio, sr);
        }
        // mallet excitation: raised-cosine pulse + noise
        float x = 0;
        if (excite > 0)
        {
            const float ph = 1.0f - (float) excite / (float) exciteLen;
            const float hard = juce::jmap (params.material, 0.2f, 1.0f);
            x = (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * ph)) * (1.0f - hard)
              + (rnd.nextFloat() * 2.0f - 1.0f) * hard;
            x *= vel * 40.0f;
            --excite;
        }
        float out = 0.0f;
        for (auto& m : modes) out += m.amp * m.process (x);

        // Tuned membrane body: a short pitch fall on the kick creates the familiar beater thump.
        if (bodyEnv > 1.0e-6f)
        {
            const float pitchSlew = (type == DrumType::Kick ? 0.0018f : 0.0008f);
            bodyFreq += (bodyTargetFreq - bodyFreq) * pitchSlew;
            bodyPhase += juce::MathConstants<float>::twoPi * bodyFreq / sr;
            if (bodyPhase >= juce::MathConstants<float>::twoPi) bodyPhase -= juce::MathConstants<float>::twoPi;
            const float bodyLevel = (type == DrumType::Kick ? 1.65f : (type == DrumType::Snare ? 0.48f : 0.9f));
            out += std::sin (bodyPhase) * bodyEnv * bodyLevel * vel;
            bodyEnv *= bodyDecay;
        }
        // snare wires / cymbal shimmer: noise modulated by membrane energy, bandpassed
        const float white = rnd.nextFloat() * 2.0f - 1.0f;
        noiseLP += (type == DrumType::Snare ? 0.075f : 0.22f) * (white - noiseLP);
        const float n = (type == DrumType::Snare ? (white - noiseLP) * 0.72f + noiseLP * 0.22f : white - noiseLP);
        noiseEnv *= noiseDecay;
        if (type == DrumType::Snare || type >= DrumType::HatClosed)
            out += n * noiseEnv * vel * (type == DrumType::Snare ? 2.8f : 1.9f);
        lp = 0.999f * lp + 0.001f * std::abs (out);
        env = juce::jmax (lp, std::abs (noiseEnv), excite > 0 ? 1.0f : 0.0f);
        return std::tanh (out * 0.8f);
    }

    DrumType type = DrumType::Kick;
private:
    std::array<Mode, N> modes;
    DrumParams params;
    juce::Random rnd;
    float sr = 44100, vel = 1, env = 0, glide = 0, baseFreq = 60;
    float bodyPhase = 0, bodyFreq = 60, bodyTargetFreq = 60, bodyEnv = 0, bodyDecay = 0.999f;
    float noiseEnv = 0, noiseDecay = 0.99f, noiseLP = 0, lp = 0, bp1 = 0, bp2 = 0;
    int excite = 0, exciteLen = 1;
    unsigned counter = 0;
};
