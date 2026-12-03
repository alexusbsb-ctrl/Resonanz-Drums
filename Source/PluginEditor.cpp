#include "PluginEditor.h"
#include "BinaryData.h"

static const juce::Colour bg (0xff0d0f14), panel (0xff161a22), accent (0xffff7a1a), textC (0xffe8e8ee);

void ModernLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) / 2, cx = b.getCentreX(), cy = b.getCentreY();
    const float ang = a0 + pos * (a1 - a0);
    juce::Path track, val;
    track.addCentredArc (cx, cy, r, r, 0, a0, a1, true);
    val.addCentredArc (cx, cy, r, r, 0, a0, ang, true);
    g.setColour (juce::Colours::white.withAlpha (0.08f)); g.strokePath (track, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent); g.strokePath (val, juce::PathStrokeType (5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (panel.brighter (0.15f)); g.fillEllipse (cx - r * 0.7f, cy - r * 0.7f, r * 1.4f, r * 1.4f);
    juce::Path dot; dot.addEllipse (-3, -r * 0.6f, 6, 6);
    g.setColour (textC); g.fillPath (dot, juce::AffineTransform::rotation (ang).translated (cx, cy));
}

static const char* padNames[] = { "KICK", "SNARE", "TOM 1", "TOM 2", "FLOOR", "HH CL", "HH OP", "CRASH", "RIDE" };
static const DrumType padTypes[] = { DrumType::Kick, DrumType::Snare, DrumType::TomHigh, DrumType::TomMid, DrumType::TomLow,
                                     DrumType::HatClosed, DrumType::HatOpen, DrumType::Crash, DrumType::Ride };

ResonanzEditor::ResonanzEditor (ResonanzProcessor& p) : AudioProcessorEditor (p), proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look);
    drum = juce::ImageCache::getFromMemory (BinaryData::drum_png, BinaryData::drum_pngSize);
    keyboard.setAvailableRange (35, 59); // General MIDI percussion: B0 to B1
    keyboard.setKeyWidth (30.0f);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe6e8ed));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff252a34));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff11141b));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, accent.withAlpha (0.35f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, accent.withAlpha (0.75f));
    addAndMakeVisible (keyboard);
    const char* ids[] = { "tension", "damping", "position", "material", "snares", "gain" };
    const char* names[] = { "TENSION", "DAMPING", "POSITION", "HARDNESS", "SNARES", "MASTER" };
    for (int i = 0; i < 6; ++i)
    {
        auto& k = knobs[i];
        k.s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.s.setColour (juce::Slider::textBoxTextColourId, textC.withAlpha (0.7f));
        k.l.setText (names[i], juce::dontSendNotification);
        k.l.setJustificationType (juce::Justification::centred);
        k.l.setColour (juce::Label::textColourId, textC);
        k.l.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        addAndMakeVisible (k.s); addAndMakeVisible (k.l);
        k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, ids[i], k.s);
    }
    for (int i = 0; i < 9; ++i)
    {
        auto* b = pads.add (new juce::TextButton (padNames[i]));
        b->setColour (juce::TextButton::buttonColourId, panel.brighter (0.1f));
        b->setColour (juce::TextButton::textColourOffId, textC);
        const int note = ResonanzProcessor::noteFor (padTypes[i]);
        b->onClick = [this, note] { proc.keyboardState.noteOn (1, note, 0.9f); proc.keyboardState.noteOff (1, note, 0.0f); };
        addAndMakeVisible (b);
    }
    setResizable (true, true);
    setResizeLimits (900, 600, 1800, 1200);
    setSize (1000, 760);
    startTimerHz (30);
}

ResonanzEditor::~ResonanzEditor() { setLookAndFeel (nullptr); }

void ResonanzEditor::timerCallback()
{
    const int h = proc.lastHit.exchange (-1);
    if (h >= 0) { flash = 1.0f; for (int i = 0; i < 9; ++i) if ((int) padTypes[i] == h) flashPad = i; }
    if (flash > 0) { flash = juce::jmax (0.0f, flash - 0.08f); repaint(); }
}

void ResonanzEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto r = getLocalBounds();
    auto header = r.removeFromTop (56);
    g.setGradientFill (juce::ColourGradient (panel, 0, 0, bg, 0, 56, false)); g.fillRect (header);
    g.setColour (textC); g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText (juce::String::fromUTF8 ("RESONANZ DRUMS"), header.reduced (20, 0), juce::Justification::centredLeft);
    g.setColour (accent); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("PHYSICAL MODELING DRUMS", header.reduced (20, 0), juce::Justification::centredRight);

    if (drum.isValid())
    {
        auto da = drumArea.toFloat();
        g.setColour (accent.withAlpha (0.12f + flash * 0.25f));
        g.fillEllipse (da.reduced (da.getWidth() * 0.1f).translated (0, da.getHeight() * 0.05f));
        g.drawImageWithin (drum, drumArea.getX(), drumArea.getY(), drumArea.getWidth(), drumArea.getHeight(), juce::RectanglePlacement::centred);
    }
    if (flashPad >= 0 && flash > 0)
    {
        g.setColour (accent.withAlpha (flash));
        g.drawRoundedRectangle (pads[flashPad]->getBounds().toFloat().expanded (2), 6, 2);
    }
}

void ResonanzEditor::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (60);
    auto knobRow = r.removeFromBottom (130).reduced (20, 10);
    auto keyboardArea = r.removeFromBottom (92).reduced (20, 8);
    auto padRow = r.removeFromBottom (48).reduced (20, 4);
    drumArea = r.reduced (20);
    const int kw = knobRow.getWidth() / 6;
    for (auto& k : knobs) { auto c = knobRow.removeFromLeft (kw); k.l.setBounds (c.removeFromTop (18)); k.s.setBounds (c); }
    keyboard.setBounds (keyboardArea);
    const int pw = padRow.getWidth() / 9;
    for (auto* b : pads) b->setBounds (padRow.removeFromLeft (pw).reduced (4, 0));
}
