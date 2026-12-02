#!/bin/sh
# Empaqueta Don-Key GM para Debian/Ubuntu/Linux Mint (requiere build-linux/).
# El plugin (con sus sonidos dentro del bundle) queda en /usr/lib/vst3/Don-Key GM.vst3.
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(sed -n 's/^project(DonKeyGM VERSION \([0-9.]*\).*/\1/p' "$ROOT/CMakeLists.txt")"
VST3="$ROOT/build-linux/DonKeyGM_artefacts/Release/VST3/Don-Key GM.vst3"
SO="$VST3/Contents/x86_64-linux/Don-Key GM.so"
OUT="$ROOT/dist"
P="$OUT/deb-work"

[ -n "$VERSION" ] || { echo "No se pudo leer la versión de CMakeLists.txt"; exit 1; }
[ -f "$SO" ] || { echo "Falta $SO (compila primero)"; exit 1; }
[ -f "$VST3/Contents/Resources/Sounds/000-000.sf3" ] || { echo "Faltan los sonidos en el bundle (tools/fetch-sounds.sh)"; exit 1; }

rm -rf "$P"
mkdir -p "$P/usr/lib/vst3" "$P/usr/share/doc/don-key-gm" "$P/DEBIAN"
cp -R "$VST3" "$P/usr/lib/vst3/"
strip --strip-unneeded "$P/usr/lib/vst3/Don-Key GM.vst3/Contents/x86_64-linux/Don-Key GM.so" || true
cp "$ROOT/LICENSE" "$P/usr/share/doc/don-key-gm/copyright"
cp "$ROOT/data/CREDITS.txt" "$P/usr/share/doc/don-key-gm/CREDITS.txt"
cp -R "$ROOT/licenses" "$P/usr/share/doc/don-key-gm/licenses"

SIZE="$(du -sk "$P" | cut -f1)"
cat > "$P/DEBIAN/control" <<CTRL
Package: don-key-gm
Version: $VERSION
Section: sound
Priority: optional
Architecture: amd64
Depends: libc6, libstdc++6, libfreetype6, libfontconfig1, libasound2 | libasound2t64
Installed-Size: $SIZE
Maintainer: Manuel Camargo (Don-Key)
Homepage: https://github.com/manueljcamargop/Don-Key-GM
Description: Don-Key GM: instrumento VST3 General MIDI (un sonido a la vez)
 128 sonidos General MIDI y 8 kits de batería de MuseScore_General (MIT),
 con selector por familia y sonido. by Manuel Camargo.
CTRL

chmod -R a+rX,go-w "$P"
find "$P" -type d -exec chmod 755 {} +
mkdir -p "$OUT"
DEB="$OUT/don-key-gm_${VERSION}_amd64.deb"
dpkg-deb --root-owner-group --build "$P" "$DEB" > /dev/null
rm -rf "$P"
echo "Paquete: $DEB ($(du -h "$DEB" | cut -f1))"
