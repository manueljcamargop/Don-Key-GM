#include "AboutPanel.h"
#include "MJLookAndFeel.h"
#include "Strings.h"
#include "Theme.h"
#include "DonKeyGMData.h"

namespace mj
{

using namespace theme;
using text::str;

AboutPanel::AboutPanel()
    : sourceButton (str (text::aboutSource), FlatButton::Style::accent),
      licenseButton (str (text::aboutLicense)),
      closeButton (str (text::aboutClose))
{
    sourceButton.setToggleState (true, juce::dontSendNotification);   // botón azul principal
    sourceButton.onClick  = [] { juce::URL (sourceUrl).launchInDefaultBrowser(); };
    licenseButton.onClick = [] { juce::URL (licenseUrl).launchInDefaultBrowser(); };
    closeButton.onClick   = [this] { setVisible (false); };

    body.setMultiLine (true, true);
    body.setReadOnly (true);
    body.setCaretVisible (false);
    body.setScrollbarsShown (true);
    body.setWantsKeyboardFocus (false);
    body.setFont (MJLookAndFeel::font (12.0f));
    body.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    body.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    body.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    body.setColour (juce::TextEditor::textColourId, colour::text);
    body.setText (juce::String::fromUTF8 (DonKeyGMData::CREDITS_txt, DonKeyGMData::CREDITS_txtSize), false);

    for (juce::Component* c : std::initializer_list<juce::Component*> { &sourceButton, &licenseButton, &closeButton, &body })
        addAndMakeVisible (c);
}

juce::Rectangle<int> AboutPanel::cardBounds() const
{
    return getLocalBounds().withSizeKeepingCentre (juce::jmin (getWidth() - 40, 600), juce::jmin (getHeight() - 24, 470));
}

void AboutPanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.68f));

    const auto card = cardBounds();
    MJLookAndFeel::drawPanel (g, card.toFloat());

    // Encabezado igual al de la barra superior: burrito, nombre y autor.
    auto head = card.reduced (22, 18).removeFromTop (48);
    const auto icon = juce::ImageCache::getFromMemory (DonKeyGMData::donkeyicon256_png, DonKeyGMData::donkeyicon256_pngSize);
    g.setColour (juce::Colours::white);
    g.drawImage (icon, head.removeFromLeft (44).toFloat(), juce::RectanglePlacement::centred);
    head.removeFromLeft (12);
    g.setColour (colour::textStrong);
    g.setFont (MJLookAndFeel::font (19.0f, true));
    g.drawText (text::productName, head.removeFromTop (26), juce::Justification::bottomLeft, false);
    g.setColour (colour::accent);
    g.setFont (MJLookAndFeel::font (12.0f));
    g.drawText (str (text::byAuthor) + juce::String::fromUTF8 ("  \xc2\xb7  v") + JucePlugin_VersionString,
                head, juce::Justification::topLeft, false);
}

void AboutPanel::resized()
{
    auto card = cardBounds().reduced (20, 16);
    card.removeFromTop (60);
    auto buttons = card.removeFromBottom (32);
    closeButton.setBounds (buttons.removeFromRight (100));
    buttons.removeFromRight (8);
    licenseButton.setBounds (buttons.removeFromRight (150));
    buttons.removeFromRight (8);
    sourceButton.setBounds (buttons.removeFromRight (170));
    card.removeFromBottom (12);
    body.setBounds (card);
}

void AboutPanel::mouseDown (const juce::MouseEvent& e)
{
    if (! cardBounds().contains (e.getPosition()))
        setVisible (false);
}

} // namespace mj
