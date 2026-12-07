#pragma once

/** Etiquetas visibles de la interfaz, centralizadas (UTF-8: convertir con str()). */
#include <juce_core/juce_core.h>

namespace mj::text
{
    inline juce::String str (const char* utf8) { return juce::String::fromUTF8 (utf8); }

    inline constexpr auto productName   = "Don-Key GM";
    inline constexpr auto versionPrefix = "v";

    // Parámetros
    inline constexpr auto volumeName    = "Volume";
    inline constexpr auto reverbName    = "Reverb";
    inline constexpr auto transposeName = "Transpose";
    inline constexpr auto masterVolume  = "MASTER";
    inline constexpr auto reverb        = "Reverb";
    inline constexpr auto transpose     = "Transponer";

    // Selector de sonido
    inline constexpr auto soundSection    = "M\xc3\xb3" "dulo de Sonido GM";
    inline constexpr auto settingsSection = "Ambiente y Tono";
    inline constexpr auto family          = "Familia";
    inline constexpr auto sound           = "Sonido";
    inline constexpr auto prevSoundTip    = "Sonido anterior";
    inline constexpr auto nextSoundTip    = "Sonido siguiente";
    inline constexpr auto loading         = "Cargando\xe2\x80\xa6";
    inline constexpr auto missingFile     = "No se encontr\xc3\xb3 el archivo de este sonido. Reinstala Don-Key GM.";
    inline constexpr auto programPrefix   = "Programa GM ";
    inline constexpr auto drumKitInfo     = "Bater\xc3\xad" "a GM (kit ";
    inline constexpr auto programChangeHint = "Responde a Program Change MIDI";
    inline constexpr auto statusReady     = "LISTO";
    inline constexpr auto statusLoading   = "CARGANDO";
    inline constexpr auto statusMissing   = "SIN ARCHIVO";

    // Teclado
    inline constexpr auto computerKeyboardActive   = "Teclado del computador activo";
    inline constexpr auto computerKeyboardInactive = "Haz clic en el plugin para tocar con el teclado del computador";
    inline constexpr auto octaveDownTip = "Bajar una octava (Z)";
    inline constexpr auto octaveUpTip   = "Subir una octava (X)";
    inline constexpr auto scaleTip      = "Tama\xc3\xb1o de la interfaz";

    // Marca y créditos
    inline constexpr auto byAuthor     = "by Manuel Camargo";
    inline constexpr auto aboutTip     = "Acerca de y licencias";
    inline constexpr auto aboutSource  = "C\xc3\xb3" "digo fuente";
    inline constexpr auto aboutLicense = "Licencia AGPLv3";
    inline constexpr auto aboutClose   = "Cerrar";
}
