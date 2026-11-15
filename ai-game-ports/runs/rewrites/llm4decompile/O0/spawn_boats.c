#include "ghidra_types.h"
void spawn_boats(World *w, int n) {
    for (int i = 0; i < n && w->nboats < MAX_BOATS; ++i) {
        Boat *b = &w->boats[w->nboats++];
        b->x = 24 - (rng_next(&w->rng) & 3);
        b->y = rng_next(&w->rng) & 15;
        b->dx = (rng_next(&w->rng) % 3) - 1;
        b->dy = 0;
        b->alive = 1;
        b->home = 0;
        w->map[b->y][b->x] = 0;
    }
}
