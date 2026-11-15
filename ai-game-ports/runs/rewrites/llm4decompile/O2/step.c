#include "ghidra_types.h"
void step(World *w, char input) {
    if (input == '-') {
        w->width--;
        w->width = clampi(w->width, 1, 4);
    } else if (input == 'b') {
        spawn_boats(w, 2);
    } else if (input == '+') {
        w->width++;
        w->width = clampi(w->width, 1, 4);
    }
    w->beam = (w->beam + 1) & 15;
    for (int i = 0; i < w->nboats; i++) {
        Boat *b = &w->boats[i];
        if (b->alive) {
            steer(w, b);
            b->x = clampi(b->x + b->dx, 0, W - 1);
            b->y = clampi(b->y + b->dy, 0, H - 1);
            if (w->map[b->y][b->x] == REEF) {
                b->alive = 0;
                w->lost++;
            } else if (w->map[b->y][b->x] == HARBOUR) {
                b->alive = 0;
                b->home = 1;
                w->saved++;
            }
        }
    }
    w->ticks++;
}
