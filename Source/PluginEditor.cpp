#include "PluginEditor.h"

using namespace juce;

//==============================================================================
const Colour OudLookAndFeel::wood     { 0xff3b2417 };
const Colour OudLookAndFeel::woodDark { 0xff1e120b };
const Colour OudLookAndFeel::panel    { 0xff2b1a10 };
const Colour OudLookAndFeel::brass    { 0xffd6a54e };
const Colour OudLookAndFeel::cream    { 0xfff3e7d1 };
const Colour OudLookAndFeel::muted    { 0xffa98f74 };
const Colour OudLookAndFeel::quarter  { 0xff3fb6a8 };
const Colour OudLookAndFeel::sharp    { 0xffe0774a };

OudLookAndFeel::OudLookAndFeel()
{
    setColour (Slider::textBoxTextColourId, cream);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, cream);
    setColour (ComboBox::backgroundColourId, woodDark);
    setColour (ComboBox::outlineColourId, brass.withAlpha (0.6f));
    setColour (ComboBox::textColourId, cream);
    setColour (ComboBox::arrowColourId, brass);
    setColour (ToggleButton::textColourId, cream);
    setColour (ToggleButton::tickColourId, brass);
    setColour (ToggleButton::tickDisabledColourId, muted);
    setColour (PopupMenu::backgroundColourId, woodDark);
    setColour (PopupMenu::textColourId, cream);
    setColour (PopupMenu::highlightedBackgroundColourId, brass.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, cream);
    setColour (TooltipWindow::backgroundColourId, woodDark);
    setColour (TooltipWindow::textColourId, cream);
    setColour (TooltipWindow::outlineColourId, brass);
}

void OudLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto bounds = Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float r = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);
    const float track = jmax (3.0f, r * 0.13f);

    Path bg;
    bg.addCentredArc (c.x, c.y, r - track, r - track, 0.0f, start, end, true);
    g.setColour (woodDark);
    g.strokePath (bg, PathStrokeType (track, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    val.addCentredArc (c.x, c.y, r - track, r - track, 0.0f, start, angle, true);
    g.setColour (brass);
    g.strokePath (val, PathStrokeType (track, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r - track * 2.2f;
    g.setGradientFill (ColourGradient (wood.brighter (0.35f), c.x - kr * 0.5f, c.y - kr * 0.6f,
                                       woodDark, c.x + kr * 0.6f, c.y + kr * 0.8f, true));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (brass.withAlpha (0.5f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    const auto tip = c.getPointOnCircumference (kr * 0.8f, angle);
    const auto inner = c.getPointOnCircumference (kr * 0.25f, angle);
    g.setColour (cream);
    g.drawLine ({ inner, tip }, 2.2f);
}

void OudLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float,
                                       Slider::SliderStyle style, Slider& s)
{
    if (style != Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s);
        return;
    }
    const float cx = (float) x + (float) w * 0.5f;
    const float zeroY = (float) y + (float) h * 0.5f; // the fine sliders are centred on 0 cents
    g.setColour (woodDark);
    g.fillRoundedRectangle (cx - 2.5f, (float) y, 5.0f, (float) h, 2.5f);
    g.setColour (s.getValue() < 0 ? quarter : sharp);
    g.fillRect (Rectangle<float>::leftTopRightBottom (cx - 2.5f, jmin (pos, zeroY), cx + 2.5f, jmax (pos, zeroY)));
    g.setColour (muted.withAlpha (0.6f));
    g.drawHorizontalLine ((int) zeroY, cx - 7.0f, cx + 7.0f);
    g.setColour (cream);
    g.fillRoundedRectangle (cx - 8.0f, pos - 3.0f, 16.0f, 6.0f, 2.0f);
}

//==============================================================================
MaqamKeyboard::MaqamKeyboard (MidiKeyboardState& s, RishaOudProcessor& p)
    : MidiKeyboardComponent (s, MidiKeyboardComponent::horizontalKeyboard), proc (p)
{
    setAvailableRange (36, 84); // C2 .. C6, the range of an Arabic oud
    setOctaveForMiddleC (4);
    setColour (keyDownOverlayColourId, OudLookAndFeel::brass.withAlpha (0.7f));
    setColour (mouseOverKeyOverlayColourId, OudLookAndFeel::brass.withAlpha (0.25f));
    setColour (whiteNoteColourId, Colour (0xfff7efe0));
    setColour (blackNoteColourId, Colour (0xff20140d));
    setColour (keySeparatorLineColourId, Colour (0xff6b4a33));
    setColour (shadowColourId, Colours::transparentBlack);
    refresh();
}

void MaqamKeyboard::refresh()
{
    params = proc.readParams();
    repaint();
}

void MaqamKeyboard::drawScaleMark (Graphics& g, int note, Rectangle<float> area, bool black)
{
    if (params.scale == 0) return;
    if (risha::OudEngine::inScale (params, note))
    {
        g.setColour (OudLookAndFeel::brass);
        g.fillRect (area.reduced (2.0f, 0.0f).removeFromBottom (4.0f));
    }
    else // fade keys outside the scale
    {
        g.setColour (black ? Colour (0xff8d8074) : OudLookAndFeel::wood.withAlpha (0.45f));
        g.fillRect (area.reduced (1.0f, 0.0f));
    }
}

void MaqamKeyboard::drawBadge (Graphics& g, int note, Rectangle<float> area, bool black)
{
    const float cents = risha::OudEngine::centsOffset (params, note);
    if (std::abs (cents) < 0.5f) return;
    const auto col = cents < 0 ? OudLookAndFeel::quarter : OudLookAndFeel::sharp;
    const float d = jmin (area.getWidth() * 0.82f, 20.0f);
    const auto badge = Rectangle<float> (d, d).withCentre ({ area.getCentreX(), area.getBottom() - d * (black ? 0.9f : 1.6f) });
    g.setColour (col);
    g.fillEllipse (badge);
    g.setColour (Colours::white);
    g.setFont (FontOptions (d * 0.5f, Font::bold));
    const auto txt = (std::abs (cents - (-50.0f)) < 0.5f) ? String ("1/2") : String ((int) std::lround (cents));
    g.drawText (txt, badge.expanded (4.0f, 0.0f), Justification::centred, false);
}

void MaqamKeyboard::drawWhiteNote (int note, Graphics& g, Rectangle<float> area, bool isDown, bool isOver,
                                   Colour lineColour, Colour textColour)
{
    MidiKeyboardComponent::drawWhiteNote (note, g, area, isDown, isOver, lineColour, textColour);
    drawScaleMark (g, note, area, false);
    drawBadge (g, note, area, false);
}

void MaqamKeyboard::drawBlackNote (int note, Graphics& g, Rectangle<float> area, bool isDown, bool isOver, Colour fill)
{
    MidiKeyboardComponent::drawBlackNote (note, g, area, isDown, isOver, fill);
    drawScaleMark (g, note, area, true);
    drawBadge (g, note, area, true);
}

//==============================================================================
RishaOudEditor::RishaOudEditor (RishaOudProcessor& p)
    : AudioProcessorEditor (&p), proc (p), keyboard (p.keyboardState, p)
{
    setLookAndFeel (&lnf);

    auto setupCombo = [this] (ComboBox& box, Label& label, const String& text, const StringArray& items, const char* id,
                              std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& att)
    {
        box.addItemList (items, 1);
        addAndMakeVisible (box);
        label.setText (text, dontSendNotification);
        label.setFont (FontOptions (12.0f, Font::bold));
        label.setColour (Label::textColourId, OudLookAndFeel::brass);
        addAndMakeVisible (label);
        att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, box);
    };
    StringArray maqams;
    for (auto& m : risha::maqamTable()) maqams.add (m.name);
    setupCombo (maqamBox, maqamLabel, "MAQAM", maqams, "maqam", maqamAtt);
    setupCombo (tonicBox, tonicLabel, "ROOT / TONIC", RishaOudProcessor::rootNames(), "tonic", tonicAtt);
    setupCombo (scaleBox, scaleLabel, "SCALE", RishaOudProcessor::scaleNames(), "scale", scaleAtt);
    scaleBox.setTooltip ("The same scales as FL Studio's typing keyboard menu. Pick the same scale and root in both.");
    snapButton.setTooltip ("On: keys outside the scale play the nearest scale note. Off: the scale is only shown on the keyboard.");
    addAndMakeVisible (snapButton);
    snapAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "snap", snapButton);
    maqamBox.setTooltip ("Scale tuning. Keys that are moved off the piano grid are marked on the keyboard.");
    tonicBox.setTooltip ("The note the scale and the maqam start on. Use the traditional tonic, or move it to transpose.");

    infoLabel.setFont (FontOptions (12.5f));
    infoLabel.setColour (Label::textColourId, OudLookAndFeel::muted);
    infoLabel.setJustificationType (Justification::centredLeft);
    addAndMakeVisible (infoLabel);

    kBright  = &addKnob ("brightness", "Brightness", "Tone of the strings and the risha attack");
    kPluck   = &addKnob ("pluckPos",   "Pluck Pos",  "Where the risha hits the string: low = near the bridge (thin, nasal), high = warmer");
    kBody    = &addKnob ("body",       "Body",       "Resonance of the bowl-shaped body");
    kWidth   = &addKnob ("width",      "Width",      "Stereo spread of the two strings of each course");
    kSustain = &addKnob ("sustain",    "Sustain",    "How long a string rings while the key is held");
    kRelease = &addKnob ("release",    "Release",    "How fast a string is damped after the key is released");
    kDetune  = &addKnob ("detune",     "Detune",     "Tuning difference between the two strings of a course (chorus)");
    kStrum   = &addKnob ("strum",      "Strum",      "Time between hitting the two strings of a course");
    kTrem    = &addKnob ("tremolo",    "Tremolo",    "Rish tremolo: repeated down/up strokes while a key is held. 0 = off");
    kGlide   = &addKnob ("glide",      "Slide",      "Fretless slide time between overlapping (legato) notes. 0 = off");
    kVib     = &addKnob ("vibrato",    "Vibrato",    "Maximum vibrato depth, controlled by the mod wheel (CC1)");
    kBend    = &addKnob ("bendRange",  "Bend",       "Pitch-bend range in semitones");
    kVel     = &addKnob ("velSens",    "Velocity",   "How much key velocity changes loudness and brightness");
    kGain    = &addKnob ("gain",       "Gain",       "Output level");

    const auto names = RishaOudProcessor::noteNames();
    for (int i = 0; i < 12; ++i)
    {
        auto& s = fine[i];
        s.setSliderStyle (Slider::LinearVertical);
        s.setTextBoxStyle (Slider::TextBoxBelow, false, 34, 16);
        s.setTooltip ("Fine tuning for every " + names[i] + " in cents, added to the maqam");
        s.setDoubleClickReturnValue (true, 0.0);
        addAndMakeVisible (s);
        fineAtt[i] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "fine" + String (i), s);
        fineLabel[i].setText (names[i], dontSendNotification);
        fineLabel[i].setJustificationType (Justification::centred);
        fineLabel[i].setFont (FontOptions (12.0f, Font::bold));
        addAndMakeVisible (fineLabel[i]);
    }

    addAndMakeVisible (keyboard);

    setSize (940, 620);
    updateInfo();
    startTimerHz (15);
}

RishaOudEditor::~RishaOudEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

RishaOudEditor::Knob& RishaOudEditor::addKnob (const char* paramId, const String& text, const String& tooltip)
{
    auto k = std::make_unique<Knob>();
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 16);
    k->slider.setTooltip (tooltip);
    k->slider.setDoubleClickReturnValue (true, (double) proc.apvts.getParameterRange (paramId)
                                                           .convertFrom0to1 (proc.apvts.getParameter (paramId)->getDefaultValue()));
    addAndMakeVisible (k->slider);
    k->label.setText (text, dontSendNotification);
    k->label.setJustificationType (Justification::centred);
    k->label.setFont (FontOptions (13.0f, Font::bold));
    addAndMakeVisible (k->label);
    k->attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k->slider);
    knobs.push_back (std::move (k));
    return *knobs.back();
}

void RishaOudEditor::updateInfo()
{
    const auto p = proc.readParams();
    const auto& m = risha::maqamTable()[(size_t) jlimit (0, (int) risha::maqamTable().size() - 1, p.maqam)];
    String s = "Traditional tonic: " + String (m.suggestedTonic);
    if (p.maqam == 0) s = "Plain piano tuning. Use the fine-tune sliders for your own quarter tones.";
    else s << "    |    Marked keys are moved off the piano grid (1/2 = half-flat)";
    infoLabel.setText (s, dontSendNotification);
}

void RishaOudEditor::timerCallback()
{
    const auto p = proc.readParams();
    String sig;
    sig << p.maqam << ":" << p.tonic << ":" << p.scale;
    for (float f : p.fineCents) sig << ":" << (int) f;
    if (sig != lastTuningSig)
    {
        lastTuningSig = sig;
        keyboard.refresh();
        updateInfo();
    }
}

void RishaOudEditor::drawRosette (Graphics& g, Point<float> c, float r)
{
    // an 8-point star inside a ring, like the rosette (shamsiyya) of an oud
    g.setColour (OudLookAndFeel::woodDark);
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (OudLookAndFeel::brass);
    g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.6f);
    for (int layer = 0; layer < 2; ++layer)
    {
        const float rr = r * (layer == 0 ? 0.82f : 0.5f);
        Path star;
        for (int i = 0; i < 16; ++i)
        {
            const float a = (float) i * MathConstants<float>::pi / 8.0f + (layer == 0 ? 0.0f : MathConstants<float>::pi / 8.0f);
            const float rad = (i % 2 == 0) ? rr : rr * 0.62f;
            const auto pt = c.getPointOnCircumference (rad, a);
            if (i == 0) star.startNewSubPath (pt); else star.lineTo (pt);
        }
        star.closeSubPath();
        g.strokePath (star, PathStrokeType (1.2f));
    }
    g.fillEllipse (c.x - r * 0.12f, c.y - r * 0.12f, r * 0.24f, r * 0.24f);
}

void RishaOudEditor::drawPanel (Graphics& g, Rectangle<int> area, const String& title)
{
    const auto a = area.toFloat();
    g.setColour (OudLookAndFeel::panel.withAlpha (0.85f));
    g.fillRoundedRectangle (a, 10.0f);
    g.setColour (OudLookAndFeel::brass.withAlpha (0.25f));
    g.drawRoundedRectangle (a.reduced (0.5f), 10.0f, 1.0f);
    g.setColour (OudLookAndFeel::brass);
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText (title, area.withHeight (24).reduced (12, 0), Justification::centredLeft);
}

void RishaOudEditor::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (OudLookAndFeel::wood, 0, 0, OudLookAndFeel::woodDark, 0, b.getHeight(), false));
    g.fillAll();

    // subtle wood grain, like the ribs of an oud bowl
    Random rng (7);
    for (int i = 0; i < 26; ++i)
    {
        Path grain;
        const float y0 = rng.nextFloat() * b.getHeight();
        const float amp = 3.0f + rng.nextFloat() * 8.0f, ph = rng.nextFloat() * 6.0f;
        grain.startNewSubPath (0, y0);
        for (float x = 0; x <= b.getWidth(); x += 20.0f)
            grain.lineTo (x, y0 + amp * std::sin (x * 0.006f + ph));
        g.setColour (Colours::black.withAlpha (0.08f + rng.nextFloat() * 0.06f));
        g.strokePath (grain, PathStrokeType (0.8f + rng.nextFloat() * 1.5f));
    }

    // header
    drawRosette (g, { 44.0f, 40.0f }, 26.0f);
    g.setColour (OudLookAndFeel::cream);
    g.setFont (FontOptions (28.0f, Font::bold));
    g.drawText ("RISHA OUD", 82, 12, 250, 34, Justification::centredLeft);
    g.setColour (OudLookAndFeel::muted);
    g.setFont (FontOptions (12.5f));
    g.drawText ("Physically modelled oud with maqam tuning", 84, 44, 270, 18, Justification::centredLeft);

    drawPanel (g, toneArea, "TONE");
    drawPanel (g, stringArea, "STRINGS");
    drawPanel (g, playArea, "PLAYING");
    drawPanel (g, fineArea, "FINE TUNING (cents per note)");
}

void RishaOudEditor::layoutKnobs (std::initializer_list<Knob*> list, Rectangle<int> area)
{
    auto inner = area.reduced (8).withTrimmedTop (18);
    const int w = inner.getWidth() / (int) list.size();
    for (auto* k : list)
    {
        auto cell = inner.removeFromLeft (w).reduced (2);
        k->label.setBounds (cell.removeFromTop (18));
        k->slider.setBounds (cell);
    }
}

void RishaOudEditor::resized()
{
    auto r = getLocalBounds().reduced (14, 10);
    headerArea = r.removeFromTop (64);

    auto hdr = headerArea;
    auto tonicCol = hdr.removeFromRight (110);
    hdr.removeFromRight (10);
    auto maqamCol = hdr.removeFromRight (230);
    hdr.removeFromRight (10);
    auto scaleCol = hdr.removeFromRight (190);
    scaleLabel.setBounds (scaleCol.removeFromTop (20));
    scaleBox.setBounds (scaleCol.removeFromTop (30));
    maqamLabel.setBounds (maqamCol.removeFromTop (20));
    maqamBox.setBounds (maqamCol.removeFromTop (30));
    tonicLabel.setBounds (tonicCol.removeFromTop (20));
    tonicBox.setBounds (tonicCol.removeFromTop (30));

    auto infoRow = r.removeFromTop (22);
    snapButton.setBounds (infoRow.removeFromRight (130));
    infoLabel.setBounds (infoRow.withTrimmedLeft (4));
    r.removeFromTop (6);

    auto row1 = r.removeFromTop (160);
    toneArea = row1.removeFromLeft (row1.getWidth() / 2 - 5);
    row1.removeFromLeft (10);
    stringArea = row1;
    r.removeFromTop (10);

    auto row2 = r.removeFromTop (160);
    playArea = row2.removeFromLeft (row2.getWidth() * 55 / 100);
    row2.removeFromLeft (10);
    fineArea = row2;
    r.removeFromTop (10);

    keyboard.setBounds (r);
    keyboard.setKeyWidth ((float) r.getWidth() / 29.0f); // 29 white keys from C2 to C6

    layoutKnobs ({ kBright, kPluck, kBody, kWidth }, toneArea);
    layoutKnobs ({ kSustain, kRelease, kDetune, kStrum }, stringArea);
    layoutKnobs ({ kTrem, kGlide, kVib, kBend, kVel, kGain }, playArea);

    auto fa = fineArea.reduced (8).withTrimmedTop (18);
    const int fw = fa.getWidth() / 12;
    for (int i = 0; i < 12; ++i)
    {
        auto cell = fa.removeFromLeft (fw);
        fineLabel[i].setBounds (cell.removeFromTop (16));
        fine[i].setBounds (cell);
    }
}
