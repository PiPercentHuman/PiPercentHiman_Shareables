#!/bin/sh
# Builds port/lantern.dll from src/. Run from the repository root.
set -e
gcc -O2 -shared -static-libgcc -o port/lantern.dll src/lantern.c src/gpu.c -lgdi32 -luser32 -lwinmm
