#include "ghidra_types.h"
uint32_t play(uint32_t seed, const char *inputs) {
    World w;
    make_world(&w, seed);
    for (int i = 0; i < MAX_BOATS; ++i) {
        Boat *b = &w.boats[i];
        b->x = (i * 3 + 1) % W;
        b->y = (i * 7 + 1) % H;
        b->dx = 0;
        b->dy = 1;
        b->alive = 1;
        w.map[b->y][b->x] = 0;
    }
    while (*inputs) {
        step(&w, *inputs++);
    }
    uint32_t h = 2166136261u;
    for (int i = 0; i < w.nboats; ++i) {
        Boat *b = &w.boats[i];
        h = (h ^ b->x) * 16777619u;
        h = (h ^ b->y) * 16777619u;
        h = (h ^ b->dx) * 16777619u;
        h = (h ^ b->dy) * 16777619u;
    }
    h = (h ^ w.beam) * 16777619u;
    h = (h ^ w.width) * 16777619u;
    h = (h ^ w.rng) * 16777619u;
    return h;
}
