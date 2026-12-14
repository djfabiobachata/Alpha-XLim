// Alpha XLim - engine tests (no framework needed). Returns non-zero on failure.
#include "MaximizerEngine.h"

#include <chrono>
#include <functional>
#include <limits>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

using namespace xlim;

static int failures = 0;
#define CHECK(cond, ...)                                    \
    do {                                                    \
        if (! (cond)) { ++failures; std::printf ("  FAIL: "); std::printf (__VA_ARGS__); std::printf ("\n"); } \
        else { std::printf ("  ok:   "); std::printf (__VA_ARGS__); std::printf ("\n"); } \
    } while (0)


static double toDb (double g) { return 20.0 * std::log10 (std::max (g, 1.0e-12)); }

using Buffer = std::vector<std::vector<float>>;

static void run (MaximizerEngine& e, Buffer& b, int block)
{
    const int n = (int) b[0].size();
    std::vector<float*> ptr (b.size());
    for (int pos = 0; pos < n; pos += block)
    {
        const int len = std::min (block, n - pos);
        for (size_t c = 0; c < b.size(); ++c) ptr[c] = b[c].data() + pos;
        e.process (ptr.data(), (int) b.size(), len);
    }
}

/** ITU-R BS.1770-4 (Annex 2) true-peak meter: 4x oversampling, 48 tap interpolation filter. */
static const double ituTaps[4][12] = {
    { 0.0017089843750, 0.0109863281250, -0.0196533203125, 0.0332031250000, -0.0594482421875, 0.1373291015625, 0.9721679687500, -0.1022949218750, 0.0476074218750, -0.0266113281250, 0.0148925781250, -0.0083007812500 },
    { -0.0291748046875, 0.0292968750000, -0.0517578125000, 0.0891113281250, -0.1665039062500, 0.4650878906250, 0.7797851562500, -0.2003173828125, 0.1015625000000, -0.0582275390625, 0.0330810546875, -0.0189208984375 },
    { -0.0189208984375, 0.0330810546875, -0.0582275390625, 0.1015625000000, -0.2003173828125, 0.7797851562500, 0.4650878906250, -0.1665039062500, 0.0891113281250, -0.0517578125000, 0.0292968750000, -0.0291748046875 },
    { -0.0083007812500, 0.0148925781250, -0.0266113281250, 0.0476074218750, -0.1022949218750, 0.9721679687500, 0.1373291015625, -0.0594482421875, 0.0332031250000, -0.0196533203125, 0.0109863281250, 0.0017089843750 } };

static double truePeak (const std::vector<float>& x, int skip)
{
    double pk = 0;
    for (size_t i = (size_t) skip + 12; i < x.size(); ++i)
        for (int p = 0; p < 4; ++p)
        {
            double a = 0;
            for (int k = 0; k < 12; ++k) a += ituTaps[p][k] * x[i - (size_t) k];
            pk = std::max (pk, std::abs (a));
        }
    return pk;
}

/** Stricter reference (like a 192 kHz resampler): 16x, long Kaiser windowed low-pass at fc. */
static double besselI0 (double x)
{
    double sum = 1, term = 1;
    for (int k = 1; k < 50; ++k) { term *= (x / (2 * k)) * (x / (2 * k)); sum += term; }
    return sum;
}

static double sharpTruePeak (const std::vector<float>& x, int skip, double fc)
{
    const int os = 16, half = 64;
    const double beta = 8.0;
    std::vector<std::vector<double>> taps;
    {
        for (int p = 0; p < os; ++p)
        {
            std::vector<double> h;
            double sum = 0;
            for (int k = -half + 1; k <= half; ++k)
            {
                const double t = (double) p / os - k;
                const double a = 2 * fc * t;
                const double sinc = std::abs (a) < 1e-12 ? 1.0 : std::sin (kPi * a) / (kPi * a);
                const double r = t / half;
                const double w = std::abs (r) >= 1 ? 0 : besselI0 (beta * std::sqrt (1 - r * r)) / besselI0 (beta);
                h.push_back (sinc * w);
                sum += sinc * w;
            }
            for (auto& v : h) v /= sum;
            taps.push_back (h);
        }
    }
    double peak = 0.0;
    for (int i = skip + half; i < (int) x.size() - half; ++i)
        for (int p = 0; p < os; ++p)
        {
            double acc = 0.0;
            const auto& h = taps[(size_t) p];
            for (int k = -half + 1, j = 0; k <= half; ++k, ++j)
                acc += x[(size_t) (i + k)] * h[(size_t) j];
            peak = std::max (peak, std::abs (acc));
        }
    return peak;
}

static double samplePeak (const std::vector<float>& x, int skip)
{
    double p = 0.0;
    for (size_t i = (size_t) skip; i < x.size(); ++i) p = std::max (p, (double) std::abs (x[i]));
    return p;
}

/** Music-like test signal: kick + bass + noise "hats" + chord, with fast transients. */
static Buffer makeMusic (double fs, double seconds, unsigned seed = 7)
{
    const int n = (int) (fs * seconds);
    Buffer b (2, std::vector<float> ((size_t) n));
    std::mt19937 rng (seed);
    std::normal_distribution<float> nd (0.0f, 1.0f);
    double kickPhase = 0.0;
    double lp1 = 0.0, lp2 = 0.0;   // gentle low-pass on the noise (real recordings are band limited)
    for (int i = 0; i < n; ++i)
    {
        const double t = i / fs;
        const double beat = std::fmod (t, 0.5);
        const double kf = 50.0 + 120.0 * std::exp (-beat * 40.0);
        kickPhase += 2 * kPi * kf / fs;
        const double kick = 0.9 * std::exp (-beat * 9.0) * std::sin (kickPhase);
        const double bass = 0.35 * std::sin (2 * kPi * 55.0 * t) * (0.6 + 0.4 * std::sin (2 * kPi * 0.5 * t));
        const double raw = std::fmod (t, 0.125) < 0.02 ? 0.5 * nd (rng) * std::exp (-std::fmod (t, 0.125) * 200.0) : 0.0;
        lp1 += 0.6 * (raw - lp1);
        lp2 += 0.6 * (lp1 - lp2);
        const double hat = 0.5 * raw;
        const double chord = 0.15 * (std::sin (2 * kPi * 261.6 * t) + std::sin (2 * kPi * 329.6 * t) + std::sin (2 * kPi * 392.0 * t + 0.3));
        b[0][(size_t) i] = (float) (kick + bass + hat + chord + 0.02 * nd (rng));
        b[1][(size_t) i] = (float) (kick + bass - 0.7 * hat + 0.9 * chord + 0.02 * nd (rng));
    }
    return b;
}

// ---- recovery from NaN / Inf ------------------------------------------------------------
// 3 s of sine; at 1.5 s one bad block (NaN / Inf / huge) and/or a poisoned engine state.
// Returns the output peak in the last second; -1 if a non-finite value reached the output.
static double poisonRun (double fs, int block, bool poisonInput, std::function<void (MaximizerEngine&)> poisonState)
{
    MaximizerEngine e;
    Settings s; s.thresholdDb = -6; s.ceilingDb = -1; s.truePeak = true; s.autoRelease = true;
    e.setSettings (s);
    e.prepare (fs, 2);
    const int total = (int) (fs * 3.0), poisonAt = ((int) (fs * 1.5) / block) * block;
    Buffer b (2, std::vector<float> ((size_t) total));
    for (int i = 0; i < total; ++i)
        b[0][(size_t) i] = b[1][(size_t) i] = 0.5f * (float) std::sin (6.283185307 * 220.0 * i / fs);
    if (poisonInput)
        for (int c = 0; c < 2; ++c)
        {
            b[(size_t) c][(size_t) poisonAt]     = std::numeric_limits<float>::quiet_NaN();
            b[(size_t) c][(size_t) poisonAt + 1] = std::numeric_limits<float>::infinity();
            b[(size_t) c][(size_t) poisonAt + 2] = -std::numeric_limits<float>::infinity();
            b[(size_t) c][(size_t) poisonAt + 3] = 1.0e30f;
        }
    std::vector<float*> ptr (2);
    double peak = 0.0;
    bool finite = true;
    for (int pos = 0; pos < total; pos += block)
    {
        const int len = std::min (block, total - pos);
        if (pos == poisonAt && poisonState) poisonState (e);
        for (int c = 0; c < 2; ++c) ptr[(size_t) c] = b[(size_t) c].data() + pos;
        e.process (ptr.data(), 2, len);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < len; ++i)
            {
                const float v = ptr[(size_t) c][i];
                if (! std::isfinite (v)) finite = false;
                else if (pos + i >= (int) (fs * 2.0)) peak = std::max (peak, (double) std::abs (v));
            }
    }
    return finite ? peak : -1.0;
}


int main()
{
    const double fs = 48000.0;

    std::printf ("[latency / transparency]\n");
    {
        MaximizerEngine e;
        Settings s; s.thresholdDb = 0; s.ceilingDb = 0; s.truePeak = false;
        e.setSettings (s);
        e.prepare (fs, 2);
        const int L = e.getLatencySamples();
        Buffer b (2, std::vector<float> (4096, 0.0f));
        b[0][100] = 0.5f; b[1][100] = -0.25f;
        run (e, b, 256);
        CHECK (std::abs (b[0][(size_t) (100 + L)] - 0.5f) < 1e-6f && std::abs (b[1][(size_t) (100 + L)] + 0.25f) < 1e-6f,
               "impulse below the ceiling comes out unchanged after %d samples (%.2f ms)", L, 1000.0 * L / fs);
        double other = 0; for (int i = 0; i < 4096; ++i) if (i != 100 + L) other += std::abs (b[0][(size_t) i]);
        CHECK (other < 1e-6, "no other output");
    }

    std::printf ("[brickwall, sample peak mode]\n");
    {
        MaximizerEngine e;
        Settings s; s.thresholdDb = -12; s.ceilingDb = -1; s.truePeak = false; s.autoRelease = true;
        e.setSettings (s);
        e.prepare (fs, 2);
        auto b = makeMusic (fs, 10.0);
        run (e, b, 512);
        const double sp = std::max (samplePeak (b[0], 4800), samplePeak (b[1], 4800));
        CHECK (toDb (sp) <= -1.0 + 1e-4, "sample peak %.4f dBFS <= ceiling -1.0", toDb (sp));
    }

    std::printf ("[brickwall, true peak mode]\n");
    for (double thr : { -3.0, -12.0, -24.0 })
    {
        MaximizerEngine e;
        Settings s; s.thresholdDb = (float) thr; s.ceilingDb = -1; s.truePeak = true;
        e.setSettings (s);
        e.prepare (fs, 2);
        auto b = makeMusic (fs, 3.0, 11);   // includes full-band noise bursts (worst case)
        run (e, b, 333);
        const double tpk = std::max (truePeak (b[0], 4800), truePeak (b[1], 4800));
        CHECK (toDb (tpk) <= -1.0 + 0.01, "threshold %.0f dB: %.3f dBTP on a BS.1770 meter (ceiling -1.0)", thr, toDb (tpk));
        if (thr == -12.0)
        {
            const double all = std::max (truePeak (b[0], 0), truePeak (b[1], 0));
            const double meter = e.meters.truePeakHold.load();
            CHECK (std::abs (toDb (meter) - toDb (all)) < 0.01, "plug-in TRUE PEAK read-out %.3f dBTP = BS.1770 meter %.3f dBTP", toDb (meter), toDb (all));
        }
    }
    {
        // band-limited material, checked with a much stricter reconstruction filter
        auto b = makeMusic (fs, 3.0, 5);
        for (auto& c : b)
        {
            double s1 = 0, s2 = 0, s3 = 0, s4 = 0;
            for (auto& v : c) { s1 += 0.75 * (v - s1); s2 += 0.75 * (s1 - s2); s3 += 0.75 * (s2 - s3); s4 += 0.75 * (s3 - s4); v = (float) s4; }
        }
        MaximizerEngine e;
        Settings s; s.thresholdDb = -14; s.ceilingDb = -1; s.truePeak = true;
        e.setSettings (s); e.prepare (fs, 2);
        run (e, b, 512);
        const double tpk = std::max (sharpTruePeak (b[0], 4800, 0.485), sharpTruePeak (b[1], 4800, 0.485));
        CHECK (toDb (tpk) <= -1.0 + 0.05, "band-limited music, 16x sharp reconstruction: %.3f dBTP", toDb (tpk));
    }
    {
        // worst case: fs/4 sine at 45 degrees (samples at 0.707 of the true peak)
        MaximizerEngine e;
        Settings s; s.thresholdDb = -6; s.ceilingDb = -1; s.truePeak = true;
        e.setSettings (s);
        e.prepare (fs, 1);
        Buffer b (1, std::vector<float> (48000));
        for (int i = 0; i < 48000; ++i) b[0][(size_t) i] = (float) (0.9 * std::sin (2 * kPi * i / 4.0 + kPi / 4));
        run (e, b, 512);
        const double tpk = truePeak (b[0], 4800);
        CHECK (toDb (tpk) <= -1.0 + 0.1, "fs/4 inter-sample test: %.3f dBTP", toDb (tpk));
        // sample-peak mode lets this through (shows that the true-peak detector does its job)
        MaximizerEngine e2;
        s.truePeak = false; e2.setSettings (s); e2.prepare (fs, 1);
        Buffer b2 (1, std::vector<float> (48000));
        for (int i = 0; i < 48000; ++i) b2[0][(size_t) i] = (float) (0.9 * std::sin (2 * kPi * i / 4.0 + kPi / 4));
        run (e2, b2, 512);
        std::printf ("        (same signal in sample-peak mode: %.2f dBTP)\n", toDb (truePeak (b2[0], 4800)));
    }

    std::printf ("[gain reduction amount]\n");
    {
        MaximizerEngine e;
        Settings s; s.thresholdDb = -10; s.ceilingDb = 0; s.truePeak = false; s.autoRelease = false; s.releaseMs = 100;
        e.setSettings (s);
        e.prepare (fs, 2);
        Buffer b (2, std::vector<float> (96000));
        for (int i = 0; i < 96000; ++i) b[0][(size_t) i] = b[1][(size_t) i] = (float) (0.5 * std::sin (2 * kPi * 1000.0 * i / fs));
        run (e, b, 512);
        // input -6 dBFS + 10 dB gain = +4 dBFS -> limited to 0 dBFS => 4 dB of reduction, peak at 0 dBFS
        const double sp = samplePeak (b[0], 48000);
        CHECK (std::abs (toDb (sp) - 0.0) < 0.05, "steady sine reaches the ceiling (%.3f dBFS)", toDb (sp));
        e.meters.grDb.store (0.0f);
        Buffer b3 (2, std::vector<float> (4800));
        for (int i = 0; i < 4800; ++i) b3[0][(size_t) i] = b3[1][(size_t) i] = (float) (0.5 * std::sin (2 * kPi * 1000.0 * (i + 96000) / fs));
        run (e, b3, 512);
        CHECK (std::abs (e.meters.grDb.load() - 4.0) < 0.2, "gain reduction meter %.2f dB (expected ~4.0)", e.meters.grDb.load());
        // low distortion: THD of a limited 1 kHz sine with 100 ms release
        double fund = 0, total = 0;
        const int N = 48000;
        std::vector<double> y (N);
        for (int i = 0; i < N; ++i) y[(size_t) i] = b[0][(size_t) (48000 + i)];
        double re = 0, im = 0;
        for (int i = 0; i < N; ++i) { re += y[(size_t) i] * std::cos (2 * kPi * 1000.0 * i / fs); im += y[(size_t) i] * std::sin (2 * kPi * 1000.0 * i / fs); }
        fund = 2.0 * std::sqrt (re * re + im * im) / N;
        for (int i = 0; i < N; ++i) total += y[(size_t) i] * y[(size_t) i];
        const double rms = std::sqrt (total / N);
        const double thd = std::sqrt (std::max (0.0, rms * rms - fund * fund / 2.0)) / (fund / std::sqrt (2.0));
        CHECK (thd < 0.01, "THD+N of a limited 1 kHz sine: %.4f %%", thd * 100.0);
    }

    std::printf ("[block size independence]\n");
    {
        Settings s; s.thresholdDb = -9; s.ceilingDb = -0.3f; s.truePeak = true; s.link = 0.6f;
        MaximizerEngine a, b2;
        a.setSettings (s); b2.setSettings (s);
        a.prepare (fs, 2); b2.prepare (fs, 2);
        auto x1 = makeMusic (fs, 2.0, 3), x2 = x1;
        run (a, x1, 1);
        run (b2, x2, 4096);
        double diff = 0; for (size_t i = 0; i < x1[0].size(); ++i) diff = std::max (diff, (double) std::abs (x1[0][i] - x2[0][i]));
        CHECK (diff < 1e-6, "block size 1 vs 4096: max difference %.2e", diff);
    }

    std::printf ("[bypass]\n");
    {
        Settings s; s.thresholdDb = -12; s.ceilingDb = -1; s.bypass = true;
        MaximizerEngine e; e.setSettings (s); e.prepare (fs, 2);
        auto x = makeMusic (fs, 1.0), ref = x;
        run (e, x, 512);
        const int L = e.getLatencySamples();
        double diff = 0; for (size_t i = (size_t) L; i < x[0].size(); ++i) diff = std::max (diff, (double) std::abs (x[0][i] - ref[0][i - (size_t) L]));
        CHECK (diff < 1e-7, "bypass = input delayed by the latency (max diff %.2e)", diff);
    }

    std::printf ("[dither]\n");
    {
        Settings s; s.thresholdDb = -6; s.ceilingDb = -0.1f; s.ditherBits = 16; s.shaping = 2;
        MaximizerEngine e; e.setSettings (s); e.prepare (44100.0, 2);
        auto x = makeMusic (44100.0, 2.0);
        run (e, x, 512);
        bool onGrid = true;
        for (size_t i = 10000; i < x[0].size(); ++i)
        {
            const double v = x[0][i] * 32768.0;
            if (std::abs (v - std::round (v)) > 1e-3) { onGrid = false; break; }
        }
        CHECK (onGrid, "16-bit output lands on the 16-bit grid");
        CHECK (toDb (samplePeak (x[0], 10000)) <= -0.1 + 1e-4, "dithered output stays under the ceiling (%.4f)", toDb (samplePeak (x[0], 10000)));
    }

    std::printf ("[loudness]\n");
    {
        Settings s; s.thresholdDb = 0; s.ceilingDb = 0; s.truePeak = false;
        MaximizerEngine e; e.setSettings (s); e.prepare (fs, 2);
        Buffer b (2, std::vector<float> ((size_t) (fs * 5)));
        for (size_t i = 0; i < b[0].size(); ++i) b[0][i] = b[1][i] = (float) (0.1 * std::sin (2 * kPi * 997.0 * i / fs));
        run (e, b, 512);
        const float st = e.meters.shortTerm.load(), in = e.meters.integrated.load();
        CHECK (std::abs (st + 20.0f) < 0.1f && std::abs (in + 20.0f) < 0.1f,
               "stereo 997 Hz at -20 dBFS: short-term %.2f, integrated %.2f LUFS (expected -20.0)", st, in);
    }

    std::printf ("[odd input]\n");
    {
        Settings s; s.thresholdDb = -20;
        MaximizerEngine e; e.setSettings (s); e.prepare (fs, 2);
        Buffer b (2, std::vector<float> (2048, 0.0f));
        b[0][10] = NAN; b[1][20] = INFINITY; b[0][30] = 1e30f;
        run (e, b, 64);
        bool finite = true; double pk = 0;
        for (auto& c : b) for (auto v : c) { finite &= std::isfinite (v); pk = std::max (pk, (double) std::abs (v)); }
        CHECK (finite && toDb (pk) <= -1.0 + 1e-4, "NaN / Inf / huge input -> finite output under the ceiling");
    }

    std::printf ("[CPU]\n");
    for (double rate : { 44100.0, 96000.0 })
    {
        Settings s; s.thresholdDb = -10; s.ceilingDb = -1; s.truePeak = true; s.ditherBits = 24;
        MaximizerEngine e; e.setSettings (s); e.prepare (rate, 2);
        auto x = makeMusic (rate, 30.0);
        const auto t0 = std::chrono::steady_clock::now();
        run (e, x, 512);
        const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        const double load = 100.0 * secs / 30.0;
        CHECK (load < 10.0, "%.0f Hz stereo, true peak + dither: %.2f %% of one core", rate, load);
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED", failures, failures == 1 ? "" : "s");
    std::printf ("== Recovery from NaN / Inf (the plug-in must not stay silent)\n");
    {
        const double fs = 48000.0;
        for (int block : { 64, 512 })
        {
            const double clean = poisonRun (fs, block, false, {});
            const double bad = poisonRun (fs, block, true, {});
            CHECK (bad >= 0.0, "output stays finite after a NaN/Inf input block (block %d)", block);
            CHECK (bad > 0.0 && std::abs (toDb (bad) - toDb (clean)) < 1.0,
                   "level back to normal after a NaN/Inf input block (block %d: %.4f, clean run %.4f)", block, bad, clean);
        }
        const double clean = poisonRun (fs, 256, false, {});
        const double bad = poisonRun (fs, 256, false, [] (MaximizerEngine& e) { e.debugPoisonForTests(); });
        CHECK (bad >= 0.0, "output stays finite with an infinite release envelope");
        CHECK (bad > 0.0 && std::abs (toDb (bad) - toDb (clean)) < 1.0,
               "level back to normal after an infinite release envelope (%.4f, clean run %.4f)", bad, clean);
    }

    return failures == 0 ? 0 : 1;
}
