#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mj
{

/** Capa de estilo: toda la apariencia de los controles vive aquí y en Theme.h. */
class MJLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MJLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

    // Menús desplegables (familia y sonido), con el aspecto del navegador de presets del Synth.
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;

    /** Propiedad de un Slider con sus posiciones de referencia (Array de var). */
    static inline const juce::Identifier detentsProperty { "detents" };
    /** Propiedad de un Slider bipolar: el arco se dibuja desde el centro. */
    static inline const juce::Identifier bipolarProperty { "bipolar" };

    /** Fondo de un panel de sección. */
    static void drawPanel (juce::Graphics&, juce::Rectangle<float> area);

    /** Título de sección: mayúsculas, azul, con espaciado. */
    static void drawSectionTitle (juce::Graphics&, const juce::String& title, juce::Rectangle<int> area);

    static juce::Font font (float height, bool bold = false);
};

} // namespace mj
