# Don-Key GM

*by Manuel Camargo* · plugins **Don-Key**

Instrumento virtual **VST3** General MIDI, gratis y de código abierto, para **macOS, Windows y Linux**. Toca **un sonido a la vez**: a la izquierda eliges la **familia** (Pianos, Guitarras, Cuerdas, Metales, Baterías…) y a la derecha el **sonido** de esa familia.

Estado actual: ver [CHANGELOG.md](CHANGELOG.md).

## Sonidos

**MuseScore_General 0.2** (licencia MIT): los 128 programas General MIDI y 8 kits de batería GS (Standard, Room, Power, Electronic, TR-808, Jazz, Brush, Orchestra). Es la evolución de FluidR3 (Frank Wen) hecha por S. Christian Collins para MuseScore, con varias muestras nuevas de origen documentado (por ejemplo, el piano "Splendid Grand", de dominio público). Se eligió por ser el banco GM libre de mejor calidad **con licencia clara para redistribuir**; GeneralUser GS suena muy bien, pero su autor advierte que no puede garantizar el origen de todas sus muestras.

El banco se divide en un archivo `.sf3` por sonido (`tools/split_soundfont.py`), sin cambiar las muestras. Así el plugin sólo carga en memoria el sonido elegido.

Autoría y licencias: [data/CREDITS.txt](data/CREDITS.txt) (también en el botón **ⓘ**) y la carpeta [licenses/](licenses/).

## Uso rápido

- **Familia / Sonido**: menús desplegables; **‹ ›** pasan al sonido anterior o siguiente. Cambiar de familia carga su primer sonido.
- **Program Change** MIDI también cambia el sonido (banco 0).
- **Ajustes**: Reverb y Transponer (±24 semitonos). **Volumen** arriba a la derecha.
- **Teclado del computador**: haz clic en el plugin. A S D F G H J K L = teclas blancas, W E T Y U O P = negras, Z / X = octava. En REAPER, si las teclas activan atajos, activa *Send all keyboard input to plugin* en el menú del FX.
- **Doble clic** en una perilla = valor por defecto. **Escala** de la interfaz: botón junto al nombre.

## Instalación

| Sistema | Instalador | Carpeta del plugin |
|---|---|---|
| macOS 11+ (Apple Silicon e Intel) | `Don-Key GM 0.1.0 (Mac).pkg` | `/Library/Audio/Plug-Ins/VST3/` |
| Windows 10/11 x64 | `Don-Key GM 0.1.0 (Windows x64) Instalador.exe` | `C:\Program Files\Common Files\VST3\` |
| Linux x64 (Ubuntu, Mint, Debian) | `sudo apt install ./don-key-gm_0.1.0_amd64.deb` | `/usr/lib/vst3/` |

También se puede copiar la carpeta `Don-Key GM.vst3` a mano: los sonidos van **dentro** del bundle (`Contents/Resources/Sounds`). Después, vuelve a escanear plugins en el DAW.

macOS: sin firma de Apple Developer, al abrir el `.pkg` haz clic derecho → **Abrir**. Si copiaste el `.vst3` descargado de internet:

```bash
xattr -dr com.apple.quarantine "/Library/Audio/Plug-Ins/VST3/Don-Key GM.vst3"
```

## Compilar

Requisitos: CMake 3.22+, Git, Python 3 y curl. macOS: Xcode o Command Line Tools. Windows: Visual Studio 2022 (*Desktop development with C++*). Linux: ver `tools/build-linux.sh --deps`.

```bash
git clone --recurse-submodules https://github.com/manueljcamargop/Don-Key-GM.git
```

Descargar el banco (40 MB, se comprueba su SHA-256) y dividirlo en `Resources/Sounds/`:

```bash
tools/fetch-sounds.sh
```

### macOS (universal)

```bash
cmake -S . -B build-mac -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build-mac
```

Resultado: `build-mac/DonKeyGM_artefacts/Release/VST3/Don-Key GM.vst3` (firmado ad-hoc). Instalador: `installer/mac/make-mac-pkg.sh` (firma y notarización opcionales, ver el script).

### Windows x64

```bash
cmake -B build -G "Visual Studio 17 2022" -A x64
```

```bash
cmake --build build --config Release
```

Runtime estático (`/MT`): no requiere redistributables. Instalador: Inno Setup con `installer/DonKeyGM.iss`.

### Linux x64

```bash
tools/build-linux.sh --deps
```

Genera `dist/don-key-gm_<versión>_amd64.deb`.

### Integración continua

`.github/workflows/build.yml` compila en macOS, Windows y Linux, ejecuta las pruebas y pluginval (nivel 10), y deja como artefactos el `.vst3` de cada sistema, el instalador `.exe` y el `.deb`.

### Pruebas

```bash
./build-mac/DonKeyGMTests_artefacts/Release/DonKeyGMTests
```

Carga y toca los 136 sonidos (sin NaN, con nivel razonable), silencio tras el release, regla de Fairlight, Program Change, cambio de sonido sin saltos y estado guardado/restaurado. Herramientas: `--snapshot captura.png` (imagen de la interfaz) y `--render demo.wav` (escala con 14 sonidos).

## Estructura

```
CMakeLists.txt          Proyecto y versión (único lugar donde se define)
Source/
  PluginProcessor.*     Parámetros, estado, MIDI, reverb y volumen
  PluginEditor.*        Interfaz: barra superior, selector de sonido, ajustes, teclado
  engine/SoundEngine.*  Reproductor (TinySoundFont), carga en segundo plano sin bloqueos
  engine/SoundLibrary.* Catálogo de familias y sonidos
  ui/                   Capa visual compartida con Don-Key Synth (tema, perillas, teclado, créditos)
third_party/            TinySoundFont (MIT) y stb_vorbis (dominio público / MIT)
tools/                  División del banco, descarga, compilación y .deb de Linux
Resources/Sounds/       catalog.json (+ los .sf3 generados)
installer/              Instaladores de macOS y Windows
```

## Licencia

Copyright © 2026 Manuel Camargo.

Don-Key GM es **software libre** bajo la **GNU Affero General Public License v3.0 (AGPLv3)**. Ver [LICENSE](LICENSE). Cualquiera puede usarlo gratis, estudiarlo, modificarlo y compartirlo; quien lo distribuya (original o modificado) debe hacerlo con la misma licencia y entregando el código fuente. La música que hagas con él es tuya.

Componentes de terceros: JUCE 8 (AGPLv3), VST3 SDK (MIT; VST es marca registrada de Steinberg Media Technologies GmbH), TinySoundFont (MIT), stb_vorbis (dominio público / MIT), MuseScore_General (MIT).
