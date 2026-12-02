// Pruebas de Don-Key GM (sin DAW):
//   DonKeyGMTests                     carga y toca los 136 sonidos, estado, MIDI
//   DonKeyGMTests --snapshot out.png  guarda una imagen de la interfaz
//   DonKeyGMTests --render out.wav    graba una escala con varios sonidos (para escuchar)
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mj;

namespace
{
    int failures = 0;
    void check (bool ok, const juce::String& what)
    {
        if (! ok) { ++failures; std::cout << "  FALLO: " << what << std::endl; }
    }

    struct Stats { float peak = 0; bool finite = true; };

    Stats renderBlocks (DonKeyGMProcessor& p, juce::MidiBuffer first, int blocks, int blockSize = 512)
    {
        Stats st;
        juce::AudioBuffer<float> buf (2, blockSize);
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0) midi = first;
            p.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < blockSize; ++i)
                {
                    const float v = buf.getSample (ch, i);
                    if (! std::isfinite (v)) st.finite = false;
                    st.peak = juce::jmax (st.peak, std::abs (v));
                }
        }
        return st;
    }

    void waitActive (DonKeyGMProcessor& p, int idx)
    {
        for (int i = 0; i < 400 && p.getEngine().getActiveSound() != idx; ++i)
        {
            juce::AudioBuffer<float> buf (2, 64);
            juce::MidiBuffer m;
            p.processBlock (buf, m);
            juce::Thread::sleep (5);
        }
    }

    juce::MidiBuffer chord (int note, juce::uint8 vel = 100)
    {
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, note, vel), 0);
        m.addEvent (juce::MidiMessage::noteOn (1, note + 4, vel), 10);
        m.addEvent (juce::MidiMessage::noteOn (1, note + 7, vel), 20);
        return m;
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String soundsDir = juce::String (DKGM_SOURCE_DIR) + "/Resources/Sounds";
   #if JUCE_WINDOWS
    _putenv_s ("DONKEYGM_SOUNDS", soundsDir.toRawUTF8());
   #else
    setenv ("DONKEYGM_SOUNDS", soundsDir.toRawUTF8(), 1);
   #endif

    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (argv[i]);

    if (args[0] == "--snapshot" && args.size() > 1)
    {
        DonKeyGMProcessor p;
        p.prepareToPlay (48000.0, 512);
        const float scale = args.size() > 2 ? args[2].getFloatValue() : 1.0f;
        p.setUiProperty ("scale", (double) scale);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        if (args.contains ("--about"))
            if (auto* e = dynamic_cast<DonKeyGMEditor*> (ed.get()))
                for (auto* c : e->getChildren())
                    for (auto* cc : c->getChildren())
                        if (dynamic_cast<AboutPanel*> (cc) != nullptr) cc->setVisible (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        out.deleteFile();
        juce::FileOutputStream os (out);
        juce::PNGImageFormat().writeImageToStream (img, os);
        std::cout << "Captura: " << out.getFullPathName() << " (" << ed->getWidth() << "x" << ed->getHeight() << ")" << std::endl;
        return 0;
    }

    if (args[0] == "--render" && args.size() > 1)
    {
        DonKeyGMProcessor p;
        const double sr = 48000.0;
        p.prepareToPlay (sr, 512);
        juce::AudioBuffer<float> all (2, 0);
        const int picks[][2] = { { 0, 0 }, { 0, 4 }, { 0, 19 }, { 0, 24 }, { 0, 33 }, { 0, 40 }, { 0, 48 }, { 0, 56 },
                                 { 0, 65 }, { 0, 73 }, { 0, 81 }, { 0, 89 }, { 0, 105 }, { 128, 0 } };
        for (auto& pk : picks)
        {
            const int idx = p.getLibrary().find (pk[0], pk[1]);
            p.getEngine().loadSoundNow (idx);
            waitActive (p, idx);
            const int len = (int) (sr * 2.4);
            juce::AudioBuffer<float> take (2, len);
            take.clear();
            for (int pos = 0; pos < len; pos += 512)
            {
                const int n = juce::jmin (512, len - pos);
                juce::AudioBuffer<float> blk (2, n);
                juce::MidiBuffer m;
                const int t = pos / (int) (sr * 0.25);
                if (pos % (int) (sr * 0.25) < 512 && t < 8)
                {
                    const int scale[] = { 0, 2, 4, 5, 7, 9, 11, 12 };
                    const int base = pk[0] == 128 ? 36 : 60;
                    m.addEvent (juce::MidiMessage::noteOn (1, base + (pk[0] == 128 ? t * 2 : scale[t]), (juce::uint8) 100), 0);
                    if (t > 0) m.addEvent (juce::MidiMessage::noteOff (1, base + (pk[0] == 128 ? (t - 1) * 2 : scale[t - 1])), 0);
                }
                if (pos >= (int) (sr * 2.0) && pos < (int) (sr * 2.0) + 512)
                    m.addEvent (juce::MidiMessage::allNotesOff (1), 0);
                p.processBlock (blk, m);
                for (int ch = 0; ch < 2; ++ch) take.copyFrom (ch, pos, blk, ch, 0, n);
            }
            const int old = all.getNumSamples();
            all.setSize (2, old + len, true);
            for (int ch = 0; ch < 2; ++ch) all.copyFrom (ch, old, take, ch, 0, len);
        }
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (args[1]));
        out.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (
            new juce::FileOutputStream (out), sr, 2, 24, {}, 0));
        w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
        std::cout << "Render: " << out.getFullPathName() << std::endl;
        return 0;
    }

    // ---------------------------------------------------------------------------
    std::cout << "Don-Key GM: pruebas" << std::endl;
    {
        DonKeyGMProcessor p;
        p.prepareToPlay (44100.0, 512);
        const auto& lib = p.getLibrary();
        check (lib.getFamilies().size() == 17, "17 familias");
        check (lib.getSounds().size() == 136, "136 sonidos");

        std::cout << "- Cada sonido carga y suena" << std::endl;
        for (int i = 0; i < (int) lib.getSounds().size(); ++i)
        {
            const auto& s = lib.getSounds()[(size_t) i];
            p.getEngine().loadSoundNow (i);
            waitActive (p, i);
            check (p.getEngine().getActiveSound() == i, "carga de " + s.name);
            const int note = s.bank == 128 ? 38 : 60;
            auto st = renderBlocks (p, chord (note), 40);
            check (st.finite, "sin NaN/Inf en " + s.name);
            check (st.peak > 1.0e-3f, "suena " + s.name + " (pico " + juce::String (st.peak) + ")");
            check (st.peak < 8.0f, "nivel razonable en " + s.name + " (pico " + juce::String (st.peak) + ")");
            juce::MidiBuffer off; off.addEvent (juce::MidiMessage::allSoundOff (1), 0);
            renderBlocks (p, off, 2);
        }

        std::cout << "- Silencio tras Note Off + release" << std::endl;
        p.getEngine().loadSoundNow (lib.find (0, 0));
        waitActive (p, lib.find (0, 0));
        renderBlocks (p, chord (60), 10);
        juce::MidiBuffer offs;
        for (int n : { 60, 64, 67 }) offs.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        renderBlocks (p, offs, 1);
        auto tail = renderBlocks (p, {}, 600);   // ~7 s
        auto after = renderBlocks (p, {}, 20);
        check (after.peak < 1.0e-3f, "silencio tras el release (pico " + juce::String (after.peak) + ")");
        juce::ignoreUnused (tail);

        std::cout << "- Fairlight: Note On con velocidad 1 suelta la nota" << std::endl;
        juce::MidiBuffer on; on.addEvent (juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100), 0);
        renderBlocks (p, on, 2);
        check (p.isNoteActive (72), "nota 72 activa");
        juce::MidiBuffer v1; v1.addEvent (juce::MidiMessage::noteOn (1, 72, (juce::uint8) 1), 0);
        renderBlocks (p, v1, 1);
        check (! p.isNoteActive (72), "nota 72 suelta con velocidad 1");

        std::cout << "- Program Change cambia el sonido" << std::endl;
        juce::MidiBuffer pc; pc.addEvent (juce::MidiMessage::programChange (1, 40), 0);
        renderBlocks (p, pc, 1);
        waitActive (p, lib.find (0, 40));
        check (p.getEngine().getActiveSound() == lib.find (0, 40), "Program Change 40 = Violín");

        std::cout << "- Cambio de sonido con notas sonando, sin saltos" << std::endl;
        renderBlocks (p, chord (60), 4);
        p.selectSound (lib.find (0, 0));
        float maxJump = 0, prev = 0;
        for (int b = 0; b < 60; ++b)
        {
            juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer m;
            p.processBlock (buf, m);
            for (int i = 0; i < 256; ++i) { maxJump = juce::jmax (maxJump, std::abs (buf.getSample (0, i) - prev)); prev = buf.getSample (0, i); }
            juce::Thread::sleep (2);
        }
        check (maxJump < 0.5f, "salto máximo " + juce::String (maxJump));

        std::cout << "- Estado guardado y restaurado" << std::endl;
        p.getEngine().loadSoundNow (lib.find (0, 73));
        p.getParameters().getParameter (params::id::reverb)->setValueNotifyingHost (0.5f);
        p.setUiProperty ("scale", 1.25);
        juce::MemoryBlock state;
        p.getStateInformation (state);

        DonKeyGMProcessor q;
        q.prepareToPlay (96000.0, 128);
        q.setStateInformation (state.getData(), (int) state.getSize());
        waitActive (q, lib.find (0, 73));
        check (q.getEngine().getRequestedSound() == lib.find (0, 73), "sonido restaurado (flauta)");
        check (std::abs (q.getParameters().getParameter (params::id::reverb)->getValue() - 0.5f) < 0.01f, "reverb restaurada");
        check (std::abs ((double) q.getUiProperty ("scale", 1.0) - 1.25) < 0.01, "escala restaurada");
        auto st96 = renderBlocks (q, chord (60), 50, 128);
        check (st96.finite && st96.peak > 1.0e-3f, "suena a 96 kHz");
    }

    std::cout << (failures == 0 ? "OK: todas las pruebas pasaron" : juce::String (failures) + " pruebas fallaron") << std::endl;
    return failures == 0 ? 0 : 1;
}
