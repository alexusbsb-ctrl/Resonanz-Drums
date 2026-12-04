#include "ChannelStrip.h"
#include <algorithm>
#include <cmath>

namespace resonanz
{
namespace
{
double dbToGain(double db) noexcept { return std::pow(10.0, db / 20.0); }
float clampFinite(float v, float fallback, float lo, float hi) noexcept
{ return std::isfinite(v) ? std::clamp(v, lo, hi) : fallback; }
}
void ChannelStrip::prepare(double sampleRate) noexcept
{
    rate = sampleRate > 0.0 ? sampleRate : 44100.0;
    lowPole = std::exp(-2.0 * 3.141592653589793 * tiltFrequency / rate);
    attack = std::exp(-1.0 / (0.005 * rate));
    release = std::exp(-1.0 / (0.120 * rate));
    reset();
}
void ChannelStrip::reset() noexcept
{
    lowLeft = lowRight = 0.0;
    envelopeDb = -120.0;
}
void ChannelStrip::setEq(float tilt) noexcept
{
    const double t = clampFinite(tilt, 0.0f, -1.0f, 1.0f);
    lowGain = dbToGain(-t * maxTiltDb);
    highGain = dbToGain(t * maxTiltDb);
}
void ChannelStrip::setCompression(float amount) noexcept
{
    const double c = clampFinite(amount, 0.0f, 0.0f, 1.0f);
    thresholdDb = -6.0 - 24.0 * c;
    ratio = 1.0 + 5.0 * c;
    // Make-up gain gives back most of the reduction at the threshold so the drum sounds louder and fuller.
    makeupDb = -thresholdDb * (1.0 - 1.0 / ratio) * 0.6;
}
StereoSample ChannelStrip::process(StereoSample input) noexcept
{
    lowLeft = (1.0 - lowPole) * input.left + lowPole * lowLeft;
    lowRight = (1.0 - lowPole) * input.right + lowPole * lowRight;
    double left = lowLeft * lowGain + (input.left - lowLeft) * highGain;
    double right = lowRight * lowGain + (input.right - lowRight) * highGain;
    if (ratio > 1.0)
    {
        const double peak = std::max(std::abs(left), std::abs(right));
        const double levelDb = 20.0 * std::log10(std::max(peak, 1.0e-6));
        const double coeff = levelDb > envelopeDb ? attack : release;
        envelopeDb = coeff * envelopeDb + (1.0 - coeff) * levelDb;
        const double over = envelopeDb - thresholdDb;
        const double reductionDb = over > 0.0 ? over * (1.0 - 1.0 / ratio) : 0.0;
        const double gain = dbToGain(makeupDb - reductionDb);
        left *= gain;
        right *= gain;
    }
    return { static_cast<float>(left), static_cast<float>(right) };
}
}
