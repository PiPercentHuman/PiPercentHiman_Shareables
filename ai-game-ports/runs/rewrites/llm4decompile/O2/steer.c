#include "ghidra_types.h"
void steer(World *w, Boat *b) {
    int bx = w->beam % 4;
    int by = w->beam;
    int w2 = w->width / 2;
    int w4 = w->width / 4;
    if (w2 > 7) w2 = 7;
    if (w4 > 7) w4 = 7;
    if (b->x > bx * 3 + 6 && b->y < w2 * 2 - w4 && b->y > w2 * 2 + w4) {
        b->dx = -1;
        b->dy = 0;
        b->alive = 255;
    } else if (b->x < bx * 3 + 6 && b->y < w2 * 2 - w4 && b->y > w2 * 2 + w4) {
        b->dx = 1;
        b->dy = 0;
        b->alive = 255;
    } else {
        w->rng = (25214903917ULL * w->rng + 11) % 16777215;
        if (w->rng / 256 % 3 == 0) {
            w->rng = (25214903917ULL * w->rng + 11) % 16777215;
            b->dx = w->rng / 256 % 3 - 1;
        }
    }
}
