// Alpha XLim - look-ahead brickwall peak maximizer engine.
//
// Signal flow (per sample):
//   input -> threshold gain -> peak detector (sample or true-peak) -> stereo link
//   -> required gain -> look-ahead hold (sliding minimum) -> release / auto release
//   -> two cascaded moving averages (smooth attack that always lands before the peak)
//   -> gain applied to the delayed signal -> safety clip at the ceiling
//   -> optional dither + noise shaping -> bypass crossfade.
//
// The engine has no framework dependency so it can be unit tested on its own.
// Latency is constant for a given sample rate (it does not change with any setting),
// which keeps plugin delay compensation stable in every host.
#pragma once

#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

#include "Dither.h"
#include "Loudness.h"

namespace xlim
{

struct Settings
{
    float thresholdDb = 0.0f;   // -30 .. 0
    float ceilingDb = -1.0f;    // -30 .. 0
    float releaseMs = 60.0f;    // 1 .. 1000
    bool autoRelease = true;
    bool truePeak = true;
    float link = 1.0f;          // 0 .. 1 (stereo link amount)
    int ditherBits = 0;         // 0 = off, 16, 20, 24
    int shaping = 1;            // 0 moderate, 1 normal, 2 ultra
    bool bypass = false;
};

/** Values for the meters, written by the audio thread and read (and cleared) by the UI. */
struct MeterState
{
    std::array<std::atomic<float>, 2> inPeak {}, outPeak {};
    std::atomic<float> grDb { 0.0f };            // max gain reduction since last read (positive dB)
    std::atomic<float> outTruePeak { 0.0f };     // max output true peak since last read (linear)
    std::atomic<float> truePeakHold { 0.0f };    // max output true peak since reset (linear)
    std::atomic<float> momentary { -100.0f }, shortTerm { -100.0f }, integrated { -100.0f };

    // gain-reduction history for the scope: one point every 10 ms
    static constexpr int historySize = 1024;
    std::array<std::atomic<float>, historySize> historyGr {}, historyOut {};
    std::atomic<uint32_t> historyWrite { 0 };
};

class MaximizerEngine
{
public:
    static constexpr int maxChannels = 8;
    static constexpr int tpHalf = 16;         // true-peak interpolator half length (taps per side)
    static constexpr int tpPhases = 8;        // 8x oversampled detection

    MaximizerEngine();

    void prepare (double sampleRate, int numChannels);
    void reset();

    /** Total latency in samples (constant for a given sample rate). */
    int getLatencySamples() const noexcept { return latency; }
    double getLookaheadMs() const noexcept { return 1000.0 * (double) lookahead / fs; }

    void setSettings (const Settings& s) noexcept { pending = s; }

    /** In-place processing; numChannels <= the value given to prepare(). */
    void process (float* const* channels, int numChannels, int numSamples) noexcept;

    MeterState meters;
    void resetLoudness() noexcept { resetLoudnessFlag.store (true); }

    /** How many times the engine had to recover from a NaN / Inf (tests, diagnostics). */
    int getRecoveries() const noexcept { return recoveries; }

    /** Tests only: an infinite release envelope, as a numerical accident would leave. */
    void debugPoisonForTests() noexcept { for (auto& ch : chans) ch.envDb = std::numeric_limits<double>::infinity(); }

private:
    struct Ramp
    {
        float current = 1.0f, target = 1.0f, step = 0.0f;
        int left = 0, length = 1;
        void setLength (int n) { length = n < 1 ? 1 : n; }
        void reset (float v) { current = target = v; left = 0; step = 0.0f; }
        void set (float v)
        {
            if (std::abs (v - target) < 1.0e-9f) return;
            target = v;
            left = length;
            step = (target - current) / (float) length;
        }
        float next()
        {
            if (left > 0) { current += step; if (--left == 0) current = target; }
            return current;
        }
    };

    /** Sliding minimum over the last N values (monotonic queue on a ring buffer). */
    struct SlidingMin
    {
        std::vector<float> val;
        std::vector<int64_t> idx;
        int head = 0, tail = 0, cap = 1, window = 1;
        int64_t n = 0;
        void prepare (int w)
        {
            window = w < 1 ? 1 : w;
            cap = window + 2;
            val.assign ((size_t) cap, 1.0f);
            idx.assign ((size_t) cap, 0);
            clear();
        }
        void clear() { head = tail = 0; n = 0; }
        float push (float v) noexcept
        {
            // drop larger values from the back
            while (tail != head)
            {
                const int last = (tail - 1 + cap) % cap;
                if (val[(size_t) last] >= v) tail = last; else break;
            }
            val[(size_t) tail] = v;
            idx[(size_t) tail] = n;
            tail = (tail + 1) % cap;
            // drop expired values from the front
            while (idx[(size_t) head] <= n - window) head = (head + 1) % cap;
            ++n;
            return val[(size_t) head];
        }
    };

    /** Moving average with a double precision running sum (periodically re-summed). */
    struct MovingAverage
    {
        std::vector<double> buf;
        double sum = 0.0;
        int pos = 0, len = 1;
        void prepare (int l) { len = l < 1 ? 1 : l; buf.assign ((size_t) len, 1.0); sum = (double) len; pos = 0; }
        void clear() { std::fill (buf.begin(), buf.end(), 1.0); sum = (double) len; pos = 0; }
        float push (double v) noexcept
        {
            sum += v - buf[(size_t) pos];
            buf[(size_t) pos] = v;
            if (++pos == len)
            {
                pos = 0;
                double s = 0.0;                       // re-sum once per period: no drift
                for (auto x : buf) s += x;
                sum = s;
            }
            return (float) (sum / (double) len);
        }
    };

    int recoveries = 0;

    struct Channel
    {
        std::vector<float> history;   // recent pre-gained input for the true-peak interpolator
        int histPos = 0;
        std::vector<float> delay;     // audio delay line (pre-gained signal)
        std::vector<float> dryDelay;  // dry delay line for bypass
        int delayPos = 0;
        SlidingMin hold;
        MovingAverage avg1, avg2;
        double envDb = 0.0, avgDb = 0.0;
        std::vector<float> outHist;   // output history for the output true-peak meter
        int outPos = 0;
        Ditherer dither;
    };

    float detectPeak (const std::vector<float>& h, int newestPos) const noexcept;
    float meterTruePeak (const std::vector<float>& h, int newestPos) const noexcept;
    void applySettings() noexcept;

    double fs = 48000.0;
    int numCh = 2;
    int lookahead = 72;   // samples
    int len1 = 36, len2 = 37;
    int latency = 0;
    int histLen = 2 * tpHalf + 1;
    int delayLen = 1;

    Settings pending, current;
    Ramp inGain, ceiling, bypassMix;
    double relCoef = 0.0, fastCoef = 0.0, slowCoef = 0.0, avgCoef = 0.0;

    std::array<std::array<float, 2 * tpHalf>, tpPhases> tpTaps {};
    float tpBound = 2.0f;   // max over phases of sum |taps|: |interpolated| <= tpBound * max |window|
    std::array<Channel, maxChannels> chans;

    LoudnessMeter loudness;
    std::atomic<bool> resetLoudnessFlag { false };

    // meter accumulators
    std::array<float, 2> accIn {}, accOut {};
    float accGr = 0.0f, accTp = 0.0f, tpHold = 0.0f;
    int histCounter = 0, histInterval = 480;
    float histGr = 0.0f, histOut = 0.0f;
};

} // namespace xlim
