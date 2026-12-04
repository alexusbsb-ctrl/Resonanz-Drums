#include "PluginEditor.h"
#include <cmath>

namespace resonanz::ui
{
InstrumentLookAndFeel::InstrumentLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, Palette::foreground());
    setColour(juce::Slider::textBoxBackgroundColourId, Palette::background());
    setColour(juce::Slider::textBoxOutlineColourId, Palette::track());
    setColour(juce::TextButton::buttonColourId, Palette::track());
    setColour(juce::TextButton::buttonOnColourId, Palette::accent());
    setColour(juce::TextButton::textColourOffId, Palette::foreground());
    setColour(juce::Label::textColourId, Palette::muted());
    setColour(juce::TextButton::textColourOnId, Palette::background());
    setColour(juce::ComboBox::backgroundColourId, Palette::panel());
    setColour(juce::ComboBox::outlineColourId, Palette::accent());
    setColour(juce::ComboBox::textColourId, Palette::foreground());
    setColour(juce::ComboBox::arrowColourId, Palette::accent());
    setColour(juce::PopupMenu::backgroundColourId, Palette::background());
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Palette::accent());
    setColour(juce::PopupMenu::textColourId, Palette::foreground());
}
void InstrumentLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float position, float start, float end, juce::Slider& slider)
{
    juce::ignoreUnused(slider);
    const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                        static_cast<float>(width), static_cast<float>(height)).reduced(9.0f);
    const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX(), cy = bounds.getCentreY();
    const float angle = start + position * (end - start);
    juce::Path track, active;
    track.addCentredArc(cx, cy, radius, radius, 0.0f, start, end, true);
    active.addCentredArc(cx, cy, radius, radius, 0.0f, start, angle, true);
    g.setColour(Palette::track());
    g.strokePath(track, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Palette::accent());
    g.strokePath(active, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Palette::background());
    g.fillEllipse(cx - radius + 7.0f, cy - radius + 7.0f, (radius - 7.0f) * 2.0f, (radius - 7.0f) * 2.0f);
    g.setColour(Palette::foreground());
    g.drawLine(cx + std::sin(angle) * radius * 0.34f, cy - std::cos(angle) * radius * 0.34f,
               cx + std::sin(angle) * radius * 0.67f, cy - std::cos(angle) * radius * 0.67f, 2.0f);
}
}
void ResonanzDrumsEditor::setupSlider(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 78, 22);
    slider.setPopupDisplayEnabled(true, false, this);
    addAndMakeVisible(slider);
}
ResonanzDrumsEditor::ResonanzDrumsEditor(ResonanzDrumsProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);
    background = juce::ImageCache::getFromMemory(BinaryData::kit_background_jpg, BinaryData::kit_background_jpgSize);
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem(processor.getProgramName(i), i + 1);
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setWantsKeyboardFocus(false);
    presetBox.onChange = [this]
    {
        processor.setCurrentProgram(presetBox.getSelectedId() - 1);
        processor.updateHostDisplay(juce::AudioProcessor::ChangeDetails().withProgramChanged(true));
        grabKeyboardFocus();
    };
    addAndMakeVisible(presetBox);
    presetLabel.setText("PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(presetLabel);
    constexpr std::array<const char*, resonanz::instrumentCount> names
        { "KICK", "SNARE", "LOW TOM", "HIGH TOM", "CLOSED HAT", "OPEN HAT", "CRASH", "RIDE", "SPLASH", "CLAP", "SHAKER" };
    constexpr std::array<int, resonanz::instrumentCount> notes {36,38,43,48,42,46,49,51,55,39,54};
    for (std::size_t i = 0; i < pads.size(); ++i)
    {
        pads[i].setButtonText(names[i]);
        pads[i].setTooltip("Disparar " + juce::String(names[i]));
        pads[i].onClick = [this, i] { processor.queuePad(i); grabKeyboardFocus(); };
        pads[i].setWantsKeyboardFocus(false);
        addAndMakeVisible(pads[i]);
        midiLabels[i].setText("MIDI " + juce::String(notes[i]) + "  [" + juce::String::charToString(keyMap[i]) + "]", juce::dontSendNotification);
        midiLabels[i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(midiLabels[i]);
        setupSlider(levels[i]);
        levels[i].setWantsKeyboardFocus(false);
        levels[i].setName(juce::String(names[i]) + " level");
        levels[i].setDoubleClickReturnValue(true, i == 0 ? 0.8 : i < 4 ? 0.7 : i == 9 ? 0.6 : i == 10 ? 0.45 : 0.5);
        levelAttachments[i] = std::make_unique<Attachment>(processor.parameters, processor.levelIds[i], levels[i]);
        setupSlider(eqs[i]);
        eqs[i].setWantsKeyboardFocus(false);
        eqs[i].setName(juce::String(names[i]) + " EQ");
        eqs[i].setTooltip("EQ: esquerda = mais grave, direita = mais agudo");
        eqs[i].setDoubleClickReturnValue(true, 0.0);
        eqAttachments[i] = std::make_unique<Attachment>(processor.parameters, processor.eqIds[i], eqs[i]);
        setupSlider(comps[i]);
        comps[i].setWantsKeyboardFocus(false);
        comps[i].setName(juce::String(names[i]) + " compressor");
        comps[i].setTooltip("Compressor: comprime e da mais volume e corpo ao som");
        comps[i].setDoubleClickReturnValue(true, 0.0);
        compAttachments[i] = std::make_unique<Attachment>(processor.parameters, processor.compIds[i], comps[i]);
    }
    constexpr std::array<const char*, 5> ids {"tuning", "decay", "strike", "sensitivity", "master"};
    constexpr std::array<const char*, 5> labels {"TUNING", "DECAY", "STRIKE", "SENSITIVITY", "MASTER"};
    constexpr std::array<double, 5> defaults {0.0, 1.0, 0.5, 0.5, -3.0};
    for (std::size_t i = 0; i < globalControls.size(); ++i)
    {
        setupSlider(globalControls[i]);
        globalControls[i].setName(labels[i]);
        globalControls[i].setWantsKeyboardFocus(false);
        globalControls[i].setDoubleClickReturnValue(true, defaults[i]);
        globalAttachments[i] = std::make_unique<Attachment>(processor.parameters, ids[i], globalControls[i]);
        globalLabels[i].setText(labels[i], juce::dontSendNotification);
        globalLabels[i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(globalLabels[i]);
    }
    globalControls[0].setTextValueSuffix(" st");
    globalControls[1].setTextValueSuffix(" x");
    globalControls[3].setTooltip("Resposta ao toque: mais alto = ataque mais imediato e golpes leves mais presentes");
    globalControls[4].setTextValueSuffix(" dB");
    pianoKeyboard.setAvailableRange(35, 59);
    pianoKeyboard.setLowestVisibleKey(35);
    pianoKeyboard.setVelocity(0.85f, true);
    pianoKeyboard.setScrollButtonsVisible(false);
    pianoKeyboard.setWantsKeyboardFocus(false);
    pianoKeyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, resonanz::ui::Palette::accent());
    pianoKeyboard.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, resonanz::ui::Palette::accent().withAlpha(0.35f));
    pianoKeyboard.setColour(juce::MidiKeyboardComponent::textLabelColourId, juce::Colour(0xff2a1a10));
    addAndMakeVisible(pianoKeyboard);
    setSize(1100, 912);
    setResizable(false, false);
    setWantsKeyboardFocus(true);
    juce::Component::SafePointer<ResonanzDrumsEditor> safe(this);
    juce::MessageManager::callAsync([safe] { if (safe != nullptr && safe->isShowing()) safe->grabKeyboardFocus(); });
}
void ResonanzDrumsEditor::mouseDown(const juce::MouseEvent&) { grabKeyboardFocus(); }
void ResonanzDrumsEditor::triggerFromKeyboard(std::size_t index)
{
    processor.queuePad(index);
    pads[index].setToggleState(true, juce::dontSendNotification);
    juce::Component::SafePointer<juce::TextButton> pad(&pads[index]);
    juce::Timer::callAfterDelay(90, [pad] { if (pad != nullptr) pad->setToggleState(false, juce::dontSendNotification); });
}
bool ResonanzDrumsEditor::keyPressed(const juce::KeyPress& key)
{
    const auto c = static_cast<char>(juce::CharacterFunctions::toUpperCase(key.getTextCharacter()));
    for (std::size_t i = 0; i < keyMap.size(); ++i)
        if (c == keyMap[i])
        {
            if (! keyHeld[i]) { keyHeld[i] = true; triggerFromKeyboard(i); }
            return true; // consume auto-repeat without retriggering
        }
    return false;
}
bool ResonanzDrumsEditor::keyStateChanged(bool)
{
    bool handled = false;
    for (std::size_t i = 0; i < keyMap.size(); ++i)
    {
        const bool down = juce::KeyPress::isKeyCurrentlyDown(static_cast<int>(keyMap[i]))
                       || juce::KeyPress::isKeyCurrentlyDown(static_cast<int>(juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(keyMap[i]))));
        if (keyHeld[i] && ! down) keyHeld[i] = false;
        handled = handled || down;
    }
    return handled;
}
juce::String ResonanzDrumsEditor::DrumKeyboard::getWhiteNoteText(int note)
{
    switch (note)
    {
        case 36: return "KICK";
        case 38: return "SNR";
        case 43: return "LTOM";
        case 48: return "HTOM";
        default: return note % 12 == 0 ? juce::MidiMessage::getMidiNoteName(note, true, true, 3) : juce::String();
    }
}
ResonanzDrumsEditor::~ResonanzDrumsEditor() { setLookAndFeel(nullptr); }
void ResonanzDrumsEditor::paint(juce::Graphics& g)
{
    using resonanz::ui::Palette;
    g.fillAll(Palette::background());
    if (background.isValid())
        g.drawImage(background, getLocalBounds().toFloat(), juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
    juce::ColourGradient shade(juce::Colour(0xe60d0b0a), 0.0f, 0.0f, juce::Colour(0xf00d0b0a), 0.0f, static_cast<float>(getHeight()), false);
    shade.addColour(0.45, juce::Colour(0x990d0b0a));
    g.setGradientFill(shade);
    g.fillAll();
    g.setColour(Palette::accent());
    g.setFont(juce::FontOptions("Segoe UI", 30.0f, juce::Font::bold));
    g.setColour(Palette::foreground());
    g.drawText("Resonanz-", 28, 22, 160, 44, juce::Justification::centredLeft);
    g.setColour(Palette::accent());
    g.drawText("Drums", 172, 22, 200, 44, juce::Justification::centredLeft);
    g.setColour(Palette::muted());
    g.setFont(juce::FontOptions(13.0f));
    g.drawText("PHYSICAL MODELLING  /  MODAL PERCUSSION", 30, 69, 660, 24, juce::Justification::centredLeft);
    g.drawText("VST3  •  1.4.0", getWidth() - 180, 72, 150, 20, juce::Justification::centredRight);
    g.setColour(Palette::track());
    g.drawHorizontalLine(109, 28.0f, static_cast<float>(getWidth() - 28));
    const int cellWidth = (getWidth() - 56) / static_cast<int>(resonanz::instrumentCount);
    for (int i = 0; i < static_cast<int>(resonanz::instrumentCount); ++i)
    {
        const int x = 28 + i * cellWidth;
        g.setColour(Palette::panel());
        g.fillRoundedRectangle(static_cast<float>(x + 3), 132.0f, static_cast<float>(cellWidth - 6), 420.0f, 6.0f);
        g.setColour(Palette::track());
        g.drawRoundedRectangle(static_cast<float>(x + 3), 132.0f, static_cast<float>(cellWidth - 6), 420.0f, 6.0f, 1.0f);
        g.setColour(Palette::muted());
        g.drawText("LEVEL", x, 317, cellWidth, 22, juce::Justification::centred);
        g.drawText("EQ", x, 413, cellWidth, 18, juce::Justification::centred);
        g.drawText("GRAVE  AGUDO", x, 431, cellWidth, 14, juce::Justification::centred);
        g.drawText("COMP", x, 529, cellWidth, 22, juce::Justification::centred);
    }
    g.setColour(Palette::track());
    g.drawHorizontalLine(577, 28.0f, static_cast<float>(getWidth() - 28));
    g.setColour(Palette::muted());
    g.setColour(Palette::track());
    g.drawHorizontalLine(738, 28.0f, static_cast<float>(getWidth() - 28));
    g.setColour(Palette::muted());
    g.drawText("PIANO  -  KICK C1  SNARE D1  CLOSED HAT F#1  OPEN HAT A#1  LOW TOM G1  HIGH TOM C2  CRASH C#2  RIDE D#2  CLAP D#1  SHAKER F#2  SPLASH G2", 30, 744, getWidth() - 60, 20, juce::Justification::centredLeft);
    g.drawText("TECLADO: A S D F G H J K  Z X C  (clique no plugin para ativar)", 30, 880, 560, 22, juce::Justification::centredLeft);
    g.drawText("32 VOICES  /  STEREO", getWidth() - 260, 880, 230, 22, juce::Justification::centredRight);
}
void ResonanzDrumsEditor::resized()
{
    presetLabel.setBounds(getWidth() - 330, 32, 70, 28);
    presetBox.setBounds(getWidth() - 254, 32, 226, 28);
    const int cellWidth = (getWidth() - 56) / static_cast<int>(resonanz::instrumentCount);
    for (std::size_t i = 0; i < pads.size(); ++i)
    {
        const int x = 28 + static_cast<int>(i) * cellWidth;
        pads[i].setBounds(x + 9, 144, cellWidth - 18, 48);
        midiLabels[i].setBounds(x + 4, 196, cellWidth - 8, 24);
        levels[i].setBounds(x + 9, 222, cellWidth - 18, 92);
        eqs[i].setBounds(x + 9, 340, cellWidth - 18, 72);
        comps[i].setBounds(x + 9, 450, cellWidth - 18, 78);
    }
    const int groupWidth = (getWidth() - 120) / static_cast<int>(globalControls.size());
    for (std::size_t i = 0; i < globalControls.size(); ++i)
    {
        const int x = 60 + static_cast<int>(i) * groupWidth;
        globalLabels[i].setBounds(x, 592, groupWidth, 24);
        globalControls[i].setBounds(x + (groupWidth - 112) / 2, 618, 112, 108);
    }
    pianoKeyboard.setBounds(28, 768, getWidth() - 56, 106);
    pianoKeyboard.setKeyWidth(static_cast<float>(getWidth() - 56) / 15.0f);
}
