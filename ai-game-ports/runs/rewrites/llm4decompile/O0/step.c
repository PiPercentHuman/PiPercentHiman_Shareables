#include "ghidra_types.h"
void step(World *w, char input) {
    switch (input) {
        case 'b':
            spawn_boats(w, 2);
            break;
        case '+':
            w->width = clampi(w->width + 1, 1, 4);
            break;
        case '-':
            w->width = clampi(w->width - 1, 1, 4);
            break;
    }
    w->beam = (w->beam + 1) & 15;
    for (int i = 0; i < w->nboats; i++) {
        Boat *b = &w->boats[i];
        move_boat(w, b);
    }
    w->ticks++;
}
