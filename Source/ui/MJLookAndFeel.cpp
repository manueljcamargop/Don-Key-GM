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
    setColour (juce::PopupMenu::textColourId, textStrong);
    setColour (juce::PopupMenu::headerTextColourId, textDim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentDark);
    setColour (juce::PopupMenu::highlightedTextColourId, accentBright);
    setColour (juce::TextEditor::backgroundColourId, inset);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, panelOutline);
    setColour (juce::TextEditor::focusedOutlineColourId, accent);
    setColour (juce::TextButton::buttonColourId, control);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::ComboBox::backgroundColourId, inset);
    setColour (juce::ComboBox::outlineColourId, panelOutline);
    setColour (juce::ComboBox::textColourId, textStrong);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::AlertWindow::backgroundColourId, panel);
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::AlertWindow::outlineColourId, panelOutline);
    setColour (juce::TooltipWindow::backgroundColourId, panelHi);
    setColour (juce::TooltipWindow::textColourId, textStrong);
    setColour (juce::ScrollBar::thumbColourId, accentDark);
    setColour (juce::ScrollBar::trackColourId, inset);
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
    const float R      = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre  = bounds.getCentre();
    const float angle  = startAngle + sliderPos * (endAngle - startAngle);
    const bool enabled = slider.isEnabled();
    const bool bipolar = static_cast<bool> (slider.getProperties()[bipolarProperty]);

    // Puntos de escala alrededor del arco (iluminados según valor activo).
    const int numTicks = R > 20.0f ? 11 : 7;
    const float tickR = R - 1.2f;
    for (int i = 0; i < numTicks; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (numTicks - 1);
        const float a = startAngle + t * (endAngle - startAngle);
        const auto pt = centre.getPointOnCircumference (tickR, a);
        const bool active = enabled && (bipolar
            ? ((sliderPos >= 0.5f && t >= 0.49f && t <= sliderPos + 0.02f)
               || (sliderPos < 0.5f && t <= 0.51f && t >= sliderPos - 0.02f))
            : (t <= sliderPos + 0.02f));
        g.setColour (active ? accentBright.withAlpha (0.9f) : textDim.withAlpha (0.35f));
        g.fillEllipse (pt.x - 1.1f, pt.y - 1.1f, 2.2f, 2.2f);
    }

    // Pista hundida y arco de valor ámbar con brillo suave.
    const float arcW = juce::jmax (2.3f, R * 0.11f);
    const float arcR = R * 0.84f;
    const juce::PathStrokeType stroke (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (knobTrack);
    g.strokePath (track, stroke);

    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.004f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                             juce::jmin (from, angle), juce::jmax (from, angle), true);
        if (enabled)
        {
            g.setColour (accentGlow);
            g.strokePath (value, juce::PathStrokeType (arcW * 2.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (enabled ? accent : textDim);
        g.strokePath (value, stroke);
    }

    // Marcas de detención opcionales.
    if (auto* detents = slider.getProperties()[detentsProperty].getArray())
    {
        g.setColour (detent);
        for (const auto& d : *detents)
        {
            const auto prop = (float) slider.valueToProportionOfLength ((double) d);
            const auto a = startAngle + prop * (endAngle - startAngle);
            g.fillEllipse (juce::Rectangle<float> (2.6f, 2.6f)
                               .withCentre (centre.getPointOnCircumference (R + 1.0f, a)));
        }
    }

    // Sombra bajo la perilla.
    const float knobR = juce::jmax (7.0f, arcR - arcW * 1.45f);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.fillEllipse (centre.x - knobR + 0.5f, centre.y - knobR + 2.0f, knobR * 2.0f, knobR * 2.0f);

    // Bisel exterior metálico mecanizado + estriado sutil.
    const auto outerBody = juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff565a64), centre.x - knobR * 0.45f, centre.y - knobR * 0.65f,
                                             juce::Colour (0xff15171c), centre.x + knobR * 0.55f, centre.y + knobR * 0.85f, true));
    g.fillEllipse (outerBody);

    g.setColour (juce::Colours::white.withAlpha (0.09f));
    const int knurls = 24;
    for (int i = 0; i < knurls; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / (float) knurls;
        g.drawLine (juce::Line<float> (centre.getPointOnCircumference (knobR * 0.84f, a),
                                       centre.getPointOnCircumference (knobR * 0.97f, a)), 0.75f);
    }

    // Tapa superior cepillada oscura.
    const float capR = knobR * 0.74f;
    const auto capBody = juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3c4049), centre.x, capBody.getY(),
                                             juce::Colour (0xff1d1f24), centre.x, capBody.getBottom(), false));
    g.fillEllipse (capBody);

    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawEllipse (capBody, 0.8f);
    g.setColour (divider.withAlpha (0.9f));
    g.drawEllipse (outerBody, 1.0f);

    // Indicador luminoso marfil / ámbar.
    const auto base = centre.getPointOnCircumference (capR * 0.24f, angle);
    const auto tip  = centre.getPointOnCircumference (knobR * 0.90f, angle);
    g.setColour (juce::Colour (0xff0c0d10));
    g.drawLine ({ base, tip }, juce::jmax (2.4f, R * 0.085f));
    g.setColour (enabled ? accentBright : textDim);
    g.drawLine ({ centre.getPointOnCircumference (capR * 0.28f, angle),
                  centre.getPointOnCircumference (knobR * 0.86f, angle) }, juce::jmax (1.6f, R * 0.06f));
}

void MJLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (theme::colour::panel);
    g.setColour (theme::colour::accentDark);
    g.drawRect (0, 0, width, height, 1);
}

void MJLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                  int, int, int, int, juce::ComboBox& box)
{
    using namespace theme::colour;
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    const bool open = box.isPopupActive();

    g.setColour (divider);
    g.fillRoundedRectangle (r.translated (0.0f, 1.0f), theme::size::smallRadius + 1.0f);

    juce::ColourGradient grad (open ? controlHover : panelHi, 0.0f, r.getY(),
                               inset.interpolatedWith (panel, 0.55f), 0.0f, r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, theme::size::smallRadius + 1.0f);

    g.setColour (open ? accent : (box.isMouseOver (true) ? accent.withAlpha (0.65f) : panelOutline));
    g.drawRoundedRectangle (r, theme::size::smallRadius + 1.0f, open ? 1.3f : 1.0f);

    // Triángulo desplegable ámbar (estilo Don-Key Bass / Drums).
    juce::Path arrow;
    const float ax = (float) width - 16.0f;
    const float ay = (float) height * 0.5f;
    arrow.addTriangle (ax - 4.5f, ay - 2.2f, ax + 4.5f, ay - 2.2f, ax, ay + 3.2f);
    g.setColour (box.isEnabled() ? accent : textDim);
    g.fillPath (arrow);
}

juce::Font MJLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return font (juce::jmin (14.0f, (float) box.getHeight() * 0.46f), true);
}

void MJLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 32, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setColour (juce::Label::textColourId, theme::colour::textStrong);
}

juce::Font MJLookAndFeel::getPopupMenuFont()
{
    return font (13.5f);
}

void MJLookAndFeel::drawPanel (juce::Graphics& g, juce::Rectangle<float> area)
{
    using namespace theme::colour;
    juce::ColourGradient grad (panelHi.interpolatedWith (panel, 0.35f), area.getX(), area.getY(),
                               panel, area.getX(), area.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (area, theme::size::cornerRadius);

    g.setColour (divider.withAlpha (0.85f));
    g.drawRoundedRectangle (area.reduced (0.5f), theme::size::cornerRadius, 1.0f);

    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (area.reduced (1.5f), theme::size::cornerRadius - 1.0f, 1.0f);
}

void MJLookAndFeel::drawRackPanel (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& title)
{
    using namespace theme::colour;
    drawPanel (g, area);

    auto hdr = area.withHeight ((float) theme::size::sectionHeader).reduced (1.0f, 1.0f);
    juce::ColourGradient hdrGrad (headerTop.withAlpha (0.75f), hdr.getX(), hdr.getY(),
                                  panel, hdr.getX(), hdr.getBottom(), false);
    g.setGradientFill (hdrGrad);
    g.fillRoundedRectangle (hdr, theme::size::cornerRadius - 1.0f);

    g.setColour (divider);
    g.drawLine (area.getX() + 1.0f, hdr.getBottom(), area.getRight() - 1.0f, hdr.getBottom(), 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawLine (area.getX() + 1.0f, hdr.getBottom() + 1.0f, area.getRight() - 1.0f, hdr.getBottom() + 1.0f, 1.0f);

    drawSectionTitle (g, title, hdr.toNearestInt().reduced (12, 0));
}

void MJLookAndFeel::drawSectionTitle (juce::Graphics& g, const juce::String& title, juce::Rectangle<int> area)
{
    auto f = font (theme::font::sectionTitle, true).withExtraKerningFactor (theme::font::sectionKerning);
    g.setFont (f);
    g.setColour (theme::colour::accentBright.withAlpha (0.88f));
    g.drawText (title.toUpperCase(), area, juce::Justification::centredLeft, false);
}

void MJLookAndFeel::drawWoodCheek (juce::Graphics& g, juce::Rectangle<float> r, bool leftSide)
{
    using namespace theme::colour;
    juce::ColourGradient wg (woodDark, r.getX(), 0.0f, woodDark, r.getRight(), 0.0f, false);
    wg.addColour (0.35, woodLight);
    wg.addColour (0.65, woodMid);
    g.setGradientFill (wg);
    g.fillRect (r);

    // Vetas orgánicas de madera vertical.
    juce::Random rng ((juce::int64) (leftSide ? 17 : 73));
    for (float y = r.getY(); y < r.getBottom(); y += 3.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.07f + 0.09f * rng.nextFloat()));
        g.drawLine (r.getX(), y, r.getRight(), y + (rng.nextFloat() - 0.5f) * 2.5f, 0.8f);
    }

    // Bisel exterior e interior hacia el chasis metálico.
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawLine (leftSide ? r.getX() + 0.5f : r.getRight() - 0.5f, r.getY(),
                leftSide ? r.getX() + 0.5f : r.getRight() - 0.5f, r.getBottom(), 1.0f);

    const float innerX = leftSide ? r.getRight() - 1.0f : r.getX();
    g.setColour (woodEdge);
    g.fillRect (innerX, r.getY(), 1.5f, r.getHeight());
}

void MJLookAndFeel::drawScrew (juce::Graphics& g, float cx, float cy, float r)
{
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (cx - r * 1.15f, cy - r * 1.15f, r * 2.3f, r * 2.3f);

    juce::ColourGradient grad (juce::Colour (0xff7c818a), cx - r * 0.4f, cy - r * 0.5f,
                               juce::Colour (0xff1d1f24), cx + r * 0.6f, cy + r * 0.6f, true);
    g.setGradientFill (grad);
    g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawEllipse (cx - r + 0.4f, cy - r + 0.4f, (r - 0.4f) * 2.0f, (r - 0.4f) * 2.0f, 0.6f);

    g.setColour (juce::Colour (0xff101114));
    g.drawLine (cx - r * 0.5f, cy - r * 0.25f, cx + r * 0.5f, cy + r * 0.25f, 1.1f);
    g.drawLine (cx - r * 0.25f, cy + r * 0.45f, cx + r * 0.25f, cy - r * 0.45f, 1.0f);
}

} // namespace mj
