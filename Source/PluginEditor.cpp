#include "PluginEditor.h"
#include "BinaryData.h"

using namespace rzui;

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float startAngle, float endAngle, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const auto accent = s.findColour (juce::Slider::rotarySliderFillColourId);

    g.setColour (juce::Colour (0xff1c212d));
    g.fillEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f);
    g.setColour (stroke);
    g.drawEllipse (c.x - r * 0.72f, c.y - r * 0.72f, r * 1.44f, r * 1.44f, 1.f);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r * 0.9f, r * 0.9f, 0.f, startAngle, endAngle, true);
    g.setColour (stroke);
    g.strokePath (track, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (c.x, c.y, r * 0.9f, r * 0.9f, 0.f, startAngle, angle, true);
    g.setColour (accent.withAlpha (0.25f));
    g.strokePath (value, juce::PathStrokeType (8.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -r * 0.62f, 3.f, r * 0.3f, 1.5f);
    g.setColour (text);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void Pad::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (2.f);
    const auto accent = label.startsWith ("HH") || label == "CRASH" ? amber : cyan;

    g.setColour (panel.interpolatedWith (accent, flash * 0.55f));
    g.fillRoundedRectangle (b, 10.f);
    if (flash > 0.01f)
    {
        g.setColour (accent.withAlpha (flash * 0.5f));
        g.drawRoundedRectangle (b.expanded (1.f), 11.f, 4.f);
    }
    g.setColour (selected ? accent : stroke);
    g.drawRoundedRectangle (b, 10.f, selected ? 2.f : 1.f);

    g.setColour (accent.withAlpha (selected ? 1.f : 0.6f));
    g.fillEllipse (b.getX() + 12.f, b.getCentreY() - 4.f, 8.f, 8.f);

    g.setColour (text);
    g.setFont (juce::FontOptions (15.f, juce::Font::bold));
    g.drawText (label, b.withTrimmedLeft (30.f).withTrimmedRight (10.f), juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (11.f));
    g.drawText (note, b.withTrimmedRight (12.f), juce::Justification::centredRight);
}

ResonanzDrumsEditor::ResonanzDrumsEditor (ResonanzDrumsProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    drumImage = juce::ImageCache::getFromMemory (BinaryData::drumkit_jpg, BinaryData::drumkit_jpgSize);

    for (int i = 0; i < rz::numPieces; ++i)
    {
        auto& pad = pads[(size_t) i];
        pad.label = rz::pieces()[(size_t) i].name;
        pad.note = "MIDI " + juce::String (rz::pieces()[(size_t) i].note);
        pad.onHit = [this, i] { proc.triggerPadFromUI (i); selectPiece (i); };
        addAndMakeVisible (pad);
    }

    setupKnob (tune, "TUNE");
    setupKnob (decay, "DECAY");
    setupKnob (tone, "TONE");
    setupKnob (level, "LEVEL");
    setupKnob (hardness, "MALLET");
    setupKnob (position, "POSITION");
    setupKnob (master, "MASTER");
    for (auto* k : { &hardness, &position, &master })
        k->slider.setColour (juce::Slider::rotarySliderFillColourId, amber);

    aHard   = std::make_unique<Attachment> (proc.apvts, "hardness", hardness.slider);
    aPos    = std::make_unique<Attachment> (proc.apvts, "position", position.slider);
    aMaster = std::make_unique<Attachment> (proc.apvts, "master", master.slider);

    selectPiece (0);
    setSize (1100, 700);
    startTimerHz (60);
}

ResonanzDrumsEditor::~ResonanzDrumsEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ResonanzDrumsEditor::setupKnob (Knob& k, const juce::String& name)
{
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, cyan);
    k.slider.setColour (juce::Slider::textBoxTextColourId, textDim);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);
    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (12.f, juce::Font::bold));
    k.label.setColour (juce::Label::textColourId, text);
    addAndMakeVisible (k.label);
}

void ResonanzDrumsEditor::selectPiece (int piece)
{
    selected = piece;
    for (int i = 0; i < rz::numPieces; ++i)
    {
        pads[(size_t) i].selected = (i == piece);
        pads[(size_t) i].repaint();
    }
    aTune.reset(); aDecay.reset(); aTone.reset(); aLevel.reset();
    aTune  = std::make_unique<Attachment> (proc.apvts, ResonanzDrumsProcessor::pid (piece, "tune"),  tune.slider);
    aDecay = std::make_unique<Attachment> (proc.apvts, ResonanzDrumsProcessor::pid (piece, "decay"), decay.slider);
    aTone  = std::make_unique<Attachment> (proc.apvts, ResonanzDrumsProcessor::pid (piece, "tone"),  tone.slider);
    aLevel = std::make_unique<Attachment> (proc.apvts, ResonanzDrumsProcessor::pid (piece, "level"), level.slider);
    repaint (controlArea);
}

void ResonanzDrumsEditor::timerCallback()
{
    const uint32_t flags = proc.fetchHitFlags();
    for (int i = 0; i < rz::numPieces; ++i)
    {
        auto& pad = pads[(size_t) i];
        const float old = pad.flash;
        if (flags & (1u << i)) pad.flash = 1.f;
        else pad.flash *= 0.86f;
        if (pad.flash < 0.01f) pad.flash = 0.f;
        if (old != pad.flash) pad.repaint();
    }
}

void ResonanzDrumsEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    // Header
    auto header = getLocalBounds().removeFromTop (64).reduced (28, 0);
    g.setColour (text);
    g.setFont (juce::FontOptions (26.f, juce::Font::bold));
    g.drawText ("RESONANZ", header, juce::Justification::centredLeft);
    g.setColour (cyan);
    g.drawText ("DRUMS", header.withTrimmedLeft (140), juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (12.f));
    g.drawText ("PHYSICAL MODELING DRUM SYNTHESIZER  |  v1.0", header, juce::Justification::centredRight);
    g.setColour (stroke);
    g.drawHorizontalLine (64, 0.f, (float) getWidth());

    // Centre stage glow + drum image
    auto img = imageArea.toFloat();
    juce::ColourGradient glow (cyan.withAlpha (0.18f), img.getCentreX(), img.getCentreY() + 40.f,
                               bg.withAlpha (0.f), img.getCentreX(), img.getBottom() + 60.f, true);
    g.setGradientFill (glow);
    g.fillEllipse (img.expanded (40.f, 10.f));
    if (drumImage.isValid())
        g.drawImage (drumImage, img, juce::RectanglePlacement::centred);

    g.setColour (pads[(size_t) selected].label.startsWith ("HH") || selected == 7 ? amber : cyan);
    g.setFont (juce::FontOptions (13.f, juce::Font::bold));
    g.drawText (juce::String ("SELECTED  /  ") + rz::pieces()[(size_t) selected].name,
                imageArea.withY (imageArea.getBottom() - 4).withHeight (20), juce::Justification::centred);

    // Control panel
    auto cp = controlArea.toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (cp, 14.f);
    g.setColour (stroke);
    g.drawRoundedRectangle (cp, 14.f, 1.f);
    const float split = cp.getX() + cp.getWidth() * 4.f / 7.f;
    g.drawVerticalLine ((int) split, cp.getY() + 16.f, cp.getBottom() - 16.f);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (11.f, juce::Font::bold));
    g.drawText ("DRUM  -  MODAL RESONATOR", juce::Rectangle<float> (cp.getX() + 20.f, cp.getY() + 10.f, 300.f, 16.f), juce::Justification::left);
    g.drawText ("EXCITER  /  OUTPUT", juce::Rectangle<float> (split + 20.f, cp.getY() + 10.f, 300.f, 16.f), juce::Justification::left);
}

void ResonanzDrumsEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (64).reduced (24, 16);
    controlArea = area.removeFromBottom (170);
    area.removeFromBottom (16);

    auto left = area.removeFromLeft (200);
    auto right = area.removeFromRight (200);
    imageArea = area.reduced (16, 0).withTrimmedBottom (20);

    const int padH = left.getHeight() / 4;
    for (int i = 0; i < 4; ++i)
    {
        pads[(size_t) i].setBounds (left.removeFromTop (padH).reduced (0, 6));
        pads[(size_t) (i + 4)].setBounds (right.removeFromTop (padH).reduced (0, 6));
    }

    auto knobs = controlArea.reduced (12, 0).withTrimmedTop (30).withTrimmedBottom (10);
    const int kw = knobs.getWidth() / 7;
    for (auto* k : { &tune, &decay, &tone, &level, &hardness, &position, &master })
    {
        auto cell = knobs.removeFromLeft (kw);
        k->label.setBounds (cell.removeFromTop (18));
        k->slider.setBounds (cell.reduced (8, 0));
    }
}
