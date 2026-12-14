// Alpha XLim - look-ahead brickwall peak maximizer engine.
#include "MaximizerEngine.h"
#include "AlphaSafety.h"

#include <algorithm>
#include <cmath>

namespace xlim
{

namespace
{
constexpr double kPiD = 3.14159265358979323846;
constexpr float kDbToNeper = 0.11512925464970229f;   // ln(10) / 20

inline float dbToGain (float db) noexcept { return std::exp (db * kDbToNeper); }

inline void storeMax (std::atomic<float>& a, float v) noexcept
{
    if (v > a.load (std::memory_order_relaxed))
        a.store (v, std::memory_order_relaxed);
}

/** Zeroth order modified Bessel function (Kaiser window). */
double besselI0 (double x) noexcept
{
    double sum = 1.0, term = 1.0;
    for (int k = 1; k < 40; ++k)
    {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum += term;
        if (term < 1.0e-12 * sum) break;
    }
    return sum;
}

inline double timeCoef (double seconds, double fs) noexcept
{
    return std::exp (-1.0 / std::max (1.0, seconds * fs));
}
} // namespace

MaximizerEngine::MaximizerEngine()
{
    // 8x polyphase interpolator for true-peak detection: Kaiser windowed sinc, 32 taps per phase
    // (flat to ~0.44 fs, so it reads at least as high as a BS.1770 true-peak meter).
    const double beta = 7.0, i0b = besselI0 (beta);
    for (int p = 0; p < tpPhases; ++p)
    {
        const double f = (double) p / (double) tpPhases;
        double sum = 0.0;
        for (int i = 0; i < 2 * tpHalf; ++i)
        {
            const double t = f - (double) (i - (tpHalf - 1));   // distance from the tap to the wanted position
            const double sinc = std::abs (t) < 1.0e-9 ? 1.0 : std::sin (kPiD * t) / (kPiD * t);
            const double x = t / (double) tpHalf;                // -1 .. 1
            const double win = std::abs (x) >= 1.0 ? 0.0 : besselI0 (beta * std::sqrt (1.0 - x * x)) / i0b;
            tpTaps[(size_t) p][(size_t) i] = (float) (sinc * win);
            sum += sinc * win;
        }
        for (auto& v : tpTaps[(size_t) p])
            v = (float) (v / sum);
    }
    tpBound = 1.0f;
    for (const auto& ph : tpTaps)
    {
        float s = 0.0f;
        for (auto v : ph) s += std::abs (v);
        tpBound = std::max (tpBound, s * 1.0001f);
    }
}

namespace
{
// ITU-R BS.1770-4 annex 2 true-peak meter filter (4x, 48 taps), used for the output read-out
constexpr float ituTaps[4][12] = {
    { 0.0017089843750f, 0.0109863281250f, -0.0196533203125f, 0.0332031250000f, -0.0594482421875f, 0.1373291015625f, 0.9721679687500f, -0.1022949218750f, 0.0476074218750f, -0.0266113281250f, 0.0148925781250f, -0.0083007812500f },
    { -0.0291748046875f, 0.0292968750000f, -0.0517578125000f, 0.0891113281250f, -0.1665039062500f, 0.4650878906250f, 0.7797851562500f, -0.2003173828125f, 0.1015625000000f, -0.0582275390625f, 0.0330810546875f, -0.0189208984375f },
    { -0.0189208984375f, 0.0330810546875f, -0.0582275390625f, 0.1015625000000f, -0.2003173828125f, 0.7797851562500f, 0.4650878906250f, -0.1665039062500f, 0.0891113281250f, -0.0517578125000f, 0.0292968750000f, -0.0291748046875f },
    { -0.0083007812500f, 0.0148925781250f, -0.0266113281250f, 0.0476074218750f, -0.1022949218750f, 0.9721679687500f, 0.1373291015625f, -0.0594482421875f, 0.0332031250000f, -0.0196533203125f, 0.0109863281250f, 0.0017089843750f } };
} // namespace

float MaximizerEngine::meterTruePeak (const std::vector<float>& h, int pos) const noexcept
{
    // newest 12 samples, newest first: h[pos + H - k]
    const float* newest = h.data() + pos + 2 * tpHalf;
    float peak = 0.0f;
    for (int p = 0; p < 4; ++p)
    {
        float acc = 0.0f;
        for (int k = 0; k < 12; ++k)
            acc += ituTaps[p][k] * newest[-k];
        peak = std::max (peak, std::abs (acc));
    }
    return peak;
}

void MaximizerEngine::prepare (double sampleRate, int numChannels)
{
    fs = sampleRate > 0.0 ? sampleRate : 48000.0;
    numCh = std::clamp (numChannels, 1, maxChannels);

    lookahead = std::max (4, (int) std::lround (0.0015 * fs));   // 1.5 ms
    len1 = lookahead / 2;
    len2 = lookahead - len1 + 1;                                 // len1 + len2 - 1 == lookahead
    delayLen = tpHalf + lookahead - 1;
    latency = delayLen;

    for (auto& ch : chans)
    {
        ch.history.assign ((size_t) (4 * tpHalf), 0.0f);
        ch.histPos = 0;
        ch.delay.assign ((size_t) delayLen + 1, 0.0f);
        ch.dryDelay.assign ((size_t) delayLen + 1, 0.0f);
        ch.delayPos = 0;
        ch.hold.prepare (lookahead);
        ch.avg1.prepare (len1);
        ch.avg2.prepare (len2);
        ch.outHist.assign ((size_t) (4 * tpHalf), 0.0f);
        ch.outPos = 0;
    }

    const int rampLen = std::max (1, (int) std::lround (0.02 * fs));
    inGain.setLength (rampLen);
    ceiling.setLength (rampLen);
    bypassMix.setLength (rampLen);

    loudness.prepare (fs, numCh);
    histInterval = std::max (1, (int) std::lround (0.01 * fs));

    current = pending;
    applySettings();
    reset();
}

void MaximizerEngine::reset()
{
    uint32_t seed = 12345u;
    for (auto& ch : chans)
    {
        std::fill (ch.history.begin(), ch.history.end(), 0.0f);
        std::fill (ch.delay.begin(), ch.delay.end(), 0.0f);
        std::fill (ch.dryDelay.begin(), ch.dryDelay.end(), 0.0f);
        std::fill (ch.outHist.begin(), ch.outHist.end(), 0.0f);
        ch.histPos = ch.delayPos = ch.outPos = 0;
        ch.hold.clear();
        ch.avg1.clear();
        ch.avg2.clear();
        ch.envDb = ch.avgDb = 0.0;
        ch.dither.reset (seed);
        seed = seed * 1664525u + 1013904223u;
    }
    current = pending;
    inGain.reset (dbToGain (-current.thresholdDb));
    ceiling.reset (dbToGain (current.ceilingDb));
    bypassMix.reset (current.bypass ? 0.0f : 1.0f);
    applySettings();
    loudness.reset();
    accIn = accOut = {};
    accGr = accTp = tpHold = 0.0f;
    histCounter = 0;
    histGr = histOut = 0.0f;
}

void MaximizerEngine::applySettings() noexcept
{
    current = pending;
    current.thresholdDb = std::clamp (current.thresholdDb, -40.0f, 0.0f);
    current.ceilingDb = std::clamp (current.ceilingDb, -40.0f, 0.0f);
    current.releaseMs = std::clamp (current.releaseMs, 0.1f, 5000.0f);
    current.link = std::clamp (current.link, 0.0f, 1.0f);

    inGain.set (dbToGain (-current.thresholdDb));
    ceiling.set (dbToGain (current.ceilingDb));
    bypassMix.set (current.bypass ? 0.0f : 1.0f);

    const double rel = (double) current.releaseMs * 0.001;
    relCoef = timeCoef (rel, fs);
    fastCoef = timeCoef (0.5 * rel + 0.010, fs);
    slowCoef = timeCoef (4.0 * rel + 0.300, fs);
    avgCoef = timeCoef (1.0, fs);
}

float MaximizerEngine::detectPeak (const std::vector<float>& h, int pos) const noexcept
{
    // h[pos + 1 .. pos + 2*tpHalf] holds the last 32 samples, oldest first.
    const float* w = h.data() + pos + 1;
    float peak = std::abs (w[tpHalf - 1]);
    for (int p = 1; p < tpPhases; ++p)
    {
        const float* k = tpTaps[(size_t) p].data();
        float acc = 0.0f;
        for (int i = 0; i < 2 * tpHalf; ++i)
            acc += w[i] * k[i];
        peak = std::max (peak, std::abs (acc));
    }
    return peak;
}

void MaximizerEngine::process (float* const* io, int nChannels, int numSamples) noexcept
{
    const int nc = std::clamp (nChannels, 0, numCh);
    if (nc == 0 || numSamples <= 0)
        return;

    if (resetLoudnessFlag.exchange (false))
    {
        loudness.resetIntegrated();
        tpHold = 0.0f;
        meters.truePeakHold.store (0.0f);
    }

    applySettings();

    const bool tp = current.truePeak;
    const bool autoRel = current.autoRelease;
    const float link = current.link;
    const int bits = current.ditherBits;
    const int shaping = current.shaping;
    const int H = 2 * tpHalf;          // history length

    float minGain = 1.0f;
    float det[maxChannels];
    float frame[maxChannels];

    for (int n = 0; n < numSamples; ++n)
    {
        const float gIn = inGain.next();
        const float ceil = ceiling.next();
        const float mix = bypassMix.next();
        // true-peak mode keeps a 0.1 dB safety margin: different true-peak meters reconstruct
        // the signal with different filters, the margin keeps all of them under the ceiling
        const float target = tp ? ceil * 0.98855f : ceil;

        // ---- detection
        float maxDet = 0.0f;
        for (int c = 0; c < nc; ++c)
        {
            auto& ch = chans[(size_t) c];
            float x = io[c][n];
            x = alpha_safety::sanitize (x);   // NaN -> 0, Inf / absurd values clamped
            io[c][n] = x;
            if (c < 2) accIn[(size_t) c] = std::max (accIn[(size_t) c], std::abs (x));

            const float u = x * gIn;
            ch.histPos = (ch.histPos + 1) % H;
            ch.history[(size_t) ch.histPos] = u;
            ch.history[(size_t) (ch.histPos + H)] = u;
            // window = history[histPos + 1 .. histPos + H]
            const float centre = std::abs (ch.history[(size_t) (ch.histPos + tpHalf)]);
            if (tp)
            {
                // cheap bound first: if no interpolated value can reach the target, skip the 8x filter
                const float* w = ch.history.data() + ch.histPos + 1;
                float wmax = 0.0f;
                for (int i = 0; i < H; ++i) wmax = std::max (wmax, std::abs (w[i]));
                det[c] = wmax * tpBound <= target ? centre : detectPeak (ch.history, ch.histPos);
            }
            else
                det[c] = centre;
            maxDet = std::max (maxDet, det[c]);
        }

        for (int c = 0; c < nc; ++c)
        {
            auto& ch = chans[(size_t) c];
            const float d = std::max (det[c], link * maxDet);
            const float req = d > target ? target / d : 1.0f;
            const float m = ch.hold.push (req);

            // ---- release (in dB of gain reduction)
            const double tgt = m < 1.0f ? -20.0 * std::log10 ((double) m) : 0.0;
            if (tgt >= ch.envDb)
                ch.envDb = tgt;
            else if (! autoRel)
                ch.envDb = tgt + (ch.envDb - tgt) * relCoef;
            else
            {
                const double floorDb = std::max (tgt, ch.avgDb);
                if (ch.envDb > floorDb)
                    ch.envDb = floorDb + (ch.envDb - floorDb) * fastCoef;
                else
                    ch.envDb = tgt + (ch.envDb - tgt) * slowCoef;
            }
            if (autoRel)
                ch.avgDb = ch.envDb + (ch.avgDb - ch.envDb) * avgCoef;
            if (ch.envDb < 1.0e-7) ch.envDb = 0.0;

            const double r = ch.envDb > 0.0 ? std::exp (-ch.envDb * (double) kDbToNeper) : 1.0;
            const float g = std::min (1.0f, ch.avg2.push (ch.avg1.push (r)));
            minGain = std::min (minGain, g);

            // ---- delay lines
            const int wp = ch.delayPos;
            int rp = wp - delayLen;
            if (rp < 0) rp += delayLen + 1;
            const float uDel = ch.delay[(size_t) rp];
            const float dryDel = ch.dryDelay[(size_t) rp];
            // the pre-gained value of the newest sample is in the history
            ch.delay[(size_t) wp] = ch.history[(size_t) (ch.histPos + H)];
            ch.dryDelay[(size_t) wp] = io[c][n];
            ch.delayPos = (wp + 1) % (delayLen + 1);

            float y = uDel * g;
            y = std::clamp (y, -ceil, ceil);   // safety: never above the ceiling

            if (bits > 0)
            {
                const float q = std::ldexp (1.0f, -(bits - 1));
                const float qCeil = std::floor (ceil / q) * q;
                y = std::clamp (ch.dither.process (y, bits, shaping), -qCeil, qCeil);
            }

            const float out = mix >= 1.0f ? y : (mix <= 0.0f ? dryDel : dryDel + (y - dryDel) * mix);
            io[c][n] = out;
            frame[c] = out;

            const float a = std::abs (out);
            if (c < 2) accOut[(size_t) c] = std::max (accOut[(size_t) c], a);
            histOut = std::max (histOut, a);

            // output true peak (meter)
            ch.outPos = (ch.outPos + 1) % H;
            ch.outHist[(size_t) ch.outPos] = out;
            ch.outHist[(size_t) (ch.outPos + H)] = out;
            const float otp = meterTruePeak (ch.outHist, ch.outPos);
            accTp = std::max (accTp, otp);
        }

        loudness.push (frame, nc);

        if (++histCounter >= histInterval)
        {
            histCounter = 0;
            float grDb = 0.0f;
            for (int c = 0; c < nc; ++c)
                grDb = std::max (grDb, (float) chans[(size_t) c].envDb);
            histGr = std::max (histGr, grDb);
            const uint32_t w = meters.historyWrite.load (std::memory_order_relaxed);
            meters.historyGr[(size_t) (w % MeterState::historySize)].store (histGr, std::memory_order_relaxed);
            meters.historyOut[(size_t) (w % MeterState::historySize)].store (histOut, std::memory_order_relaxed);
            meters.historyWrite.store (w + 1, std::memory_order_release);
            histGr = histOut = 0.0f;
        }
    }

    // self-healing: a NaN / Inf in the release envelope gives a gain of exp(-inf) = 0, i.e. a valid
    // looking but silent output that would last until the plug-in is re-inserted. Reset instead.
    bool healthy = alpha_safety::isClean (io, nc, numSamples);
    for (int c = 0; c < nc && healthy; ++c)
        healthy = alpha_safety::isFinite (chans[(size_t) c].envDb) && alpha_safety::isFinite (chans[(size_t) c].avgDb);
    if (! healthy)
    {
        for (int c = 0; c < nc; ++c)
            std::fill (io[c], io[c] + numSamples, 0.0f);
        reset();
        loudness.reset();
        ++recoveries;
    }

    // mono input: show it on both meter sides
    if (nc == 1)
    {
        accIn[1] = accIn[0];
        accOut[1] = accOut[0];
    }

    accGr = minGain < 1.0f ? -20.0f * std::log10 (std::max (minGain, 1.0e-6f)) : 0.0f;
    for (int c = 0; c < 2; ++c)
    {
        storeMax (meters.inPeak[(size_t) c], accIn[(size_t) c]);
        storeMax (meters.outPeak[(size_t) c], accOut[(size_t) c]);
    }
    storeMax (meters.grDb, accGr);
    storeMax (meters.outTruePeak, accTp);
    tpHold = std::max (tpHold, accTp);
    meters.truePeakHold.store (tpHold, std::memory_order_relaxed);
    meters.momentary.store (loudness.momentary, std::memory_order_relaxed);
    meters.shortTerm.store (loudness.shortTerm, std::memory_order_relaxed);
    meters.integrated.store (loudness.integrated, std::memory_order_relaxed);
    accIn = accOut = {};
    accGr = accTp = 0.0f;
}

} // namespace xlim
