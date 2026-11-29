#!/bin/sh
# Builds port/lantern.dll from src/ (MinGW-w64 gcc).
cd "$(dirname "$0")/.."
gcc -O2 -ffp-contract=off -fno-fast-math -Wall -shared -static-libgcc -o port/lantern.dll src/lantern.c src/gpu.c \
    -luser32 -lgdi32 -lwinmm -Wl,--out-implib,src/liblantern.a.tmp && rm -f src/liblantern.a.tmp
