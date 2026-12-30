#pragma once
#include <array>
#include <cmath>
#include <algorithm>

namespace cosmic
{
struct Settings
{
    double diffusion = 20.0;
    double fluxLimit = 0.05;
    double excitation = 100.0;
    bool delta = false;
    double outputDb = 0.0;
};

// Standalone JSFX translation: same operations, order, six samples of latency.
class DSP
{
public:
    static constexpr int passes = 6;
    void reset() noexcept { channels = {}; }
    void setSettings(const Settings& s) noexcept
    {
        k = s.diffusion * 0.005;
        q = std::max(0.001, s.fluxLimit);
        amount = s.excitation * 0.01;
        gain = std::pow(10.0, s.outputDb / 20.0);
        delta = s.delta;
    }

    double process(double x, int ch) noexcept
    {
        auto& state = channels[static_cast<unsigned>(ch)];
        const double dry = state.dry[state.pos];
        state.dry[state.pos] = x;
        state.pos = (state.pos + 1) % passes;
        for (int i = 0; i < passes; ++i)
        {
            const double c = state.prev[i];
            const double f = flux(x - c) - flux(c - state.past[i]);
            state.past[i] = c;
            state.prev[i] = x;
            x = c + 0.5 * k * f;
        }
        const double d = dry - x;
        return delta ? d * amount * gain : (dry + amount * d) * gain;
    }
private:
    double flux(double d) const noexcept
    {
        const double z = std::abs(d) / q;
        return 3.0 * d * (2.0 + z) / (6.0 + 3.0 * z + z * z);
    }
    struct Channel
    {
        std::array<double, passes> prev{}, past{}, dry{};
        unsigned pos = 0;
    };
    std::array<Channel, 2> channels{};
    double k = 0.1, q = 0.05, amount = 1.0, gain = 1.0;
    bool delta = false;
};
}
