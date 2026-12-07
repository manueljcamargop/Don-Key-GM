#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mj
{

/** Capa de estilo hardware Don-Key: perillas metálicas mecanizadas,
    paneles biselados, controles oscuros y acentos ámbar/dorado. */
class MJLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MJLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;

    /** Propiedad de un Slider con sus posiciones de referencia (Array de var). */
    static inline const juce::Identifier detentsProperty { "detents" };
    /** Propiedad de un Slider bipolar: el arco se dibuja desde el centro. */
    static inline const juce::Identifier bipolarProperty { "bipolar" };

    /** Fondo de un panel de sección con bisel metálico oscuro. */
    static void drawPanel (juce::Graphics&, juce::Rectangle<float> area);

    /** Panel tipo rack con cabecera metálica oscura y título centrado/izquierda. */
    static void drawRackPanel (juce::Graphics&, juce::Rectangle<float> area, const juce::String& title);

    /** Título de sección en mayúsculas con espaciado. */
    static void drawSectionTitle (juce::Graphics&, const juce::String& title, juce::Rectangle<int> area);

    /** Laterales de madera cálida de estudio (como en Don-Key Drums / Bass). */
    static void drawWoodCheek (juce::Graphics&, juce::Rectangle<float> area, bool leftSide);

    /** Tornillo metálico avellanado para el chasis y pantallas. */
    static void drawScrew (juce::Graphics&, float cx, float cy, float radius);

    static juce::Font font (float height, bool bold = false);
};

} // namespace mj
