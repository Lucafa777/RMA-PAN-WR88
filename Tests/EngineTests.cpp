// Offline tests of the audio engine. Prints PASS or FAIL per line and returns the number of failures.
#include "../Source/dsp/ChannelStrip.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <random>

using namespace wr;

static int failures = 0;
static void check (bool ok, const char* name, double value) { std::printf ("%s  %-58s %.3f\n", ok ? "PASS" : "FAIL", name, value); failures += ok ? 0 : 1; }
static double dB (double x) { return 20.0 * std::log10 (std::max (x, 1.0e-12)); }

struct Run { std::vector<float> l, r; };

static Run run (double fs, const Params& p, const std::vector<float>& in, int block = 256)
{
    ChannelStrip s;
    s.prepare (fs, p);
    Run out { in, in };
    for (size_t i = 0; i < in.size(); i += (size_t) block)
        s.process (out.l.data() + i, out.r.data() + i, (int) std::min (in.size() - i, (size_t) block), p);
    return out;
}

static std::vector<float> sine (double fs, double hz, double level, double seconds)
{
    std::vector<float> x ((size_t) (fs * seconds));
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (level * std::sin (6.283185307179586 * hz * (double) i / fs));
    return x;
}

/** Amplitude of one frequency over the last half of the signal, with a Hann window. */
static double tone (const std::vector<float>& x, double fs, double hz)
{
    const size_t start = x.size() / 2, n = x.size() - start;
    double re = 0, im = 0, sum = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (6.283185307179586 * (double) i / (double) n), a = 6.283185307179586 * hz * (double) i / fs;
        re += w * x[start + i] * std::cos (a); im += w * x[start + i] * std::sin (a); sum += w;
    }
    return 2.0 * std::sqrt (re * re + im * im) / sum;
}

static double gainAt (double fs, const Params& p, double hz, double level = 0.01) { return dB (tone (run (fs, p, sine (fs, hz, level, 0.6)).l, fs, hz) / level); }

static double thd (double fs, const Params& p, double hz, double level)
{
    const auto y = run (fs, p, sine (fs, hz, level, 0.8)).l;
    double sum = 0;
    for (int h = 2; h * hz < fs * 0.45 && h < 12; ++h) sum += std::pow (tone (y, fs, h * hz), 2);
    return 100.0 * std::sqrt (sum) / tone (y, fs, hz);
}

int main (int argc, char**)
{
    const double fs = 48000;
    const double level18 = std::pow (10.0, -18.0 / 20.0);
    Params flat;

    if (argc > 1)   // table for tuning
    {
        for (float bias : { -1.0f, -0.5f, -0.25f, 0.0f, 0.25f, 0.5f, 1.0f })
            for (int input = 0; input < 3; input += 2)
                for (double in : { -30., -18., -6. })
                {
                    Params p; p.input = input; p.bias = bias;
                    const double a = std::pow (10.0, in / 20.0);
                    const auto y = run (fs, p, sine (fs, 220, a, 0.8)).l;
                    const double f = tone (y, fs, 220);
                    std::printf ("bias %+4.1f  input %d  %5.0f dBFS  out %6.2f dB  THD %7.3f%%  h2 %6.1f  h3 %6.1f  h5 %6.1f\n", bias, input, in, dB (f / a), thd (fs, p, 220, a),
                                 dB (tone (y, fs, 440) / f), dB (tone (y, fs, 660) / f), dB (tone (y, fs, 1100) / f));
                }
        for (int input = 0; input < 3; ++input)
            for (double in : { -30., -18., -12., -6., 0. })
            {
                Params p; p.input = input;
                const double a = std::pow (10.0, in / 20.0);
                const auto y = run (fs, p, sine (fs, 220, a, 0.8)).l;
                const double f = tone (y, fs, 220);
                std::printf ("input %d  %5.0f dBFS  out %6.2f dB  THD %7.3f%%  h2 %6.1f  h3 %6.1f  h5 %6.1f\n", input, in, dB (f / a), thd (fs, p, 220, a),
                             dB (tone (y, fs, 440) / f), dB (tone (y, fs, 660) / f), dB (tone (y, fs, 1100) / f));
            }
        return 0;
    }

    // The same response at every oversampling setting
    for (int os = 0; os < 4; ++os)
    {
        Params p; p.oversampling = os;
        double worst = 0;
        for (double f : { 20., 100., 1000., 5000., 10000., 15000. })
            worst = std::max (worst, std::abs (gainAt (fs, p, f)));
        char name[80]; std::snprintf (name, sizeof name, "flat 20 Hz - 15 kHz with oversampling %dx (dB)", 1 << os);
        check (worst < 1.1, name, worst);
    }

    // Response with everything flat, against the manual: 20 Hz to 20 kHz within 1 dB (or so at the very edges).
    for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        double worst = 0;
        for (double f : { 20., 40., 100., 1000., 5000., 10000., 15000., 19000. })
            worst = std::max (worst, std::abs (gainAt (rate, flat, f)));
        char name[80]; std::snprintf (name, sizeof name, "flat 20 Hz - 19 kHz at %.0f Hz (dB)", rate);
        check (worst < 1.3, name, worst);
    }

    // Equaliser against points read from the published curves, knob at maximum.
    struct Point { const char* name; int band, pos; double hz, want; };
    for (const Point& t : { Point { "low 60: 60 Hz", 0, 0, 60, 13.9 }, { "low 60: 184 Hz", 0, 0, 184, 10 }, { "low 60: 445 Hz", 0, 0, 445, 4 },
                            { "low 120: 300 Hz", 0, 1, 300, 10 }, { "low 120: 723 Hz", 0, 1, 723, 4 }, { "low 240: 473 Hz", 0, 2, 473, 10 }, { "low 240: 1.25 kHz", 0, 2, 1250, 4 },
                            { "mid 400: 387 Hz", 1, 0, 387, 13.1 }, { "mid 400: 158 Hz", 1, 0, 158, 4 }, { "mid 400: 950 Hz", 1, 0, 950, 4 },
                            { "high 4k: 2.17 kHz", 2, 0, 2170, 8 }, { "high 8k: 4.9 kHz", 2, 1, 4900, 10 }, { "high 8k: 1.65 kHz", 2, 1, 1650, 4 }, { "high 12k: 5.9 kHz", 2, 2, 5900, 8 }, { "high 12k: 2.5 kHz", 2, 2, 2500, 4 } })
        for (float sign : { 1.0f, -1.0f })
        {
            Params p;
            if (t.band == 0) { p.lowDb = 12 * sign; p.lowFreq = t.pos; }
            if (t.band == 1) { p.midDb = 12 * sign; p.midHz = 400; }
            if (t.band == 2) { p.highDb = 12 * sign; p.highFreq = t.pos; }
            const double got = gainAt (fs, p, t.hz, 0.003) - gainAt (fs, flat, t.hz, 0.003);
            char name[80]; std::snprintf (name, sizeof name, "%s %s, manual %.1f dB", t.name, sign > 0 ? "boost" : "cut", t.want * sign);
            check (std::abs (got - t.want * sign) < 1.3, name, got);
        }

    { Params p; p.highDb = p.midDb = p.lowDb = 12; p.eqIn = false; check (std::abs (gainAt (fs, p, 400) - gainAt (fs, flat, 400)) < 0.01, "EQ switched out is flat (dB)", gainAt (fs, p, 400)); }

    { Params p; p.lowCut = true;
      const double at80 = gainAt (fs, p, 80) - gainAt (fs, flat, 80), oct = gainAt (fs, p, 20) - gainAt (fs, p, 40) - gainAt (fs, flat, 20) + gainAt (fs, flat, 40);
      check (std::abs (at80 + 3.0) < 0.2, "low cut at 80 Hz (dB)", at80);
      check (std::abs (oct + 18.0) < 0.6, "low cut slope (dB per octave)", oct); }

    // Preamp
    check (thd (fs, flat, 1000, level18) < 0.03, "Line at -18 dBFS: distortion, manual typical 0.02 (%)", thd (fs, flat, 1000, level18));
    { Params p; p.input = 1; const double t = thd (fs, p, 220, level18); check (t > 0.1 && t < 1.5, "Pad at -18 dBFS warms up (% THD)", t); }
    { Params p; p.input = 2; const double t = thd (fs, p, 220, level18 * 2); check (t > 4 && t < 25, "Mic at -12 dBFS drives (% THD)", t); }
    { double worst = 0; for (int i = 0; i < 3; ++i) { Params p; p.input = i; worst = std::max (worst, std::abs (gainAt (fs, p, 1000, 0.003))); } check (worst < 0.15, "Line, Pad and Mic keep the same quiet level (dB)", worst); }

    // Aliasing: a loud 5 kHz tone in Mic. Anything that is not a harmonic was folded.
    double folded[4] {};
    for (double rate : { 44100.0, 96000.0 })
    for (int os = 0; os < 4; ++os)
    {
        Params p; p.input = 2; p.gainDb = 12; p.oversampling = os; p.bias = 0.5f;
        const double f0 = 4987.0;
        const auto y = run (rate, p, sine (rate, f0, 0.5, 1.0)).l;
        double worst = 0;
        for (int h = 5; h < 30; ++h)
        {
            double f = std::fmod (h * f0, rate); if (f > rate / 2) f = rate - f;
            if (f < 20 || f > 18000 || std::abs (std::remainder (f, f0)) < 60) continue;
            worst = std::max (worst, tone (y, rate, f));
        }
        const double level = dB (worst / tone (y, rate, f0));
        char name[80]; std::snprintf (name, sizeof name, "aliasing when driven hard, %.0f Hz at %dx (dB)", rate, 1 << os);
        const double limits[4] { -10, -25, -60, -75 };
        check (level < limits[os], name, level);
        if (rate < 50000) folded[os] = level;
    }
    check (folded[1] < folded[0] - 10 && folded[2] < folded[1] - 10 && folded[3] < folded[2], "each step of oversampling folds less (dB at 8x)", folded[3]);

    // Bias. It has to be plain to hear on any input and at any level, without changing the loudness much.
    {
        // A decaying chord with some pick noise, as loud as an ordinary track
        std::vector<float> chord ((size_t) (fs * 3));
        std::mt19937 rng (5); std::uniform_real_distribution<float> u (-1.0f, 1.0f);
        for (size_t i = 0; i < chord.size(); ++i)
        {
            const double t = (double) (i % 48000) / fs, a = 0.16 * std::exp (-t * 3.0) * std::min (1.0, t * 500.0);
            double v = 0;
            for (double f : { 110.0, 164.8, 220.0, 277.2 }) for (int h = 1; h < 6; ++h) v += std::sin (6.283185307179586 * f * h * t) / (h * h);
            chord[i] = (float) (a * v) + 0.05f * u (rng) * (float) std::exp (-t * 200.0);
        }
        const auto rms = [] (const std::vector<float>& x) { double s = 0; for (float v : x) s += (double) v * v; return std::sqrt (s / (double) x.size()); };
        const auto top = [] (const std::vector<float>& x) { double s = 0; for (float v : x) s = std::max (s, (double) std::abs (v)); return s; };
        for (int input = 0; input < 3; ++input)
        {
            Params p; p.input = input;
            const auto middle = run (fs, p, chord).l;
            for (float bias : { -1.0f, -0.5f, 0.5f, 1.0f })
            {
                p.bias = bias;
                const auto y = run (fs, p, chord).l;
                const double gain = rms (y) / rms (middle);
                auto rest = y; for (size_t i = 0; i < y.size(); ++i) rest[i] = (float) (y[i] / gain - middle[i]);
                char name[90];
                std::snprintf (name, sizeof name, "bias %+.1f on input %d: what changes in the sound (dB)", bias, input);
                check (dB (rms (rest) / rms (middle)) > (std::abs (bias) > 0.9f ? -12 : -18), name, dB (rms (rest) / rms (middle)));
                std::snprintf (name, sizeof name, "bias %+.1f on input %d: loudness (dB)", bias, input);
                check (std::abs (dB (gain)) < 2, name, dB (gain));
                std::snprintf (name, sizeof name, "bias %+.1f on input %d: peaks (dB)", bias, input);
                check (dB (top (y) / top (middle)) < 5, name, dB (top (y) / top (middle)));
            }
        }
        const auto harmonic = [&] (float bias, int h) { Params p; p.bias = bias; const auto y = run (fs, p, sine (fs, 220, level18, 0.8)).l; return dB (tone (y, fs, 220 * h) / tone (y, fs, 220)); };
        check (harmonic (1, 2) > -20 && harmonic (1, 2) > harmonic (1, 3), "hot is mostly second harmonic (dB)", harmonic (1, 2));
        check (harmonic (-1, 3) > -20 && harmonic (-1, 2) < -50, "cold is odd harmonics (dB)", harmonic (-1, 3));
    }

    // Levels, pan, phase, bypass, latency
    { Params p; p.faderDb = kFaderOff; const auto y = run (fs, p, sine (fs, 440, 0.5, 0.5)); double m = 0; for (float v : y.l) m = std::max (m, (double) std::abs (v)); check (m == 0.0, "fader at the bottom is silence", m); }
    { Params p; p.faderDb = 10; check (std::abs (gainAt (fs, p, 1000) - 10) < 0.05, "fader at +10 (dB)", gainAt (fs, p, 1000)); }
    { Params p; p.pan = 1; const auto y = run (fs, p, sine (fs, 440, 0.1, 0.4)); check (tone (y.l, fs, 440) < 1e-5 && std::abs (dB (tone (y.r, fs, 440) / 0.1)) < 0.1, "pan right mutes left only", tone (y.l, fs, 440)); }
    { Params p; p.phase = true; const auto a = run (fs, flat, sine (fs, 440, 0.01, 0.4)).l, b = run (fs, p, sine (fs, 440, 0.01, 0.4)).l; double m = 0; for (size_t i = 0; i < a.size(); ++i) m = std::max (m, (double) std::abs (a[i] + b[i])); check (m < 2e-5, "phase switch inverts", m * 1000); }
    for (double rate : { 44100.0, 96000.0, 192000.0 })
        for (int os = 0; os < 4; ++os)
        {
            Params p; p.oversampling = os;
            ChannelStrip s; s.prepare (rate, p);
            std::vector<float> x (4096, 0.0f); x[100] = 0.01f;
            const auto y = run (rate, p, x).l;
            size_t at = 0; for (size_t i = 0; i < y.size(); ++i) if (std::abs (y[i]) > std::abs (y[at])) at = i;
            char name[80]; std::snprintf (name, sizeof name, "latency at %.0f Hz with %dx (samples)", rate, 1 << os);
            check (std::abs ((int) at - 100 - s.latency (os)) <= (rate > 100000 ? 1 : 0), name, s.latency (os));

            p.bypass = true;
            const auto z = run (rate, p, x).l; bool same = true;
            for (size_t i = 0; i < z.size(); ++i) same = same && z[i] == ((int) i == 100 + s.latency (os) ? 0.01f : 0.0f);
            check (same, "bypass is the untouched input", same);
        }

    // Robustness
    std::mt19937 rng (7);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    { std::vector<float> noise (48000); for (auto& v : noise) v = u (rng) - 0.5f;
      Params p; p.input = 1; p.gainDb = 9; p.highDb = 6; p.lowDb = -5; p.midDb = 4; p.lowCut = true;
      const auto a = run (fs, p, noise, 32).l, b = run (fs, p, noise, 1021).l; double m = 0; for (size_t i = 0; i < a.size(); ++i) m = std::max (m, (double) std::abs (a[i] - b[i])); check (m == 0.0, "same sound at any buffer size", m); }
    for (double rate : { 44100.0, 192000.0 })
    {
        ChannelStrip s; s.prepare (rate, flat);
        bool finite = true; double top = 0; int os = 2;
        for (int i = 0; i < 1500; ++i)
        {
            Params p; p.gainDb = -12 + 48 * u (rng); p.input = (int) (u (rng) * 2.99f); p.phase = u (rng) > 0.5f; p.eqIn = u (rng) > 0.3f;
            p.highDb = 24 * u (rng) - 12; p.midDb = 24 * u (rng) - 12; p.lowDb = 24 * u (rng) - 12; p.highFreq = (int) (u (rng) * 2.99f); p.lowFreq = (int) (u (rng) * 2.99f);
            p.midHz = 400 + 5900 * u (rng); p.lowCut = u (rng) > 0.5f; p.faderDb = -70 + 80 * u (rng); p.pan = 2 * u (rng) - 1; p.bypass = u (rng) > 0.9f; p.bias = 2 * u (rng) - 1; if (i % 9 == 0) os = (int) (u (rng) * 3.99f); p.oversampling = os;
            std::vector<float> l (333), r (333); for (auto* v : { &l, &r }) for (auto& x : *v) x = 2 * u (rng) - 1;
            if (i == 700) l[5] = std::nanf ("");
            s.process (l.data(), r.data(), 333, p);
            for (auto* v : { &l, &r }) for (float x : *v) { finite = finite && std::isfinite (x); top = std::max (top, (double) std::abs (x)); }
        }
        check (finite && top < 12, "wild automation stays finite and bounded (peak)", top);
    }
    { // A click is energy above the tone: move every continuous control during a sine and look at the largest jump between samples.
      ChannelStrip s; Params p; s.prepare (fs, p); auto x = sine (fs, 100, 0.1, 1.0); auto r = x; double jump = 0; float last = 0;
      for (size_t i = 0; i + 64 <= x.size(); i += 64) { if (i == 64 * 300) { p.faderDb = -20; p.midDb = 12; p.lowFreq = 2; p.lowDb = 6; p.input = 2; p.lowCut = true; p.phase = true; p.bias = 0.7f; } if (i == 64 * 500) p.oversampling = 3; if (i == 64 * 600) p.oversampling = 0;
          s.process (x.data() + i, r.data() + i, 64, p); for (size_t k = i; k < i + 64; ++k) { if (i > 64 * 200) jump = std::max (jump, (double) std::abs (x[k] - last)); last = x[k]; } }
      check (jump < 0.006, "switching everything at once does not click (step)", jump); }

    for (int os = 0; os < 4; ++os)
    {
        ChannelStrip s; Params p; p.input = 1; p.midDb = 3; p.oversampling = os; s.prepare (fs, p);
        auto l = sine (fs, 220, 0.3, 5); auto r = l;
        const auto t = std::chrono::steady_clock::now();
        for (size_t i = 0; i + 256 <= l.size(); i += 256) s.process (l.data() + i, r.data() + i, 256, p);
        std::printf ("INFO  stereo at 48 kHz, one core of this machine, %dx %*s %.2f %%\n", 1 << os, 12, "", std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count() * 20.0);
    }

    std::printf ("%d failure(s)\n", failures);
    return failures;
}
