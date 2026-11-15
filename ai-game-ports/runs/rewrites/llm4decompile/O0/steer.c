#include "ghidra_types.h"
void steer(World *w, Boat *b) {
    if (beam_hits(w, b->x, b->y)) {
        b->dy = 0;
        b->dx = sign(8 - b->y);
    } else if (rng_next(&w->rng) % 5 == 0) {
        b->dx = rng_next(&w->rng) % 3 - 1;
    }
}
