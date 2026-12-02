#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "engine/SoundLibrary.h"
#include "engine/SoundEngine.h"

namespace mj
{

namespace params::id
{
    inline constexpr auto volume    = "volume";
    inline constexpr auto reverb    = "reverb";
    inline constexpr auto transpose = "transpose";
}

/** Don-Key GM: un sonido General MIDI a la vez. */
class DonKeyGMProcessor : public juce::AudioProcessor
{
public:
    DonKeyGMProcessor();
    ~DonKeyGMProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override    { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::String getVersionString() { return JucePlugin_VersionString; }

    juce::AudioProcessorValueTreeState& getParameters() noexcept { return apvts; }
    const dk::SoundLibrary& getLibrary() const noexcept { return library; }
    dk::SoundEngine& getEngine() noexcept { return engine; }

    /** Elige el sonido (índice del catálogo). */
    void selectSound (int soundIndex);

    // Teclado en pantalla y del computador (hilo de mensajes → audio, sin bloqueos).
    void sendUiNoteOn (int note, float velocity);
    void sendUiNoteOff (int note);
    bool isNoteActive (int note) const noexcept { return engine.isNoteActive (note); }

    // Propiedades de la interfaz (escala) guardadas con el proyecto.
    juce::var getUiProperty (const juce::Identifier& id, const juce::var& fallback) const;
    void setUiProperty (const juce::Identifier& id, const juce::var& value);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    dk::SoundLibrary library;
    dk::SoundEngine engine;
    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState { "UI" };

    std::atomic<float>* volumeParam = nullptr;
    std::atomic<float>* reverbParam = nullptr;
    std::atomic<float>* transposeParam = nullptr;

    struct UiNote { int note; float velocity; };
    juce::AbstractFifo uiFifo { 256 };
    std::array<UiNote, 256> uiNotes {};
    juce::MidiBuffer combinedMidi;

    juce::Reverb reverb;
    juce::SmoothedValue<float> gain;
    float lastReverb = -1.0f;
    bool wasPlaying = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DonKeyGMProcessor)
};

} // namespace mj
