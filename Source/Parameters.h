#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/ChannelStrip.h"

// Parameter IDs are saved in projects and automation: never rename them.
namespace id
{
    inline constexpr auto gain = "gain", input = "input", bias = "bias", oversampling = "oversampling", phase = "phase", eqIn = "eqin",
        highGain = "highgain", highFreq = "highfreq", midGain = "midgain", midFreq = "midfreq",
        lowGain = "lowgain", lowFreq = "lowfreq", lowCut = "lowcut", fader = "fader", pan = "pan", bypass = "bypass";
}

/** Oversampling and Bypass belong to the project, not to the sound: presets never touch them. */
inline bool isSetup (const juce::String& parameterId) { return parameterId == id::bypass || parameterId == id::oversampling; }

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** Reads the parameters without locks, so it is safe on the audio thread. */
class ParameterReader
{
public:
    explicit ParameterReader (juce::AudioProcessorValueTreeState&);
    wr::Params read() const;

private:
    using Value = std::atomic<float>*;
    Value gain, input, bias, oversampling, phase, eqIn, highGain, highFreq, midGain, midFreq, lowGain, lowFreq, lowCut, fader, pan, bypass;
};

/** Fader travel, from 0 at the bottom to 1 at the top, as printed beside it. */
float faderToDb (float position);
float dbToFader (float db);
