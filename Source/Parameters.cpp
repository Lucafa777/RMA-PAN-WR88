#include "Parameters.h"

namespace
{
// Finer around 0 dB, coarser below, like a console fader.
constexpr std::array<std::pair<float, float>, 8> kTravel {{ { 0.0f, wr::kFaderOff }, { 0.04f, -60.0f }, { 0.14f, -40.0f }, { 0.25f, -30.0f },
                                                            { 0.38f, -20.0f }, { 0.55f, -10.0f }, { 0.78f, 0.0f }, { 1.0f, 10.0f } }};

float interpolate (float x, bool toDb)
{
    const auto from = [toDb] (size_t i) { return toDb ? kTravel[i].first : kTravel[i].second; };
    const auto to   = [toDb] (size_t i) { return toDb ? kTravel[i].second : kTravel[i].first; };
    for (size_t i = 1; i < kTravel.size(); ++i)
        if (x <= from (i) || i == kTravel.size() - 1)
            return juce::jlimit (to (0), to (kTravel.size() - 1), juce::jmap (x, from (i - 1), from (i), to (i - 1), to (i)));
    return to (0);
}

using Range = juce::NormalisableRange<float>;
using Text  = std::function<juce::String (float)>;

juce::String signedDb (float v)
{
    const float rounded = std::round (v * 10.0f) / 10.0f;
    return (rounded > 0.0f ? "+" : "") + juce::String (juce::approximatelyEqual (rounded, 0.0f) ? 0.0f : rounded, 1) + " dB";
}

juce::String hertz (float v) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000.0f, 2) + " kHz"; }

float parseNumber (const juce::String& text) { return text.trim().replaceCharacter (',', '.').getFloatValue(); }

float parseHertz (const juce::String& text)
{
    const float v = parseNumber (text);
    return text.containsIgnoreCase ("k") || v < 20.0f ? v * 1000.0f : v;
}

std::unique_ptr<juce::RangedAudioParameter> number (const char* pid, const char* name, Range range, float initial, Text text,
                                                    std::function<float (const juce::String&)> parse = parseNumber)
{
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { pid, 1 }, name, range, initial,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([text] (float v, int) { return text (v); })
            .withValueFromStringFunction (std::move (parse)));
}

std::unique_ptr<juce::RangedAudioParameter> toggle (const char* pid, const char* name, bool initial)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { pid, 1 }, name, initial);
}

std::unique_ptr<juce::RangedAudioParameter> choice (const char* pid, const char* name, const juce::StringArray& items, int initial)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { pid, 1 }, name, items, initial);
}
}

float faderToDb (float position) { return interpolate (juce::jlimit (0.0f, 1.0f, position), true); }
float dbToFader (float db)       { return interpolate (db, false); }

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    Range mid { 400.0f, 6300.0f, 0.0f };
    mid.setSkewForCentre (std::sqrt (400.0f * 6300.0f));
    const Range eq { -12.0f, 12.0f, 0.1f };
    const Range travel { wr::kFaderOff, 10.0f,
                         [] (float, float, float v) { return faderToDb (v); },
                         [] (float, float, float v) { return dbToFader (v); },
                         [] (float lo, float hi, float v) { return juce::jlimit (lo, hi, std::round (v * 10.0f) / 10.0f); } };

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (number (id::gain, "Gain", { -12.0f, 36.0f, 0.1f }, 0.0f, signedDb),
                choice (id::input, "Input", { "Line", "Pad", "Mic" }, 0),
                number (id::bias, "Bias", { -100.0f, 100.0f, 1.0f }, 0.0f,
                        [] (float v)
                        {
                            const int n = juce::roundToInt (v);
                            return n == 0 ? juce::String ("Neutral") : (n < 0 ? "Cold " : "Hot ") + juce::String (std::abs (n));
                        },
                        [] (const juce::String& t)
                        {
                            const auto s = t.trim();
                            const float n = std::abs (parseNumber (s.retainCharacters ("0123456789.,")));
                            return s.startsWithIgnoreCase ("c") || s.startsWith ("-") ? -n : n;
                        }),
                toggle (id::phase, "Phase", false),
                toggle (id::eqIn, "EQ In", true),
                number (id::highGain, "High Gain", eq, 0.0f, signedDb),
                choice (id::highFreq, "High Frequency", { "4 kHz", "8 kHz", "12 kHz" }, 1),
                number (id::midGain, "Mid Gain", eq, 0.0f, signedDb),
                number (id::midFreq, "Mid Frequency", mid, 1600.0f, hertz, parseHertz),
                number (id::lowGain, "Low Gain", eq, 0.0f, signedDb),
                choice (id::lowFreq, "Low Frequency", { "60 Hz", "120 Hz", "240 Hz" }, 1),
                toggle (id::lowCut, "Low Cut", false),
                number (id::pan, "Pan", { -100.0f, 100.0f, 1.0f }, 0.0f,
                        [] (float v)
                        {
                            const int n = juce::roundToInt (v);
                            return n == 0 ? juce::String ("Center") : (n < 0 ? "L " : "R ") + juce::String (std::abs (n));
                        },
                        [] (const juce::String& t)
                        {
                            const auto s = t.trim();
                            const float n = std::abs (parseNumber (s.retainCharacters ("0123456789.,")));
                            return s.startsWithIgnoreCase ("l") || s.startsWith ("-") ? -n : n;
                        }),
                number (id::fader, "Volume", travel, 0.0f,
                        [] (float v) { return v <= wr::kFaderOff + 0.05f ? juce::String ("Off") : signedDb (v); },
                        [] (const juce::String& t) { return t.containsIgnoreCase ("off") ? wr::kFaderOff : parseNumber (t); }),
                std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::bypass, 1 }, "Bypass", false),
                // Changes the latency, so it is a setting and not something to automate.
                std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id::oversampling, 1 }, "Oversampling", juce::StringArray { "Off", "2x", "4x", "8x" }, 2,
                                                              juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    return layout;
}

ParameterReader::ParameterReader (juce::AudioProcessorValueTreeState& s)
{
    const auto get = [&s] (const char* pid) { return s.getRawParameterValue (pid); };
    gain = get (id::gain); input = get (id::input); phase = get (id::phase); eqIn = get (id::eqIn);
    bias = get (id::bias); oversampling = get (id::oversampling);
    highGain = get (id::highGain); highFreq = get (id::highFreq); midGain = get (id::midGain); midFreq = get (id::midFreq);
    lowGain = get (id::lowGain); lowFreq = get (id::lowFreq); lowCut = get (id::lowCut); fader = get (id::fader);
    pan = get (id::pan); bypass = get (id::bypass);
}

wr::Params ParameterReader::read() const
{
    wr::Params p;
    p.gainDb = gain->load();
    p.input = juce::roundToInt (input->load());
    p.bias = bias->load() * 0.01f;
    p.oversampling = juce::roundToInt (oversampling->load());
    p.phase = phase->load() > 0.5f;
    p.eqIn = eqIn->load() > 0.5f;
    p.highDb = highGain->load();
    p.highFreq = juce::roundToInt (highFreq->load());
    p.midDb = midGain->load();
    p.midHz = midFreq->load();
    p.lowDb = lowGain->load();
    p.lowFreq = juce::roundToInt (lowFreq->load());
    p.lowCut = lowCut->load() > 0.5f;
    p.faderDb = fader->load();
    p.pan = pan->load() * 0.01f;
    p.bypass = bypass->load() > 0.5f;
    return p;
}
