#include "ghidra_types.h"
void move_boat(World *w, Boat *b) {
    if (!b->alive) return;
    steer(w, b);
    b->x = clampi(b->x + b->dx, 0, W - 1);
    b->y = clampi(b->y + b->dy, 0, H - 1);
    switch (w->map[b->y][b->x]) {
    case REEF:
        b->alive = 0;
        w->lost++;
        break;
    case HARBOUR:
        b->alive = 256;
        w->saved++;
        break;
    }
}
