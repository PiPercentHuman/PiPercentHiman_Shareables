#include "ghidra_types.h"
void make_world(World *w, uint32_t seed)
{
    int i, j;
    w->nboats = 0;
    w->beam = 2;
    w->width = 2;
    w->rng = seed ? seed : 1;
    w->saved = 0;
    w->lost = 0;
    w->ticks = 0;
    for (i = 0; i < H; ++i) {
        for (j = 0; j < W; ++j) {
            w->rng = w->rng * 1664525 + 1013904223;
            w->map[i][j] = (w->rng >> 8) % 3;
        }
    }
    w->map[H - 1][W - 1] = 2;
    w->map[H - 1][W - 2] = 2;
    w->map[H - 2][W - 1] = 2;
}
