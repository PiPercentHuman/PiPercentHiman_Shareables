#include "ghidra_types.h"
void move_boat(World *w, Boat *b) {
    if (!b->alive) return;
    steer(w, b);
    b->x = clampi(b->x + b->dx, 0, 23);
    b->y = clampi(b->y + b->dy, 0, 15);
    if (w->map[b->y][b->x] == 1) {
        b->alive = 0;
        w->lost++;
    } else if (w->map[b->y][b->x] == 2) {
        b->alive = 0;
        b->home = 1;
        w->saved++;
    }
}
