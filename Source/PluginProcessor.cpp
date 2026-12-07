#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ui/Strings.h"

namespace mj
{

namespace
{
    const juce::Identifier bankProperty { "soundBank" }, programProperty { "soundProgram" };
}

DonKeyGMProcessor::DonKeyGMProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      engine (library),
      apvts (*this, nullptr, "DonKeyGM", createLayout())
{
    volumeParam    = apvts.getRawParameterValue (params::id::volume);
    reverbParam    = apvts.getRawParameterValue (params::id::reverb);
    transposeParam = apvts.getRawParameterValue (params::id::transpose);

    // Piano de cola por defecto, listo antes del primer bloque.
    engine.loadSoundNow (library.getDefaultSound());
}

DonKeyGMProcessor::~DonKeyGMProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout DonKeyGMProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { params::id::volume, 1 }, text::volumeName,
        NormalisableRange<float> (-48.0f, 6.0f, 0.1f, 2.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return v <= -47.95f ? String ("-inf dB") : String (v, 1) + " dB"; })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { params::id::reverb, 1 }, text::reverbName,
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 20.0f,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })));

    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { params::id::transpose, 1 }, text::transposeName, -24, 24, 0,
        AudioParameterIntAttributes().withLabel ("st")
            .withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v) + " st"; })));

    return layout;
}

bool DonKeyGMProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void DonKeyGMProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate.store (sampleRate, std::memory_order_relaxed);
    engine.prepare (sampleRate, samplesPerBlock);
    combinedMidi.ensureSize (8192);
    reverb.setSampleRate (sampleRate);
    reverb.reset();
    lastReverb = -1.0f;
    gain.reset (sampleRate, 0.03);
    gain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (volumeParam->load(), -48.0f));
    for (auto& p : peakLevels)
        p.store (0.0f, std::memory_order_relaxed);
    for (auto& s : scopeBuffer)
        s.store (0.0f, std::memory_order_relaxed);
}

// ============================================================================
void DonKeyGMProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    // Al detener el transporte no quedan notas colgadas.
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            const bool playing = pos->getIsPlaying();
            if (wasPlaying && ! playing)
                engine.allNotesOff (false);
            wasPlaying = playing;
        }

    // Exportación offline: el sonido pedido debe estar cargado antes de sonar.
    if (isNonRealtime())
        engine.waitForPendingSound (8000);

    // MIDI del host + notas del teclado en pantalla (al inicio del bloque).
    combinedMidi.clear();
    combinedMidi.addEvents (midi, 0, numSamples, 0);
    uiFifo.read (uiFifo.getNumReady()).forEach ([this] (int i)
    {
        const auto& e = uiNotes[(size_t) i];
        combinedMidi.addEvent (e.velocity > 0.0f ? juce::MidiMessage::noteOn (1, e.note, e.velocity)
                                                 : juce::MidiMessage::noteOff (1, e.note), 0);
    });

    if (! combinedMidi.isEmpty())
    {
        for (const auto meta : combinedMidi)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn() || msg.isProgramChange())
            {
                midiActivityCount.fetch_add (1, std::memory_order_relaxed);
                break;
            }
        }
    }

    engine.render (buffer, combinedMidi, juce::roundToInt (transposeParam->load()));

    // Reverb (Freeverb de JUCE): seco siempre al 100 %, húmedo según la perilla.
    const float rev = reverbParam->load() * 0.01f;
    if (std::abs (rev - lastReverb) > 1.0e-4f)
    {
        juce::Reverb::Parameters p;
        p.roomSize = 0.62f;
        p.damping = 0.45f;
        p.width = 1.0f;
        p.dryLevel = 1.0f;
        p.wetLevel = 0.45f * rev;
        reverb.setParameters (p);
        lastReverb = rev;
    }
    if (rev > 0.0f || lastReverb > 0.0f)
    {
        if (buffer.getNumChannels() > 1)
            reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
        else
            reverb.processMono (buffer.getWritePointer (0), numSamples);
    }

    // Volumen general, suavizado.
    gain.setTargetValue (juce::Decibels::decibelsToGain (volumeParam->load(), -48.0f));
    if (gain.isSmoothing())
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float g = gain.getNextValue();
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.getWritePointer (ch)[i] *= g;
        }
    }
    else
    {
        buffer.applyGain (gain.getTargetValue());
    }

    // Medidores de pico y osciloscopio para la interfaz.
    const int numCh = buffer.getNumChannels();
    for (int ch = 0; ch < juce::jmin (2, numCh); ++ch)
    {
        const float blkPeak = buffer.getMagnitude (ch, 0, numSamples);
        float prev = peakLevels[(size_t) ch].load (std::memory_order_relaxed);
        while (blkPeak > prev && ! peakLevels[(size_t) ch].compare_exchange_weak (prev, blkPeak, std::memory_order_relaxed)) {}
    }
    if (numCh == 1)
    {
        const float p0 = peakLevels[0].load (std::memory_order_relaxed);
        peakLevels[1].store (p0, std::memory_order_relaxed);
    }

    if (numCh > 0)
    {
        const float* l = buffer.getReadPointer (0);
        const float* r = numCh > 1 ? buffer.getReadPointer (1) : l;
        int wp = scopeWritePos.load (std::memory_order_relaxed);
        for (int i = 0; i < numSamples; ++i)
        {
            if (++scopeDecim >= 4)
            {
                scopeDecim = 0;
                scopeBuffer[(size_t) wp].store (0.5f * (l[i] + r[i]), std::memory_order_relaxed);
                wp = (wp + 1) % scopeSize;
            }
        }
        scopeWritePos.store (wp, std::memory_order_relaxed);
    }
}

// ============================================================================
void DonKeyGMProcessor::selectSound (int soundIndex)
{
    engine.requestSound (soundIndex);
}

void DonKeyGMProcessor::sendUiNoteOn (int note, float velocity)
{
    uiFifo.write (1).forEach ([&] (int i) { uiNotes[(size_t) i] = { note, juce::jlimit (0.01f, 1.0f, velocity) }; });
}

void DonKeyGMProcessor::sendUiNoteOff (int note)
{
    uiFifo.write (1).forEach ([&] (int i) { uiNotes[(size_t) i] = { note, 0.0f }; });
}

juce::var DonKeyGMProcessor::getUiProperty (const juce::Identifier& id, const juce::var& fallback) const
{
    return uiState.getProperty (id, fallback);
}

void DonKeyGMProcessor::setUiProperty (const juce::Identifier& id, const juce::var& value)
{
    uiState.setProperty (id, value, nullptr);
}

float DonKeyGMProcessor::takePeakLevel (int channel) noexcept
{
    if (channel < 0 || channel >= 2)
        return 0.0f;
    return peakLevels[(size_t) channel].exchange (0.0f, std::memory_order_relaxed);
}

void DonKeyGMProcessor::readScope (std::array<float, scopeSize>& dest) const noexcept
{
    const int wp = scopeWritePos.load (std::memory_order_relaxed);
    for (int i = 0; i < scopeSize; ++i)
        dest[(size_t) i] = scopeBuffer[(size_t) ((wp + i) % scopeSize)].load (std::memory_order_relaxed);
}

// ============================================================================
void DonKeyGMProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    const int idx = engine.getRequestedSound();
    if (juce::isPositiveAndBelow (idx, (int) library.getSounds().size()))
    {
        const auto& s = library.getSounds()[(size_t) idx];
        state.setProperty (bankProperty, s.bank, nullptr);
        state.setProperty (programProperty, s.program, nullptr);
    }
    state.removeChild (state.getChildWithName (uiState.getType()), nullptr);
    state.appendChild (uiState.createCopy(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void DonKeyGMProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    auto state = juce::ValueTree::fromXml (*xml);
    if (auto ui = state.getChildWithName (uiState.getType()); ui.isValid())
    {
        uiState.copyPropertiesFrom (ui, nullptr);
        state.removeChild (ui, nullptr);
    }

    const int bank = state.getProperty (bankProperty, 0);
    const int program = state.getProperty (programProperty, 0);
    apvts.replaceState (state);

    int idx = library.find (bank, program);
    if (idx < 0)
        idx = library.getDefaultSound();
    engine.loadSoundNow (idx);   // sonido idéntico al reabrir el proyecto
}

juce::AudioProcessorEditor* DonKeyGMProcessor::createEditor()
{
    return new DonKeyGMEditor (*this);
}

} // namespace mj

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new mj::DonKeyGMProcessor();
}
