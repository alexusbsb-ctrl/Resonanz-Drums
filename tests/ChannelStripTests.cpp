#include "ChannelStrip.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
void check(bool condition, const std::string& rule)
{
    if (!condition) { std::cerr << "FAIL: " << rule << '\n'; std::exit(EXIT_FAILURE); }
}
// RMS of the second half of a sine through a strip (first half lets filters/envelope settle).
double rms(float eq, float comp, double freq, double amplitude)
{
    resonanz::ChannelStrip strip;
    strip.prepare(48000);
    strip.setEq(eq);
    strip.setCompression(comp);
    double sum = 0.0; int n = 0;
    for (int i = 0; i < 48000; ++i)
    {
        const float x = static_cast<float>(amplitude * std::sin(2.0 * 3.141592653589793 * freq * i / 48000.0));
        const auto y = strip.process({x, x});
        check(std::isfinite(y.left) && std::isfinite(y.right), "finite output");
        if (i >= 24000) { sum += y.left * y.left; ++n; }
    }
    return std::sqrt(sum / n);
}
}
int main()
{
    const double flatIn = 0.5 / std::sqrt(2.0);
    check(std::abs(rms(0.0f, 0.0f, 1000.0, 0.5) - flatIn) < flatIn * 0.01, "EQ centred and compressor off leave the sound unchanged");
    check(rms(-1.0f, 0.0f, 80.0, 0.3) > rms(0.0f, 0.0f, 80.0, 0.3) * 1.5, "EQ toward grave boosts bass");
    check(rms(-1.0f, 0.0f, 8000.0, 0.3) < rms(0.0f, 0.0f, 8000.0, 0.3) * 0.7, "EQ toward grave cuts treble");
    check(rms(1.0f, 0.0f, 8000.0, 0.3) > rms(0.0f, 0.0f, 8000.0, 0.3) * 1.5, "EQ toward agudo boosts treble");
    check(rms(1.0f, 0.0f, 80.0, 0.3) < rms(0.0f, 0.0f, 80.0, 0.3) * 0.7, "EQ toward agudo cuts bass");
    check(rms(0.0f, 1.0f, 1000.0, 0.1) > rms(0.0f, 0.0f, 1000.0, 0.1) * 2.0, "compressor makes the sound louder");
    const double inRange = 1.0 / 0.05;
    const double outRange = rms(0.0f, 1.0f, 1000.0, 1.0) / rms(0.0f, 1.0f, 1000.0, 0.05);
    check(outRange < inRange * 0.5, "compressor narrows the gap between loud and soft hits");
    std::cout << "All channel strip tests passed\n";
}
