#pragma once

#include <array>
#include <atomic>
#include <vector>

/** The sound of the plugin, free of any framework so that it can be tested on its own.

    Signal path, in the order of the console's block diagram:
    phase > preamp (Gain, Line/Pad/Mic) > 3-band EQ > 80 Hz low cut > fader > output stage > pan */
namespace wr
{
struct Params
{
    float gainDb = 0.0f;          // -12 to +36
    int   input = 0;              // 0 Line, 1 Pad, 2 Mic
    float bias = 0.0f;            // -1 cold, 0 as the console, +1 hot
    int   oversampling = 2;       // 0 off, 1 2x, 2 4x, 3 8x
    bool  phase = false;
    bool  eqIn = true;
    float highDb = 0.0f, midDb = 0.0f, lowDb = 0.0f;   // -12 to +12, as printed on the panel
    int   highFreq = 1;           // 4, 8, 12 kHz
    float midHz = 1600.0f;        // 400 to 6300
    int   lowFreq = 1;            // 60, 120, 240 Hz
    bool  lowCut = false;
    float faderDb = 0.0f;         // kFaderOff or below is silence
    float pan = 0.0f;             // -1 to +1
    bool  bypass = false;
};

inline constexpr float kFaderOff = -70.0f;

/** Doubles or halves the sample rate with a linear-phase half-band filter. */
class HalfBand
{
public:
    void design (int m);                                  // 4m + 3 taps
    void reset();
    void up (float in, float& first, float& second);
    float down (float first, float second);
    int latency() const { return 2 * m + 1; }             // up and down together, at the lower rate

private:
    int m = 0, taps = 0, upPos = 0, downPos = 0, midPos = 0;
    std::vector<float> h, upLine, downLine, midLine;
};

/** Two-integrator filter that can change frequency and gain while it runs. */
struct Svf
{
    double a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0, s1 = 0, s2 = 0;
    void set (double g, double k, double n0, double n1, double n2);
    float process (float x);
    void reset() { s1 = s2 = 0; }
};

struct OnePole
{
    double g = 0, s = 0;                                  // g = G / (1 + G)
    float low (float x) { const double v = (x - s) * g, y = v + s; s = y + v; return (float) y; }
    void reset() { s = 0; }
};

class ChannelStrip
{
public:
    void prepare (double sampleRate, const Params& initial);
    void reset();
    void process (float* left, float* right, int numSamples, const Params&);

    /** Delay in samples for an oversampling setting. Changes nothing, so any thread may ask. */
    int latency (int oversampling) const;

    /** Highest preamp level since the last call, where 1 is the clipping point. */
    float takePreampPeak() { return preampPeak.exchange (0.0f); }

private:
    struct Channel
    {
        std::array<HalfBand, 3> stages;
        std::array<float, 3> align {};                    // whole-sample delays that round the latency
        Svf high, mid, low, cut2;
        OnePole cut1, dc, top, pre, post, tilt;
        float sag = 0, level = 0;
        std::vector<float> dry;
        void reset();
    };

    // Everything that glides. Levels are linear gains, frequencies are logarithms.
    enum Glide { gain, drive, push, offset, hotLevel, gap, coldLevel, lows, highs, high, mid, low, highHz, midHz, lowHz, cut, fader, panL, panR, wet, numGlides };

    void setTargets (const Params&);
    void setBias (float bias);
    void tick();                                          // every kTick input samples
    void updateFilters();
    float strip (Channel&, float x);
    float oversampled (Channel&, float x, int stage);     // doubles until the last stage, then runs the strip
    int   stagesFor (int oversampling) const;
    void  configure (int stages);                         // no allocation: safe while playing
    void  clear();

    static constexpr int kTick = 16;
    double inputRate = 48000, rate = 192000;
    int numStages = 2, totalLatency = 0, countdown = 0, dryPos = 0;
    float swap = 1.0f, swapStep = 0.0f;                   // fades out and in around a change of oversampling
    bool filtersMoving = true;
    float tickCoeff = 0.1f, sagCoeff = 0, levelUp = 0, levelDown = 0;
    float lastBias = -2.0f;
    std::array<float, numGlides> target {}, block {}, value {}, step {};
    std::array<Channel, 2> channels;
    float peak = 0;
    std::atomic<float> preampPeak { 0.0f };
};
}
