#include "ghidra_types.h"
void spawn_boats(World *w, int n) {
    for (; n > 0 && w->nboats < MAX_BOATS; n--) {
        Boat *b = &w->boats[w->nboats++];
        b->alive = 255;
        b->x = 24 - (w->rng = (214013 * w->rng + 2531011) * (w->rng = (214013 * w->rng + 2531011)) >> 8) % 4;
        b->y = (w->rng = (214013 * w->rng + 2531011) * (w->rng = (214013 * w->rng + 2531011)) >> 8) % 16;
        b->dx = (w->rng = (214013 * w->rng + 2531011) * (w->rng = (214013 * w->rng + 2531011)) >> 8) % 3 - 1;
        b->dy = (w->rng = (214013 * w->rng + 2531011) * (w->rng = (214013 * w->rng + 2531011)) >> 8) % 3 - 1;
        w->map[b->x][b->y] = 0;
    }
}
