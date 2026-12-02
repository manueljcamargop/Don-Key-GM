#include "SoundEngine.h"
#include "tsf.h"
#include <map>

namespace dk
{

namespace
{
    constexpr int maxVoices = 128;
    constexpr double fadeSeconds = 0.03;

    /** Caché compartida por todas las instancias del plugin: un sonido abierto en
        varias pistas sólo ocupa memoria una vez (tsf_copy comparte las muestras).
        tsf_copy / tsf_close no son atómicos: siempre bajo el mutex. */
    class SoundCache
    {
    public:
        ~SoundCache()
        {
            for (auto& [key, entry] : entries)
                tsf_close (entry.master);
        }

        tsf* acquire (const juce::File& file)
        {
            const std::lock_guard<std::mutex> lock (mutex);
            const auto key = file.getFullPathName();
            auto it = entries.find (key);
            if (it == entries.end())
            {
                juce::MemoryBlock data;
                if (! file.loadFileAsData (data) || data.getSize() == 0)
                    return nullptr;
                tsf* master = tsf_load_memory (data.getData(), (int) data.getSize());
                if (master == nullptr)
                    return nullptr;
                it = entries.emplace (key, Entry { master, 0 }).first;
            }
            tsf* copy = tsf_copy (it->second.master);
            if (copy != nullptr)
                ++it->second.users;
            return copy;
        }

        void release (tsf* copy, const juce::String& key)
        {
            const std::lock_guard<std::mutex> lock (mutex);
            tsf_close (copy);
            auto it = entries.find (key);
            if (it != entries.end() && --it->second.users <= 0)
            {
                tsf_close (it->second.master);
                entries.erase (it);
            }
        }

    private:
        struct Entry { tsf* master; int users; };
        std::mutex mutex;
        std::map<juce::String, Entry> entries;
    };

    bool isPassedController (int cc) noexcept
    {
        switch (cc)
        {
            case 6: case 38: case 7: case 39: case 10: case 42: case 11: case 43:
            case 64: case 98: case 99: case 100: case 101: case 120: case 121: case 123:
                return true;
            default:
                return false;
        }
    }
}

// ============================================================================
SoundEngine::SoundEngine (const SoundLibrary& lib)
    : juce::Thread ("Don-Key GM loader"), library (lib)
{
    programToSound.fill (-1);
    for (int p = 0; p < 128; ++p)
        programToSound[(size_t) p] = library.find (0, p);
    playedKey.fill (-1);
    for (auto& r : retired)
        r.store (nullptr);
    for (auto& n : noteLit)
        n.store (false);
    startThread (juce::Thread::Priority::low);
}

SoundEngine::~SoundEngine()
{
    stopThread (4000);
    collectRetired();
    release (pending.exchange (nullptr));
    release (current);
    release (fading);
    for (int i = 0; i < overflowCount; ++i)
        release (overflow[(size_t) i]);
}

static SoundCache& cache()
{
    static SoundCache instance;   // una por proceso: compartida por todas las instancias
    return instance;
}

void SoundEngine::release (Loaded* l)
{
    if (l == nullptr)
        return;
    if (l->synth != nullptr)
        cache().release (l->synth, l->key);
    delete l;
}

void SoundEngine::prepare (double sr, int maxBlockSize)
{
    sampleRate.store (sr);
    scratch.assign ((size_t) juce::jmax (512, maxBlockSize) * 2, 0.0f);
    fadeLen = juce::jmax (1, juce::roundToInt (sr * fadeSeconds));

    // El audio está detenido: se puede tocar el sonido actual.
    for (auto* l : { current, fading })
        if (l != nullptr)
            tsf_set_output (l->synth, TSF_STEREO_UNWEAVED, (int) sr, 0.0f);
}

// ============================================================================
void SoundEngine::requestSound (int soundIndex)
{
    if (! juce::isPositiveAndBelow (soundIndex, (int) library.getSounds().size()))
        return;
    requested.store (soundIndex);
    notify();
}

void SoundEngine::loadSoundNow (int soundIndex)
{
    if (! juce::isPositiveAndBelow (soundIndex, (int) library.getSounds().size()))
        return;
    requested.store (soundIndex);
    const std::lock_guard<std::mutex> lock (loadLock);
    loadLocked (soundIndex);
}

void SoundEngine::loadLocked (int soundIndex)
{
    lastLoadRequest = soundIndex;
    if (soundIndex == active.load() && pending.load() == nullptr)
        return;   // ya suena

    auto* l = new Loaded();
    l->soundIndex = soundIndex;
    l->key = library.getFile (soundIndex).getFullPathName();
    l->synth = cache().acquire (library.getFile (soundIndex));
    if (l->synth == nullptr)
    {
        failed.store (soundIndex);
        delete l;
        return;
    }
    failed.store (-1);

    // Toda la memoria (voces y canal) se reserva aquí, nunca en el hilo de audio.
    tsf_set_output (l->synth, TSF_STEREO_UNWEAVED, (int) sampleRate.load(), 0.0f);
    tsf_set_max_voices (l->synth, maxVoices);
    tsf_channel_set_presetindex (l->synth, 0, 0);
    tsf_channel_set_pitchrange (l->synth, 0, 2.0f);

    release (pending.exchange (l));
    loaded.store (soundIndex);
}

void SoundEngine::run()
{
    while (! threadShouldExit())
    {
        collectRetired();
        const int want = requested.load();
        if (want >= 0)
        {
            const std::lock_guard<std::mutex> lock (loadLock);
            if (want != lastLoadRequest)
                loadLocked (want);
        }
        wait (25);
    }
}

void SoundEngine::collectRetired()
{
    for (auto& slot : retired)
        release (slot.exchange (nullptr));
}

// ============================================================================
bool SoundEngine::retire (Loaded* l) noexcept
{
    if (l == nullptr)
        return true;
    for (auto& slot : retired)
    {
        Loaded* expected = nullptr;
        if (slot.compare_exchange_strong (expected, l))
            return true;
    }
    if (overflowCount < (int) overflow.size())
    {
        overflow[(size_t) overflowCount++] = l;
        return true;
    }
    return false;
}

void SoundEngine::applyChannelState (tsf* s) noexcept
{
    tsf_channel_set_pitchwheel (s, 0, pitchWheel);
    tsf_channel_midi_control (s, 0, 7, ccVolume);
    tsf_channel_midi_control (s, 0, 11, ccExpression);
    tsf_channel_midi_control (s, 0, 10, ccPan);
}

void SoundEngine::swapInPending() noexcept
{
    // Reintenta entregar al hilo de carga los sonidos que no cupieron antes.
    for (int i = overflowCount; --i >= 0;)
    {
        Loaded* l = overflow[(size_t) i];
        overflow[(size_t) i] = nullptr;
        --overflowCount;
        bool placed = false;
        for (auto& slot : retired)
        {
            Loaded* expected = nullptr;
            if (slot.compare_exchange_strong (expected, l)) { placed = true; break; }
        }
        if (! placed) { overflow[(size_t) overflowCount++] = l; break; }
    }

    if (pending.load (std::memory_order_relaxed) == nullptr)
        return;
    if (fading != nullptr && ! retire (fading))
        return;   // sin sitio: se intenta en el siguiente bloque
    fading = nullptr;

    Loaded* next = pending.exchange (nullptr);
    if (next == nullptr)
        return;

    tsf_set_output (next->synth, TSF_STEREO_UNWEAVED, (int) sampleRate.load (std::memory_order_relaxed), 0.0f);
    applyChannelState (next->synth);

    if (current != nullptr)
    {
        tsf_channel_set_sustain (current->synth, 0, 0);
        fading = current;
        fadePos = 0;
    }
    current = next;
    active.store (next->soundIndex);
    playedKey.fill (-1);   // las notas que sonaban se desvanecen con el sonido anterior
}

// ============================================================================
void SoundEngine::handleMidi (const juce::MidiMessage& m, int transpose) noexcept
{
    tsf* s = current != nullptr ? current->synth : nullptr;

    if (m.isNoteOn() || m.isNoteOff())
    {
        const int n = m.getNoteNumber();
        const bool sounding = playedKey[(size_t) n] >= 0;
        // Fairlight envía Note On con velocidad mínima para soltar una nota que suena.
        const bool off = m.isNoteOff() || (sounding && m.getVelocity() <= 1);

        if (sounding && s != nullptr)
            tsf_channel_note_off (s, 0, playedKey[(size_t) n]);
        playedKey[(size_t) n] = -1;

        if (! off)
        {
            const int key = n + transpose;
            if (juce::isPositiveAndBelow (key, 128))
            {
                playedKey[(size_t) n] = key;
                if (s != nullptr)
                    tsf_channel_note_on (s, 0, key, m.getFloatVelocity());
            }
        }
        noteLit[(size_t) n].store (! off, std::memory_order_relaxed);
    }
    else if (m.isPitchWheel())
    {
        pitchWheel = m.getPitchWheelValue();
        if (s != nullptr)
            tsf_channel_set_pitchwheel (s, 0, pitchWheel);
    }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 7)  ccVolume = v;
        if (cc == 11) ccExpression = v;
        if (cc == 10) ccPan = v;
        if (cc == 64) sustainDown = v >= 64;
        if (cc == 121) { pitchWheel = 8192; ccVolume = 100; ccExpression = 127; ccPan = 64; }
        if (cc == 120 || cc == 123)
        {
            allNotesOff (cc == 120);
            return;
        }
        if (s != nullptr && isPassedController (cc))
            tsf_channel_midi_control (s, 0, cc, v);
    }
    else if (m.isProgramChange())
    {
        const int idx = programToSound[(size_t) m.getProgramChangeNumber()];
        if (idx >= 0)
            requested.store (idx, std::memory_order_relaxed);   // el hilo de carga lo recoge
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        allNotesOff (m.isAllSoundOff());
    }
}

void SoundEngine::allNotesOff (bool immediate) noexcept
{
    for (auto* l : { current, fading })
    {
        if (l == nullptr)
            continue;
        tsf_channel_set_sustain (l->synth, 0, 0);
        if (immediate)
            tsf_channel_sounds_off_all (l->synth, 0);
        else
            tsf_channel_note_off_all (l->synth, 0);
    }
    sustainDown = false;
    playedKey.fill (-1);
    for (auto& n : noteLit)
        n.store (false, std::memory_order_relaxed);
}

void SoundEngine::waitForPendingSound (int timeoutMs) noexcept
{
    const auto until = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;
    while (juce::Time::getMillisecondCounter() < until)
    {
        const int want = requested.load();
        if (want < 0 || want == active.load() || want == failed.load())
            break;
        if (pending.load() != nullptr)
        {
            swapInPending();
            if (want == active.load())
                break;
        }
        juce::Thread::sleep (2);
    }
}

// ============================================================================
void SoundEngine::render (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, int transpose) noexcept
{
    swapInPending();

    int pos = 0;
    const int total = out.getNumSamples();
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, total, meta.samplePosition);
        if (at > pos)
        {
            renderRange (out, pos, at - pos);
            pos = at;
        }
        handleMidi (meta.getMessage(), transpose);
    }
    if (pos < total)
        renderRange (out, pos, total - pos);
}

void SoundEngine::renderRange (juce::AudioBuffer<float>& out, int start, int num) noexcept
{
    if (scratch.empty())
        return;
    const int chunk = (int) scratch.size() / 2;
    const int outChannels = out.getNumChannels();
    if (outChannels == 0)
        return;

    while (num > 0)
    {
        const int n = juce::jmin (num, chunk);
        float* l = out.getWritePointer (0, start);
        float* r = outChannels > 1 ? out.getWritePointer (1, start) : nullptr;

        if (current != nullptr)
        {
            tsf_render_float (current->synth, scratch.data(), n, 0);
            const float* sl = scratch.data();
            const float* sr = scratch.data() + n;
            if (r != nullptr)
            {
                juce::FloatVectorOperations::add (l, sl, n);
                juce::FloatVectorOperations::add (r, sr, n);
            }
            else
            {
                juce::FloatVectorOperations::addWithMultiply (l, sl, 0.5f, n);
                juce::FloatVectorOperations::addWithMultiply (l, sr, 0.5f, n);
            }
        }

        if (fading != nullptr)
        {
            tsf_render_float (fading->synth, scratch.data(), n, 0);
            const float* sl = scratch.data();
            const float* sr = scratch.data() + n;
            for (int i = 0; i < n; ++i)
            {
                const float g = fadePos < fadeLen ? 1.0f - (float) fadePos / (float) fadeLen : 0.0f;
                ++fadePos;
                if (r != nullptr) { l[i] += sl[i] * g; r[i] += sr[i] * g; }
                else              { l[i] += 0.5f * (sl[i] + sr[i]) * g; }
            }
            if (fadePos >= fadeLen && retire (fading))
                fading = nullptr;
        }

        start += n;
        num -= n;
    }
}

} // namespace dk
