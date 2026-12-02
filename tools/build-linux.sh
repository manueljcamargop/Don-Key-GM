#!/bin/sh
# Compila Don-Key GM en Linux (Ubuntu 22.04+/Debian 12+/Linux Mint 21+) y arma el .deb.
# Uso: tools/build-linux.sh [--deps]
#   --deps   instala antes las dependencias con apt (pide la contraseña de sudo)
set -eu

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

if [ "${1:-}" = "--deps" ]; then
    sudo apt-get update
    sudo apt-get install -y build-essential cmake ninja-build pkg-config git dpkg-dev curl python3 \
        libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev \
        libfreetype-dev libfontconfig1-dev libgl1-mesa-dev
fi

git submodule update --init --recursive
[ -f Resources/Sounds/000-000.sf3 ] || tools/fetch-sounds.sh

# Con pocos núcleos y 8 GB de RAM, -j2 evita quedarse sin memoria.
JOBS="${JOBS:-2}"
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux -j "$JOBS"

tools/make-deb.sh

echo
echo "Para instalar:  sudo apt install ./dist/don-key-gm_*_amd64.deb"
