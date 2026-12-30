#include "PluginEditor.h"
#include "Presets.h"

//==============================================================================
Control::Control (juce::RangedAudioParameter& p, juce::LookAndFeel& look, juce::String shownName, SliderStyle style)
    : juce::Slider (style, NoTextBox), parameter (p), caption (std::move (shownName))
{
    setLookAndFeel (&look);
    setTitle (caption);
    setSliderSnapsToMousePosition (false);
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (false);        // keeps the DAW shortcuts working after a click
    setDoubleClickReturnValue (true, parameter.convertFrom0to1 (parameter.getDefaultValue()));

    const int stops = parameter.getAllValueStrings().size();
    if (style == RotaryHorizontalVerticalDrag)
    {
        if (dynamic_cast<juce::AudioParameterChoice*> (&parameter) != nullptr)
        {
            const float half = juce::degreesToRadians ((stops == 4 ? 46.0f : 48.0f) * (float) (stops - 1) * 0.5f);
            setRotaryParameters (juce::MathConstants<float>::twoPi - half, juce::MathConstants<float>::twoPi + half, true);
            setMouseDragSensitivity (45 * (stops - 1));
        }
        else
        {
            const float half = juce::degreesToRadians (135.0f);
            setRotaryParameters (juce::MathConstants<float>::twoPi - half, juce::MathConstants<float>::twoPi + half, true);
            setMouseDragSensitivity (240);
        }
    }
    attachment = std::make_unique<juce::SliderParameterAttachment> (parameter, *this);
}

Control::~Control() { setLookAndFeel (nullptr); }

float Control::angle()
{
    const auto r = getRotaryParameters();
    return r.startAngleRadians + (float) valueToProportionOfLength (getValue()) * (r.endAngleRadians - r.startAngleRadians) - juce::MathConstants<float>::twoPi;
}

void Control::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (onType) onType();
        return;
    }
    juce::Slider::mouseDown (e);
}

void Control::mouseDrag (const juce::MouseEvent& e) { if (! e.mods.isPopupMenu()) juce::Slider::mouseDrag (e); }
void Control::mouseUp (const juce::MouseEvent& e)   { if (! e.mods.isPopupMenu()) juce::Slider::mouseUp (e); }

//==============================================================================
SavePrompt::SavePrompt (const Look& l) : look (l)
{
    name.setFont (look.label (21.0f));
    name.setInputRestrictions (24);
    name.setIndents (10, 8);
    name.setColour (juce::TextEditor::backgroundColourId, colours::groove);
    name.setColour (juce::TextEditor::textColourId, colours::ink);
    name.setColour (juce::TextEditor::outlineColourId, colours::lampDim);
    name.setColour (juce::TextEditor::focusedOutlineColourId, colours::lamp);
    name.setTitle ("Preset name");
    name.onTextChange = [this] { message = {}; update(); };
    name.onReturnKey  = [this] { confirm(); };
    name.onEscapeKey  = [this] { setVisible (false); };
    save.onClick      = [this] { confirm(); };
    cancel.onClick    = [this] { setVisible (false); };
    addAndMakeVisible (name);
    addAndMakeVisible (save);
    addAndMakeVisible (cancel);
    setVisible (false);
}

void SavePrompt::open (const juce::String& suggestion)
{
    message = {};
    name.setText (suggestion, false);
    update();
    setVisible (true);
    toFront (true);
    name.grabKeyboardFocus();
    name.selectAll();
}

void SavePrompt::showError (const juce::String& text)
{
    message = text;
    repaint();
}

void SavePrompt::update()
{
    const auto clean = UserPresets::cleanName (name.getText());
    save.setEnabled (clean.isNotEmpty());
    save.setButtonText (clean.isNotEmpty() && UserPresets::fileFor (clean).existsAsFile() ? "Replace" : "Save");
    repaint();
}

void SavePrompt::confirm()
{
    const auto clean = UserPresets::cleanName (name.getText());
    if (clean.isNotEmpty() && onSave)
        onSave (clean);
}

void SavePrompt::resized()
{
    auto area = getLocalBounds().withSizeKeepingCentre (280, 132);
    area.removeFromTop (32);
    name.setBounds (area.removeFromTop (40));
    area.removeFromTop (14);
    auto row = area.removeFromTop (38);
    save.setBounds (row.removeFromRight (100));
    row.removeFromRight (10);
    cancel.setBounds (row.removeFromRight (90));
}

void SavePrompt::paint (juce::Graphics& g)
{
    g.setColour (colours::panel.withAlpha (0.96f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);
    g.setColour (colours::inkDim.withAlpha (0.4f));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8.0f, 1.0f);

    auto area = getLocalBounds().withSizeKeepingCentre (280, 132);
    g.setColour (colours::ink);
    g.setFont (look.label (16.0f, true));
    g.drawText ("Save preset", area.removeFromTop (26), juce::Justification::centredLeft);
    const auto note = message.isNotEmpty() ? message : save.getButtonText() == "Replace" ? juce::String ("This name already exists") : juce::String();
    g.setFont (look.label (13.0f));
    g.setColour (colours::lamp);
    g.drawText (note, getLocalBounds().withSizeKeepingCentre (280, 132).withTrimmedTop (4).withHeight (20), juce::Justification::centredRight);
}

//==============================================================================
namespace
{
const juce::Rectangle<int> kDisplay { 48, 48, 192, 20 };

// The keys that the mouse can press, without the shadow and the lamp around them
const std::array<juce::Rectangle<int>, Skin::numKeys> kKeys {{
    { 167, 116, 46, 24 }, { 219, 116, 46, 24 }, { 271, 116, 46, 24 }, { 277, 278, 46, 22 }, { 177, 618, 50, 24 }, { 257, 618, 50, 24 },
    { 15, 45, 26, 26 }, { 247, 45, 26, 26 }, { 279, 45, 46, 26 } }};

struct KnobSetup { const char* parameter; const char* name; const char* tip; };
const std::array<KnobSetup, Skin::numKnobs> kKnobs {{
    { id::bias, "Bias", "Cold: thin, grainy, breaking up as notes fade. Hot: thick, round, full of even harmonics. Centre: the console" },
    { id::highGain, "High", "Treble shelf" }, { id::highFreq, "High freq", "Where the treble shelf starts" },
    { id::midGain, "Mid", "Midrange bell" }, { id::midFreq, "Mid freq", "Centre of the midrange bell" },
    { id::lowGain, "Low", "Bass shelf" }, { id::lowFreq, "Low freq", "Where the bass shelf starts" },
    { id::oversampling, "Oversampling", "Cleaner distortion, more CPU and a little latency. Off has no latency" },
    { id::gain, "Gain", "Level into the preamp. The higher, the more it distorts" } }};
}

Panel::Panel (StripProcessor& p) : processor (p)
{
    setLookAndFeel (&look);
    setOpaque (true);

    for (size_t i = 0; i < Skin::numKnobs; ++i)
    {
        const auto k = (Skin::Knob) i;
        auto& place = Skin::knobPlaces[i];
        auto& c = add (knobs[i], kKnobs[i].parameter, kKnobs[i].name, kKnobs[i].tip, juce::Slider::RotaryHorizontalVerticalDrag);
        const float reach = place.r + 6.0f;
        c.setBounds (juce::Rectangle<float> (reach * 2, reach * 2).withCentre ({ place.x, place.y }).toNearestInt());
        c.onValueChange = [this, k] { repaint (Skin::knobArea (k).expanded (16, 12)); showValue(); };
    }

    auto& v = add (volume, id::fader, "Volume", "Final level, after the EQ", juce::Slider::LinearVertical);
    v.setBounds (juce::roundToInt (Skin::kVolumeX) - 22, (int) Skin::kVolumeTop - Look::kVolumeCap / 2, 44,
                 (int) (Skin::kVolumeBottom - Skin::kVolumeTop) + Look::kVolumeCap);
    v.setMouseDragSensitivity ((int) (Skin::kVolumeBottom - Skin::kVolumeTop));     // the cap follows the hand
    v.onValueChange = [this] { moveCap (volumeAt, volumeY(), &Skin::volumeArea); };

    auto& b = add (pan, id::pan, "Pan", "Balance between left and right", juce::Slider::LinearHorizontal);
    b.setBounds ((int) (Skin::kPanCentre - Skin::kPanReach) - Look::kPanCap / 2, (int) Skin::kPanY - 13, (int) Skin::kPanReach * 2 + Look::kPanCap, 26);
    b.setMouseDragSensitivity ((int) Skin::kPanReach * 2);
    b.onValueChange = [this] { moveCap (panAt, panX(), &Skin::panArea); };
    volumeAt = volumeY();
    panAt = panX();

    // Keys
    static constexpr std::array<std::pair<const char*, const char*>, Skin::numKeys> kText {{
        { "Line", "Clean. How hard the preamp works, for any instrument" }, { "Pad", "Warmer. How hard the preamp works, for any instrument" }, { "Mic", "Driven. How hard the preamp works, for any instrument" },
        { "EQ In", "Switches the three bands in or out without losing their settings" }, { "Low Cut", "Removes rumble below 80 Hz, 18 dB per octave" },
        { "Phase", "Inverts the polarity" }, { "Previous preset", "Previous preset" }, { "Next preset", "Next preset" }, { "Save", "Save the current settings as your own preset" } }};
    for (size_t i = 0; i < Skin::numKeys; ++i)
    {
        auto& key = keys[i];
        key.setTitle (kText[i].first);
        key.setTooltip (kText[i].second);
        key.setBounds (kKeys[i]);
        key.setMouseClickGrabsKeyboardFocus (false);
        key.onLook = [this, i] { repaint (Skin::keyPlaces[i]); };        // the lamp above the key included
        key.setTriggeredOnMouseDown (i < Skin::previous);                // switches answer on the way down
        addAndMakeVisible (key);
    }
    for (int i = 0; i < 3; ++i)
    {
        keys[(size_t) i].setRadioGroupId (88, juce::dontSendNotification);
        keys[(size_t) i].onClick = [this, i] { inputAttachment->setValueAsCompleteGesture ((float) i); };
    }
    inputAttachment = std::make_unique<juce::ParameterAttachment> (*processor.state.getParameter (id::input), [this] (float value)
    {
        for (int i = 0; i < 3; ++i)
            keys[(size_t) i].setToggleState (i == juce::roundToInt (value), juce::dontSendNotification);
    });
    inputAttachment->sendInitialUpdate();
    for (const auto& [key, parameterId] : { std::pair { Skin::eqIn, id::eqIn }, std::pair { Skin::lowCut, id::lowCut }, std::pair { Skin::phase, id::phase } })
    {
        keys[(size_t) key].setClickingTogglesState (true);
        toggles.push_back (std::make_unique<juce::ButtonParameterAttachment> (*processor.state.getParameter (parameterId), keys[(size_t) key]));
    }
    keys[Skin::previous].onClick = [this] { stepPreset (-1); };
    keys[Skin::next].onClick     = [this] { stepPreset (1); };
    keys[Skin::save].onClick     = [this] { prompt.open (processor.userPresetName()); };

    browse.setTitle ("Presets");
    browse.setTooltip ("Choose a preset");
    browse.setBounds (kDisplay);
    browse.setMouseClickGrabsKeyboardFocus (false);
    browse.onClick = [this] { showPresets(); };
    addAndMakeVisible (browse);

    // Typing a value: right-click a control, and the display becomes a text field.
    entry.setBounds (kDisplay);
    entry.setJustification (juce::Justification::centred);
    entry.setFont (look.label (16.0f, true));
    entry.setIndents (4, 0);
    entry.setColour (juce::TextEditor::backgroundColourId, colours::groove);
    entry.setColour (juce::TextEditor::outlineColourId, colours::lampDim);
    entry.setColour (juce::TextEditor::focusedOutlineColourId, colours::lampDim);
    entry.onReturnKey = [this] { finishTyping (true); };
    entry.onEscapeKey = [this] { finishTyping (false); };
    entry.onFocusLost = [this] { finishTyping (false); };
    addChildComponent (entry);

    addChildComponent (prompt);
    prompt.setBounds (16, 80, Skin::kWidth - 32, 160);
    prompt.onSave = [this] (const juce::String& name)
    {
        if (processor.saveUserPreset (name)) prompt.setVisible (false);
        else                                 prompt.showError ("Could not write the file");
    };

    setSize (Skin::kWidth, Skin::kHeight);
    timerCallback();
    startTimerHz (60);
}

Panel::~Panel()
{
    entry.onFocusLost = nullptr;
    setLookAndFeel (nullptr);
}

Control& Panel::add (std::unique_ptr<Control>& control, const char* parameterId, const char* name, const char* tip, juce::Slider::SliderStyle style)
{
    control = std::make_unique<Control> (*processor.state.getParameter (parameterId), look, name, style);
    auto* c = control.get();
    c->setTooltip (tip);
    c->addMouseListener (this, false);
    c->onType = [this, c] { startTyping (*c); };
    addAndMakeVisible (*c);
    return *c;
}

//==============================================================================
float Panel::volumeY() const { return Skin::kVolumeBottom - (float) volume->valueToProportionOfLength (volume->getValue()) * (Skin::kVolumeBottom - Skin::kVolumeTop); }
float Panel::panX() const    { return Skin::kPanCentre + (float) pan->getValue() * 0.01f * Skin::kPanReach; }

void Panel::moveCap (float& at, float now, juce::Rectangle<int> (*area) (float))
{
    repaint (area (at));
    at = now;
    repaint (area (at));
    showValue();
}

void Panel::showValue()
{
    // The display names the control under the mouse, and goes back to the preset afterwards.
    juce::String text = processor.presetName();
    for (auto* child : getChildren())
        if (auto* c = dynamic_cast<Control*> (child); c != nullptr && (c->isMouseButtonDown() || c->isMouseOver()))
            text = c->caption + "  " + c->parameter.getCurrentValueAsText();
    if (text != shown)
    {
        shown = text;
        repaint (kDisplay);
    }
}

void Panel::startTyping (Control& c)
{
    typing = &c;
    entry.setText (c.parameter.getCurrentValueAsText(), false);
    entry.setVisible (true);
    entry.toFront (true);
    entry.grabKeyboardFocus();
    entry.selectAll();
}

void Panel::finishTyping (bool apply)
{
    auto* c = std::exchange (typing, nullptr);
    if (c != nullptr && apply && entry.getText().trim().isNotEmpty())
    {
        c->parameter.beginChangeGesture();
        c->parameter.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, c->parameter.getValueForText (entry.getText())));
        c->parameter.endChangeGesture();
    }
    entry.setVisible (false);
}

void Panel::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    const float fall = juce::jlimit (0.0f, 10.0f, (float) (now - lastTime) * 0.08f);       // up at once, down 80 dB per second
    lastTime = now;
    for (size_t side = 0; side < 2; ++side)
    {
        const float level = juce::Decibels::gainToDecibels (processor.outputPeak[side].exchange (0.0f), -100.0f);
        meter[side] = juce::jmax (level, meter[side] - fall);
        const int count = (int) std::count_if (Skin::kMeterLevels.begin(), Skin::kMeterLevels.end(), [&] (int step) { return meter[side] >= (float) step - 0.05f; });
        for (int i = juce::jmin (count, lit[side]); i < juce::jmax (count, lit[side]); ++i)
            repaint (Skin::lampArea (Skin::meterPlace (Skin::kMeterLamps - 1 - i, (int) side)));
        lit[side] = count;
    }

    const bool was = peakHold > 0;
    peakHold = processor.takePreampPeak() >= 0.5f ? 10 : juce::jmax (0, peakHold - 1);     // 6 dB below clipping
    if (was != (peakHold > 0))
        repaint (Skin::lampArea (Skin::peakPlace));

    showValue();
}

//==============================================================================
void Panel::stepPreset (int direction)
{
    // Factory presets first, then the user's own.
    const auto own = UserPresets::names();
    const int factory = (int) factoryPresets().size(), count = factory + own.size();
    const int mine = own.indexOf (processor.userPresetName());
    const int target = ((mine >= 0 ? factory + mine : processor.presetIndex()) + direction + count) % count;
    if (target < factory) processor.loadPreset (target);
    else                  processor.loadUserPreset (own[target - factory]);
}

void Panel::showPresets()
{
    enum { ownItems = 1000, deleteItems = 5000, openFolder = 9000 };
    const auto own = UserPresets::names();
    const auto current = processor.userPresetName();
    const auto& presets = factoryPresets();

    juce::PopupMenu menu;
    menu.setLookAndFeel (&look);
    for (int group = 0; group < (int) presetGroups.size(); ++group)
    {
        juce::PopupMenu list;
        bool here = false;
        for (size_t i = 0; i < presets.size(); ++i)
            if (presets[i].group == group)
            {
                const bool chosen = current.isEmpty() && (int) i == processor.presetIndex();
                here = here || chosen;
                list.addItem ((int) i + 1, presets[i].name, true, chosen);
            }
        menu.addSubMenu (presetGroups[(size_t) group], list, true, nullptr, here);
    }

    menu.addSeparator();
    juce::PopupMenu mine, remove;
    for (int i = 0; i < own.size(); ++i)
    {
        mine.addItem (ownItems + i, own[i], true, own[i] == current);
        remove.addItem (deleteItems + i, own[i]);
    }
    mine.addSeparator();
    mine.addSubMenu ("Move to trash", remove);
    mine.addItem (openFolder, "Open preset folder");
    menu.addSubMenu (own.isEmpty() ? "Your presets (none yet)" : "Your presets", mine, ! own.isEmpty(), nullptr, current.isNotEmpty());

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (browse),
                        [safe = juce::Component::SafePointer<Panel> (this), own] (int choice)
                        {
                            if (safe == nullptr || choice <= 0)
                                return;
                            if (choice == openFolder)       UserPresets::folder().startAsProcess();
                            else if (choice >= deleteItems) UserPresets::fileFor (own[choice - deleteItems]).moveToTrash();
                            else if (choice >= ownItems)    safe->processor.loadUserPreset (own[choice - ownItems]);
                            else                            safe->processor.loadPreset (choice - 1);
                        });
}

//==============================================================================
void Panel::paint (juce::Graphics& g)
{
    skin.fit (g.getInternalContext().getPhysicalPixelScaleFactor());
    skin.drawPanel (g);

    for (size_t i = 0; i < Skin::numKnobs; ++i)
        if (const auto k = (Skin::Knob) i; g.clipRegionIntersects (Skin::knobArea (k)))
            skin.drawKnob (g, k, knobs[i]->angle());

    for (size_t i = 0; i < Skin::numKeys; ++i)
        if ((i < Skin::previous ? keys[i].getToggleState() : keys[i].isDown()) && g.clipRegionIntersects (Skin::keyPlaces[i]))
            skin.drawKeyLit (g, (Skin::Key) i);

    for (int side = 0; side < 2; ++side)
        for (int i = Skin::kMeterLamps - lit[(size_t) side]; i < Skin::kMeterLamps; ++i)
            if (g.clipRegionIntersects (Skin::lampArea (Skin::meterPlace (i, side))))
                skin.drawMeterLamp (g, i, side);
    if (peakHold > 0)
        skin.drawPeakLamp (g);

    // The positions of the switches, with the chosen one highlighted
    const auto stops = [&] (Skin::Knob k, const juce::StringArray& names, float degrees)
    {
        if (! g.clipRegionIntersects (Skin::knobArea (k).expanded (16, 12)))
            return;
        const auto& place = Skin::knobPlaces[(size_t) k];
        const int chosen = juce::roundToInt (knobs[(size_t) k]->getValue());
        for (int i = 0; i < names.size(); ++i)
        {
            const float a = juce::degreesToRadians (((float) i - (float) (names.size() - 1) * 0.5f) * degrees);
            const auto at = juce::Point<float> (place.x, place.y).getPointOnCircumference (place.r + (std::abs (a) < 0.1f ? 13.5f : 16.5f), a);
            g.setFont (look.label (12.5f, i == chosen));
            g.setColour (i == chosen ? colours::ink : colours::inkDim.withAlpha (0.8f));
            g.drawText (names[i], juce::Rectangle<float> (34.0f, 14.0f).withCentre (at), juce::Justification::centred, false);
        }
    };
    stops (Skin::highHz, { "4", "8", "12" }, 48.0f);
    stops (Skin::lowHz, { "60", "120", "240" }, 48.0f);
    stops (Skin::oversampling, { "OFF", "2x", "4x", "8x" }, 46.0f);

    if (g.clipRegionIntersects (Skin::volumeArea (volumeAt))) skin.drawVolumeCap (g, volumeAt);
    if (g.clipRegionIntersects (Skin::panArea (panAt)))       skin.drawPanCap (g, panAt);

    g.setColour (browse.isOver() ? colours::lamp.brighter (0.3f) : colours::lamp);
    g.setFont (look.label (16.5f, true));
    g.drawFittedText (shown, kDisplay.reduced (6, 0), juce::Justification::centred, 1, 0.8f);

    // Keyboard focus
    for (auto* child : getChildren())
        if (child->hasKeyboardFocus (false) && child != &entry)
        {
            g.setColour (colours::lamp);
            g.drawRoundedRectangle (child->getBounds().toFloat().reduced (0.5f), 4.0f, 1.2f);
        }
}

//==============================================================================
StripEditor::StripEditor (StripProcessor& p) : AudioProcessorEditor (p), strip (p), panel (p)
{
    addAndMakeVisible (panel);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) Skin::kWidth / Skin::kHeight);
    getConstrainer()->setSizeLimits (Skin::kWidth * 7 / 10, Skin::kHeight * 7 / 10, Skin::kWidth * 2, Skin::kHeight * 2);

    // The first time, as large as the screen comfortably allows.
    double scale = p.state.state.getProperty ("scale", 0.0);
    if (scale <= 0.0)
    {
        scale = 1.1;
        if (const auto* screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jlimit (0.8, 1.25, screen->userBounds.getHeight() * 0.84 / Skin::kHeight);
    }
    scale = juce::jlimit (0.7, 2.0, scale);
    setSize (juce::roundToInt (Skin::kWidth * scale), juce::roundToInt (Skin::kHeight * scale));
}

void StripEditor::resized()
{
    const auto scale = (float) getWidth() / (float) Skin::kWidth;
    panel.setTransform (juce::AffineTransform::scale (scale));
    strip.state.state.setProperty ("scale", scale, nullptr);
}
