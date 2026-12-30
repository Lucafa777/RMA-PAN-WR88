#include "Look.h"
#include <BinaryData.h>

Look::Look()
    : regular (juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiCondensedMedium_ttf, BinaryData::BarlowSemiCondensedMedium_ttfSize)),
      bold    (juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowSemiCondensedSemiBold_ttf, BinaryData::BarlowSemiCondensedSemiBold_ttfSize))
{
    using namespace colours;
    setColour (juce::TextEditor::textColourId, lamp);
    setColour (juce::TextEditor::highlightColourId, lampDim);
    setColour (juce::TextEditor::highlightedTextColourId, ink);
    setColour (juce::CaretComponent::caretColourId, lamp);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, ink);
    setColour (juce::PopupMenu::headerTextColourId, lamp);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, lampDim);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TooltipWindow::backgroundColourId, panel);
    setColour (juce::TooltipWindow::textColourId, ink);
    setColour (juce::TooltipWindow::outlineColourId, inkDim.withAlpha (0.4f));
}

juce::Font Look::label (float height, bool strong) const { return juce::Font (juce::FontOptions (strong ? bold : regular).withHeight (height)); }

juce::Slider::SliderLayout Look::getSliderLayout (juce::Slider& slider)
{
    juce::Slider::SliderLayout layout;
    layout.sliderBounds = slider.getLocalBounds();
    if (slider.isVertical())        layout.sliderBounds.reduce (0, kVolumeCap / 2);
    else if (slider.isHorizontal()) layout.sliderBounds.reduce (kPanCap / 2, 0);
    return layout;
}

void Look::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    auto top = juce::Colour (down ? 0xff333334 : 0xff4a4a4b), bottom = juce::Colour (down ? 0xff2a2a2b : 0xff2d2d2e);
    if (over) { top = top.brighter (0.1f); bottom = bottom.brighter (0.1f); }
    g.setGradientFill ({ top, 0.0f, r.getY(), bottom, 0.0f, r.getBottom(), false });
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (b.hasKeyboardFocus (false) ? colours::lamp : colours::groove);
    g.drawRoundedRectangle (r, 3.0f, 1.4f);
}

void Look::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (label (16.0f, true));
    g.setColour (b.isEnabled() ? colours::ink : colours::inkDim.withAlpha (0.45f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (5, 0), juce::Justification::centred, 1, 0.85f);
}

void Look::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (colours::panel);
    g.setColour (colours::inkDim.withAlpha (0.35f));
    g.drawRect (0, 0, w, h);
}
