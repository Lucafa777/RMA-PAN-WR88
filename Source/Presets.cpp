#include "Presets.h"

#include <optional>

const std::vector<Preset>& factoryPresets()
{
    using namespace id;
    constexpr float pad = 1, mic = 2;
    enum { start, voice, strings, drums, bus };

    static const std::vector<Preset> presets {
        { "Flat Channel", start, {} },
        { "Warm Channel", start, { { input, pad }, { gain, 1 } } },
        { "Pushed Channel", start, { { input, mic }, { gain, 3 } } },
        { "Hot Bias", start, { { input, pad }, { gain, 1 }, { bias, 60 } } },
        { "Cold Bias", start, { { input, pad }, { gain, 2 }, { bias, -50 } } },

        { "Clear Lead Vocal", voice, { { input, pad }, { gain, 2 }, { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -2 }, { midFreq, 3200 }, { midGain, 2 }, { highFreq, 2 }, { highGain, 3 } } },
        { "Close Warm Vocal", voice, { { input, pad }, { gain, 1.5f }, { lowCut, 1 }, { lowFreq, 1 }, { lowGain, 1.5f }, { midFreq, 900 }, { midGain, -2 }, { highFreq, 2 }, { highGain, 2 } } },
        { "Backing Vocals", voice, { { input, pad }, { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -5 }, { midFreq, 1200 }, { midGain, -1.5f }, { highFreq, 2 }, { highGain, 4 } } },
        { "Spoken Voice", voice, { { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -2.5f }, { midFreq, 2600 }, { midGain, 2.5f }, { highFreq, 1 }, { highGain, 1 } } },
        { "Shouting Vocal", voice, { { input, mic }, { gain, 6 }, { bias, 20 }, { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -3 }, { midFreq, 1800 }, { midGain, 3 }, { highFreq, 2 }, { highGain, -1 } } },

        { "Austin Lead", strings, { { input, mic }, { gain, 6 }, { bias, 35 }, { lowCut, 1 }, { lowFreq, 2 }, { lowGain, 1 }, { midFreq, 800 }, { midGain, 3 }, { highFreq, 0 }, { highGain, -3 } } },
        { "Glass Clean Guitar", strings, { { input, pad }, { gain, 1 }, { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -2 }, { midFreq, 600 }, { midGain, -2.5f }, { highFreq, 1 }, { highGain, 3.5f } } },
        { "Crunch Rhythm", strings, { { input, mic }, { gain, 4 }, { lowCut, 1 }, { lowFreq, 1 }, { lowGain, -2 }, { midFreq, 1500 }, { midGain, 2.5f } } },
        { "Direct Into Console", strings, { { input, mic }, { gain, 24 }, { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -2 }, { midFreq, 700 }, { midGain, 4 }, { highFreq, 0 }, { highGain, -8 } } },
        { "Strummed Acoustic", strings, { { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -3.5f }, { midFreq, 1000 }, { midGain, -2 }, { highFreq, 2 }, { highGain, 3 } } },
        { "Round Bass", strings, { { input, mic }, { gain, -1 }, { lowFreq, 0 }, { lowGain, 3 }, { midFreq, 450 }, { midGain, -3 }, { highFreq, 0 }, { highGain, 1 } } },
        { "Growling Bass", strings, { { input, mic }, { gain, 4 }, { bias, 40 }, { lowFreq, 0 }, { lowGain, 2.5f }, { midFreq, 900 }, { midGain, 3.5f }, { highFreq, 0 }, { highGain, -2 } } },
        { "Piano In The Mix", strings, { { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -2.5f }, { midFreq, 500 }, { midGain, -2 }, { highFreq, 1 }, { highGain, 2.5f } } },
        { "Electric Piano Bite", strings, { { input, mic }, { lowFreq, 1 }, { lowGain, 1 }, { midFreq, 1400 }, { midGain, 2 }, { highFreq, 1 }, { highGain, 2 } } },

        { "Kick Weight", drums, { { input, pad }, { gain, -1 }, { lowFreq, 0 }, { lowGain, 5 }, { midFreq, 400 }, { midGain, -7 }, { highFreq, 0 }, { highGain, 4 } } },
        { "Snare Crack", drums, { { input, mic }, { gain, -1 }, { lowCut, 1 }, { lowFreq, 2 }, { lowGain, 3 }, { midFreq, 800 }, { midGain, -3 }, { highFreq, 0 }, { highGain, 4 } } },
        { "Open Toms", drums, { { input, pad }, { gain, -1 }, { lowFreq, 1 }, { lowGain, 4 }, { midFreq, 500 }, { midGain, -6 }, { highFreq, 0 }, { highGain, 3 } } },
        { "Smooth Overheads", drums, { { lowCut, 1 }, { lowFreq, 2 }, { lowGain, -4 }, { midFreq, 3500 }, { midGain, -1.5f }, { highFreq, 2 }, { highGain, 2 } } },
        { "Crushed Room", drums, { { input, mic }, { gain, 12 }, { bias, -25 }, { lowFreq, 1 }, { lowGain, 2 }, { midFreq, 1000 }, { midGain, -3 }, { highFreq, 1 }, { highGain, -2 } } },

        { "Drum Bus Density", bus, { { input, pad }, { gain, 1 }, { lowFreq, 0 }, { lowGain, 1.5f }, { midFreq, 450 }, { midGain, -1.5f }, { highFreq, 1 }, { highGain, 1.5f } } },
        { "Guitar Bus", bus, { { input, pad }, { lowCut, 1 }, { midFreq, 2200 }, { midGain, 1 }, { highFreq, 2 }, { highGain, 1 } } },
        { "Gentle Mix Lift", bus, { { lowFreq, 0 }, { lowGain, 0.8f }, { midFreq, 500 }, { midGain, -0.6f }, { highFreq, 2 }, { highGain, 1 } } }
    };
    return presets;
}

namespace
{
/** Moves every parameter to the value that lookup returns, in real units, or to its default. */
template <typename Lookup>
void applyValues (juce::AudioProcessorValueTreeState& state, Lookup&& lookup)
{
    for (auto* parameter : state.processor.getParameters())
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*> (parameter);
        if (p == nullptr || isSetup (p->paramID))
            continue;

        const std::optional<float> value = lookup (*p);
        const auto target = value ? p->convertTo0to1 (*value) : p->getDefaultValue();
        if (! juce::approximatelyEqual (p->getValue(), target))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (target);
            p->endChangeGesture();
        }
    }
}

const juce::Identifier presetTag { "RMAPANWR88PRESET" };
constexpr int kMaxName = 24;
}

void applyPreset (juce::AudioProcessorValueTreeState& state, const Preset& preset)
{
    applyValues (state, [&] (juce::RangedAudioParameter& p) -> std::optional<float>
    {
        if (p.paramID == id::fader || p.paramID == id::pan || p.paramID == id::phase)
            return p.convertFrom0to1 (p.getValue());
        for (const auto& [pid, value] : preset.values)
            if (p.paramID == pid)
                return value;
        return std::nullopt;
    });
}

namespace UserPresets
{
juce::File folder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
              #if JUCE_MAC
               .getChildFile ("Application Support")
              #endif
               .getChildFile ("RMA/PAN-WR88/Presets");
}

juce::File fileFor (const juce::String& name) { return folder().getChildFile (name + ".xml"); }

juce::String cleanName (const juce::String& typed)
{
    // Windows also refuses names that end in a dot.
    return juce::File::createLegalFileName (typed.trim()).substring (0, kMaxName).trimCharactersAtEnd (". ");
}

juce::StringArray names()
{
    juce::StringArray result;
    for (const auto& file : folder().findChildFiles (juce::File::findFiles, false, "*.xml"))
        result.add (file.getFileNameWithoutExtension());
    result.sortNatural();
    return result;
}

bool save (juce::AudioProcessorValueTreeState& state, const juce::String& name)
{
    if (name.isEmpty() || folder().createDirectory().failed())
        return false;

    juce::XmlElement xml (presetTag);
    xml.setAttribute ("version", 1);
    for (auto* parameter : state.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            if (! isSetup (p->paramID))
            {
                auto* item = xml.createNewChildElement ("PARAM");
                item->setAttribute ("id", p->paramID);
                item->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
            }
    return xml.writeTo (fileFor (name));
}

bool load (juce::AudioProcessorValueTreeState& state, const juce::String& name)
{
    const auto xml = juce::parseXML (fileFor (name));
    if (xml == nullptr || ! xml->hasTagName (presetTag))
        return false;

    applyValues (state, [&] (juce::RangedAudioParameter& p) -> std::optional<float>
    {
        if (const auto* item = xml->getChildByAttribute ("id", p.paramID))
            return (float) item->getDoubleAttribute ("value");
        return std::nullopt;
    });
    return true;
}
}
