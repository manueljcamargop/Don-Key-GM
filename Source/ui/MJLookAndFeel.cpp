#include "MJLookAndFeel.h"
#include "Theme.h"

namespace mj
{

MJLookAndFeel::MJLookAndFeel()
{
    using namespace theme::colour;

    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::Label::textColourId, text);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, knobTrack);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::headerTextColourId, textDim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentDark);
    setColour (juce::PopupMenu::highlightedTextColourId, textStrong);
    setColour (juce::TextEditor::backgroundColourId, inset);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, panelOutline);
    setColour (juce::TextEditor::focusedOutlineColourId, accentDark);
    setColour (juce::TextButton::buttonColourId, control);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::ComboBox::backgroundColourId, control);
    setColour (juce::ComboBox::outlineColourId, panelOutline);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, textDim);
    setColour (juce::AlertWindow::backgroundColourId, panel);
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::AlertWindow::outlineColourId, panelOutline);
    setColour (juce::TooltipWindow::backgroundColourId, control);
    setColour (juce::TooltipWindow::textColourId, text);
}

juce::Font MJLookAndFeel::font (float height, bool bold)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

void MJLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float startAngle, float endAngle,
                                      juce::Slider& slider)
{
    using namespace theme::colour;

    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (2.0f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const auto lineW  = juce::jmax (2.5f, radius * 0.17f);
    const auto arcR   = radius - lineW * 0.5f;
    const auto angle  = startAngle + sliderPos * (endAngle - startAngle);
    const bool enabled = slider.isEnabled();

    const juce::PathStrokeType stroke (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (knobTrack);
    g.strokePath (track, stroke);

    // Arco de valor (desde el centro si el parámetro es bipolar).
    const bool bipolar = slider.getProperties()[bipolarProperty];
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (enabled ? accent : textDim);
        g.strokePath (value, stroke);
    }

    // Marcas de las posiciones de referencia (p. ej. ancho de pulso).
    if (auto* detents = slider.getProperties()[detentsProperty].getArray())
    {
        g.setColour (detent);
        for (const auto& d : *detents)
        {
            const auto prop = (float) slider.valueToProportionOfLength ((double) d);
            const auto a = startAngle + prop * (endAngle - startAngle);
            g.fillEllipse (juce::Rectangle<float> (2.6f, 2.6f)
                               .withCentre (centre.getPointOnCircumference (radius + 2.2f, a)));
        }
    }

    // Cuerpo gris con degradado y borde fino (igual que las perillas de Don-Key Auto Limiter).
    const auto bodyR = arcR - lineW * 1.1f;
    const auto body = juce::Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff404040), centre.x, body.getY(),
                                             juce::Colour (0xff2c2c2c), centre.x, body.getBottom(), false));
    g.fillEllipse (body);
    g.setColour (juce::Colour (0xff4a4a4a));
    g.drawEllipse (body, 1.0f);

    const auto tip  = centre.getPointOnCircumference (bodyR * 0.82f, angle);
    const auto base = centre.getPointOnCircumference (bodyR * 0.25f, angle);
    g.setColour (enabled ? textStrong : textDim);
    g.drawLine ({ base, tip }, juce::jmax (2.0f, lineW * 0.55f));
}

void MJLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (theme::colour::panel);
    g.setColour (theme::colour::panelOutline);
    g.drawRect (0, 0, width, height);
}

void MJLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                  int, int, int, int, juce::ComboBox& box)
{
    using namespace theme::colour;
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    const bool open = box.isPopupActive();
    g.setColour (box.isMouseOver (true) || open ? controlHover : inset);
    g.fillRoundedRectangle (r, theme::size::smallRadius + 1.0f);
    g.setColour (open ? accentDark : panelOutline);
    g.drawRoundedRectangle (r, theme::size::smallRadius + 1.0f, open ? 1.5f : 1.0f);

    // Flecha hacia abajo.
    const auto a = juce::Rectangle<float> ((float) width - 26.0f, 0.0f, 16.0f, (float) height).withSizeKeepingCentre (9.0f, 5.0f);
    juce::Path p;
    p.startNewSubPath (a.getX(), a.getY());
    p.lineTo (a.getCentreX(), a.getBottom());
    p.lineTo (a.getRight(), a.getY());
    g.setColour (box.isEnabled() ? text : textDim);
    g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font MJLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return font (juce::jmin (15.0f, (float) box.getHeight() * 0.48f), true);
}

void MJLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 40, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setColour (juce::Label::textColourId, theme::colour::textStrong);
}

juce::Font MJLookAndFeel::getPopupMenuFont()
{
    return font (14.0f);
}

void MJLookAndFeel::drawPanel (juce::Graphics& g, juce::Rectangle<float> area)
{
    g.setColour (theme::colour::panel);
    g.fillRoundedRectangle (area, theme::size::cornerRadius);
    g.setColour (theme::colour::panelOutline);
    g.drawRoundedRectangle (area.reduced (0.5f), theme::size::cornerRadius, 1.0f);
}

void MJLookAndFeel::drawSectionTitle (juce::Graphics& g, const juce::String& title, juce::Rectangle<int> area)
{
    auto f = font (theme::font::sectionTitle, true).withExtraKerningFactor (theme::font::sectionKerning);
    g.setFont (f);
    g.setColour (theme::colour::textDim);   // como las secciones del Explorador FX de Logic
    g.drawText (title.toUpperCase(), area, juce::Justification::centredLeft, false);
}

} // namespace mj
