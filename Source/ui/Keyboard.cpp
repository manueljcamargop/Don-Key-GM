#include "Keyboard.h"
#include "MJLookAndFeel.h"
#include "Strings.h"
#include "Theme.h"
#include "PluginProcessor.h"

namespace mj
{

using namespace theme;

// ============================================================================
PianoKeyboard::PianoKeyboard (DonKeyGMProcessor& p) : processor (p)
{
    setWantsKeyboardFocus (false);
    startTimerHz (30);
}

PianoKeyboard::~PianoKeyboard()
{
    releaseMouseNote();
}

void PianoKeyboard::setRange (int first, int octaves)
{
    firstNote = juce::jlimit (0, 127 - octaves * 12, first);
    numOctaves = octaves;
    repaint();
}

void PianoKeyboard::setComputerKeyLabels (std::array<juce::String, 128> labels, bool show)
{
    keyLabels = std::move (labels);
    showKeyLabels = show;
    repaint();
}

juce::String PianoKeyboard::noteName (int note)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return juce::String (names[note % 12]) + juce::String (note / 12 - 1);
}

bool PianoKeyboard::isBlack (int note) noexcept
{
    const int n = note % 12;
    return n == 1 || n == 3 || n == 6 || n == 8 || n == 10;
}

int PianoKeyboard::numWhiteKeys() const noexcept
{
    return numOctaves * 7 + 1;   // incluye la C final
}

juce::Rectangle<float> PianoKeyboard::keyBounds (int note) const
{
    constexpr float cheekW = 14.0f;
    constexpr float feltH  = 6.0f;
    const auto area = getLocalBounds().toFloat().withTrimmedLeft (cheekW).withTrimmedRight (cheekW).withTrimmedTop (feltH);
    const float whiteW = area.getWidth() / (float) numWhiteKeys();

    int whiteIndex = 0;
    for (int n = firstNote; n < note; ++n)
        if (! isBlack (n))
            ++whiteIndex;

    if (! isBlack (note))
        return { area.getX() + (float) whiteIndex * whiteW, area.getY(), whiteW, area.getHeight() };

    const float blackW = whiteW * 0.60f;
    return { area.getX() + (float) whiteIndex * whiteW - blackW * 0.5f, area.getY(), blackW, area.getHeight() * 0.61f };
}

int PianoKeyboard::noteAt (juce::Point<float> p, float& velocity) const
{
    // Primero las negras (están encima).
    for (int pass = 0; pass < 2; ++pass)
        for (int n = firstNote; n <= getLastNote(); ++n)
        {
            if (isBlack (n) != (pass == 0))
                continue;
            const auto r = keyBounds (n);
            if (r.contains (p))
            {
                velocity = juce::jlimit (0.2f, 1.0f, 0.3f + 0.7f * (p.y - r.getY()) / r.getHeight());
                return n;
            }
        }
    return -1;
}

void PianoKeyboard::mouseDown (const juce::MouseEvent& e)
{
    float vel = 0.8f;
    const int n = noteAt (e.position, vel);
    if (n >= 0)
    {
        mouseNote = n;
        processor.sendUiNoteOn (n, vel);
    }
}

void PianoKeyboard::mouseDrag (const juce::MouseEvent& e)
{
    float vel = 0.8f;
    const int n = noteAt (e.position, vel);
    if (n != mouseNote)
    {
        releaseMouseNote();
        if (n >= 0)
        {
            mouseNote = n;
            processor.sendUiNoteOn (n, vel);
        }
    }
}

void PianoKeyboard::mouseUp (const juce::MouseEvent&)
{
    releaseMouseNote();
}

void PianoKeyboard::releaseMouseNote()
{
    if (mouseNote >= 0)
    {
        processor.sendUiNoteOff (mouseNote);
        mouseNote = -1;
    }
}

void PianoKeyboard::timerCallback()
{
    bool changed = false;
    for (int n = firstNote; n <= getLastNote(); ++n)
    {
        const bool on = processor.isNoteActive (n) || n == mouseNote;
        if (on != lit[(size_t) n])
        {
            lit[(size_t) n] = on;
            changed = true;
        }
    }
    if (changed)
        repaint();
}

void PianoKeyboard::paint (juce::Graphics& g)
{
    constexpr float cheekW = 14.0f;
    constexpr float feltH  = 6.0f;
    const auto bounds = getLocalBounds().toFloat();
    const auto keysArea = bounds.withTrimmedLeft (cheekW).withTrimmedRight (cheekW).withTrimmedTop (feltH);

    // Bloques laterales de caoba oscura (como en Don-Key Piano).
    const juce::Rectangle<float> leftCheek  (bounds.getX(), bounds.getY(), cheekW, bounds.getHeight());
    const juce::Rectangle<float> rightCheek (keysArea.getRight(), bounds.getY(), cheekW, bounds.getHeight());
    for (const auto& c : { leftCheek, rightCheek })
    {
        juce::ColourGradient cg (colour::woodMid.darker (0.45f), c.getX(), c.getY(),
                                 colour::woodEdge, c.getX(), c.getBottom(), false);
        g.setGradientFill (cg);
        g.fillRoundedRectangle (c, 2.0f);
    }

    // Tira de fieltro carmesí sobre las teclas.
    const juce::Rectangle<float> felt (keysArea.getX(), bounds.getY(), keysArea.getWidth(), feltH);
    g.setColour (colour::feltRed);
    g.fillRect (felt);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawLine (felt.getX(), felt.getBottom(), felt.getRight(), felt.getBottom(), 1.2f);

    // Teclas blancas (marfil cálido con bisel frontal y brillo ámbar al pulsar).
    for (int n = firstNote; n <= getLastNote(); ++n)
    {
        if (isBlack (n))
            continue;
        auto r = keyBounds (n);
        r.setWidth (r.getWidth() - 0.7f);
        const bool down = lit[(size_t) n];

        juce::ColourGradient wg (down ? colour::accentBright : colour::whiteKeyTop, r.getX(), r.getY(),
                                 down ? colour::accent       : colour::whiteKeyBot, r.getX(), r.getBottom(), false);
        g.setGradientFill (wg);
        g.fillRoundedRectangle (r, 2.0f);

        const float lipH = down ? 2.5f : 5.0f;
        g.setColour (down ? colour::accentDark : colour::whiteKeyLip);
        g.fillRect (r.getX(), r.getBottom() - lipH, r.getWidth(), lipH);

        g.setColour (colour::whiteKeyEdge.withAlpha (0.75f));
        g.drawRect (r, 0.7f);

        auto bottom = r.reduced (2.0f, 5.0f);
        if (n % 12 == 0)
        {
            g.setColour (down ? colour::divider : juce::Colour (0xff787062));
            g.setFont (MJLookAndFeel::font (font::small - 0.5f, true));
            g.drawText (noteName (n), bottom.removeFromBottom (13.0f), juce::Justification::centred, false);
        }
        if (showKeyLabels && keyLabels[(size_t) n].isNotEmpty())
        {
            auto box = bottom.removeFromBottom (16.0f).withSizeKeepingCentre (15.0f, 15.0f);
            g.setColour (down ? colour::divider.withAlpha (0.8f) : juce::Colour (0xff5c5448));
            g.drawRoundedRectangle (box, 3.0f, 1.0f);
            g.setFont (MJLookAndFeel::font (font::small - 0.5f, true));
            g.drawText (keyLabels[(size_t) n], box, juce::Justification::centred, false);
        }
    }

    // Sombra superior del teclado bajo el fieltro.
    juce::ColourGradient topShadow (juce::Colours::black.withAlpha (0.42f), 0.0f, keysArea.getY(),
                                    juce::Colours::transparentBlack, 0.0f, keysArea.getY() + 7.0f, false);
    g.setGradientFill (topShadow);
    g.fillRect (keysArea.getX(), keysArea.getY(), keysArea.getWidth(), 7.0f);

    // Teclas negras esculpidas con sombra y bisel especular.
    for (int n = firstNote; n <= getLastNote(); ++n)
    {
        if (! isBlack (n))
            continue;
        auto r = keyBounds (n);
        const bool down = lit[(size_t) n];

        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (1.0f, 1.8f), 2.0f);

        juce::ColourGradient bg (down ? colour::accentBright : colour::blackKeyTop, r.getX(), r.getY(),
                                 down ? colour::accentDark   : colour::blackKey,    r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 2.0f);

        const auto innerFace = r.reduced (1.6f, 2.0f).withTrimmedBottom (down ? 3.5f : 6.5f);
        g.setColour (down ? colour::accentBright.withAlpha (0.45f) : juce::Colours::white.withAlpha (0.11f));
        g.fillRoundedRectangle (innerFace, 1.2f);

        g.setColour (juce::Colours::black);
        g.drawRoundedRectangle (r, 2.0f, 0.8f);

        if (showKeyLabels && keyLabels[(size_t) n].isNotEmpty())
        {
            g.setColour (down ? colour::divider : juce::Colours::white.withAlpha (0.85f));
            g.setFont (MJLookAndFeel::font (font::small - 0.5f, true));
            g.drawText (keyLabels[(size_t) n], r.removeFromBottom (17.0f), juce::Justification::centred, false);
        }
    }
}

// ============================================================================
// Fila A S D F G H J K L = blancas; W E T Y U O P = negras.
const std::array<KeyboardPanel::ComputerKey, 16> KeyboardPanel::computerKeys {{
    { 'a', 0 }, { 'w', 1 }, { 's', 2 }, { 'e', 3 }, { 'd', 4 }, { 'f', 5 }, { 't', 6 }, { 'g', 7 },
    { 'y', 8 }, { 'h', 9 }, { 'u', 10 }, { 'j', 11 }, { 'k', 12 }, { 'o', 13 }, { 'l', 14 }, { 'p', 15 } }};

KeyboardPanel::KeyboardPanel (DonKeyGMProcessor& p, std::function<bool()> focus)
    : processor (p), hasFocus (std::move (focus)), keyboard (p)
{
    heldComputerNotes.fill (-1);
    setWantsKeyboardFocus (false);

    addAndMakeVisible (keyboard);
    addAndMakeVisible (downButton);
    addAndMakeVisible (upButton);
    downButton.setTooltip (text::octaveDownTip);
    upButton.setTooltip (text::octaveUpTip);
    downButton.onClick = [this] { shiftOctave (-1); };
    upButton.onClick   = [this] { shiftOctave (+1); };

    rangeLabel.setFont (MJLookAndFeel::font (font::button, true));
    rangeLabel.setColour (juce::Label::textColourId, colour::accentBright);
    rangeLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (rangeLabel);

    updateLabels();
    startTimerHz (10);
}

KeyboardPanel::~KeyboardPanel()
{
    releaseAllComputerNotes();
}

void KeyboardPanel::shiftOctave (int delta)
{
    releaseAllComputerNotes();
    keyboard.setRange (keyboard.getFirstNote() + 12 * delta, 4);
    updateLabels();
}

void KeyboardPanel::updateLabels()
{
    rangeLabel.setText (PianoKeyboard::noteName (keyboard.getFirstNote()) + juce::String::fromUTF8 (" \xe2\x80\x93 ")
                        + PianoKeyboard::noteName (keyboard.getLastNote()), juce::dontSendNotification);

    std::array<juce::String, 128> labels;
    for (const auto& k : computerKeys)
    {
        const int n = computerBaseNote() + k.semitone;
        if (n >= 0 && n < 128)
            labels[(size_t) n] = juce::String::charToString ((juce::juce_wchar) k.keyCode).toUpperCase();
    }
    keyboard.setComputerKeyLabels (labels, focusShown);
}

void KeyboardPanel::timerCallback()
{
    const bool focused = hasFocus != nullptr && hasFocus();
    if (focused != focusShown)
    {
        focusShown = focused;
        if (! focused)
            releaseAllComputerNotes();
        updateLabels();
        repaint();
    }
}

bool KeyboardPanel::handleKeyPressed (const juce::KeyPress& key)
{
    if (key.getModifiers().isCommandDown() || key.getModifiers().isCtrlDown() || key.getModifiers().isAltDown())
        return false;

    const auto c = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
    if (c == 'z') { shiftOctave (-1); return true; }
    if (c == 'x') { shiftOctave (+1); return true; }

    for (const auto& k : computerKeys)
        if (c == k.keyCode)
            return true;   // las notas se gestionan en handleKeyStateChanged
    return false;
}

bool KeyboardPanel::handleKeyStateChanged()
{
    bool used = false;
    for (size_t i = 0; i < computerKeys.size(); ++i)
    {
        const bool down = juce::KeyPress::isKeyCurrentlyDown (computerKeys[i].keyCode);
        if (down && heldComputerNotes[i] < 0)
        {
            const int n = computerBaseNote() + computerKeys[i].semitone;
            if (n >= 0 && n < 128)
            {
                heldComputerNotes[i] = n;
                processor.sendUiNoteOn (n, 100.0f / 127.0f);
            }
            used = true;
        }
        else if (! down && heldComputerNotes[i] >= 0)
        {
            processor.sendUiNoteOff (heldComputerNotes[i]);
            heldComputerNotes[i] = -1;
            used = true;
        }
    }
    return used;
}

void KeyboardPanel::releaseAllComputerNotes()
{
    for (auto& n : heldComputerNotes)
    {
        if (n >= 0)
            processor.sendUiNoteOff (n);
        n = -1;
    }
}

void KeyboardPanel::paint (juce::Graphics& g)
{
    MJLookAndFeel::drawPanel (g, getLocalBounds().toFloat());

    // Fondo hundido para el indicador de rango (C3 – C7).
    const auto rangeBox = rangeLabel.getBounds().toFloat().reduced (2.0f, 1.0f);
    g.setColour (colour::inset);
    g.fillRoundedRectangle (rangeBox, size::smallRadius);
    g.setColour (colour::panelOutline.withAlpha (0.7f));
    g.drawRoundedRectangle (rangeBox, size::smallRadius, 1.0f);

    auto top = getLocalBounds().reduced (12, 8).removeFromTop (24);
    auto indicator = top.removeFromRight (380);
    const auto textCol = focusShown ? colour::text : colour::textDim;
    const auto msg = focusShown ? juce::String::fromUTF8 (text::computerKeyboardActive)
                                : juce::String::fromUTF8 (text::computerKeyboardInactive);

    g.setFont (MJLookAndFeel::font (font::small + 0.5f));
    const int textW = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), msg);
    auto textArea = indicator.removeFromRight (textW + 2);
    const auto ledBounds = indicator.removeFromRight (16).toFloat().withSizeKeepingCentre (8.0f, 8.0f);
    if (focusShown)
    {
        g.setColour (colour::good.withAlpha (0.35f));
        g.fillEllipse (ledBounds.expanded (2.5f));
    }
    g.setColour (focusShown ? colour::good : colour::knobTrack);
    g.fillEllipse (ledBounds);
    g.setColour (textCol);
    g.drawText (msg, textArea, juce::Justification::centredRight, false);
}

void KeyboardPanel::resized()
{
    auto area = getLocalBounds().reduced (12, 8);
    auto top = area.removeFromTop (24);
    downButton.setBounds (top.removeFromLeft (44));
    rangeLabel.setBounds (top.removeFromLeft (78));
    upButton.setBounds (top.removeFromLeft (44));
    area.removeFromTop (6);
    keyboard.setBounds (area);
}

} // namespace mj
