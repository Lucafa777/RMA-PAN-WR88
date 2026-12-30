#pragma once

#include "Parameters.h"

class StripProcessor final : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater
{
public:
    StripProcessor();
    ~StripProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                        { return true; }
    const juce::String getName() const override            { return JucePlugin_Name; }
    bool acceptsMidi() const override                      { return false; }
    bool producesMidi() const override                     { return false; }
    double getTailLengthSeconds() const override           { return 0.1; }
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter (id::bypass); }

    // Presets live in the plugin window; one host program avoids clashes with saved sessions.
    int getNumPrograms() override                          { return 1; }
    int getCurrentProgram() override                       { return 0; }
    void setCurrentProgram (int) override                  {}
    const juce::String getProgramName (int) override       { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Presets. Message thread only.
    void loadPreset (int factoryIndex);
    bool loadUserPreset (const juce::String& name);
    bool saveUserPreset (const juce::String& name);
    int  presetIndex() const;               // the factory preset in use, or the last one used
    juce::String userPresetName() const;    // empty while a factory preset is in use
    juce::String presetName() const;

    juce::AudioProcessorValueTreeState state;

    // For the interface: highest levels since it last looked
    std::array<std::atomic<float>, 2> outputPeak { 0.0f, 0.0f };
    float takePreampPeak() { return engine.takePreampPeak(); }

private:
    // A new oversampling setting changes the latency, which hosts want to hear about on the message thread.
    void parameterChanged (const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override;
    void reportLatency();

    ParameterReader reader;
    wr::ChannelStrip engine;
    juce::AudioBuffer<float> scratch;
    bool prepared = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StripProcessor)
};
