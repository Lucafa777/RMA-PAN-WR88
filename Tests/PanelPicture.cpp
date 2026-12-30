// Draws the panel into a PNG and compares it with a reference, so that every system is seen to look the same.
// Usage: RMAPANWR88Picture <output.png> [reference.png]
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"
#include <iostream>

/** Works the controls while the panel redraws only the areas it asked for, as in a real window, and then compares
    with a complete redraw. Finds lamps and caps that stay behind because nobody asked for their area. */
static bool repaintsEverything (StripProcessor& processor)
{
    std::unique_ptr<juce::AudioProcessorEditor> window (processor.createEditor()), fresh;
    auto* panel = window->getChildComponent (0);
    panel->setBufferedToImage (true);
    const auto draw = [] (juce::Component& c) { return c.createComponentSnapshot (c.getLocalBounds(), true, 1.0f).convertedToFormat (juce::Image::RGB); };
    const auto wait = [] { juce::MessageManager::getInstance()->runDispatchLoopUntil (40); };
    wait();
    draw (*window);

    bool ok = true;
    const auto state = processor.state.copyState();
    for (const auto& [id, value] : { std::pair { id::input, 0.5f }, std::pair { id::input, 1.0f }, std::pair { id::input, 0.0f }, std::pair { id::eqIn, 0.0f }, std::pair { id::lowCut, 0.0f },
                                     std::pair { id::phase, 1.0f }, std::pair { id::fader, 0.3f }, std::pair { id::pan, 0.9f }, std::pair { id::gain, 0.9f }, std::pair { id::bias, 0.1f },
                                     std::pair { id::highFreq, 1.0f }, std::pair { id::midFreq, 0.8f }, std::pair { id::lowFreq, 0.0f }, std::pair { id::oversampling, 1.0f } })
    {
        processor.state.getParameter (id)->setValueNotifyingHost (value);
        wait();
        const auto seen = draw (*window);
        fresh.reset (processor.createEditor());
        const auto wanted = draw (*fresh);
        fresh.reset();
        int wrong = 0;
        for (int y = 0; y < seen.getHeight(); ++y)
            for (int x = 0; x < seen.getWidth(); ++x)
                wrong += std::abs (seen.getPixelAt (x, y).getPerceivedBrightness() - wanted.getPixelAt (x, y).getPerceivedBrightness()) > 0.12f ? 1 : 0;
        if (wrong > 12)
        {
            ok = false;
            std::cout << "FAIL  " << id << " leaves " << wrong << " old pixels on the panel" << std::endl;
        }
    }
    processor.state.replaceState (state);
    wait();
    if (ok)
        std::cout << "PASS  every control repaints all of its area" << std::endl;
    return ok;
}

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

    if (! repaintsEverything (processor))
        return 1;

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
