#!/usr/bin/env bash
# Add the cross compiler alongside Jet Run's local 68000 assembler.
set -euo pipefail
cd "$(dirname "$0")"
if [[ ! -x ../tools/nuked || ! -x ../tools/blastem64-1.0.0/blastem || ! -x ../tools/deps/usr/bin/m68k-linux-gnu-as ]]; then
    bash ../setup.sh
fi
cd ../tools
if [[ ! -x deps/usr/bin/m68k-linux-gnu-gcc-13 || ! -x deps/usr/libexec/gcc-cross/m68k-linux-gnu/13/cc1 ]]; then
    apt-get download gcc-13-m68k-linux-gnu cpp-13-m68k-linux-gnu libgcc-13-dev-m68k-cross
    for f in gcc-13-m68k-linux-gnu_*.deb cpp-13-m68k-linux-gnu_*.deb libgcc-13-dev-m68k-cross_*.deb; do
        dpkg-deb -x "$f" deps
    done
fi
