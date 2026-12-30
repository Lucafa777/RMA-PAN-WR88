// Draws the panel into a PNG and compares it with a reference, so that every system is seen to look the same.
// Usage: RMAPANWR88Picture <output.png> [reference.png]
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"
#include <iostream>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto file = [] (const char* path) { return juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (path)); };
    if (argc < 2)
        return 2;

    StripProcessor processor;
    processor.setPlayConfigDetails (2, 2, 48000, 512);
    processor.prepareToPlay (48000, 512);
    for (size_t i = 0; i < factoryPresets().size(); ++i)
        if (juce::String (factoryPresets()[i].name) == "Austin Lead")
            processor.loadPreset ((int) i);
    processor.state.state.setProperty ("scale", 1.0, nullptr);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditor());
    for (int i = 0; i < 60; ++i)
    {
        juce::AudioBuffer<float> audio (2, 512);
        juce::MidiBuffer midi;
        for (int n = 0; n < 512; ++n)
        {
            const float tone = std::sin ((float) (i * 512 + n) * 0.06f);
            audio.setSample (0, n, 0.75f * tone);
            audio.setSample (1, n, 0.22f * tone);
        }
        processor.processBlock (audio, midi);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (10);
    }

    const auto picture = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f).convertedToFormat (juce::Image::RGB);
    file (argv[1]).deleteFile();
    juce::FileOutputStream out (file (argv[1]));
    if (! out.openedOk() || ! juce::PNGImageFormat().writeImageToStream (picture, out))
        return 2;
    if (argc < 3)
        return 0;

    const auto reference = juce::ImageFileFormat::loadFrom (file (argv[2]));
    if (reference.getBounds() != picture.getBounds())
    {
        std::cout << "FAIL  size " << picture.getBounds().toString() << " instead of " << reference.getBounds().toString() << std::endl;
        return 1;
    }
    double sum = 0;
    int far = 0;
    for (int y = 0; y < picture.getHeight(); ++y)
        for (int x = 0; x < picture.getWidth(); ++x)
        {
            const auto a = picture.getPixelAt (x, y), b = reference.getPixelAt (x, y);
            const int d = std::abs (a.getRed() - b.getRed()) + std::abs (a.getGreen() - b.getGreen()) + std::abs (a.getBlue() - b.getBlue());
            sum += d / 3.0;
            far += d > 150 ? 1 : 0;
        }
    const double pixels = (double) picture.getWidth() * picture.getHeight(), mean = sum / pixels, strange = 100.0 * far / pixels;
    const bool same = mean < 2.0 && strange < 1.0;      // letters and curves are drawn a little differently on each system
    std::cout << (same ? "PASS" : "FAIL") << "  panel against the reference: mean difference " << mean << " of 255, " << strange << "% of the pixels clearly different" << std::endl;
    return same ? 0 : 1;
}
