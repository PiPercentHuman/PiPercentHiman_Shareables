#include "ghidra_types.h"
void make_world(World *w, uint32_t seed)
{
    int i, j;
    w->rng = seed ? seed : 1;
    w->beam = 0;
    w->width = 2;
    w->nboats = 0;
    w->saved = w->lost = w->ticks = 0;
    for (i = 0; i < H; ++i) {
        for (j = 0; j < W; ++j) {
            w->map[i][j] = rng_next(&w->rng) % 11 == 0;
        }
    }
    for (i = 7; i < 10; ++i) {
        w->map[i][0] = 2;
    }
}
