#include "ghidra_types.h"
int beam_hits(const World *w, int x, int y) {
    int bx = w->beam % 4;
    int by = w->beam / 4;
    int ww = w->width * 2;
    int wx = ww / 2;
    int wy = ww - wx;
    return x <= bx * 3 + 6 && y >= wy - by && y <= wy + by;
}
