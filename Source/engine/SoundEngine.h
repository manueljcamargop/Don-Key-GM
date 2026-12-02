#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <mutex>
#include "SoundLibrary.h"

struct tsf;

namespace dk
{

/** Reproductor de un único sonido General MIDI (TinySoundFont).

    - Cada sonido es un .sf3 pequeño; se carga en un hilo aparte y se entrega
      al hilo de audio sin bloqueos (punteros atómicos).
    - Varias instancias del plugin con el mismo sonido comparten las muestras.
    - Al cambiar de sonido, el anterior se desvanece en 30 ms (sin clics).
    - En processBlock no hay asignaciones de memoria, locks ni E/S. */
class SoundEngine : private juce::Thread
{
public:
    explicit SoundEngine (const SoundLibrary&);
    ~SoundEngine() override;

    void prepare (double sampleRate, int maxBlockSize);

    // --- Fuera del hilo de audio -------------------------------------------------
    /** Pide un sonido; se carga en segundo plano. */
    void requestSound (int soundIndex);
    /** Carga el sonido ya (al restaurar el estado): queda listo para el siguiente bloque. */
    void loadSoundNow (int soundIndex);
    /** Sonido elegido (puede estar cargándose todavía). */
    int  getRequestedSound() const noexcept { return requested.load(); }
    /** Sonido que suena ahora. */
    int  getActiveSound() const noexcept    { return active.load(); }
    /** Último sonido cargado y listo (sonando o a punto de sonar). */
    int  getLoadedSound() const noexcept    { return loaded.load(); }
    /** Índice del último sonido que no se pudo cargar (archivo ausente), o -1. */
    int  getFailedSound() const noexcept    { return failed.load(); }
    bool isNoteActive (int note) const noexcept { return juce::isPositiveAndBelow (note, 128) && noteLit[(size_t) note].load (std::memory_order_relaxed); }

    // --- Hilo de audio -------------------------------------------------------------
    /** Mezcla el sonido en `out` (que debe venir en silencio) procesando el MIDI. */
    void render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, int transpose) noexcept;
    /** Suelta todas las notas (con release) o las corta de inmediato. */
    void allNotesOff (bool immediate) noexcept;
    /** Para la exportación offline: espera (con límite) a que el sonido pedido esté listo. */
    void waitForPendingSound (int timeoutMs) noexcept;

private:
    struct Loaded
    {
        tsf* synth = nullptr;
        juce::String key;
        int soundIndex = -1;
    };

    void run() override;
    void loadLocked (int soundIndex);
    void release (Loaded*);
    void collectRetired();
    bool retire (Loaded*) noexcept;
    void swapInPending() noexcept;
    void handleMidi (const juce::MidiMessage&, int transpose) noexcept;
    void renderRange (juce::AudioBuffer<float>&, int start, int num) noexcept;
    void applyChannelState (tsf*) noexcept;

    const SoundLibrary& library;
    std::array<int, 128> programToSound {};

    std::mutex loadLock;              // cargas (hilo de carga y mensajes), nunca el audio
    int lastLoadRequest = -2;

    std::atomic<int> requested { -1 }, active { -1 }, failed { -1 }, loaded { -1 };
    std::atomic<double> sampleRate { 44100.0 };
    std::atomic<Loaded*> pending { nullptr };
    std::array<std::atomic<Loaded*>, 8> retired {};

    // Sólo hilo de audio.
    Loaded* current = nullptr;
    Loaded* fading = nullptr;
    int fadePos = 0, fadeLen = 1;
    std::array<Loaded*, 16> overflow {};
    int overflowCount = 0;
    std::vector<float> scratch;
    std::array<int, 128> playedKey {};
    int pitchWheel = 8192, ccVolume = 100, ccExpression = 127, ccPan = 64;
    bool sustainDown = false;

    std::array<std::atomic<bool>, 128> noteLit {};
};

} // namespace dk
