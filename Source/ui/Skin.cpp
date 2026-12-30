#include "Skin.h"
#include <BinaryData.h>

const std::array<Skin::KnobPlace, Skin::numKnobs> Skin::knobPlaces {{
    { 242, 214, 23, 16, true },
    { 198, 350, 25, 16, true }, { 288, 356, 16, 14, true },
    { 198, 443, 25, 16, true }, { 288, 447, 16, 14, true },
    { 198, 536, 25, 16, true }, { 288, 542, 16, 14, true },
    { 242, 728, 16, 14, false }, { 66, 732, 16, 14, false } }};

const std::array<juce::Rectangle<int>, Skin::numKeys> Skin::keyPlaces {{
    { 164, 96, 52, 57 }, { 216, 96, 52, 57 }, { 268, 96, 56, 57 },
    { 268, 255, 60, 58 }, { 166, 600, 75, 55 }, { 246, 600, 78, 55 },
    { 13, 43, 31, 33 }, { 245, 43, 31, 33 }, { 277, 43, 53, 33 } }};

Skin::Sources::Sources()
{
    const auto load = [] (const void* data, int size) { return juce::ImageFileFormat::loadFrom (data, (size_t) size); };
    panel     = load (BinaryData::panel_jpg, BinaryData::panel_jpgSize);
    keys      = load (BinaryData::keys_jpg, BinaryData::keys_jpgSize);
    lamps     = load (BinaryData::lamps_png, BinaryData::lamps_pngSize);
    volumeCap = load (BinaryData::volume_png, BinaryData::volume_pngSize);
    panCap    = load (BinaryData::pan_png, BinaryData::pan_pngSize);
    for (int i = 0; i < numKnobs; ++i)
    {
        int size = 0;
        const auto* data = BinaryData::getNamedResource (("knob" + juce::String (i) + "_jpg").toRawUTF8(), size);
        knobs[(size_t) i] = load (data, size);
    }
}

juce::Rectangle<int> Skin::knobArea (Knob k)
{
    const auto& p = knobPlaces[(size_t) k];
    const float m = p.r * 1.03f;
    return juce::Rectangle<int>::leftTopRightBottom (juce::roundToInt (p.x - m - 5), juce::roundToInt (p.y - m - 5),
                                                     juce::roundToInt (p.x + m + 20), juce::roundToInt (p.y + m + 27));
}

//==============================================================================
juce::Image Skin::resample (const juce::Image& original, juce::Point<float> start, float stepPerPixel, int width, int height)
{
    // Each new pixel is the average of the area it covers, which keeps small print clean at any window size.
    const auto source = original.convertedToFormat (juce::Image::ARGB);
    juce::Image result (juce::Image::ARGB, juce::jmax (1, width), juce::jmax (1, height), true, juce::SoftwareImageType());
    const float reach = juce::jmax (1.0f, stepPerPixel) * 0.5f;

    struct Span { int first = 0; std::vector<float> weights; };
    const auto spans = [&] (float begin, int count, int limit)
    {
        std::vector<Span> list ((size_t) count);
        for (int i = 0; i < count; ++i)
        {
            const float centre = begin + ((float) i + 0.5f) * stepPerPixel, a = centre - reach, b = centre + reach;
            auto& s = list[(size_t) i];
            s.first = juce::jlimit (0, limit - 1, (int) std::floor (a));
            const int last = juce::jlimit (s.first, limit - 1, (int) std::ceil (b) - 1);
            float sum = 0;
            for (int p = s.first; p <= last; ++p)
            {
                const float w = juce::jmax (0.0f, juce::jmin (b, (float) p + 1.0f) - juce::jmax (a, (float) p));
                s.weights.push_back (w);
                sum += w;
            }
            for (auto& w : s.weights)
                w = sum > 0 ? w / sum : 1.0f / (float) s.weights.size();
        }
        return list;
    };
    const auto columns = spans (start.x, result.getWidth(), source.getWidth());
    const auto rows    = spans (start.y, result.getHeight(), source.getHeight());

    const juce::Image::BitmapData in (source, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData out (result, juce::Image::BitmapData::writeOnly);
    std::vector<float> line ((size_t) result.getWidth() * 4);
    for (int y = 0; y < result.getHeight(); ++y)
    {
        std::fill (line.begin(), line.end(), 0.0f);
        const auto& row = rows[(size_t) y];
        for (size_t j = 0; j < row.weights.size(); ++j)
        {
            const auto* pixels = in.getLinePointer (row.first + (int) j);
            for (int x = 0; x < result.getWidth(); ++x)
            {
                const auto& column = columns[(size_t) x];
                const auto* p = pixels + column.first * in.pixelStride;
                auto* sum = line.data() + x * 4;
                for (const float weight : column.weights)
                {
                    const float w = weight * row.weights[j];
                    for (int c = 0; c < 4; ++c)
                        sum[c] += w * (float) p[c];     // colours are stored multiplied by alpha, so this is exact
                    p += in.pixelStride;
                }
            }
        }
        auto* pixels = out.getLinePointer (y);
        for (int x = 0; x < result.getWidth(); ++x, pixels += out.pixelStride)
            for (int c = 0; c < 4; ++c)
                pixels[c] = (juce::uint8) juce::jlimit (0, 255, juce::roundToInt (line[(size_t) (x * 4 + c)]));
    }
    return juce::NativeImageType().convert (result);      // the kind that is quickest to draw here
}

Skin::Tile Skin::tile (const juce::Image& source, juce::Point<int> sourceStart, juce::Rectangle<float> place) const
{
    // The whole pixels inside this part of the panel, on the grid that the panel itself uses.
    const int x0 = (int) std::ceil (place.getX() * scale - 0.001f), y0 = (int) std::ceil (place.getY() * scale - 0.001f);
    const int x1 = (int) std::floor (place.getRight() * scale + 0.001f), y1 = (int) std::floor (place.getBottom() * scale + 0.001f);
    const float step = (float) kDensity / scale;
    const juce::Point<float> start { (float) sourceStart.x + (float) x0 * step - place.getX() * (float) kDensity,
                                     (float) sourceStart.y + (float) y0 * step - place.getY() * (float) kDensity };
    return { resample (source, start, step, x1 - x0, y1 - y0), x0, y0 };
}

void Skin::fit (float newScale)
{
    if (std::abs (newScale - scale) < 1.0e-4f)
        return;
    scale = newScale;
    const float step = (float) kDensity / scale;

    panel = { resample (sources->panel, {}, step, (int) std::ceil (kWidth * scale), (int) std::ceil (kHeight * scale)), 0, 0 };

    for (size_t i = 0; i < numKeys; ++i)
        keys[i] = tile (sources->keys, keyPlaces[i].getPosition() * kDensity, keyPlaces[i].toFloat());

    for (size_t i = 0; i < numKnobs; ++i)
    {
        const auto area = knobArea ((Knob) i);
        for (int f = 0; f < kFrames; ++f)
            knobs[i][(size_t) f] = tile (sources->knobs[i], { f * area.getWidth() * kDensity, 0 }, area.toFloat());
    }

    const auto lamp = [&] (Lamp kind, juce::Point<float> centre)
    {
        return tile (sources->lamps, { (int) kind * 38 * kDensity, 0 }, juce::Rectangle<float> (38.0f, 38.0f).withCentre (centre));
    };
    for (int i = 0; i < kMeterLamps; ++i)
        for (int side = 0; side < 2; ++side)
            meterLamps[(size_t) i][(size_t) side] = lamp (kMeterLevels[(size_t) i] >= 0 ? red : kMeterLevels[(size_t) i] >= -9 ? amber : green, meterPlace (i, side));
    peakLamp = lamp (peak, peakPlace);

    volumeCap = resample (sources->volumeCap, {}, step, juce::roundToInt (68.0f * scale), juce::roundToInt (100.0f * scale));
    panCap    = resample (sources->panCap, {}, step, juce::roundToInt (44.0f * scale), juce::roundToInt (52.0f * scale));
}

void Skin::draw (juce::Graphics& g, const Tile& t) const
{
    g.setOpacity (1.0f);     // pictures are drawn with the transparency of the last colour
    g.drawImageTransformed (t.image, juce::AffineTransform::translation ((float) t.x, (float) t.y).scaled (1.0f / scale));
}

void Skin::drawPanel     (juce::Graphics& g) const                       { draw (g, panel); }
void Skin::drawKeyLit    (juce::Graphics& g, Key k) const                { draw (g, keys[(size_t) k]); }
void Skin::drawMeterLamp (juce::Graphics& g, int lamp, int side) const   { draw (g, meterLamps[(size_t) lamp][(size_t) side]); }
void Skin::drawPeakLamp  (juce::Graphics& g) const                       { draw (g, peakLamp); }

void Skin::drawVolumeCap (juce::Graphics& g, float y) const
{
    draw (g, { volumeCap, juce::roundToInt ((kVolumeX - 24.0f) * scale), juce::roundToInt ((y - 36.0f) * scale) });
}

void Skin::drawPanCap (juce::Graphics& g, float x) const
{
    draw (g, { panCap, juce::roundToInt ((x - 16.0f) * scale), juce::roundToInt ((kPanY - 16.0f) * scale) });
}

void Skin::drawKnob (juce::Graphics& g, Knob k, float angle) const
{
    const auto& p = knobPlaces[(size_t) k];
    const float tooth = juce::MathConstants<float>::twoPi / (float) p.teeth;
    const float part = angle / tooth - std::floor (angle / tooth);
    draw (g, knobs[(size_t) k][(size_t) (juce::roundToInt (part * kFrames) % kFrames)]);

    // The pointer is flat and white, so it can turn freely without a picture.
    const float width = juce::jmax (1.8f, p.r * (p.capped ? 0.085f : 0.10f));
    const float inner = p.r * (p.capped ? 0.18f : 0.12f), outer = p.r * (p.capped ? 0.93f : 0.92f);
    juce::Path pointer;
    pointer.addRoundedRectangle (-width * 0.5f, -outer, width, outer - inner, 0.4f);
    const auto turn = juce::AffineTransform::rotation (angle).translated (p.x, p.y);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillPath (pointer, turn.translated (0.45f, 0.8f));
    g.setColour (juce::Colour (0xfff8f5ec));
    g.fillPath (pointer, turn);
}
