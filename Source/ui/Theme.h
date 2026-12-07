#pragma once

#include <juce_graphics/juce_graphics.h>

/** Archivo de tema: colores, tipografía y medidas.
    Identidad visual hardware Don-Key (alineada con Don-Key Drums, Bass y Piano):
    chasis carbón metálico, laterales de madera cálida y acentos ámbar/dorado. */
namespace mj::theme
{
namespace colour
{
    // Chasis y paneles metálicos oscuros
    inline const juce::Colour background   { 0xff121317 };   // fondo principal del chasis
    inline const juce::Colour headerBg     { 0xff1c1e24 };   // barra superior
    inline const juce::Colour headerTop    { 0xff282b33 };
    inline const juce::Colour headerBot    { 0xff14161a };
    inline const juce::Colour divider      { 0xff07080a };
    inline const juce::Colour panel        { 0xff1b1d23 };   // tarjetas / racks
    inline const juce::Colour panelHi      { 0xff252830 };
    inline const juce::Colour panelOutline { 0xff32353f };
    inline const juce::Colour inset        { 0xff0d0e12 };   // pantalla OLED, campos hundidos
    inline const juce::Colour control      { 0xff292c34 };   // botones
    inline const juce::Colour controlHover { 0xff343842 };

    // Madera cálida de estudio (laterales del chasis y bloques del teclado)
    inline const juce::Colour woodLight    { 0xff7a4726 };
    inline const juce::Colour woodMid      { 0xff4c2914 };
    inline const juce::Colour woodDark     { 0xff2b150a };
    inline const juce::Colour woodEdge     { 0xff160a04 };

    // Tipografía
    inline const juce::Colour textStrong   { 0xfff2eee6 };
    inline const juce::Colour text         { 0xffd6d1c7 };
    inline const juce::Colour textDim      { 0xff8b867d };

    // Acento hardware Ámbar / Dorado (arcos, LEDs, selección)
    inline const juce::Colour accent       { 0xffe89d3c };
    inline const juce::Colour accentBright { 0xffffc46b };
    inline const juce::Colour accentGlow   { 0x55ff9933 };
    inline const juce::Colour accentDark   { 0xff6e4314 };
    inline const juce::Colour knobTrack    { 0xff0c0d10 };
    inline const juce::Colour knobBody     { 0xff2c2f37 };
    inline const juce::Colour detent       { 0xff9a958c };

    // Estados y medidores LED
    inline const juce::Colour record       { 0xffe8564a };
    inline const juce::Colour recordDark   { 0xff4a201d };
    inline const juce::Colour good         { 0xff4cc46a };
    inline const juce::Colour warn         { 0xffe8b04a };
    inline const juce::Colour ledRed       { 0xffe8503c };

    // Teclado realista (fieltro carmesí + marfil cálido + ébano)
    inline const juce::Colour feltRed      { 0xff6e1819 };
    inline const juce::Colour whiteKeyTop  { 0xfff7f3ea };
    inline const juce::Colour whiteKeyBot  { 0xffe2dbcc };
    inline const juce::Colour whiteKeyLip  { 0xffc6bda6 };
    inline const juce::Colour whiteKey     { 0xffeae4d7 };
    inline const juce::Colour whiteKeyEdge { 0xff2a2621 };
    inline const juce::Colour blackKeyTop  { 0xff2c2a27 };
    inline const juce::Colour blackKey     { 0xff11100f };
}

namespace font
{
    inline constexpr float title          = 20.5f;
    inline constexpr float version        = 11.5f;
    inline constexpr float sectionTitle   = 10.5f;
    inline constexpr float sectionKerning = 0.08f;
    inline constexpr float label          = 11.5f;
    inline constexpr float value          = 10.5f;
    inline constexpr float button         = 12.0f;
    inline constexpr float segment        = 11.0f;
    inline constexpr float small          = 10.5f;
}

namespace size
{
    inline constexpr int woodCheek      = 16;
    inline constexpr int margin         = 12;
    inline constexpr int gap            = 10;
    inline constexpr int headerHeight   = 64;
    inline constexpr int footerHeight   = 24;
    inline constexpr int keyboardHeight = 148;

    inline constexpr int sectionHeader  = 28;
    inline constexpr int knob           = 44;
    inline constexpr int labelHeight    = 14;
    inline constexpr int valueHeight    = 14;
    inline constexpr int segmentHeight  = 22;
    inline constexpr float cornerRadius = 6.0f;
    inline constexpr float smallRadius  = 4.5f;
}
} // namespace mj::theme
