#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include "Widgets.h"

namespace mj
{

class DonKeyGMProcessor;

/** Teclado de piano: clic para tocar (más abajo en la tecla = más fuerte),
    ilumina las notas activas (MIDI del host, teclado externo, ratón o computador)
    y muestra las letras del teclado del computador cuando éste está activo. */
class PianoKeyboard : public juce::Component, private juce::Timer
{
public:
    explicit PianoKeyboard (DonKeyGMProcessor&);
    ~PianoKeyboard() override;

    void setRange (int firstNote, int numOctaves);
    int  getFirstNote() const noexcept { return firstNote; }
    int  getLastNote() const noexcept  { return firstNote + numOctaves * 12; }

    /** Etiquetas de las teclas del computador: nota MIDI → letra. */
    void setComputerKeyLabels (std::array<juce::String, 128> labels, bool show);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    /** Suelta la nota del ratón (al cerrar la interfaz, por ejemplo). */
    void releaseMouseNote();

    static juce::String noteName (int note);   // C4 = 60

private:
    void timerCallback() override;
    int  noteAt (juce::Point<float>, float& velocity) const;
    juce::Rectangle<float> keyBounds (int note) const;
    static bool isBlack (int note) noexcept;
    int numWhiteKeys() const noexcept;

    DonKeyGMProcessor& processor;
    int firstNote = 48, numOctaves = 4;
    int mouseNote = -1;
    std::array<bool, 128> lit {};
    std::array<juce::String, 128> keyLabels;
    bool showKeyLabels = false;
};

/** Panel del teclado: rango de octavas (Z / X), indicador de foco y teclado del computador. */
class KeyboardPanel : public juce::Component, private juce::Timer
{
public:
    KeyboardPanel (DonKeyGMProcessor&, std::function<bool()> hasKeyboardFocus);
    ~KeyboardPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Llamadas desde el editor (que es quien tiene el foco del teclado). */
    bool handleKeyPressed (const juce::KeyPress&);
    bool handleKeyStateChanged();
    void releaseAllComputerNotes();

private:
    void timerCallback() override;
    void shiftOctave (int delta);
    void updateLabels();
    int  computerBaseNote() const noexcept { return keyboard.getFirstNote() + 12; }

    DonKeyGMProcessor& processor;
    std::function<bool()> hasFocus;

    PianoKeyboard keyboard;
    FlatButton downButton { juce::String::fromUTF8 ("\xe2\x80\xb9 Z") }, upButton { juce::String::fromUTF8 ("X \xe2\x80\xba") };
    juce::Label rangeLabel;
    bool focusShown = false;

    struct ComputerKey { int keyCode; int semitone; };
    static const std::array<ComputerKey, 16> computerKeys;
    std::array<int, 16> heldComputerNotes;   // nota que disparó cada tecla, o -1
};

} // namespace mj
