#pragma once
// Resonanz-Drums - Physical Modeling (modal synthesis) drum engine.
// Each drum is a bank of damped resonators tuned to the vibration modes of a
// circular membrane (Bessel-function zeros) or a free metal plate (inharmonic
// modes). A mallet model (raised-cosine force pulse) excites the bank; the pulse
// width follows mallet hardness, so the spectrum is shaped physically.
#include <array>
#include <cmath>
#include <random>
#include <algorithm>

namespace rz
{
enum class Kind { Membrane, Plate };

struct PieceDef
{
    const char* id;
    const char* name;
    int note;
    Kind kind;
    float baseHz;
    float baseDecay;   // seconds (T60 of the fundamental)
    float noise;       // snare wires / stick noise amount
    float noiseHz;
    float noiseDecay;  // seconds
    float bend;        // pitch drop on attack (membrane tension modulation)
    float pan;         // -1..1
    int chokeGroup;    // 0 = none
};

constexpr int numPieces = 8;

inline const std::array<PieceDef, numPieces>& pieces()
{
    static const std::array<PieceDef, numPieces> p {{
        { "kick",     "KICK",      36, Kind::Membrane,  50.f, 0.55f, 0.06f, 2500.f, 0.010f, 1.40f,  0.00f, 0 },
        { "snare",    "SNARE",     38, Kind::Membrane, 185.f, 0.30f, 0.85f, 4500.f, 0.180f, 0.15f, -0.08f, 0 },
        { "tomhi",    "TOM HI",    48, Kind::Membrane, 210.f, 0.70f, 0.04f, 2000.f, 0.020f, 0.25f, -0.30f, 0 },
        { "tommid",   "TOM MID",   45, Kind::Membrane, 150.f, 0.85f, 0.04f, 1800.f, 0.020f, 0.25f,  0.12f, 0 },
        { "tomlow",   "TOM FLOOR", 41, Kind::Membrane,  95.f, 1.10f, 0.04f, 1500.f, 0.020f, 0.30f,  0.40f, 0 },
        { "hhclosed", "HH CLOSED", 42, Kind::Plate,    430.f, 0.07f, 0.70f, 9000.f, 0.050f, 0.00f, -0.45f, 1 },
        { "hhopen",   "HH OPEN",   46, Kind::Plate,    430.f, 0.90f, 0.70f, 9000.f, 0.600f, 0.00f, -0.45f, 1 },
        { "crash",    "CRASH",     49, Kind::Plate,    300.f, 2.40f, 0.40f, 7000.f, 1.200f, 0.00f,  0.50f, 0 },
    }};
    return p;
}

inline int pieceForNote (int note)
{
    switch (note)
    {
        case 35: case 36: return 0;
        case 37: case 38: case 40: return 1;
        case 48: case 50: return 2;
        case 45: case 47: return 3;
        case 41: case 43: return 4;
        case 42: case 44: return 5;
        case 46: return 6;
        case 49: case 51: case 52: case 55: case 57: case 59: return 7;
        default: return -1;
    }
}

class DrumVoice
{
public:
    static constexpr int maxModes = 32;

    void prepare (double sampleRate, const PieceDef& d, unsigned seed)
    {
        fs = (float) sampleRate;
        def = &d;
        numModes = d.kind == Kind::Membrane ? 16 : 32;

        static const float bessel[16] = { 1.000f, 1.593f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f,
                                          3.600f, 3.652f, 4.060f, 4.154f, 4.601f, 4.832f, 4.903f, 5.131f };
        std::mt19937 rng (seed);
        std::uniform_real_distribution<float> u (0.f, 1.f);
        for (int k = 0; k < numModes; ++k)
        {
            ratio[k] = d.kind == Kind::Membrane
                         ? bessel[k]
                         : 1.f + 0.62f * (float) k + 0.38f * std::pow ((float) k, 1.42f) + 0.55f * u (rng);
            phaseOff[k] = u (rng) * 6.2831853f;
            re[k] = im[k] = 0.f;
            amp[k] = 0.f;
        }
        noise.seed (seed * 7919u + 13u);
        active = false;
        setNoiseFilter (d.noiseHz, d.kind == Kind::Plate ? 0.6f : 1.2f);
    }

    void setParams (float tuneSemis, float decayMul, float toneIn, float levelIn)
    {
        tuneRatio = std::pow (2.f, tuneSemis / 12.f);
        decayScale = decayMul;
        tone = toneIn;
        level = levelIn;
    }

    void trigger (float velocity, float hardness, float position)
    {
        vel = velocity;
        // Mallet contact time: soft 4 ms .. hard 0.3 ms (shorter = brighter)
        const float contact = 0.004f - 0.0037f * hardness * (0.6f + 0.4f * velocity);
        exciteLen = std::max (2, (int) (contact * fs));
        excitePos = 0;
        bendEnv = velocity;
        noiseEnv = velocity;
        chokeMul = 1.f;

        const float bright = 0.25f + 0.75f * tone;
        const float strike = 0.06f + 0.44f * position; // 0 = centre, 1 = edge
        for (int k = 0; k < numModes; ++k)
        {
            const float spatial = 0.25f + 0.75f * std::abs (std::sin (3.14159265f * (float) (k + 1) * strike + phaseOff[k] * 0.15f));
            amp[k] = std::pow (ratio[k], -2.2f * (1.f - bright)) * spatial;
        }
        updateCoeffs();
        active = true;
        quietSamples = 0;
    }

    void choke() { chokeMul = 0.9985f; }

    float process()
    {
        if (! active)
            return 0.f;

        if ((counter++ & 15) == 0)
            updateCoeffs();

        float x = 0.f;
        if (excitePos < exciteLen)
        {
            const float ph = (float) excitePos / (float) exciteLen;
            x = vel * (1.f - std::cos (6.2831853f * ph)) / (float) exciteLen * 2.f;
            ++excitePos;
        }

        float out = 0.f;
        for (int k = 0; k < numModes; ++k)
        {
            const float nr = (re[k] * cs[k] - im[k] * sn[k]) * rr[k] + x * amp[k];
            const float ni = (re[k] * sn[k] + im[k] * cs[k]) * rr[k];
            re[k] = nr;
            im[k] = ni;
            out += ni;
        }
        out *= def->kind == Kind::Membrane ? 0.18f : 0.32f;

        // Stick noise / snare wires / cymbal sizzle
        if (noiseEnv > 1.0e-5f)
        {
            const float w = dist (noise);
            const float bp = svf (w);
            out += bp * noiseEnv * def->noise * (0.4f + 0.6f * tone);
            noiseEnv *= noiseCoef * chokeMul;
        }

        if (excitePos >= exciteLen && std::abs (out) < 1.0e-5f && noiseEnv < 1.0e-5f)
        {
            if (++quietSamples > 4096)
            {
                active = false;
                for (int k = 0; k < numModes; ++k) re[k] = im[k] = 0.f;
            }
        }
        else
            quietSamples = 0;

        return out * level;
    }

    bool isActive() const { return active; }

private:
    void updateCoeffs()
    {
        bendEnv *= std::exp (-16.f / (0.035f * fs));
        const float freqMul = tuneRatio * (1.f + def->bend * bendEnv);
        const float t60 = std::max (0.01f, def->baseDecay * decayScale);
        for (int k = 0; k < numModes; ++k)
        {
            const float f = def->baseHz * ratio[k] * freqMul;
            if (f > 0.45f * fs) { rr[k] = 0.f; cs[k] = 1.f; sn[k] = 0.f; continue; }
            const float w = 6.2831853f * f / fs;
            cs[k] = std::cos (w);
            sn[k] = std::sin (w);
            // Higher modes lose energy faster (air + internal damping); tone reduces damping.
            const float damp = 1.f + (1.15f - tone) * 0.7f * (ratio[k] - 1.f);
            rr[k] = std::exp (-6.9078f / (t60 / damp * fs)) * chokeMul;
        }
        const float nd = std::max (0.005f, def->noiseDecay * decayScale);
        noiseCoef = std::exp (-6.9078f / (nd * fs));
    }

    void setNoiseFilter (float hz, float q)
    {
        g = std::tan (3.14159265f * std::min (hz, 0.45f * fs) / fs);
        kq = 1.f / q;
        a1 = 1.f / (1.f + g * (g + kq));
        a2 = g * a1;
        a3 = g * a2;
    }

    float svf (float v0)
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1;
        ic2 = 2.f * v2 - ic2;
        return def->kind == Kind::Plate ? (v0 - kq * v1 - v2) : v1; // HP for metal, BP for wires
    }

    const PieceDef* def = nullptr;
    float fs = 44100.f;
    int numModes = 16;
    std::array<float, maxModes> ratio {}, phaseOff {}, amp {}, re {}, im {}, cs {}, sn {}, rr {};
    float tuneRatio = 1.f, decayScale = 1.f, tone = 0.5f, level = 0.8f;
    float vel = 0.f, bendEnv = 0.f, noiseEnv = 0.f, noiseCoef = 0.f, chokeMul = 1.f;
    int exciteLen = 1, excitePos = 1, quietSamples = 0;
    unsigned counter = 0;
    bool active = false;
    std::minstd_rand noise;
    std::uniform_real_distribution<float> dist { -1.f, 1.f };
    float g = 0, kq = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
};
} // namespace rz
