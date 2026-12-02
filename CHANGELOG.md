# Changelog

## 0.1.1 — 2026-12-02

- Grand Piano y Bright Grand ya no suenan apagados: se fijan sus moduladores de filtro (velocidad → envolvente de filtro), que TinySoundFont ignora. Los demás sonidos no cambian.
- La compilación vuelve a copiar los sonidos al bundle cuando cambian.

## 0.1.0 — 2026-12-02

Primera versión.

- Instrumento VST3 General MIDI: 128 sonidos GM y 8 kits de batería (MuseScore_General 0.2, licencia MIT).
- Un sonido a la vez: menú de **Familia** (izquierda) y de **Sonido** (derecha), con botones anterior / siguiente.
- Cada sonido es un archivo propio dentro del bundle: sólo se carga en memoria el que se usa (el piano, el más grande, ~200 MB; la mayoría, menos de 20 MB). Varias instancias con el mismo sonido comparten memoria.
- Carga en segundo plano y cambio de sonido sin clics (fundido de 30 ms).
- Responde a Program Change, pitch bend, sustain (CC64), volumen (CC7), expresión (CC11), panorama (CC10), All Notes Off / All Sound Off. Note On con velocidad ≤ 1 sobre una nota que suena = Note Off (Fairlight).
- Reverb, Transponer (±24 st) y Volumen.
- Teclado en pantalla y del computador (A S D F… / Z X), escala de la interfaz 75–150 %.
- Identidad Don-Key (como Don-Key Synth): paleta Studio Graphite, logo, "by Manuel Camargo", créditos y licencias en ⓘ.
- macOS universal (arm64 + x86_64, macOS 11+), Windows x64 y Linux x64 (CI). pluginval nivel 10.
