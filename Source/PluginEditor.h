#pragma once

#include "PluginProcessor.h"
#include "ui/Look.h"
#include "ui/Skin.h"

/** The working part of a knob or fader. It is invisible: the panel draws it from the pictures in Skin. */
class Control final : public juce::Slider
{
public:
    Control (juce::RangedAudioParameter&, juce::LookAndFeel&, juce::String caption, SliderStyle);
    ~Control() override;

    float angle();      // clockwise from the top
    void paint (juce::Graphics&) override {}
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    juce::RangedAudioParameter& parameter;
    const juce::String caption;
    std::function<void()> onType;       // right-click

private:
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

/** The working part of a key, also drawn by the panel. */
class Key final : public juce::Button
{
public:
    Key() : juce::Button ({}) {}
    void paintButton (juce::Graphics&, bool, bool) override {}
    void buttonStateChanged() override { if (onLook) onLook(); }     // pressed, released, switched on or off, by anyone
    std::function<void()> onLook;
};

/** Asks for a preset name inside the plugin window. */
class SavePrompt final : public juce::Component
{
public:
    explicit SavePrompt (const Look&);
    void open (const juce::String& suggestion);
    void showError (const juce::String&);
    void resized() override;
    void paint (juce::Graphics&) override;

    std::function<void (juce::String)> onSave;

private:
    void confirm();
    void update();

    const Look& look;
    juce::TextEditor name;
    juce::TextButton save { "Save" }, cancel { "Cancel" };
    juce::String message;
};

/** The whole panel, laid out at a fixed size and scaled by the editor. */
class Panel final : public juce::Component, private juce::Timer
{
public:
    explicit Panel (StripProcessor&);
    ~Panel() override;
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { showValue(); }
    void mouseExit (const juce::MouseEvent&) override  { showValue(); }

private:
    Control& add (std::unique_ptr<Control>&, const char* parameterId, const char* name, const char* tip, juce::Slider::SliderStyle);
    float volumeY() const;
    float panX() const;
    void moveCap (float& at, float now, juce::Rectangle<int> (*area) (float));
    void showValue();
    void startTyping (Control&);
    void finishTyping (bool apply);
    void showPresets();
    void stepPreset (int direction);
    void timerCallback() override;

    StripProcessor& processor;
    Look look;
    Skin skin;
    std::array<std::unique_ptr<Control>, Skin::numKnobs> knobs;
    std::unique_ptr<Control> volume, pan;
    std::array<Key, Skin::numKeys> keys;
    Key browse;
    juce::TextEditor entry;
    SavePrompt prompt { look };
    Control* typing = nullptr;
    juce::String shown;

    float volumeAt = 0, panAt = 0;
    std::array<float, 2> meter { -100.0f, -100.0f };
    std::array<int, 2> lit { 0, 0 };
    int peakHold = 0;
    juce::uint32 lastTime = 0;

    std::unique_ptr<juce::ParameterAttachment> inputAttachment;
    std::vector<std::unique_ptr<juce::ButtonParameterAttachment>> toggles;
    juce::TooltipWindow tooltips { this, 900 };
};

class StripEditor final : public juce::AudioProcessorEditor
{
public:
    explicit StripEditor (StripProcessor&);
    void resized() override;

private:
    StripProcessor& strip;
    Panel panel;
};
