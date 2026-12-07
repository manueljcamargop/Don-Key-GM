#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include <vector>
#include "ui/MJLookAndFeel.h"
#include "ui/Widgets.h"
#include "ui/Keyboard.h"
#include "ui/AboutPanel.h"

namespace mj
{

class DonKeyGMProcessor;

/** Barra superior estilo consola hardware Don-Key: icono, marca y versión,
    escala, créditos, perilla Master Level y medidores LED estéreo. */
class HeaderBar : public juce::Component, private juce::Timer
{
public:
    HeaderBar (DonKeyGMProcessor&, std::function<void (float)> onScaleChosen);

    void paint (juce::Graphics&) override;
    void resized() override;
    void setScale (float scale);

    FlatButton aboutButton { "i" };

private:
    void timerCallback() override;

    DonKeyGMProcessor& processor;
    FlatButton scaleButton { "100 %" };
    std::function<void (float)> onScale;
    float currentScale = 1.0f;
    juce::Slider master;
    LedMeter meterL, meterR;
    std::unique_ptr<Apvts::SliderAttachment> masterAttachment;
};

/** Módulo de sonido GM: selector de familia/sonido, pantalla OLED con osciloscopio
    en vivo y banco de 8 pads de selección directa por familia. */
class SoundPanel : public Section, private juce::Timer
{
public:
    explicit SoundPanel (DonKeyGMProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class SoundTile : public juce::Component
    {
    public:
        explicit SoundTile (SoundPanel& owner);
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseEnter (const juce::MouseEvent&) override { hovered = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override  { hovered = false; repaint(); }

        void setSoundIndex (int idx);
        int  getSoundIndex() const noexcept { return soundIndex; }

    private:
        SoundPanel& owner;
        int soundIndex = -1;
        bool hovered = false;
    };

    void timerCallback() override;
    void refresh();
    void fillSounds (int family);
    void choose (int soundIndex);
    void step (int delta);
    juce::Rectangle<int> displayArea() const;

    DonKeyGMProcessor& processor;
    juce::ComboBox familyBox, soundBox;
    FlatButton prevButton { "<" }, nextButton { ">" };
    std::vector<std::unique_ptr<SoundTile>> tiles;
    std::array<float, 96> scopeData {};
    bool hasSignal = false;
    int shownRequested = -2, shownActive = -2, shownFailed = -2, filledFamily = -1;
};

/** Rack lateral derecho: Reverb y Transponer con perillas grandes mecanizadas. */
class SettingsPanel : public Section
{
public:
    explicit SettingsPanel (Apvts&);
    void resized() override;

private:
    Knob reverb, transpose;
};

class MainView : public juce::Component, private juce::Timer
{
public:
    MainView (DonKeyGMProcessor&, std::function<void (float)> onScaleChosen, std::function<bool()> hasFocus);

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int width = 960;
    static int preferredHeight();

    HeaderBar header;
    SoundPanel sound;
    SettingsPanel settings;
    KeyboardPanel keyboard;
    AboutPanel about;

private:
    void timerCallback() override;
    void paintFooter (juce::Graphics&, juce::Rectangle<int> area) const;

    DonKeyGMProcessor& processor;
    uint32_t lastMidiCount = 0;
    int midiLedFrames = 0;
    int lastSoundShown = -2;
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
