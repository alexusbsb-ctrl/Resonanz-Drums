#pragma once
#include "DrumEngine.h"

namespace resonanz
{
// Per-instrument tone EQ (tilt: -1 = more bass, +1 = more treble) followed by a
// one-knob compressor (0 = off, 1 = heavy compression with automatic make-up gain).
class ChannelStrip
{
public:
    static constexpr double tiltFrequency = 650.0;
    static constexpr double maxTiltDb = 9.0;
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void setEq(float tilt) noexcept;      // -1 .. +1
    void setCompression(float amount) noexcept; // 0 .. 1
    StereoSample process(StereoSample input) noexcept;
private:
    double rate = 44100.0;
    double lowPole = 0.0;
    double lowLeft = 0.0, lowRight = 0.0;
    double lowGain = 1.0, highGain = 1.0;
    double thresholdDb = 0.0, ratio = 1.0, makeupDb = 0.0;
    double attack = 0.0, release = 0.0;
    double envelopeDb = -120.0;
};
}
