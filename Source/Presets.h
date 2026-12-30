#pragma once

#include "Parameters.h"

struct Setting
{
    Setting (const char* parameterId, double v) : id (parameterId), value ((float) v) {}
    const char* id;
    float value;
};

struct Preset
{
    const char* name;
    int group;                                            // index into presetGroups
    std::vector<Setting> values;    // anything not listed goes to its default
};

inline constexpr std::array<const char*, 5> presetGroups { "Start", "Voice", "Guitar, bass and keys", "Drums", "Bus and master" };

const std::vector<Preset>& factoryPresets();

/** Applies a factory preset. Volume, Pan, Phase, Oversampling and Bypass stay as they are, so browsing never upsets the mix. */
void applyPreset (juce::AudioProcessorValueTreeState&, const Preset&);

/** Presets saved by the user: one small XML file each, shared by every project. */
namespace UserPresets
{
juce::File folder();
juce::File fileFor (const juce::String& name);

/** The name as it can be saved: no characters that Windows refuses, and short enough for the display. */
juce::String cleanName (const juce::String& typed);

/** Names in alphabetical order. */
juce::StringArray names();

bool save (juce::AudioProcessorValueTreeState&, const juce::String& name);

/** Restores everything the user saved, Volume and Pan included. Oversampling and Bypass stay as they are. */
bool load (juce::AudioProcessorValueTreeState&, const juce::String& name);
}
