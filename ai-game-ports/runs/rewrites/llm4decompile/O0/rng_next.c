#include "ghidra_types.h"
uint32_t rng_next(uint32_t *s) {
    return (*s = *s * 1664525u + 1013904223u) >> 8;
}
# 128 "/scratch/repos/new/home/jordi_armengol_estape/c-scraper/outputs/2022-01-22/02-19-57/repos/kkaaii/beacon/refs/heads/master/beacon.h"
int clampi(int v, int lo, int hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

int sign(int v) {
    return v < 0 ? -1 : v > 0 ? 1 : 0;
}
