#pragma once

#include <juce_graphics/juce_graphics.h>

/** The pictures of the panel, rendered in 3D by art/panel.py, fitted to the pixels of the current window.

    Positions are in panel units: the panel is kWidth x kHeight and the pictures hold kDensity pixels per unit.
    Everything that does not travel (panel, keys, knobs, lamps) is resampled on one common pixel grid,
    so a part never shifts against its surroundings when it is drawn over them.
*/
class Skin
{
public:
    static constexpr int kWidth = 340, kHeight = 792, kDensity = 3;

    enum Knob { bias, high, highHz, mid, midHz, low, lowHz, oversampling, gain, numKnobs };
    enum Key  { line, pad, mic, eqIn, lowCut, phase, previous, next, save, numKeys };
    enum Lamp { green, amber, red, peak, numLampKinds };

    struct KnobPlace { float x, y, r; int teeth; bool capped; };
    static const std::array<KnobPlace, numKnobs> knobPlaces;
    static const std::array<juce::Rectangle<int>, numKeys> keyPlaces;      // the part of the panel that changes

    static constexpr int kMeterLamps = 14;
    static constexpr std::array<int, kMeterLamps> kMeterLevels { 0, -2, -4, -6, -9, -12, -15, -18, -22, -26, -30, -36, -42, -50 };   // dBFS
    static juce::Point<float> meterPlace (int lamp, int side)  { return { side == 0 ? 110.0f : 134.0f, 128.0f + 450.0f * (float) lamp / 13.0f }; }
    static constexpr juce::Point<float> peakPlace { 124.0f, 726.0f };

    // Travel of the caps, as printed on the panel
    static constexpr float kVolumeX = 70.0f, kVolumeTop = 128.0f, kVolumeBottom = 578.0f;
    static constexpr float kPanY = 650.0f, kPanCentre = 82.0f, kPanReach = 36.0f;

    /** Resamples everything if the scale is new. */
    void fit (float pixelsPerUnit);

    void drawPanel  (juce::Graphics&) const;
    void drawKnob   (juce::Graphics&, Knob, float angle) const;             // clockwise from the top, in radians
    void drawKeyLit (juce::Graphics&, Key) const;
    void drawMeterLamp (juce::Graphics&, int lamp, int side) const;
    void drawPeakLamp  (juce::Graphics&) const;
    void drawVolumeCap (juce::Graphics&, float y) const;
    void drawPanCap    (juce::Graphics&, float x) const;

    static juce::Rectangle<int> knobArea (Knob);
    static juce::Rectangle<int> lampArea (juce::Point<float> centre)  { return juce::Rectangle<float> (38.0f, 38.0f).withCentre (centre).getSmallestIntegerContainer(); }
    static juce::Rectangle<int> volumeArea (float y)                  { return juce::Rectangle<float> (kVolumeX - 24.0f, y - 36.0f, 68.0f, 100.0f).getSmallestIntegerContainer().expanded (1); }
    static juce::Rectangle<int> panArea (float x)                     { return juce::Rectangle<float> (x - 16.0f, kPanY - 16.0f, 44.0f, 52.0f).getSmallestIntegerContainer().expanded (1); }

private:
    static constexpr int kFrames = 8;       // the grip repeats after one tooth, so a few pictures cover the whole turn

    struct Sources                          // decoded once and shared by all open windows
    {
        Sources();
        juce::Image panel, keys, lamps, volumeCap, panCap;
        std::array<juce::Image, numKnobs> knobs;
    };
    struct Tile { juce::Image image; int x = 0, y = 0; };

    static juce::Image resample (const juce::Image&, juce::Point<float> start, float stepPerPixel, int width, int height);
    Tile tile (const juce::Image& source, juce::Point<int> sourceStart, juce::Rectangle<float> place) const;
    void draw (juce::Graphics&, const Tile&) const;

    juce::SharedResourcePointer<Sources> sources;
    float scale = 0.0f;
    Tile panel, peakLamp;
    std::array<Tile, numKeys> keys;
    std::array<std::array<Tile, kFrames>, numKnobs> knobs;
    std::array<std::array<Tile, 2>, kMeterLamps> meterLamps;
    juce::Image volumeCap, panCap;
};
