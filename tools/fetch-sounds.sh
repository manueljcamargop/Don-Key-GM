#!/bin/sh
# Descarga MuseScore_General.sf3 (MIT), comprueba su SHA-256 y lo divide en un
# archivo por sonido en Resources/Sounds (lo que va dentro del plugin).
# Uso: tools/fetch-sounds.sh
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
URL="https://ftp.osuosl.org/pub/musescore/soundfont/MuseScore_General/MuseScore_General.sf3"
SHA256="5b85b6c2c61d10b2b91cddd41efcce7b25cd31c8271d511c73afafbef20b6fa3"
SRC="$ROOT/soundfont-src/MuseScore_General.sf3"

mkdir -p "$ROOT/soundfont-src"
if [ ! -f "$SRC" ]; then
    echo "Descargando MuseScore_General.sf3 (40 MB)…"
    curl -fL --retry 5 --retry-delay 5 -o "$SRC.part" "$URL"
    mv "$SRC.part" "$SRC"
fi

if command -v sha256sum >/dev/null 2>&1; then
    GOT="$(sha256sum "$SRC" | cut -d' ' -f1)"
else
    GOT="$(shasum -a 256 "$SRC" | cut -d' ' -f1)"
fi
[ "$GOT" = "$SHA256" ] || { echo "SHA-256 distinto: $GOT"; rm -f "$SRC"; exit 1; }

PY="$(command -v python3 || command -v python)"
"$PY" -I "$ROOT/tools/split_soundfont.py" "$SRC" "$ROOT/Resources/Sounds"
