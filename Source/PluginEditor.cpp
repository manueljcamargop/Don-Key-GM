#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ui/Strings.h"
#include "ui/Theme.h"
#include "DonKeyGMData.h"

namespace mj
{

using namespace theme;
using text::str;
namespace sz = theme::size;

namespace
{
    const juce::Identifier scaleProperty { "scale" };

    constexpr int mainRowHeight = 258;
    constexpr int numBankTiles  = 8;

    juce::String scaleText (float s) { return juce::String (juce::roundToInt (s * 100.0f)) + " %"; }

    juce::String subtitleText()
    {
        return str (text::byAuthor) + juce::String::fromUTF8 ("  \xc2\xb7  ")
             + text::versionPrefix + DonKeyGMProcessor::getVersionString();
    }

    juce::String dbText (double db)
    {
        if (db <= -47.95)
            return "-inf dB";
        return (db > 0.05 ? "+" : "") + juce::String (db, 1) + " dB";
    }

    void drawChevron (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c, bool right)
    {
        auto r = a.withSizeKeepingCentre (a.getHeight() * 0.45f, a.getHeight());
        juce::Path p;
        if (right) { p.startNewSubPath (r.getX(), r.getY()); p.lineTo (r.getRight(), r.getCentreY()); p.lineTo (r.getX(), r.getBottom()); }
        else       { p.startNewSubPath (r.getRight(), r.getY()); p.lineTo (r.getX(), r.getCentreY()); p.lineTo (r.getRight(), r.getBottom()); }
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    constexpr int iconSize = 42;
    constexpr int iconGap  = 12;

    int titleBlockWidth()
    {
        const int nameW = juce::GlyphArrangement::getStringWidthInt (MJLookAndFeel::font (font::title, true), text::productName);
        const int subW  = juce::GlyphArrangement::getStringWidthInt (MJLookAndFeel::font (font::version), subtitleText());
        return iconSize + iconGap + juce::jmax (nameW, subW) + 12;
    }

    juce::Image brandIcon()
    {
        return juce::ImageCache::getFromMemory (DonKeyGMData::donkeyicon256_png, DonKeyGMData::donkeyicon256_pngSize);
    }
}

// ============================================================================
HeaderBar::HeaderBar (DonKeyGMProcessor& p, std::function<void (float)> onScaleChosen)
    : processor (p), onScale (std::move (onScaleChosen))
{
    aboutButton.setTooltip (str (text::aboutTip));
    aboutButton.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
    {
        auto circle = a.withSizeKeepingCentre (a.getHeight() + 4.0f, a.getHeight() + 4.0f);
        g.setColour (c);
        g.drawEllipse (circle, 1.4f);
        g.setFont (MJLookAndFeel::font (circle.getHeight() * 0.70f, true));
        g.drawText ("i", circle, juce::Justification::centred, false);
    };
    addAndMakeVisible (aboutButton);

    scaleButton.setTooltip (str (text::scaleTip));
    scaleButton.onClick = [this]
    {
        juce::PopupMenu menu;
        for (auto s : DonKeyGMEditor::scales)
            menu.addItem (scaleText (s), true, std::abs (s - currentScale) < 0.01f, [this, s] { if (onScale) onScale (s); });
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&scaleButton));
    };
    addAndMakeVisible (scaleButton);

    auto& apvts = p.getParameters();
    master.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    master.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    master.setWantsKeyboardFocus (false);
    master.setTooltip (str (text::volumeName));
    master.onValueChange = [this] { repaint (getWidth() - 230, 0, 230, getHeight()); };
    masterAttachment = std::make_unique<Apvts::SliderAttachment> (apvts, params::id::volume, master);
    if (auto* param = apvts.getParameter (params::id::volume))
        master.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    addAndMakeVisible (master);

    addAndMakeVisible (meterL);
    addAndMakeVisible (meterR);
    startTimerHz (30);
}

void HeaderBar::setScale (float s)
{
    currentScale = s;
    scaleButton.setButtonText (scaleText (s));
}

void HeaderBar::timerCallback()
{
    meterL.push (processor.takePeakLevel (0));
    meterR.push (processor.takePeakLevel (1));
}

void HeaderBar::paint (juce::Graphics& g)
{
    auto area = getLocalBounds();
    g.setColour (juce::Colours::white);
    g.drawImage (brandIcon(), area.removeFromLeft (iconSize).withSizeKeepingCentre (iconSize, iconSize).toFloat(),
                 juce::RectanglePlacement::centred);
    area.removeFromLeft (iconGap);

    auto block = area.withSizeKeepingCentre (area.getWidth(), 44);
    g.setColour (colour::textStrong);
    g.setFont (MJLookAndFeel::font (font::title, true));
    g.drawText (text::productName, block.removeFromTop (25), juce::Justification::bottomLeft, false);
    g.setColour (colour::textDim);
    g.setFont (MJLookAndFeel::font (font::version));
    g.drawText (subtitleText(), block, juce::Justification::topLeft, false);

    // Etiqueta y lectura dB de Master Level junto a la perilla (estilo Don-Key Drums).
    const int labelX = master.getRight() + 10;
    const int labelW = meterL.getX() - labelX - 10;
    if (labelW > 20)
    {
        g.setColour (colour::textDim);
        g.setFont (MJLookAndFeel::font (10.5f, true).withExtraKerningFactor (0.06f));
        g.drawText (text::masterVolume, labelX, 11, labelW, 14, juce::Justification::centredLeft, false);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawHorizontalLine (28, (float) labelX, (float) (labelX + juce::jmin (labelW, 74)));
        g.setColour (colour::accentBright);
        g.setFont (MJLookAndFeel::font (14.0f, true));
        g.drawText (dbText (master.getValue()), labelX, 31, labelW, 18, juce::Justification::centredLeft, false);
    }

    // Etiqueta PEAK sobre los medidores LED estéreo.
    g.setColour (colour::textDim);
    g.setFont (MJLookAndFeel::font (8.5f, true));
    g.drawText ("PEAK", meterL.getX() - 6, 1, meterR.getRight() - meterL.getX() + 12, 10,
                juce::Justification::centred, false);
}

void HeaderBar::resized()
{
    auto area = getLocalBounds();
    auto left = area.removeFromLeft (titleBlockWidth() + 96);
    left.removeFromLeft (titleBlockWidth());
    scaleButton.setBounds (left.removeFromLeft (56).withSizeKeepingCentre (56, 24));
    left.removeFromLeft (8);
    aboutButton.setBounds (left.removeFromLeft (26).withSizeKeepingCentre (26, 24));

    // Derecha: medidores L/R + Master Knob + lectura dB.
    auto right = area.removeFromRight (198);
    auto meters = right.removeFromRight (28);
    meterR.setBounds (meters.getRight() - 9, 13, 8, getHeight() - 18);
    meterL.setBounds (meters.getRight() - 21, 13, 8, getHeight() - 18);
    right.removeFromRight (88); // espacio para texto MASTER / dB
    master.setBounds (right.removeFromRight (52).withSizeKeepingCentre (50, 50));
}

// ============================================================================
SoundPanel::SoundTile::SoundTile (SoundPanel& o) : owner (o)
{
    setWantsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void SoundPanel::SoundTile::setSoundIndex (int idx)
{
    if (soundIndex != idx)
    {
        soundIndex = idx;
        setVisible (idx >= 0);
        repaint();
    }
}

void SoundPanel::SoundTile::mouseDown (const juce::MouseEvent&)
{
    if (soundIndex >= 0)
        owner.choose (soundIndex);
}

void SoundPanel::SoundTile::paint (juce::Graphics& g)
{
    if (soundIndex < 0)
        return;

    const auto& lib = owner.processor.getLibrary();
    if (! juce::isPositiveAndBelow (soundIndex, (int) lib.getSounds().size()))
        return;
    const auto& s = lib.getSounds()[(size_t) soundIndex];

    const auto& engine = owner.processor.getEngine();
    const bool selected = engine.getRequestedSound() == soundIndex;
    const bool failed   = selected && engine.getFailedSound() == soundIndex;

    auto r = getLocalBounds().toFloat().reduced (0.5f);

    g.setColour (colour::divider);
    g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 5.0f);

    juce::Colour topCol = hovered ? colour::controlHover : colour::panelHi;
    juce::Colour botCol = hovered ? colour::panelHi : colour::panel;
    if (selected)
    {
        topCol = failed ? colour::recordDark : colour::accentDark.interpolatedWith (colour::panelHi, 0.38f);
        botCol = failed ? colour::inset      : colour::accentDark.interpolatedWith (colour::inset, 0.55f);
    }

    juce::ColourGradient grad (topCol, r.getX(), r.getY(), botCol, r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 5.0f);

    if (selected)
    {
        g.setColour ((failed ? colour::record : colour::accentGlow));
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 2.2f);
    }
    g.setColour (selected ? (failed ? colour::record : colour::accent)
                          : (hovered ? colour::panelOutline.brighter (0.2f) : juce::Colours::white.withAlpha (0.07f)));
    g.drawRoundedRectangle (r, 5.0f, selected ? 1.4f : 1.0f);

    auto inner = r.reduced (8.0f, 5.0f);
    auto top = inner.removeFromTop (14.0f);

    // Número de programa GM o kit.
    const juce::String progLabel = s.bank == 128
        ? ("KIT " + juce::String (s.program + 1).paddedLeft ('0', 2))
        : juce::String (s.program + 1).paddedLeft ('0', 3);
    g.setFont (MJLookAndFeel::font (10.0f, true));
    g.setColour (selected ? (failed ? colour::record : colour::accentBright) : colour::textDim);
    g.drawText (progLabel, top, juce::Justification::centredLeft, false);

    // LED de estado en la esquina superior derecha del pad seleccionado.
    if (selected)
    {
        const bool loadingNow = ! failed && engine.getLoadedSound() != soundIndex;
        const auto dotCol = failed ? colour::record : (loadingNow ? colour::warn : colour::accentBright);
        g.setColour (dotCol);
        g.fillEllipse (top.getRight() - 6.0f, top.getCentreY() - 3.0f, 6.0f, 6.0f);
    }

    g.setColour (selected ? colour::textStrong : colour::text);
    g.setFont (MJLookAndFeel::font (12.0f, selected));
    g.drawFittedText (s.name, inner.toNearestInt(), juce::Justification::centredLeft, 2, 0.80f);
}

// ============================================================================
SoundPanel::SoundPanel (DonKeyGMProcessor& p)
    : Section (str (text::soundSection)), processor (p)
{
    const auto& lib = processor.getLibrary();
    for (size_t f = 0; f < lib.getFamilies().size(); ++f)
        familyBox.addItem (lib.getFamilies()[f].name, (int) f + 1);

    familyBox.onChange = [this]
    {
        const int f = familyBox.getSelectedId() - 1;
        const auto& fams = processor.getLibrary().getFamilies();
        if (juce::isPositiveAndBelow (f, (int) fams.size()) && ! fams[(size_t) f].sounds.empty())
        {
            const int req = processor.getEngine().getRequestedSound();
            const auto& sounds = processor.getLibrary().getSounds();
            if (! juce::isPositiveAndBelow (req, (int) sounds.size()) || sounds[(size_t) req].family != f)
                choose (fams[(size_t) f].sounds.front());
        }
    };
    soundBox.onChange = [this]
    {
        const int idx = soundBox.getSelectedId() - 1;
        if (idx >= 0 && idx != processor.getEngine().getRequestedSound())
            choose (idx);
    };

    for (auto* box : { &familyBox, &soundBox })
    {
        box->setWantsKeyboardFocus (false);
        box->setScrollWheelEnabled (false);
        addAndMakeVisible (box);
    }
    familyBox.setTooltip (str (text::family));
    soundBox.setTooltip (str (text::sound));

    prevButton.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c) { drawChevron (g, a, c, false); };
    nextButton.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c) { drawChevron (g, a, c, true); };
    prevButton.setTooltip (str (text::prevSoundTip));
    nextButton.setTooltip (str (text::nextSoundTip));
    prevButton.onClick = [this] { step (-1); };
    nextButton.onClick = [this] { step (+1); };

    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    for (int i = 0; i < numBankTiles; ++i)
    {
        tiles.push_back (std::make_unique<SoundTile> (*this));
        addAndMakeVisible (*tiles.back());
    }

    refresh();
    startTimerHz (24);
}

void SoundPanel::choose (int soundIndex)
{
    processor.selectSound (soundIndex);
    refresh();
    for (auto& t : tiles)
        t->repaint();
}

void SoundPanel::step (int delta)
{
    const int n = (int) processor.getLibrary().getSounds().size();
    const int cur = juce::jmax (0, processor.getEngine().getRequestedSound());
    choose ((cur + delta + n) % n);
}

void SoundPanel::fillSounds (int family)
{
    soundBox.clear (juce::dontSendNotification);
    const auto& lib = processor.getLibrary();
    std::vector<int> indices;
    if (juce::isPositiveAndBelow (family, (int) lib.getFamilies().size()))
    {
        indices = lib.getFamilies()[(size_t) family].sounds;
        for (int idx : indices)
        {
            const auto& s = lib.getSounds()[(size_t) idx];
            soundBox.addItem (juce::String (s.program + 1) + "   " + s.name, idx + 1);
        }
    }
    for (int i = 0; i < numBankTiles; ++i)
        tiles[(size_t) i]->setSoundIndex (i < (int) indices.size() ? indices[(size_t) i] : -1);
    filledFamily = family;
}

void SoundPanel::refresh()
{
    auto& engine = processor.getEngine();
    const int req = engine.getRequestedSound(), act = engine.getLoadedSound(), fail = engine.getFailedSound();
    if (req == shownRequested && act == shownActive && fail == shownFailed)
        return;
    shownRequested = req; shownActive = act; shownFailed = fail;

    const auto& sounds = processor.getLibrary().getSounds();
    if (juce::isPositiveAndBelow (req, (int) sounds.size()))
    {
        const auto& s = sounds[(size_t) req];
        if (filledFamily != s.family)
            fillSounds (s.family);
        familyBox.setSelectedId (s.family + 1, juce::dontSendNotification);
        soundBox.setSelectedId (req + 1, juce::dontSendNotification);
    }
    for (auto& t : tiles)
        t->repaint();
    repaint();
}

void SoundPanel::timerCallback()
{
    refresh();

    processor.readScope (scopeData);
    float peak = 0.0f;
    for (float v : scopeData)
        peak = juce::jmax (peak, std::abs (v));
    const bool activeNow = peak > 0.0015f;
    if (activeNow || hasSignal)
    {
        hasSignal = activeNow;
        repaint (displayArea());
    }
}

juce::Rectangle<int> SoundPanel::displayArea() const
{
    auto area = getContentArea();
    area.removeFromTop (30 + 8);
    return area.removeFromTop (84);
}

void SoundPanel::resized()
{
    auto area = getContentArea();
    auto row = area.removeFromTop (30);

    prevButton.setBounds (row.removeFromLeft (32));
    row.removeFromLeft (6);
    nextButton.setBounds (row.removeFromRight (32));
    row.removeFromRight (6);
    const int familyW = (row.getWidth() - 8) * 38 / 100;
    familyBox.setBounds (row.removeFromLeft (familyW));
    row.removeFromLeft (8);
    soundBox.setBounds (row);

    area.removeFromTop (8);
    area.removeFromTop (84); // pantalla OLED
    area.removeFromTop (8);

    // Banco de 8 pads (4 columnas x 2 filas).
    constexpr int cols = 4, rows = 2, gap = 6;
    const int tileW = (area.getWidth() - (cols - 1) * gap) / cols;
    const int tileH = (area.getHeight() - (rows - 1) * gap) / rows;
    for (int i = 0; i < numBankTiles; ++i)
    {
        const int c = i % cols;
        const int r = i / cols;
        const int w = (c == cols - 1) ? (area.getWidth() - c * (tileW + gap)) : tileW;
        tiles[(size_t) i]->setBounds (area.getX() + c * (tileW + gap), area.getY() + r * (tileH + gap), w, tileH);
    }
}

void SoundPanel::paint (juce::Graphics& g)
{
    Section::paint (g);

    auto& engine = processor.getEngine();
    const auto& lib = processor.getLibrary();
    const int req = engine.getRequestedSound();
    if (! juce::isPositiveAndBelow (req, (int) lib.getSounds().size()))
        return;
    const auto& s = lib.getSounds()[(size_t) req];

    const bool failedNow  = engine.getFailedSound() == req;
    const bool loadingNow = ! failedNow && engine.getLoadedSound() != req;

    // Pill de estado en la cabecera del panel (LISTO / CARGANDO / SIN ARCHIVO).
    {
        auto hdr = getHeaderArea().reduced (0, 5);
        const juce::String badgeText = failedNow ? str (text::statusMissing)
                                                 : (loadingNow ? str (text::statusLoading) : str (text::statusReady));
        const juce::Colour badgeCol = failedNow ? colour::record : (loadingNow ? colour::warn : colour::good);
        g.setFont (MJLookAndFeel::font (9.5f, true));
        const int badgeW = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), badgeText) + 24;
        auto badge = hdr.removeFromRight (badgeW).toFloat();
        g.setColour (colour::inset);
        g.fillRoundedRectangle (badge, badge.getHeight() * 0.5f);
        g.setColour (badgeCol.withAlpha (0.45f));
        g.drawRoundedRectangle (badge, badge.getHeight() * 0.5f, 1.0f);
        g.setColour (badgeCol);
        g.fillEllipse (badge.getX() + 7.0f, badge.getCentreY() - 3.0f, 6.0f, 6.0f);
        g.setColour (colour::text);
        g.drawText (badgeText, badge.withTrimmedLeft (15.0f).toNearestInt(), juce::Justification::centred, false);
    }

    // Pantalla OLED hundida con reflejo sutil de cristal y tornillos en las esquinas.
    const auto area = displayArea().toFloat();
    g.setColour (colour::divider);
    g.fillRoundedRectangle (area, sz::cornerRadius);

    juce::ColourGradient oledGrad (juce::Colour (0xff12141a), area.getX(), area.getY(),
                                   juce::Colour (0xff090a0d), area.getX(), area.getBottom(), false);
    g.setGradientFill (oledGrad);
    g.fillRoundedRectangle (area.reduced (1.5f), sz::cornerRadius - 1.0f);

    g.setColour (failedNow ? colour::record.withAlpha (0.55f) : colour::accent.withAlpha (0.30f));
    g.drawRoundedRectangle (area.reduced (1.0f), sz::cornerRadius - 0.5f, 1.0f);

    // Tornillos sutiles en las esquinas del marco OLED.
    MJLookAndFeel::drawScrew (g, area.getX() + 8.0f,     area.getY() + 8.0f,     2.6f);
    MJLookAndFeel::drawScrew (g, area.getRight() - 8.0f, area.getY() + 8.0f,     2.6f);
    MJLookAndFeel::drawScrew (g, area.getX() + 8.0f,     area.getBottom() - 8.0f, 2.6f);
    MJLookAndFeel::drawScrew (g, area.getRight() - 8.0f, area.getBottom() - 8.0f, 2.6f);

    auto inner = area.toNearestInt().reduced (18, 10);

    // Visor de onda en tiempo real a la derecha de la pantalla OLED.
    auto scopeBox = inner.removeFromRight (168).toFloat().reduced (0.0f, 2.0f);
    inner.removeFromRight (14);

    g.setColour (juce::Colour (0xff07080b));
    g.fillRoundedRectangle (scopeBox, 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (scopeBox, 4.0f, 1.0f);

    const float midY = scopeBox.getCentreY();
    g.setColour (colour::accent.withAlpha (0.14f));
    g.drawHorizontalLine (juce::roundToInt (midY), scopeBox.getX() + 4.0f, scopeBox.getRight() - 4.0f);

    if (hasSignal)
    {
        juce::Path wave;
        const float w = scopeBox.getWidth() - 8.0f;
        const float amp = scopeBox.getHeight() * 0.44f;
        for (int i = 0; i < (int) scopeData.size(); ++i)
        {
            const float x = scopeBox.getX() + 4.0f + w * (float) i / (float) (scopeData.size() - 1);
            const float y = midY - juce::jlimit (-1.0f, 1.0f, scopeData[(size_t) i] * 1.4f) * amp;
            if (i == 0) wave.startNewSubPath (x, y);
            else        wave.lineTo (x, y);
        }
        g.setColour (colour::accentGlow);
        g.strokePath (wave, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colour::accentBright);
        g.strokePath (wave, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    else
    {
        g.setColour (colour::accent.withAlpha (0.45f));
        g.drawHorizontalLine (juce::roundToInt (midY), scopeBox.getX() + 6.0f, scopeBox.getRight() - 6.0f);
    }

    // Etiqueta discreta dentro del osciloscopio.
    g.setColour (colour::textDim.withAlpha (0.75f));
    g.setFont (MJLookAndFeel::font (8.5f, true));
    g.drawText (s.bank == 128 ? "GM DRUM KIT" : "GM WAVEFORM",
                scopeBox.reduced (6.0f, 3.0f).removeFromTop (11.0f).toNearestInt(),
                juce::Justification::centredLeft, false);

    // Número de programa grande a la izquierda del texto principal.
    auto numBox = inner.removeFromLeft (68).toFloat().reduced (0.0f, 4.0f);
    inner.removeFromLeft (12);
    g.setColour (colour::accent.withAlpha (0.10f));
    g.fillRoundedRectangle (numBox, 4.0f);
    g.setColour (colour::accent.withAlpha (0.35f));
    g.drawRoundedRectangle (numBox, 4.0f, 1.0f);

    const juce::String numText = s.bank == 128
        ? ("K" + juce::String (s.program + 1).paddedLeft ('0', 2))
        : juce::String (s.program + 1).paddedLeft ('0', 3);
    g.setColour (failedNow ? colour::record : colour::accentBright);
    g.setFont (MJLookAndFeel::font (23.0f, true));
    g.drawText (numText, numBox.toNearestInt(), juce::Justification::centred, false);

    // Nombre del sonido y metadatos GM.
    g.setColour (colour::textStrong);
    g.setFont (MJLookAndFeel::font (23.0f, true));
    g.drawText (s.name, inner.removeFromTop (inner.getHeight() / 2 + 6), juce::Justification::bottomLeft, true);

    juce::String info = lib.getFamilies()[(size_t) s.family].name + juce::String::fromUTF8 ("  \xc2\xb7  ");
    if (s.bank == 128)
        info << str (text::drumKitInfo) << (s.program + 1) << ")";
    else
        info << text::programPrefix << (s.program + 1);

    if (failedNow)
        info = str (text::missingFile);
    else if (loadingNow)
        info << juce::String::fromUTF8 ("  \xc2\xb7  ") << str (text::loading);
    else
        info << juce::String::fromUTF8 ("  \xc2\xb7  ") << str (text::programChangeHint);

    g.setColour (failedNow ? colour::record : colour::textDim);
    g.setFont (MJLookAndFeel::font (12.0f));
    g.drawText (info, inner.withTrimmedTop (3), juce::Justification::topLeft, true);
}

// ============================================================================
SettingsPanel::SettingsPanel (Apvts& apvts)
    : Section (str (text::settingsSection)),
      reverb (apvts, params::id::reverb, str (text::reverb)),
      transpose (apvts, params::id::transpose, str (text::transpose), true)
{
    addAndMakeVisible (reverb);
    addAndMakeVisible (transpose);
}

void SettingsPanel::resized()
{
    auto area = getContentArea().reduced (6, 4);
    const int rowH = area.getHeight() / 2;
    for (auto* k : { &reverb, &transpose })
        k->setBounds (area.removeFromTop (rowH).withSizeKeepingCentre (juce::jmin (area.getWidth(), 132),
                                                                       juce::jmin (rowH - 4, 102)));
}

// ============================================================================
MainView::MainView (DonKeyGMProcessor& p, std::function<void (float)> onScaleChosen, std::function<bool()> hasFocus)
    : header (p, std::move (onScaleChosen)),
      sound (p),
      settings (p.getParameters()),
      keyboard (p, std::move (hasFocus)),
      processor (p)
{
    addAndMakeVisible (header);
    addAndMakeVisible (sound);
    addAndMakeVisible (settings);
    addAndMakeVisible (keyboard);
    addChildComponent (about);
    header.aboutButton.onClick = [this] { about.setVisible (true); about.toFront (false); };

    lastMidiCount = processor.getMidiActivityCount();
    startTimerHz (20);
}

int MainView::preferredHeight()
{
    return sz::headerHeight + sz::margin + mainRowHeight + sz::gap + sz::keyboardHeight + sz::margin + sz::footerHeight;
}

void MainView::timerCallback()
{
    const auto mc = processor.getMidiActivityCount();
    bool needFooterRepaint = false;

    if (mc != lastMidiCount)
    {
        lastMidiCount = mc;
        midiLedFrames = 6;
        needFooterRepaint = true;
    }
    else if (midiLedFrames > 0)
    {
        --midiLedFrames;
        needFooterRepaint = true;
    }

    const int req = processor.getEngine().getRequestedSound();
    if (req != lastSoundShown)
    {
        lastSoundShown = req;
        needFooterRepaint = true;
    }

    if (needFooterRepaint)
        repaint (sz::woodCheek, getHeight() - sz::footerHeight, getWidth() - sz::woodCheek * 2, sz::footerHeight);
}

void MainView::paintFooter (juce::Graphics& g, juce::Rectangle<int> area) const
{
    g.setColour (juce::Colour (0xff0d0e11));
    g.fillRect (area);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawHorizontalLine (area.getY(), (float) area.getX(), (float) area.getRight());

    auto r = area.reduced (16, 0);
    g.setFont (MJLookAndFeel::font (10.5f, false));
    g.setColour (colour::textDim);

    const auto& lib = processor.getLibrary();
    const int req = processor.getEngine().getRequestedSound();
    juce::String bankText = "BANCO: --";
    if (juce::isPositiveAndBelow (req, (int) lib.getSounds().size()))
    {
        const auto& s = lib.getSounds()[(size_t) req];
        bankText = (s.bank == 128 ? "BANCO: DRUMS 128" : "BANCO: GM 000")
                 + juce::String ("   |   PROG: ") + juce::String (s.program + 1).paddedLeft ('0', 3);
    }

    const double srKhz = processor.getCurrentSampleRate() * 0.001;
    const juce::String leftInfo = bankText + "   |   SR: " + juce::String (srKhz, 1) + " kHz";
    g.drawText (leftInfo, r.removeFromLeft (420), juce::Justification::centredLeft, false);

    // Indicador MIDI: ALL con LED verde.
    auto midiCell = r.removeFromLeft (140);
    g.drawText ("MIDI: ALL", midiCell.withTrimmedLeft (16), juce::Justification::centredLeft, false);
    const auto led = juce::Rectangle<float> ((float) midiCell.getX() + 4.0f, (float) midiCell.getCentreY() - 3.5f, 7.0f, 7.0f);
    if (midiLedFrames > 0)
    {
        g.setColour (colour::good.withAlpha (0.35f));
        g.fillEllipse (led.expanded (2.5f));
        g.setColour (colour::good);
    }
    else
    {
        g.setColour (colour::good.withAlpha (0.18f));
    }
    g.fillEllipse (led);

    g.setColour (colour::textDim.withAlpha (0.85f));
    g.drawText ("AGPLv3  |  Don-Key", r, juce::Justification::centredRight, false);
}

void MainView::paint (juce::Graphics& g)
{
    g.fillAll (colour::background);

    // Laterales de madera cálida (como Don-Key Drums / Bass).
    MJLookAndFeel::drawWoodCheek (g, { 0.0f, 0.0f, (float) sz::woodCheek, (float) getHeight() }, true);
    MJLookAndFeel::drawWoodCheek (g, { (float) (getWidth() - sz::woodCheek), 0.0f, (float) sz::woodCheek, (float) getHeight() }, false);

    // Barra superior metálica con degradado y borde biselado.
    const juce::Rectangle<float> top ((float) sz::woodCheek, 0.0f, (float) (getWidth() - sz::woodCheek * 2), (float) sz::headerHeight);
    juce::ColourGradient topGrad (colour::headerTop, top.getX(), 0.0f, colour::headerBot, top.getX(), top.getBottom(), false);
    g.setGradientFill (topGrad);
    g.fillRect (top);
    g.setColour (colour::divider);
    g.drawHorizontalLine (sz::headerHeight - 1, top.getX(), top.getRight());
    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawHorizontalLine (sz::headerHeight, top.getX(), top.getRight());

    // Barra inferior de estado.
    paintFooter (g, { sz::woodCheek, getHeight() - sz::footerHeight, getWidth() - sz::woodCheek * 2, sz::footerHeight });
}

void MainView::resized()
{
    about.setBounds (getLocalBounds());

    auto chassis = getLocalBounds().withTrimmedLeft (sz::woodCheek).withTrimmedRight (sz::woodCheek);
    auto hdrArea = chassis.removeFromTop (sz::headerHeight);
    header.setBounds (hdrArea.reduced (sz::margin, 6));

    chassis.removeFromBottom (sz::footerHeight);

    auto body = chassis.reduced (sz::margin);
    auto row = body.removeFromTop (mainRowHeight);
    settings.setBounds (row.removeFromRight (190));
    row.removeFromRight (sz::gap);
    sound.setBounds (row);

    body.removeFromTop (sz::gap);
    keyboard.setBounds (body.removeFromTop (sz::keyboardHeight));
}

// ============================================================================
DonKeyGMEditor::DonKeyGMEditor (DonKeyGMProcessor& p)
    : AudioProcessorEditor (p), gmProcessor (p),
      view (p, [this] (float s) { setScale (s); }, [this] { return hasKeyboardFocus (true); })
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (true);

    addAndMakeVisible (view);
    view.addMouseListener (this, true);   // cualquier clic da el foco al plugin
    sendLookAndFeelChange();

    const float saved = (float) (double) gmProcessor.getUiProperty (scaleProperty, 1.0);
    scale = 1.0f;
    for (auto s : scales)
        if (std::abs (s - saved) < 0.01f)
            scale = s;
    view.header.setScale (scale);
    updateSize();
}

DonKeyGMEditor::~DonKeyGMEditor()
{
    view.keyboard.releaseAllComputerNotes();
    setLookAndFeel (nullptr);
}

void DonKeyGMEditor::setScale (float newScale)
{
    scale = newScale;
    gmProcessor.setUiProperty (scaleProperty, (double) scale);
    view.header.setScale (scale);
    updateSize();
}

void DonKeyGMEditor::updateSize()
{
    const int h = MainView::preferredHeight();
    view.setBounds (0, 0, MainView::width, h);
    view.setTransform (juce::AffineTransform::scale (scale));
    setSize (juce::roundToInt ((float) MainView::width * scale), juce::roundToInt ((float) h * scale));
}

void DonKeyGMEditor::paint (juce::Graphics& g)
{
    g.fillAll (colour::background);
}

bool DonKeyGMEditor::keyPressed (const juce::KeyPress& key)
{
    return view.keyboard.handleKeyPressed (key);
}

bool DonKeyGMEditor::keyStateChanged (bool)
{
    return view.keyboard.handleKeyStateChanged();
}

void DonKeyGMEditor::mouseDown (const juce::MouseEvent&)
{
    if (! hasKeyboardFocus (true))
        grabKeyboardFocus();
}

void DonKeyGMEditor::focusLost (FocusChangeType)
{
    view.keyboard.releaseAllComputerNotes();
}

} // namespace mj
