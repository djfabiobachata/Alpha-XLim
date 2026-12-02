// Alpha XLim - loudness meter (ITU-R BS.1770 K-weighting, momentary / short-term / gated integrated).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace xlim
{

constexpr double kPi = 3.14159265358979323846;

class LoudnessMeter
{
public:
    void prepare (double sampleRate, int channels)
    {
        fs = sampleRate;
        numCh = channels < 1 ? 1 : (channels > 8 ? 8 : channels);
        designFilters();
        subBlockLen = (int) std::lround (fs * 0.1);   // 100 ms
        if (subBlockLen < 1) subBlockLen = 1;
        reset();
    }

    void reset()
    {
        for (auto& s : state) s = {};
        subSum = 0.0;
        subCount = 0;
        subBlocks.fill (0.0);
        subWrite = 0;
        subFilled = 0;
        resetIntegrated();
    }

    void resetIntegrated()
    {
        hist.assign (histBins, 0u);
        histTotal = 0;
        integrated = -100.0f;
    }

    /** Feed one multichannel sample frame. Returns true when the readings were updated (every 100 ms). */
    inline bool push (const float* frame, int channels) noexcept
    {
        double ms = 0.0;
        const int nc = channels < numCh ? channels : numCh;
        for (int c = 0; c < nc; ++c)
        {
            auto& s = state[(size_t) c];
            // stage 1: high shelf
            const double x = frame[c];
            const double y1 = b1[0] * x + s.z1a;
            s.z1a = b1[1] * x - a1[0] * y1 + s.z1b;
            s.z1b = b1[2] * x - a1[1] * y1;
            // stage 2: high pass
            const double y2 = b2[0] * y1 + s.z2a;
            s.z2a = b2[1] * y1 - a2[0] * y2 + s.z2b;
            s.z2b = b2[2] * y1 - a2[1] * y2;
            ms += y2 * y2;
        }
        subSum += ms;
        if (++subCount < subBlockLen)
            return false;

        subBlocks[(size_t) subWrite] = subSum / (double) subBlockLen;
        subWrite = (subWrite + 1) % 30;
        if (subFilled < 30) ++subFilled;
        subSum = 0.0;
        subCount = 0;

        momentary = toLufs (meanOfLast (4));
        shortTerm = subFilled >= 30 ? toLufs (meanOfLast (30)) : toLufs (meanOfLast (subFilled));

        // gated integrated loudness: 400 ms blocks every 100 ms (75 % overlap)
        if (subFilled >= 4 && momentary > -70.0f)
        {
            const int bin = (int) std::floor ((momentary + 70.0f) * 10.0f);
            if (bin >= 0 && bin < histBins)
            {
                ++hist[(size_t) bin];
                ++histTotal;
            }
            updateIntegrated();
        }
        return true;
    }

    float momentary = -100.0f, shortTerm = -100.0f, integrated = -100.0f;

private:
    struct State { double z1a = 0, z1b = 0, z2a = 0, z2b = 0; };

    static float toLufs (double meanSquare) noexcept
    {
        if (meanSquare <= 1.0e-12) return -100.0f;
        return (float) (-0.691 + 10.0 * std::log10 (meanSquare));
    }

    double meanOfLast (int n) const noexcept
    {
        if (n <= 0) return 0.0;
        double s = 0.0;
        for (int i = 1; i <= n; ++i)
            s += subBlocks[(size_t) ((subWrite - i + 30) % 30)];
        return s / (double) n;
    }

    static double binPower (int bin) noexcept
    {
        const double l = -70.0 + ((double) bin + 0.5) * 0.1;
        return std::pow (10.0, (l + 0.691) / 10.0);
    }

    void updateIntegrated() noexcept
    {
        if (histTotal == 0) { integrated = -100.0f; return; }
        double sum = 0.0;
        for (int b = 0; b < histBins; ++b)
            if (hist[(size_t) b] != 0) sum += (double) hist[(size_t) b] * binPower (b);
        const double ungated = sum / (double) histTotal;
        const double relGate = -0.691 + 10.0 * std::log10 (ungated) - 10.0;
        const int startBin = std::max (0, (int) std::floor ((relGate + 70.0) * 10.0));
        double s2 = 0.0;
        unsigned n2 = 0;
        for (int b = startBin; b < histBins; ++b)
            if (hist[(size_t) b] != 0) { s2 += (double) hist[(size_t) b] * binPower (b); n2 += hist[(size_t) b]; }
        integrated = n2 > 0 ? toLufs (s2 / (double) n2) : -100.0f;
    }

    void designFilters()
    {
        // BS.1770 pre-filter, re-derived for any sample rate
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / fs);
            const double Vh = std::pow (10.0, G / 20.0);
            const double Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            b1 = { (Vh + Vb * K / Q + K * K) / a0, 2.0 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0 };
            a1 = { 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (kPi * f0 / fs);
            const double a0 = 1.0 + K / Q + K * K;
            b2 = { 1.0, -2.0, 1.0 };
            a2 = { 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0 };
        }
    }

    static constexpr int histBins = 760;   // -70 .. +6 LUFS, 0.1 dB
    double fs = 48000.0;
    int numCh = 2;
    std::array<double, 3> b1 {}, b2 {};
    std::array<double, 2> a1 {}, a2 {};
    std::array<State, 8> state {};
    double subSum = 0.0;
    int subCount = 0, subBlockLen = 4800;
    std::array<double, 30> subBlocks {};
    int subWrite = 0, subFilled = 0;
    std::vector<unsigned> hist;
    unsigned histTotal = 0;
};

} // namespace xlim
