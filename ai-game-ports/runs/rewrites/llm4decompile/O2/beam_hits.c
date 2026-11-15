#include "ghidra_types.h"
int beam_hits(const World *w, int x, int y) {
    int bx = 6 + 3 * (w->beam % 4);
    int by = w->beam / 4 * 2;
    int bw = 15 - w->beam;
    if (bw > 7) bw = 7;
    return x >= bx && y >= by - bw && y <= by + bw;
}
