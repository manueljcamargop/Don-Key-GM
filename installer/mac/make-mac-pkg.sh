#!/bin/bash
# Crea el instalador de macOS de Don-Key GM:  dist/Don-Key GM <versión> (Mac).pkg
#
# Uso:   installer/mac/make-mac-pkg.sh [carpeta-de-build]      (por defecto: build-mac)
#
# Instala "Don-Key GM.vst3" en /Library/Audio/Plug-Ins/VST3 (todos los usuarios)
# y quita versiones anteriores para que el DAW no vea el plugin dos veces.
#
# FIRMA (opcional, requiere el Apple Developer Program). Si defines estas variables,
# el plugin y el .pkg se firman y el .pkg se notariza, y macOS lo instala sin avisos:
#   DEVID_APP="Developer ID Application: Tu Nombre (TEAMID)"
#   DEVID_INSTALLER="Developer ID Installer: Tu Nombre (TEAMID)"
#   NOTARY_PROFILE="donkey-notary"   # creado una vez con: xcrun notarytool store-credentials
# Sin ellas se genera un .pkg sin firmar (macOS pedirá permiso al abrirlo).

set -euo pipefail
export COPYFILE_DISABLE=1   # sin archivos "._" de macOS dentro del paquete

ROOT_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD_DIR="${1:-$ROOT_DIR/build-mac}"
NAME="Don-Key GM"
BUNDLE_ID="com.mj.donkeygm"
PKG_ID="com.mj.donkeygm.vst3"
VERSION="$(sed -nE 's/^project\(DonKeyGM VERSION ([0-9.]+).*/\1/p' "$ROOT_DIR/CMakeLists.txt")"
VST3="$BUILD_DIR/DonKeyGM_artefacts/Release/VST3/$NAME.vst3"
OUT_DIR="$ROOT_DIR/dist"
OUT="$OUT_DIR/$NAME $VERSION (Mac).pkg"

[ -d "$VST3" ] || { echo "No existe $VST3 — compila primero (cmake --build build-mac)."; exit 1; }
BUILT_VERSION="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$VST3/Contents/Info.plist")"
[ "$BUILT_VERSION" = "$VERSION" ] || { echo "El .vst3 compilado es $BUILT_VERSION pero CMakeLists dice $VERSION: recompila."; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/root" "$WORK/scripts" "$WORK/resources" "$OUT_DIR"

# 1) Copia limpia del plugin (sin atributos extendidos ni recursos).
ditto --norsrc --noextattr --noacl "$VST3" "$WORK/root/$NAME.vst3"

# 2) Firma del plugin: Developer ID si está disponible; si no, ad-hoc.
if [ -n "${DEVID_APP:-}" ]; then
    codesign --force --deep --options runtime --timestamp --sign "$DEVID_APP" "$WORK/root/$NAME.vst3"
else
    codesign --force --deep --sign - "$WORK/root/$NAME.vst3"
fi
# Quita atributos extendidos. (macOS 15+ protege "com.apple.provenance": pkgbuild lo lista
# como entradas "._" del payload, pero al instalar vuelve a ser un atributo, no un archivo.)
xattr -cr "$WORK/root" 2>/dev/null || true
codesign --verify --deep --strict "$WORK/root/$NAME.vst3"

# 3) Antes de instalar: quita versiones anteriores (nombre viejo y copias en la carpeta del usuario).
cat > "$WORK/scripts/preinstall" <<'EOF'
#!/bin/bash
SYS="/Library/Audio/Plug-Ins/VST3"
rm -rf "$SYS/Don-Key GM.vst3"
USER_NAME="$(stat -f%Su /dev/console 2>/dev/null || true)"
if [ -n "$USER_NAME" ] && [ "$USER_NAME" != "root" ]; then
    USR="/Users/$USER_NAME/Library/Audio/Plug-Ins/VST3"
    rm -rf "$USR/Don-Key GM.vst3"
fi
exit 0
EOF
chmod +x "$WORK/scripts/preinstall"

# 4) Paquete de componente (no reubicable: siempre va a /Library/Audio/Plug-Ins/VST3).
pkgbuild --analyze --root "$WORK/root" "$WORK/component.plist" >/dev/null
/usr/libexec/PlistBuddy -c "Delete :0:BundleIsRelocatable" "$WORK/component.plist" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Add :0:BundleIsRelocatable bool false" "$WORK/component.plist"
pkgbuild --root "$WORK/root" --component-plist "$WORK/component.plist" \
         --identifier "$PKG_ID" --version "$VERSION" \
         --install-location "/Library/Audio/Plug-Ins/VST3" \
         --scripts "$WORK/scripts" "$WORK/component.pkg" >/dev/null

# 5) Instalador con bienvenida y licencia.
cp "$ROOT_DIR/LICENSE" "$WORK/resources/License.txt"
cat > "$WORK/resources/Welcome.txt" <<EOF
$NAME $VERSION
by Manuel Camargo

Instrumento VST3 General MIDI: 128 sonidos y 8 baterías, un sonido a la vez.

Se instalará "$NAME.vst3" en /Library/Audio/Plug-Ins/VST3 (todos los usuarios).
Si tenías una versión anterior, se reemplaza.

Después de instalar, abre tu DAW (REAPER, DaVinci Resolve…) y vuelve a escanear los plugins.

Software libre bajo la licencia AGPLv3. Código fuente:
https://github.com/manueljcamargop/Don-Key-GM
EOF

cat > "$WORK/Distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$NAME $VERSION</title>
    <welcome file="Welcome.txt"/>
    <license file="License.txt"/>
    <options customize="never" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <domains enable_localSystem="true" enable_currentUserHome="false" enable_anywhere="false"/>
    <volume-check>
        <allowed-os-versions><os-version min="11.0"/></allowed-os-versions>
    </volume-check>
    <choices-outline><line choice="vst3"/></choices-outline>
    <choice id="vst3" visible="false"><pkg-ref id="$PKG_ID"/></choice>
    <pkg-ref id="$PKG_ID" version="$VERSION" onConclusion="none">component.pkg</pkg-ref>
</installer-gui-script>
EOF

rm -f "$OUT"
if [ -n "${DEVID_INSTALLER:-}" ]; then
    productbuild --distribution "$WORK/Distribution.xml" --resources "$WORK/resources" \
                 --package-path "$WORK" --sign "$DEVID_INSTALLER" --timestamp "$OUT"
else
    productbuild --distribution "$WORK/Distribution.xml" --resources "$WORK/resources" \
                 --package-path "$WORK" "$OUT"
fi

# 6) Notarización (solo con firma Developer ID y un perfil de notarytool).
if [ -n "${DEVID_INSTALLER:-}" ] && [ -n "${NOTARY_PROFILE:-}" ]; then
    xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$OUT"
    spctl --assess --type install -vv "$OUT"
    echo "Firmado y notarizado: macOS lo instalará sin avisos."
else
    echo "Aviso: .pkg SIN firmar. macOS pedirá permiso (clic derecho > Abrir, o Privacidad y seguridad)."
fi

echo "Listo: $OUT"
