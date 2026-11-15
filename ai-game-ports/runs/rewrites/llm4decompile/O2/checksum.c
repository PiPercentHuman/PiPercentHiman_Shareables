#include "ghidra_types.h"
uint32_t checksum(const World *w) {
    uint32_t h = 0x811c9dc5;
    for (int i = 0; i < w->nboats; ++i) {
        Boat b = w->boats[i];
        h ^= (b.x << 8) | b.y;
        h ^= (b.dx << 8) | b.dy;
        h ^= (b.alive << 8) | b.home;
        h *= 0x01000193;
    }
    h ^= w->beam;
    h ^= w->width;
    h ^= w->rng;
    h ^= w->saved;
    h ^= w->lost;
    h ^= w->ticks;
    return h;
}
