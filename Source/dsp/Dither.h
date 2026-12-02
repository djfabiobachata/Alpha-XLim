// Alpha XLim - TPDF dither with error-feedback noise shaping.
#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace xlim
{

class Ditherer
{
public:
    void reset (uint32_t seed)
    {
        err.fill (0.0f);
        state = seed ? seed : 0x9e3779b9u;
    }

    /** bits: 16, 20 or 24. shaping: 0 moderate (1st order), 1 normal (3 taps), 2 ultra (9 taps). */
    inline float process (float x, int bits, int shaping) noexcept
    {
        const float q = std::ldexp (1.0f, -(bits - 1));          // one LSB
        const float* c = coeffs (shaping);
        const int n = order (shaping);

        float fb = 0.0f;
        for (int i = 0; i < n; ++i)
            fb += c[i] * err[(size_t) i];

        const float w = x - fb;
        const float d = (rand01() - rand01()) * q;               // TPDF, +-1 LSB
        float y = std::round ((w + d) / q) * q;

        float e = y - w;
        // keep the feedback loop bounded (e.g. when the signal clips)
        if (e > 4.0f * q) e = 4.0f * q;
        if (e < -4.0f * q) e = -4.0f * q;
        for (int i = n - 1; i > 0; --i)
            err[(size_t) i] = err[(size_t) i - 1];
        err[0] = e;
        return y;
    }

private:
    static int order (int shaping) noexcept { return shaping <= 0 ? 1 : (shaping == 1 ? 3 : 9); }
    static const float* coeffs (int shaping) noexcept
    {
        static const float moderate[] = { 0.5f };
        // psychoacoustically weighted error feedback filters (Wannamaker, 3 and 9 taps)
        static const float normal[] = { 1.623f, -0.982f, 0.109f };
        static const float ultra[] = { 2.412f, -3.370f, 3.937f, -4.174f, 3.353f, -2.205f, 1.281f, -0.569f, 0.0847f };
        return shaping <= 0 ? moderate : (shaping == 1 ? normal : ultra);
    }
    inline float rand01() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return (float) (state >> 8) * (1.0f / 16777216.0f);
    }

    std::array<float, 9> err {};
    uint32_t state = 0x9e3779b9u;
};

} // namespace xlim
