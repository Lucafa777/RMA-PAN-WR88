#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace colours
{
    const juce::Colour panel   { 0xff1f1f20 };
    const juce::Colour groove  { 0xff0b0a0a };
    const juce::Colour ink     { 0xfff4efe2 };
    const juce::Colour inkDim  { 0xffc4bfb2 };
    const juce::Colour lamp    { 0xffffb648 };
    const juce::Colour lampDim { 0xff5c4220 };
}

/** Typeface, menus and the few standard widgets. The panel itself is drawn from pictures: see Skin. */
class Look final : public juce::LookAndFeel_V4
{
public:
    Look();

    static constexpr int kVolumeCap = 60, kPanCap = 20;      // how much of a slider's length its cap takes

    juce::Font label (float height, bool strong = false) const;

    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    juce::Font getPopupMenuFont() override { return label (17.0f); }

private:
    juce::Typeface::Ptr regular, bold;
};
