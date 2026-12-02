#pragma once

#include <juce_graphics/juce_graphics.h>

/** Archivo de tema: colores, tipografía y medidas.
    Identidad visual Don-Key (igual que Don-Key Auto Limiter). Para cambiarla
    basta con tocar este archivo y MJLookAndFeel. */
namespace mj::theme
{
namespace colour
{
    // Paleta Don-Key "Studio Graphite" (la misma de Don-Key Auto Limiter y Binaural 3D):
    // grises neutros, azul Logic para selección, verde Logic para medidores.
    inline const juce::Colour background   { 0xff1e1e1e };   // ventana
    inline const juce::Colour headerBg     { 0xff262626 };   // barra superior
    inline const juce::Colour divider      { 0xff151515 };
    inline const juce::Colour panel        { 0xff2a2a2a };   // tarjetas
    inline const juce::Colour panelOutline { 0xff3a3a3a };
    inline const juce::Colour inset        { 0xff181818 };   // displays, campos, segmentados
    inline const juce::Colour control      { 0xff333333 };   // botones
    inline const juce::Colour controlHover { 0xff3d3d3d };
    inline const juce::Colour textStrong   { 0xffededed };
    inline const juce::Colour text         { 0xffd2d2d2 };
    inline const juce::Colour textDim      { 0xff8b8b8b };
    inline const juce::Colour accent       { 0xff2f8fe8 };   // arcos de perillas, trazos, interruptores
    inline const juce::Colour accentBright { 0xff5aaaf0 };   // texto destacado y teclas iluminadas
    inline const juce::Colour accentDark   { 0xff0067b5 };   // azul Logic: botones y selección
    inline const juce::Colour knobTrack    { 0xff383838 };
    inline const juce::Colour knobBody     { 0xff363636 };
    inline const juce::Colour detent       { 0xff8b8b8b };
    inline const juce::Colour record       { 0xffe0565b };
    inline const juce::Colour recordDark   { 0xff4a2326 };
    inline const juce::Colour good         { 0xff3bc14a };   // verde Logic (medidores)
    inline const juce::Colour warn         { 0xffe0a030 };
    inline const juce::Colour whiteKey     { 0xffe9e9e9 };
    inline const juce::Colour whiteKeyEdge { 0xffc4c4c4 };
    inline const juce::Colour blackKey     { 0xff161616 };
}

namespace font
{
    inline constexpr float title        = 21.0f;
    inline constexpr float version      = 12.0f;
    inline constexpr float sectionTitle = 10.5f;
    inline constexpr float sectionKerning = 0.06f;
    inline constexpr float label        = 11.5f;
    inline constexpr float value        = 10.5f;
    inline constexpr float button       = 12.0f;
    inline constexpr float segment      = 11.0f;
    inline constexpr float small        = 10.5f;
}

namespace size
{
    // Medidas a escala 100 %. La interfaz completa se escala con un transform.
    inline constexpr int baseWidth      = 1000;
    inline constexpr int margin         = 12;
    inline constexpr int gap            = 8;
    inline constexpr int headerHeight   = 52;
    inline constexpr int row1Height     = 142;
    inline constexpr int row2Height     = 152;
    inline constexpr int row3Height     = 156;
    inline constexpr int fxHeight       = 146;
    inline constexpr int recorderHeight = 140;
    inline constexpr int keyboardHeight = 118;

    inline constexpr int sectionHeader  = 28;
    inline constexpr int knob           = 34;
    inline constexpr int labelHeight    = 14;
    inline constexpr int valueHeight    = 13;
    inline constexpr int knobBlock      = knob + labelHeight + valueHeight + 2;
    inline constexpr int segmentHeight  = 22;
    inline constexpr float cornerRadius = 6.0f;
    inline constexpr float smallRadius  = 5.0f;
}
} // namespace mj::theme
