#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace mj
{

using Apvts = juce::AudioProcessorValueTreeState;

/** Slider con posiciones de referencia ("detents") que atraen el valor
    al arrastrar cerca de ellas. Solo afecta a la interfaz, no a la automatización. */
class DetentSlider : public juce::Slider
{
public:
    void setDetents (std::vector<double> values, double snapDistance);
    double snapValue (double attempted, DragMode mode) override;

private:
    std::vector<double> detents;
    double snapRange = 0.0;
};

/** Perilla: knob, nombre debajo y valor con unidades.
    Doble clic = valor por defecto. */
class Knob : public juce::Component
{
public:
    Knob (Apvts&, const juce::String& paramId, const juce::String& label, bool bipolar = false);

    DetentSlider& getSlider() noexcept { return slider; }
    void resized() override;

private:
    void updateValueText();

    DetentSlider slider;
    juce::Label nameLabel, valueLabel;
    Apvts::SliderAttachment attachment;
};

/** Interruptor tipo "pill" (on/off de secciones y efectos). */
class ToggleSwitch : public juce::Button
{
public:
    ToggleSwitch (Apvts&, const juce::String& paramId);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    Apvts::ButtonAttachment attachment;
};

/** Botón de estado con punto y texto (One Shot, Sync). */
class PillToggle : public juce::Button
{
public:
    PillToggle (Apvts&, const juce::String& paramId, const juce::String& text);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

private:
    Apvts::ButtonAttachment attachment;
};

/** Botón de la barra superior y de los paneles. */
class FlatButton : public juce::Button
{
public:
    enum class Style { normal, accent, record };

    FlatButton (const juce::String& text, Style style = Style::normal);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;

    /** Icono opcional dibujado en lugar del texto. */
    std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)> drawIcon;

private:
    Style style;
};

/** Iconos de formas de onda para los selectores. */
enum class WaveIcon { none, sine, triangle, square, saw };
void drawWaveIcon (juce::Graphics&, WaveIcon, juce::Rectangle<float> area, float thickness);

/** Selector segmentado vinculado a un parámetro de elección. */
class SegmentedControl : public juce::Component
{
public:
    enum class Style { inlineSegments, cards };

    SegmentedControl (Apvts&, const juce::String& paramId, juce::StringArray labels,
                      Style style = Style::inlineSegments, std::vector<WaveIcon> icons = {});

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    int segmentAt (juce::Point<float>) const;
    juce::Rectangle<float> segmentBounds (int index) const;

    juce::StringArray labels;
    std::vector<WaveIcon> icons;
    Style style;
    int selected = 0, hovered = -1;
    juce::ParameterAttachment attachment;
};

/** Panel de sección con título en mayúsculas. */
class Section : public juce::Component
{
public:
    explicit Section (const juce::String& title);

    void paint (juce::Graphics&) override;

    /** Área bajo el encabezado. */
    juce::Rectangle<int> getContentArea() const;
    /** Encabezado a la derecha del título. */
    juce::Rectangle<int> getHeaderArea() const;
    int getTitleWidth() const;

private:
    juce::String title;
};

/** Medidor vertical de picos por LEDs segmentados con retención de pico (como Don-Key Drums). */
class LedMeter : public juce::Component
{
public:
    void push (float linearPeak);
    void paint (juce::Graphics&) override;

private:
    static constexpr float kMinDb = -48.0f, kMaxDb = 6.0f;
    float level = -100.0f, hold = -100.0f;
    int holdFrames = 0;
};

/** Texto pequeño y atenuado (ayudas como "OSC 2 → OSC 1"). */
class Caption : public juce::Label
{
public:
    explicit Caption (const juce::String& text, juce::Justification = juce::Justification::centredLeft);
};

} // namespace mj
