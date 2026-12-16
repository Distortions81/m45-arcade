#!/usr/bin/env bash
# Ubuntu 24.04 amd64, with SDL2 runtime, Pillow, make, GCC, git and curl.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p tools
cd tools
if [[ ! -e deps/usr/bin/m68k-linux-gnu-as || ! -e deps/usr/include/SDL2/SDL.h ]]; then
    apt-get download binutils-m68k-linux-gnu libsdl2-dev
    for deb in binutils-m68k-linux-gnu_*.deb libsdl2-dev_*.deb; do
        dpkg-deb -x "$deb" deps
    done
fi
if [[ ! -e blastem.tar.gz ]]; then
    curl -fLsS https://www.retrodev.com/blastem/blastem64-1.0.0.tar.gz -o blastem.tar.gz
fi
echo '9e47b68a555e24db5ef5bd77e67967124ac3e28ae04ae32e9f3af3eaecf31860  blastem.tar.gz' | sha256sum -c
tar xzf blastem.tar.gz
rev=594ca2a494104df559a907db7c8f5602a93b2078
if [[ ! -d Nuked-MD ]]; then
    git init Nuked-MD
    git -C Nuked-MD fetch --depth 1 https://github.com/nukeykt/Nuked-MD.git "$rev"
    git -C Nuked-MD checkout --detach FETCH_HEAD
fi
[[ "$(git -C Nuked-MD rev-parse HEAD)" == "$rev" ]]
gcc -O3 -Ideps/usr/include/SDL2 -Ideps/usr/include/x86_64-linux-gnu \
    Nuked-MD/{68k,arbiter,cartridge,controller,fc1004,fm,iochip,md,tmss,vdp,z80,vram,audio,video,savestate}.c \
    -l:libSDL2-2.0.so.0 -o nuked
