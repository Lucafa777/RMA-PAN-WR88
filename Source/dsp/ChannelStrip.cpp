#include "ChannelStrip.h"

#include <algorithm>
#include <cmath>

namespace wr
{
namespace
{
constexpr float kPi = 3.14159265358979f;

// Equaliser, fitted to the response curves in the WR-8816 manual ("Typical performance", page 15).
// The shelves reach their full gain near the printed frequency, so their midpoint sits well inside.
struct Shelf { float midpoint, q; };
constexpr std::array<Shelf, 3> kLow  {{ { 276.0f, 0.54f }, { 475.0f, 0.54f }, { 727.0f, 0.52f } }};   // 60, 120, 240 Hz
constexpr std::array<Shelf, 3> kHigh {{ { 1788.0f, 0.53f }, { 2841.0f, 0.49f }, { 4738.0f, 0.46f } }}; // 4, 8, 12 kHz
constexpr float kShelfScale = 14.2f / 12.0f;    // real gain at the end of the travel, over the printed one
constexpr float kBellScale  = 13.2f / 12.0f;
constexpr float kBellQ      = 1.63f;

// Level at which the preamp clips, in Line. Pad and Mic bring it 12 and 24 dB closer.
constexpr float kPreCeiling = 3.981f;           // +12 dBFS
constexpr float kOutCeiling = 3.162f;           // +10 dBFS
constexpr std::array<float, 3> kDriveDb { 0.0f, 12.0f, 24.0f };

constexpr double kMaxRate = 400000.0;           // going beyond this costs a lot and changes nothing
constexpr float  kLean = 0.028f;                // operating point of the preamp

float fromDb (float db) { return std::pow (10.0f, db * 0.05f); }

/** Straight at low level, rounding smoothly into the ceiling at 1: x / (1 + |x|^2.5)^0.4 */
float exactCurve (float a) { return a / std::pow (1.0f + a * a * std::sqrt (a), 0.4f); }

struct Curve
{
    static constexpr int kSize = 4096;
    static constexpr float kEnd = 8.0f;
    std::array<float, kSize + 2> y {};
    Curve() { for (int i = 0; i < kSize + 2; ++i) y[(size_t) i] = exactCurve ((float) i * kEnd / (float) kSize); }
    float operator() (float x) const
    {
        const float a = std::abs (x);
        if (a >= kEnd)
            return std::copysign (exactCurve (std::min (a, 1.0e6f)), x);
        const float p = a * ((float) kSize / kEnd);
        const int i = (int) p;
        return std::copysign (y[(size_t) i] + (p - (float) i) * (y[(size_t) i + 1] - y[(size_t) i]), x);
    }
};
const Curve saturate;

/** Bias turned hot: the wave leans to one side and is pressed against the curve. x is relative to the level of the signal. */
float hotShape (float x, float push, float offset) { return saturate (push * x + offset) - saturate (offset); }

/** Bias turned cold: the two halves of the wave no longer meet, and what is smaller than the gap falls into it. */
float coldShape (float x, float gap) { return std::copysign (std::sqrt (x * x + gap * gap) - gap, x); }

/** What a shape does to the loudness of a sine, to make up for it. */
template <typename Shape>
float loudness (Shape&& shape)
{
    float sum = 0, square = 0;
    constexpr int n = 64;
    for (int i = 0; i < n; ++i)
    {
        const float y = shape (0.95f * std::sin (2.0f * kPi * ((float) i + 0.5f) / (float) n));
        sum += y;
        square += y * y;
    }
    return std::sqrt (std::max (1.0e-12f, square / n - (sum / n) * (sum / n))) / (0.95f * 0.70710678f);
}

float limitOutput (float x)
{
    const float r = x / kOutCeiling, r2 = r * r;
    return r2 < 1.0e-4f ? x : x / std::sqrt (std::sqrt (1.0f + r2 * r2));
}
}

//==============================================================================
void HalfBand::design (int newM)
{
    m = newM;
    taps = 2 * m + 2;
    h.assign ((size_t) taps, 0.0f);

    const auto bessel = [] (double x)
    {
        double sum = 1, term = 1;
        for (int k = 1; k < 40; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; }
        return sum;
    };
    const double pi = 3.14159265358979323846, beta = 9.0;
    const int centre = 2 * m + 1;
    double sum = 0;
    std::vector<double> exact ((size_t) taps);
    for (int i = 0; i < taps; ++i)
    {
        const double n = 2 * i - centre, w = n / centre;
        exact[(size_t) i] = std::sin (pi * n * 0.5) / (pi * n) * bessel (beta * std::sqrt (std::max (0.0, 1.0 - w * w))) / bessel (beta);
        sum += exact[(size_t) i];
    }
    for (int i = 0; i < taps; ++i)
        h[(size_t) i] = (float) (exact[(size_t) i] * 0.5 / sum);

    upLine.assign ((size_t) taps * 2, 0.0f);
    downLine.assign ((size_t) taps * 2, 0.0f);
    midLine.assign ((size_t) m + 1, 0.0f);
    reset();
}

void HalfBand::reset()
{
    std::fill (upLine.begin(), upLine.end(), 0.0f);
    std::fill (downLine.begin(), downLine.end(), 0.0f);
    std::fill (midLine.begin(), midLine.end(), 0.0f);
    upPos = downPos = midPos = 0;
}

namespace
{
/** Writes twice, so the newest `taps` samples are always contiguous. Returns the newest, older ones follow. */
const float* push (std::vector<float>& line, int& pos, int taps, float x)
{
    pos = pos == 0 ? taps - 1 : pos - 1;
    line[(size_t) pos] = line[(size_t) (pos + taps)] = x;
    return line.data() + pos;
}

float convolve (const float* x, const float* h, int taps)
{
    // The filter is symmetrical: fold it to halve the multiplications.
    float a = 0, b = 0, c = 0, d = 0;
    const int half = taps / 2, last = taps - 1;
    int i = 0;
    for (; i + 3 < half; i += 4)
    {
        a += h[i]     * (x[i]     + x[last - i]);
        b += h[i + 1] * (x[i + 1] + x[last - i - 1]);
        c += h[i + 2] * (x[i + 2] + x[last - i - 2]);
        d += h[i + 3] * (x[i + 3] + x[last - i - 3]);
    }
    for (; i < half; ++i)
        a += h[i] * (x[i] + x[last - i]);
    return a + b + c + d;
}
}

void HalfBand::up (float in, float& first, float& second)
{
    const float* x = push (upLine, upPos, taps, in);
    first  = 2.0f * convolve (x, h.data(), taps);
    second = x[m];
}

float HalfBand::down (float first, float second)
{
    const float y = convolve (push (downLine, downPos, taps, first), h.data(), taps) + 0.5f * midLine[(size_t) midPos];
    midLine[(size_t) midPos] = second;               // read again m + 1 samples later
    if (++midPos > m) midPos = 0;
    return y;
}

void Svf::set (double g, double k, double n0, double n1, double n2)
{
    a1 = 1.0 / (1.0 + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
    m0 = n0; m1 = n1; m2 = n2;
}

float Svf::process (float x)
{
    const double v3 = x - s2;
    const double v1 = a1 * s1 + a2 * v3;
    const double v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2.0 * v1 - s1;
    s2 = 2.0 * v2 - s2;
    return (float) (m0 * x + m1 * v1 + m2 * v2);
}

//==============================================================================
void ChannelStrip::Channel::reset()
{
    for (auto& stage : stages)
        stage.reset();
    align.fill (0.0f);
    tilt.reset();
    high.reset(); mid.reset(); low.reset(); cut2.reset();
    cut1.reset(); dc.reset(); top.reset(); pre.reset(); post.reset();
    sag = level = 0;
}

void ChannelStrip::prepare (double sampleRate, const Params& p)
{
    inputRate = sampleRate;
    for (auto& c : channels)
    {
        c.stages[0].design (sampleRate < 60000.0 ? 27 : 13);
        c.stages[1].design (4);
        c.stages[2].design (4);
        c.dry.assign ((size_t) latency (3) + 1, 0.0f);
    }
    tickCoeff = 1.0f - std::exp (-(float) kTick / (0.012f * (float) sampleRate));
    swapStep  = 1.0f / (0.006f * (float) sampleRate);

    setTargets (p);
    configure (stagesFor (p.oversampling));
    reset();
}

int ChannelStrip::stagesFor (int oversampling) const
{
    int n = std::clamp (oversampling, 0, 3);
    while (n > 0 && inputRate * (1 << n) > kMaxRate)
        --n;
    return n;
}

int ChannelStrip::latency (int oversampling) const
{
    // The stages delay by 55 (or 27), 4.5 and 2.25 samples. What is missing to a whole number is added in configure().
    const int n = stagesFor (oversampling);
    const int first = inputRate < 60000.0 ? 55 : 27;
    return n == 0 ? 0 : n == 1 ? first : n == 2 ? first + 5 : first + 7;
}

void ChannelStrip::configure (int stages)
{
    numStages = stages;
    rate = inputRate * (1 << stages);
    totalLatency = latency (stages);

    const auto tangent = [this] (double hz) { return std::tan (3.14159265358979 * std::min (hz / rate, 0.49)); };
    const auto pole = [] (double g) { return g / (1.0 + g); };
    const double lift = tangent (9000.0);
    for (auto& c : channels)
    {
        c.dc.g   = pole (tangent (10.5));       // -1 dB at 20 Hz
        c.top.g  = pole (tangent (42000.0));    // just under -1 dB at 20 kHz
        c.pre.g  = pole (lift);
        c.post.g = lift / (1.6 + lift);         // 1.6 times lower, which undoes the lift exactly
        c.tilt.g = pole (tangent (650.0));
        c.cut1.g = pole (tangent (80.0));
        c.cut2.set (tangent (80.0), 1.0, 1.0, -1.0, -1.0);
    }
    sagCoeff  = 1.0f - std::exp (-1.0f / (0.040f * (float) rate));
    levelUp   = 1.0f - std::exp (-1.0f / (0.0004f * (float) rate));
    levelDown = 1.0f - std::exp (-1.0f / (0.160f * (float) rate));
    clear();
}

/** Empties the filters but keeps every control where it is. */
void ChannelStrip::clear()
{
    for (auto& c : channels)
        c.reset();
    filtersMoving = true;
    updateFilters();
}

void ChannelStrip::reset()
{
    block = value = target;
    step.fill (0.0f);
    countdown = dryPos = 0;
    peak = 0;
    swap = 1.0f;
    for (auto& c : channels)
        std::fill (c.dry.begin(), c.dry.end(), 0.0f);
    clear();
}

void ChannelStrip::setTargets (const Params& p)
{
    target[gain]   = (p.phase ? -1.0f : 1.0f) * fromDb (p.gainDb);
    target[drive]  = fromDb (kDriveDb[(size_t) std::clamp (p.input, 0, 2)]) / kPreCeiling;

    if (std::abs (p.bias - lastBias) > 1.0e-4f)
        setBias (p.bias);

    target[high]   = p.eqIn ? p.highDb * kShelfScale : 0.0f;
    target[mid]    = p.eqIn ? p.midDb  * kBellScale  : 0.0f;
    target[low]    = p.eqIn ? p.lowDb  * kShelfScale : 0.0f;
    target[highHz] = (float) std::clamp (p.highFreq, 0, 2);
    target[midHz]  = std::log (std::clamp (p.midHz, 400.0f, 6300.0f));
    target[lowHz]  = (float) std::clamp (p.lowFreq, 0, 2);
    target[cut]    = p.lowCut ? 1.0f : 0.0f;
    target[fader]  = p.faderDb <= kFaderOff + 0.05f ? 0.0f : fromDb (p.faderDb);
    const float pan = std::clamp (p.pan, -1.0f, 1.0f);
    target[panL]   = pan > 0 ? std::cos (pan * kPi * 0.5f) : 1.0f;     // unity in the centre
    target[panR]   = pan < 0 ? std::cos (pan * kPi * 0.5f) : 1.0f;
    target[wet]    = p.bypass ? 0.0f : 1.0f;
}

void ChannelStrip::setBias (float bias)
{
    // Both sides follow the level of the signal, so they work the same on a quiet track in Line and a loud one in Mic.
    lastBias = bias;
    const float b = std::clamp (bias, -1.0f, 1.0f), hot = std::pow (std::max (b, 0.0f), 1.1f), cold = std::pow (std::max (-b, 0.0f), 1.1f);

    const float press = 0.001f + 2.8f * hot, leaning = 0.85f * hot;
    target[push]      = press;
    target[offset]    = leaning;
    target[hotLevel]  = fromDb (-1.8f * hot) * press / loudness ([&] (float x) { return hotShape (x, press, leaning); });

    const float space = 0.60f * cold;
    target[gap]       = space;
    target[coldLevel] = fromDb (1.8f * cold) / loudness ([&] (float x) { return coldShape (x, space); });

    // The few dB in the levels above were set with chords, which gain and lose differently from a sine.
    // Hot is also rounder and cold leaner, a few dB around the middle.
    target[lows]  = fromDb (3.0f * hot - 3.5f * cold);
    target[highs] = fromDb (2.5f * cold - 3.0f * hot);
}

void ChannelStrip::tick()
{
    value = block;
    bool moved = false;
    for (int i = 0; i < numGlides; ++i)
    {
        const auto n = (size_t) i;
        float next = block[n] + (target[n] - block[n]) * tickCoeff;
        if (std::abs (target[n] - next) < 1.0e-5f)
            next = target[n];
        if (i >= high && i <= lowHz && ! (next >= block[n] && next <= block[n]))
            moved = true;
        step[n] = (next - block[n]) / (float) kTick;
        block[n] = next;
    }
    if (moved || filtersMoving)
        updateFilters();
    filtersMoving = moved;
}

void ChannelStrip::updateFilters()
{
    const auto between = [] (const std::array<Shelf, 3>& table, float position)
    {
        const int i = std::min ((int) position, 1);
        const float t = position - (float) i;
        const auto& a = table[(size_t) i]; const auto& b = table[(size_t) i + 1];
        return Shelf { a.midpoint * std::pow (b.midpoint / a.midpoint, t), a.q + t * (b.q - a.q) };
    };
    const auto warp = [this] (float hz) { return std::tan (3.14159265358979 * std::min ((double) hz / rate, 0.45)); };

    for (auto& c : channels)
    {
        {
            const auto s = between (kLow, block[lowHz]);
            const float A = std::pow (10.0f, block[low] / 40.0f), k = 1.0f / s.q;
            c.low.set (warp (s.midpoint) / std::sqrt (A), k, 1.0f, k * (A - 1.0f), A * A - 1.0f);
        }
        {
            const auto s = between (kHigh, block[highHz]);
            const float A = std::pow (10.0f, block[high] / 40.0f), k = 1.0f / s.q;
            c.high.set (warp (s.midpoint) * std::sqrt (A), k, A * A, k * (1.0f - A) * A, 1.0f - A * A);
        }
        {
            // Cuts mirror boosts exactly, as in the published curves.
            const float G = fromDb (std::abs (block[mid])), wide = G / kBellQ, narrow = 1.0f / kBellQ;
            const bool boost = block[mid] >= 0;
            c.mid.set (warp (std::exp (block[midHz])), boost ? narrow : wide, 1.0f, boost ? wide - narrow : narrow - wide, 0.0f);
        }
    }
}

float ChannelStrip::strip (Channel& c, float x)
{
    // Preamp. It strains a little earlier in the treble, which is how its measured distortion rises,
    // and its operating point leans over when it is held against the ceiling.
    x *= value[drive];
    peak = std::max (peak, std::abs (x));
    const float hot = x + 0.6f * (x - c.pre.low (x));
    const float point = kLean + 0.17f * c.sag;
    float y = saturate (hot + point) - saturate (point);
    c.sag += (std::min (std::abs (y), 1.0f) - c.sag) * sagCoeff;
    y -= 0.375f * (y - c.post.low (y));             // exact inverse of the treble lift
    y /= value[drive];

    if (value[push] > 0.0015f || value[gap] > 0.0f || value[lows] != 1.0f)
    {
        const float size = std::abs (y);
        c.level += (size - c.level) * (size > c.level ? levelUp : levelDown);
        const float scale = c.level + 1.0e-6f;
        float u = y / scale;
        if (value[push] > 0.0015f) u = hotShape (u, value[push], value[offset]) * value[hotLevel] / value[push];
        if (value[gap] > 0.0f)     u = coldShape (u, value[gap]) * value[coldLevel];
        y = u * scale;
        y = value[highs] * y + (value[lows] - value[highs]) * c.tilt.low (y);
    }

    y = c.low.process (c.mid.process (c.high.process (y)));

    const float cutOut = c.cut2.process (y - c.cut1.low (y));
    y += value[cut] * (cutOut - y);

    y = limitOutput (y * value[fader]);
    y -= c.dc.low (y);
    return c.top.low (y);
}

float ChannelStrip::oversampled (Channel& c, float x, int stage)
{
    if (stage == numStages)
        return strip (c, x);

    auto& filter = c.stages[(size_t) stage];
    float a, b;
    filter.up (x, a, b);
    a = oversampled (c, a, stage + 1);
    b = oversampled (c, b, stage + 1);

    // One sample at the highest rate rounds 4.5 up to 5 with two stages, and 6.75 up to 7 with three.
    if (stage == numStages - 1 && numStages > 1)
    {
        const float late = c.align[(size_t) stage];
        c.align[(size_t) stage] = b;
        b = a;
        a = late;
    }
    return filter.down (a, b);
}

void ChannelStrip::process (float* left, float* right, int numSamples, const Params& p)
{
    setTargets (p);
    float* io[2] { left, right };
    peak = 0;
    const int wanted = stagesFor (p.oversampling);

    for (int n = 0; n < numSamples; ++n)
    {
        // A change of oversampling happens in a silence of a few milliseconds.
        if (wanted != numStages)
        {
            swap = std::max (0.0f, swap - swapStep);
            if (swap <= 0.0f)
            {
                configure (wanted);
                for (auto& c : channels)
                    std::fill (c.dry.begin(), c.dry.end(), 0.0f);
                dryPos = 0;
                swap = -(float) (totalLatency + 32) * swapStep;     // stay silent until the filters have filled
            }
        }
        else if (swap < 1.0f)
            swap = std::min (1.0f, swap + swapStep);

        if (countdown == 0) { tick(); countdown = kTick; }
        --countdown;
        for (size_t i = 0; i < value.size(); ++i)
            value[i] += step[i];

        for (int ch = 0; ch < 2; ++ch)
        {
            auto& c = channels[(size_t) ch];
            const float in = std::isfinite (io[ch][n]) ? io[ch][n] : 0.0f;
            const float y = oversampled (c, in * value[gain], 0);

            c.dry[(size_t) dryPos] = in;
            const float dry = c.dry[(size_t) ((dryPos + 1) % (totalLatency + 1))];
            io[ch][n] = (dry + value[wet] * (y * value[ch == 0 ? panL : panR] - dry)) * std::max (0.0f, swap);
        }
        if (++dryPos > totalLatency) dryPos = 0;
    }

    float seen = preampPeak.load();
    while (peak > seen && ! preampPeak.compare_exchange_weak (seen, peak)) {}
}
}
