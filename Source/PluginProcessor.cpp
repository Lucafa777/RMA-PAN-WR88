#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

StripProcessor::StripProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "RMAPANWR88", createParameterLayout()),
      reader (state)
{
    state.state.setProperty ("preset", 0, nullptr);
    state.addParameterListener (id::oversampling, this);
}

StripProcessor::~StripProcessor()
{
    state.removeParameterListener (id::oversampling, this);
    cancelPendingUpdate();
}

void StripProcessor::handleAsyncUpdate() { reportLatency(); }

void StripProcessor::reportLatency()
{
    if (prepared)
        setLatencySamples (engine.latency (reader.read().oversampling));
}

bool StripProcessor::isBusesLayoutSupported (const BusesLayout& layout) const
{
    const auto in = layout.getMainInputChannelSet(), out = layout.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (in == stereo && out == stereo) || (in == mono && (out == stereo || out == mono));
}

void StripProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, reader.read());
    prepared = true;
    reportLatency();
    scratch.setSize (2, juce::jmax (32, samplesPerBlock));
}

void StripProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    if (numIn == 0 || numOut == 0)
        return;

    auto p = reader.read();
    if (numOut == 1)
        p.pan = 0.0f;   // nowhere to pan to

    for (int start = 0; start < buffer.getNumSamples();)
    {
        const int n = juce::jmin (scratch.getNumSamples(), buffer.getNumSamples() - start);
        scratch.copyFrom (0, 0, buffer, 0, start, n);
        scratch.copyFrom (1, 0, buffer, numIn > 1 ? 1 : 0, start, n);
        engine.process (scratch.getWritePointer (0), scratch.getWritePointer (1), n, p);

        for (int ch = 0; ch < 2; ++ch)
        {
            if (ch < numOut)
                buffer.copyFrom (ch, start, scratch, ch, 0, n);
            const float level = scratch.getMagnitude (ch, 0, n);
            auto& held = outputPeak[(size_t) ch];
            held = juce::jmax (held.load(), level);
        }
        start += n;
    }
}

void StripProcessor::loadPreset (int index)
{
    const auto& all = factoryPresets();
    index = juce::jlimit (0, (int) all.size() - 1, index);
    applyPreset (state, all[(size_t) index]);
    state.state.setProperty ("preset", index, nullptr);
    state.state.setProperty ("userPreset", "", nullptr);
}

bool StripProcessor::loadUserPreset (const juce::String& name)
{
    const bool ok = UserPresets::load (state, name);
    if (ok)
        state.state.setProperty ("userPreset", name, nullptr);
    return ok;
}

bool StripProcessor::saveUserPreset (const juce::String& name)
{
    const bool ok = UserPresets::save (state, name);
    if (ok)
        state.state.setProperty ("userPreset", name, nullptr);
    return ok;
}

int StripProcessor::presetIndex() const { return juce::jlimit (0, (int) factoryPresets().size() - 1, (int) state.state.getProperty ("preset", 0)); }

juce::String StripProcessor::userPresetName() const { return state.state.getProperty ("userPreset", "").toString(); }

juce::String StripProcessor::presetName() const
{
    const auto own = userPresetName();
    return own.isNotEmpty() ? own : juce::String (factoryPresets()[(size_t) presetIndex()].name);
}

void StripProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (const auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void StripProcessor::setStateInformation (const void* data, int size)
{
    if (const auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* StripProcessor::createEditor() { return new StripEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StripProcessor(); }
