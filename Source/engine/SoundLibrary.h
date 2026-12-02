#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace dk
{

/** Catálogo de sonidos (familias General MIDI + baterías).
    Se lee de catalog.json, embebido en el binario; los archivos .sf3 de cada
    sonido están en <bundle>/Contents/Resources/Sounds/. */
class SoundLibrary
{
public:
    struct Sound
    {
        juce::String name, file;
        int bank = 0, program = 0;
        int family = 0, indexInFamily = 0;
    };

    struct Family
    {
        juce::String name;
        std::vector<int> sounds;   // índices en getSounds()
    };

    SoundLibrary();

    const std::vector<Family>& getFamilies() const noexcept { return families; }
    const std::vector<Sound>&  getSounds() const noexcept   { return sounds; }

    /** Índice del sonido con ese banco y programa, o -1. */
    int find (int bank, int program) const noexcept;
    int getDefaultSound() const noexcept { return juce::jmax (0, find (0, 0)); }

    /** Identificador estable (banco * 128 + programa), usado en el estado guardado. */
    static int idOf (const Sound& s) noexcept { return s.bank * 128 + s.program; }

    /** Carpeta con los .sf3 (dentro del bundle; en desarrollo, DONKEYGM_SOUNDS). */
    static juce::File getSoundsFolder();
    juce::File getFile (int soundIndex) const;

private:
    std::vector<Family> families;
    std::vector<Sound> sounds;
};

} // namespace dk
