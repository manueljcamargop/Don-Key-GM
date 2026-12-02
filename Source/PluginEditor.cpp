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

    constexpr int soundRowHeight = 168;

    juce::String scaleText (float s) { return juce::String (juce::roundToInt (s * 100.0f)) + " %"; }

    juce::String subtitleText()
    {
        return str (text::byAuthor) + juce::String::fromUTF8 ("  \xc2\xb7  ")
             + text::versionPrefix + DonKeyGMProcessor::getVersionString();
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

    constexpr int iconSize = 40;
    constexpr int iconGap = 10;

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
    : onScale (std::move (onScaleChosen))
{
    aboutButton.setTooltip (str (text::aboutTip));
    aboutButton.drawIcon = [] (juce::Graphics& g, juce::Rectangle<float> a, juce::Colour c)
    {
        auto circle = a.withSizeKeepingCentre (a.getHeight() + 4.0f, a.getHeight() + 4.0f);
        g.setColour (c);
        g.drawEllipse (circle, 1.4f);
        g.setFont (MJLookAndFeel::font (circle.getHeight() * 0.72f, true));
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
    master.onValueChange = [this] { masterValue.setText (master.getTextFromValue (master.getValue()), juce::dontSendNotification); };
    masterAttachment = std::make_unique<Apvts::SliderAttachment> (apvts, params::id::volume, master);
    if (auto* param = apvts.getParameter (params::id::volume))
        master.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    addAndMakeVisible (master);

    masterLabel.setText (text::masterVolume, juce::dontSendNotification);
    masterLabel.setFont (MJLookAndFeel::font (font::label, true));
    masterLabel.setJustificationType (juce::Justification::centred);
    masterLabel.setBorderSize ({});
    addAndMakeVisible (masterLabel);

    masterValue.setFont (MJLookAndFeel::font (font::value));
    masterValue.setColour (juce::Label::textColourId, colour::textDim);
    masterValue.setJustificationType (juce::Justification::centred);
    masterValue.setBorderSize ({});
    addAndMakeVisible (masterValue);
    master.onValueChange();
}

void HeaderBar::setScale (float s)
{
    currentScale = s;
    scaleButton.setButtonText (scaleText (s));
}

void HeaderBar::paint (juce::Graphics& g)
{
    auto area = getLocalBounds();
    g.drawImage (brandIcon(), area.removeFromLeft (iconSize).withSizeKeepingCentre (iconSize, iconSize).toFloat(),
                 juce::RectanglePlacement::centred);
    area.removeFromLeft (iconGap);

    auto block = area.withSizeKeepingCentre (area.getWidth(), 44);
    g.setColour (colour::textStrong);
    g.setFont (MJLookAndFeel::font (font::title, true));
    g.drawText (text::productName, block.removeFromTop (26), juce::Justification::bottomLeft, false);
    g.setColour (colour::textDim);
    g.setFont (MJLookAndFeel::font (font::version));
    g.drawText (subtitleText(), block, juce::Justification::topLeft, false);
}

void HeaderBar::resized()
{
    auto area = getLocalBounds();
    auto left = area.removeFromLeft (titleBlockWidth() + 92);
    left.removeFromLeft (titleBlockWidth());
    scaleButton.setBounds (left.removeFromLeft (54).withSizeKeepingCentre (54, 24));
    left.removeFromLeft (6);
    aboutButton.setBounds (left.removeFromLeft (26).withSizeKeepingCentre (26, 24));

    auto masterArea = area.removeFromRight (70);
    master.setBounds (masterArea.removeFromTop (30).withSizeKeepingCentre (30, 30));
    masterLabel.setBounds (masterArea.removeFromTop (12));
    masterValue.setBounds (masterArea.removeFromTop (12));
}

// ============================================================================
SoundPanel::SoundPanel (DonKeyGMProcessor& p)
    : Section (str (text::soundSection)), processor (p),
      familyCaption (str (text::family)), soundCaption (str (text::sound))
{
    const auto& lib = processor.getLibrary();
    for (size_t f = 0; f < lib.getFamilies().size(); ++f)
        familyBox.addItem (lib.getFamilies()[f].name, (int) f + 1);

    familyBox.onChange = [this]
    {
        // Cambiar de familia carga su primer sonido (solo suena un sonido a la vez).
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

    for (juce::Component* c : std::initializer_list<juce::Component*> { &familyCaption, &soundCaption, &prevButton, &nextButton })
        addAndMakeVisible (c);

    refresh();
    startTimerHz (15);
}

void SoundPanel::choose (int soundIndex)
{
    processor.selectSound (soundIndex);
    refresh();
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
    if (juce::isPositiveAndBelow (family, (int) lib.getFamilies().size()))
        for (int idx : lib.getFamilies()[(size_t) family].sounds)
        {
            const auto& s = lib.getSounds()[(size_t) idx];
            soundBox.addItem (juce::String (s.program + 1) + "   " + s.name, idx + 1);
        }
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
    repaint (displayArea());
}

void SoundPanel::timerCallback()
{
    refresh();
}

juce::Rectangle<int> SoundPanel::displayArea() const
{
    auto area = getContentArea();
    area.removeFromTop (16 + 4 + 34 + 10);
    return area;
}

void SoundPanel::resized()
{
    auto area = getContentArea();
    auto captions = area.removeFromTop (16);
    area.removeFromTop (4);
    auto row = area.removeFromTop (34);

    prevButton.setBounds (row.removeFromLeft (34));
    row.removeFromLeft (8);
    nextButton.setBounds (row.removeFromRight (34));
    row.removeFromRight (8);
    const int familyW = (row.getWidth() - 10) * 2 / 5;
    familyBox.setBounds (row.removeFromLeft (familyW));
    row.removeFromLeft (10);
    soundBox.setBounds (row);

    familyCaption.setBounds (captions.withX (familyBox.getX() + 2).withWidth (familyBox.getWidth()));
    soundCaption.setBounds (captions.withX (soundBox.getX() + 2).withWidth (soundBox.getWidth()));
}

void SoundPanel::paint (juce::Graphics& g)
{
    Section::paint (g);

    auto area = displayArea();
    MJLookAndFeel::drawPanel (g, area.toFloat());
    g.setColour (colour::inset);
    g.fillRoundedRectangle (area.toFloat().reduced (1.0f), sz::cornerRadius);

    auto inner = area.reduced (16, 8);
    auto& engine = processor.getEngine();
    const auto& lib = processor.getLibrary();
    const int req = engine.getRequestedSound();
    if (! juce::isPositiveAndBelow (req, (int) lib.getSounds().size()))
        return;
    const auto& s = lib.getSounds()[(size_t) req];

    // Indicador de estado (verde = sonando, ámbar = cargando, rojo = falta el archivo).
    const bool failedNow = engine.getFailedSound() == req;
    const bool loadingNow = ! failedNow && engine.getLoadedSound() != req;
    auto statusDot = inner.removeFromRight (14);
    g.setColour (failedNow ? colour::record : loadingNow ? colour::warn : colour::good);
    g.fillEllipse (statusDot.toFloat().withSizeKeepingCentre (9.0f, 9.0f));
    inner.removeFromRight (6);

    g.setColour (colour::textStrong);
    g.setFont (MJLookAndFeel::font (24.0f, true));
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
    g.setFont (MJLookAndFeel::font (12.5f));
    g.drawText (info, inner.withTrimmedTop (4), juce::Justification::topLeft, true);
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
    auto area = getContentArea().reduced (0, 6);
    const int w = area.getWidth() / 2;
    for (auto* k : { &reverb, &transpose })
        k->setBounds (area.removeFromLeft (w).withSizeKeepingCentre (juce::jmin (w, 84), juce::jmin (area.getHeight(), 92)));
}

// ============================================================================
MainView::MainView (DonKeyGMProcessor& p, std::function<void (float)> onScaleChosen, std::function<bool()> hasFocus)
    : header (p, std::move (onScaleChosen)),
      sound (p),
      settings (p.getParameters()),
      keyboard (p, std::move (hasFocus))
{
    addAndMakeVisible (header);
    addAndMakeVisible (sound);
    addAndMakeVisible (settings);
    addAndMakeVisible (keyboard);
    addChildComponent (about);
    header.aboutButton.onClick = [this] { about.setVisible (true); about.toFront (false); };
}

int MainView::preferredHeight()
{
    return sz::margin + sz::headerHeight + sz::gap + soundRowHeight + sz::gap + sz::keyboardHeight + sz::margin;
}

void MainView::paint (juce::Graphics& g)
{
    g.fillAll (colour::background);

    // Barra superior plana a todo lo ancho, con línea divisoria (estilo Don-Key).
    const int bandH = sz::margin + sz::headerHeight + 2;
    g.setColour (colour::headerBg);
    g.fillRect (0, 0, getWidth(), bandH);
    g.setColour (colour::divider);
    g.fillRect (0, bandH, getWidth(), 1);
}

void MainView::resized()
{
    about.setBounds (getLocalBounds());
    auto area = getLocalBounds().reduced (sz::margin);
    header.setBounds (area.removeFromTop (sz::headerHeight));
    area.removeFromTop (sz::gap);
    auto row = area.removeFromTop (soundRowHeight);
    settings.setBounds (row.removeFromRight (200));
    row.removeFromRight (sz::gap);
    sound.setBounds (row);
    area.removeFromTop (sz::gap);
    keyboard.setBounds (area.removeFromTop (sz::keyboardHeight));
}

// ============================================================================
DonKeyGMEditor::DonKeyGMEditor (DonKeyGMProcessor& p)
    : AudioProcessorEditor (p), gmProcessor (p),
      view (p, [this] (float s) { setScale (s); }, [this] { return hasKeyboardFocus (true); })
{
    setLookAndFeel (&lookAndFeel);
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
