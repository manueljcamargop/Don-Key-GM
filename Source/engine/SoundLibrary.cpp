#include "SoundLibrary.h"
#include "DonKeyGMData.h"

namespace dk
{

SoundLibrary::SoundLibrary()
{
    const auto json = juce::JSON::parse (juce::String::fromUTF8 (DonKeyGMData::catalog_json, DonKeyGMData::catalog_jsonSize));
    if (auto* fams = json.getProperty ("families", {}).getArray())
    {
        for (const auto& f : *fams)
        {
            Family family;
            family.name = f.getProperty ("name", {}).toString();
            if (auto* list = f.getProperty ("sounds", {}).getArray())
            {
                for (const auto& s : *list)
                {
                    Sound sound;
                    sound.name = s.getProperty ("name", {}).toString();
                    sound.file = s.getProperty ("file", {}).toString();
                    sound.bank = (int) s.getProperty ("bank", 0);
                    sound.program = (int) s.getProperty ("program", 0);
                    sound.family = (int) families.size();
                    sound.indexInFamily = (int) family.sounds.size();
                    family.sounds.push_back ((int) sounds.size());
                    sounds.push_back (sound);
                }
            }
            families.push_back (std::move (family));
        }
    }
    jassert (! sounds.empty());
}

int SoundLibrary::find (int bank, int program) const noexcept
{
    for (size_t i = 0; i < sounds.size(); ++i)
        if (sounds[i].bank == bank && sounds[i].program == program)
            return (int) i;
    return -1;
}

juce::File SoundLibrary::getSoundsFolder()
{
    // El binario está en <bundle>/Contents/<plataforma>/; los recursos, en Contents/Resources.
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    auto folder = exe.getParentDirectory().getParentDirectory().getChildFile ("Resources").getChildFile ("Sounds");

    // Durante el desarrollo (pruebas) se usa la carpeta del repositorio.
    if (! folder.isDirectory())
        if (auto env = juce::SystemStats::getEnvironmentVariable ("DONKEYGM_SOUNDS", {}); env.isNotEmpty())
            folder = juce::File (env);
    return folder;
}

juce::File SoundLibrary::getFile (int soundIndex) const
{
    if (! juce::isPositiveAndBelow (soundIndex, (int) sounds.size()))
        return {};
    return getSoundsFolder().getChildFile (sounds[(size_t) soundIndex].file);
}

} // namespace dk
