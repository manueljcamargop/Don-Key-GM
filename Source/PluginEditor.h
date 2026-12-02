#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "ui/MJLookAndFeel.h"
#include "ui/Widgets.h"
#include "ui/Keyboard.h"
#include "ui/AboutPanel.h"

namespace mj
{

class DonKeyGMProcessor;

/** Barra superior (como la del Don-Key Synth): burrito, nombre, autor y versión,
    escala de la interfaz, créditos y volumen. */
class HeaderBar : public juce::Component
{
public:
    HeaderBar (DonKeyGMProcessor&, std::function<void (float)> onScaleChosen);

    void paint (juce::Graphics&) override;
    void resized() override;
    void setScale (float scale);

    FlatButton aboutButton { "i" };

private:
    FlatButton scaleButton { "100 %" };
    std::function<void (float)> onScale;
    float currentScale = 1.0f;
    juce::Slider master;
    juce::Label masterLabel, masterValue;
    std::unique_ptr<Apvts::SliderAttachment> masterAttachment;
};

/** Selector de sonido: familia (izquierda) y sonido de esa familia (derecha). */
class SoundPanel : public Section, private juce::Timer
{
public:
    explicit SoundPanel (DonKeyGMProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refresh();
    void fillSounds (int family);
    void choose (int soundIndex);
    void step (int delta);
    juce::Rectangle<int> displayArea() const;

    DonKeyGMProcessor& processor;
    juce::ComboBox familyBox, soundBox;
    Caption familyCaption, soundCaption;
    FlatButton prevButton { "<" }, nextButton { ">" };
    int shownRequested = -2, shownActive = -2, shownFailed = -2, filledFamily = -1;
};

/** Reverb y transposición. */
class SettingsPanel : public Section
{
public:
    explicit SettingsPanel (Apvts&);
    void resized() override;

private:
    Knob reverb, transpose;
};

class MainView : public juce::Component
{
public:
    MainView (DonKeyGMProcessor&, std::function<void (float)> onScaleChosen, std::function<bool()> hasFocus);

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int width = 880;
    static int preferredHeight();

    HeaderBar header;
    SoundPanel sound;
    SettingsPanel settings;
    KeyboardPanel keyboard;
    AboutPanel about;
};

class DonKeyGMEditor : public juce::AudioProcessorEditor
{
public:
    explicit DonKeyGMEditor (DonKeyGMProcessor&);
    ~DonKeyGMEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override {}

    bool keyPressed (const juce::KeyPress&) override;
    bool keyStateChanged (bool isKeyDown) override;
    void mouseDown (const juce::MouseEvent&) override;
    void focusLost (FocusChangeType) override;

    static constexpr float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };

private:
    void setScale (float newScale);
    void updateSize();

    DonKeyGMProcessor& gmProcessor;
    MJLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltips { this, 600 };
    MainView view;
    float scale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DonKeyGMEditor)
};

} // namespace mj
