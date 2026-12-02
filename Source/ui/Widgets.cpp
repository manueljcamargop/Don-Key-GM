#include "Widgets.h"
#include "MJLookAndFeel.h"
#include "Theme.h"

namespace mj
{

using namespace theme;

// ============================================================================
void DetentSlider::setDetents (std::vector<double> values, double snapDistance)
{
    detents = std::move (values);
    snapRange = snapDistance;

    juce::Array<juce::var> vars;
    for (auto d : detents)
        vars.add (d);
    getProperties().set (MJLookAndFeel::detentsProperty, vars);
}

double DetentSlider::snapValue (double attempted, DragMode mode)
{
    if (mode != notDragging)
        for (auto d : detents)
            if (std::abs (attempted - d) <= snapRange)
                return d;
    return attempted;
}

// ============================================================================
Knob::Knob (Apvts& apvts, const juce::String& paramId, const juce::String& label, bool bipolar)
    : attachment (apvts, paramId, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    slider.setMouseDragSensitivity (220);
    slider.setWantsKeyboardFocus (false);
    slider.getProperties().set (MJLookAndFeel::bipolarProperty, bipolar);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.onValueChange = [this] { updateValueText(); };
    addAndMakeVisible (slider);

    if (auto* param = apvts.getParameter (paramId))
    {
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        slider.setTooltip (param->getName (64));
    }

    nameLabel.setText (label, juce::dontSendNotification);
    nameLabel.setFont (MJLookAndFeel::font (font::label, true));
    nameLabel.setJustificationType (juce::Justification::centred);
    nameLabel.setMinimumHorizontalScale (0.75f);
    nameLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (nameLabel);

    valueLabel.setFont (MJLookAndFeel::font (font::value));
    valueLabel.setColour (juce::Label::textColourId, colour::textDim);
    valueLabel.setJustificationType (juce::Justification::centred);
    valueLabel.setMinimumHorizontalScale (0.8f);
    valueLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (valueLabel);

    updateValueText();
}

void Knob::updateValueText()
{
    valueLabel.setText (slider.getTextFromValue (slider.getValue()), juce::dontSendNotification);
}

void Knob::resized()
{
    auto area = getLocalBounds();
    const int knobSize = juce::jmin (area.getWidth(), area.getHeight() - size::labelHeight - size::valueHeight);
    slider.setBounds (area.removeFromTop (knobSize).withSizeKeepingCentre (knobSize + 6, knobSize));
    area.removeFromTop (1);
    nameLabel.setBounds (area.removeFromTop (size::labelHeight).expanded (6, 0));
    valueLabel.setBounds (area.removeFromTop (size::valueHeight).expanded (6, 0));
}

// ============================================================================
ToggleSwitch::ToggleSwitch (Apvts& apvts, const juce::String& paramId)
    : juce::Button (paramId), attachment (apvts, paramId, *this)
{
    setClickingTogglesState (true);
    setWantsKeyboardFocus (false);
    if (auto* p = apvts.getParameter (paramId))
        setTooltip (p->getName (64));
}

void ToggleSwitch::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    auto r = getLocalBounds().toFloat().withSizeKeepingCentre (30.0f, 17.0f);
    const bool on = getToggleState();
    auto bg = on ? colour::accent : colour::knobTrack;
    if (highlighted) bg = bg.brighter (0.1f);
    g.setColour (bg);
    g.fillRoundedRectangle (r, r.getHeight() / 2.0f);

    const float d = r.getHeight() - 4.0f;
    const float x = on ? r.getRight() - d - 2.0f : r.getX() + 2.0f;
    g.setColour (on ? juce::Colours::white : colour::textDim);
    g.fillEllipse (x, r.getY() + 2.0f, d, d);
}

// ============================================================================
PillToggle::PillToggle (Apvts& apvts, const juce::String& paramId, const juce::String& text)
    : juce::Button (text), attachment (apvts, paramId, *this)
{
    setClickingTogglesState (true);
    setWantsKeyboardFocus (false);
}

void PillToggle::paintButton (juce::Graphics& g, bool highlighted, bool)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();

    g.setColour (on ? colour::accentDark : (highlighted ? colour::controlHover : colour::control));
    g.fillRoundedRectangle (r, size::smallRadius);
    g.setColour (on ? colour::accent : colour::panelOutline);
    g.drawRoundedRectangle (r, size::smallRadius, 1.0f);

    auto content = r.reduced (8.0f, 0.0f);
    auto dot = content.removeFromLeft (8.0f).withSizeKeepingCentre (6.0f, 6.0f);
    g.setColour (on ? colour::accentBright : colour::textDim);
    g.fillEllipse (dot);

    content.removeFromLeft (5.0f);
    g.setColour (on ? colour::text : colour::textDim);
    g.setFont (MJLookAndFeel::font (font::button, true));
    g.drawText (getButtonText(), content, juce::Justification::centredLeft, false);
}

// ============================================================================
FlatButton::FlatButton (const juce::String& text, Style s) : juce::Button (text), style (s)
{
    setWantsKeyboardFocus (false);
}

void FlatButton::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();

    juce::Colour bg = colour::control, outline = colour::panelOutline, fg = colour::text;

    if (style == Style::accent && on)
    {
        bg = colour::accentDark; outline = colour::accentDark; fg = colour::textStrong;
    }
    else if (style == Style::record)
    {
        bg = on ? colour::recordDark : colour::control;
        outline = on ? colour::record : colour::panelOutline;
        fg = on ? juce::Colour (0xffffb4b4) : colour::text;
    }

    if (highlighted) bg = bg.brighter (0.08f);
    if (down)        bg = bg.brighter (0.15f);
    if (! isEnabled()) fg = colour::textDim.withAlpha (0.5f);

    g.setColour (bg);
    g.fillRoundedRectangle (r, size::smallRadius + 1.0f);
    g.setColour (outline);
    g.drawRoundedRectangle (r, size::smallRadius + 1.0f, 1.0f);

    if (drawIcon)
    {
        drawIcon (g, r.reduced (r.getHeight() * 0.28f), fg);
        return;
    }

    auto content = r;
    if (style == Style::record)
    {
        // Punto rojo delante del texto.
        const auto textW = juce::GlyphArrangement::getStringWidth (MJLookAndFeel::font (font::button, true), getButtonText());
        const float total = 8.0f + 6.0f + textW;
        auto row = content.withSizeKeepingCentre (total, content.getHeight());
        g.setColour (colour::record);
        g.fillEllipse (row.removeFromLeft (8.0f).withSizeKeepingCentre (8.0f, 8.0f));
        row.removeFromLeft (6.0f);
        content = row;
    }

    g.setColour (fg);
    g.setFont (MJLookAndFeel::font (font::button, true));
    g.drawText (getButtonText(), content, juce::Justification::centred, false);
}

// ============================================================================
void drawWaveIcon (juce::Graphics& g, WaveIcon icon, juce::Rectangle<float> a, float thickness)
{
    juce::Path p;
    const float l = a.getX(), r = a.getRight(), t = a.getY(), b = a.getBottom(), m = a.getCentreY();
    const float w = a.getWidth();

    switch (icon)
    {
        case WaveIcon::sine:
            p.startNewSubPath (l, m);
            for (int i = 1; i <= 24; ++i)
            {
                const float u = (float) i / 24.0f;
                p.lineTo (l + u * w, m - std::sin (u * juce::MathConstants<float>::twoPi) * (b - t) * 0.5f);
            }
            break;
        case WaveIcon::triangle:
            p.startNewSubPath (l, b);
            p.lineTo (l + w * 0.5f, t);
            p.lineTo (r, b);
            break;
        case WaveIcon::square:
            p.startNewSubPath (l, b);
            p.lineTo (l, t);
            p.lineTo (l + w * 0.5f, t);
            p.lineTo (l + w * 0.5f, b);
            p.lineTo (r, b);
            p.lineTo (r, t);
            break;
        case WaveIcon::saw:
            p.startNewSubPath (l, b);
            p.lineTo (l + w * 0.5f, t);
            p.lineTo (l + w * 0.5f, b);
            p.lineTo (r, t);
            break;
        case WaveIcon::none:
            return;
    }
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

// ============================================================================
SegmentedControl::SegmentedControl (Apvts& apvts, const juce::String& paramId, juce::StringArray l,
                                    Style s, std::vector<WaveIcon> i)
    : labels (std::move (l)), icons (std::move (i)), style (s),
      attachment (*apvts.getParameter (paramId),
                  [this] (float v) { selected = juce::roundToInt (v); repaint(); },
                  apvts.undoManager)
{
    attachment.sendInitialUpdate();
}

juce::Rectangle<float> SegmentedControl::segmentBounds (int index) const
{
    const int n = labels.size();
    auto area = getLocalBounds().toFloat();

    if (style == Style::cards)
    {
        const float gapW = 4.0f;
        const float w = (area.getWidth() - gapW * (float) (n - 1)) / (float) n;
        return { area.getX() + (float) index * (w + gapW), area.getY(), w, area.getHeight() };
    }

    area = area.reduced (2.0f);
    const float w = area.getWidth() / (float) n;
    return { area.getX() + (float) index * w, area.getY(), w, area.getHeight() };
}

int SegmentedControl::segmentAt (juce::Point<float> p) const
{
    for (int i = 0; i < labels.size(); ++i)
        if (segmentBounds (i).contains (p))
            return i;
    return -1;
}

void SegmentedControl::paint (juce::Graphics& g)
{
    if (style == Style::inlineSegments)
    {
        g.setColour (colour::inset);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), size::smallRadius);
    }

    for (int i = 0; i < labels.size(); ++i)
    {
        auto r = segmentBounds (i);
        const bool sel = i == selected, hov = i == hovered;

        if (style == Style::cards)
        {
            g.setColour (sel ? colour::accentDark : (hov ? colour::controlHover : colour::control));
            g.fillRoundedRectangle (r, size::smallRadius);
            if (sel)
            {
                g.setColour (colour::accent);
                g.drawRoundedRectangle (r.reduced (0.5f), size::smallRadius, 1.2f);
            }

            auto content = r.reduced (4.0f, 4.0f);
            const auto iconArea = content.removeFromTop (content.getHeight() * 0.5f);
            if (i < (int) icons.size())
            {
                g.setColour (sel ? colour::textStrong : colour::textDim);
                drawWaveIcon (g, icons[(size_t) i], iconArea.withSizeKeepingCentre (18.0f, iconArea.getHeight() * 0.62f), 1.6f);
            }
            g.setColour (sel ? colour::textStrong : colour::textDim);
            g.setFont (MJLookAndFeel::font (font::segment, sel));
            g.drawFittedText (labels[i], content.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
        else
        {
            if (sel)
            {
                g.setColour (colour::accentDark);
                g.fillRoundedRectangle (r, size::smallRadius - 1.0f);
            }
            else if (hov)
            {
                g.setColour (colour::controlHover);
                g.fillRoundedRectangle (r, size::smallRadius - 1.0f);
            }
            g.setColour (sel ? colour::textStrong : colour::textDim);
            g.setFont (MJLookAndFeel::font (font::segment, sel));
            g.drawFittedText (labels[i], r.toNearestInt(), juce::Justification::centred, 1, 0.7f);
        }
    }
}

void SegmentedControl::mouseDown (const juce::MouseEvent& e)
{
    const int i = segmentAt (e.position);
    if (i >= 0 && i != selected)
        attachment.setValueAsCompleteGesture ((float) i);
}

void SegmentedControl::mouseMove (const juce::MouseEvent& e)
{
    const int i = segmentAt (e.position);
    if (i != hovered) { hovered = i; repaint(); }
}

void SegmentedControl::mouseExit (const juce::MouseEvent&)
{
    hovered = -1;
    repaint();
}

// ============================================================================
Section::Section (const juce::String& t) : title (t)
{
    setWantsKeyboardFocus (false);
}

int Section::getTitleWidth() const
{
    auto f = MJLookAndFeel::font (font::sectionTitle, true).withExtraKerningFactor (font::sectionKerning);
    return juce::GlyphArrangement::getStringWidthInt (f, title.toUpperCase());
}

void Section::paint (juce::Graphics& g)
{
    MJLookAndFeel::drawPanel (g, getLocalBounds().toFloat());
    MJLookAndFeel::drawSectionTitle (g, title, getLocalBounds().reduced (14, 0).removeFromTop (size::sectionHeader + 2));
}

juce::Rectangle<int> Section::getContentArea() const
{
    return getLocalBounds().reduced (12, 8).withTrimmedTop (size::sectionHeader - 4);
}

juce::Rectangle<int> Section::getHeaderArea() const
{
    return getLocalBounds().reduced (12, 0).removeFromTop (size::sectionHeader + 2).withTrimmedLeft (getTitleWidth() + 10);
}

// ============================================================================
Caption::Caption (const juce::String& text, juce::Justification just)
{
    setText (text, juce::dontSendNotification);
    setFont (MJLookAndFeel::font (font::small));
    setColour (juce::Label::textColourId, colour::textDim);
    setJustificationType (just);
    setInterceptsMouseClicks (false, false);
    setBorderSize ({});
}

} // namespace mj
