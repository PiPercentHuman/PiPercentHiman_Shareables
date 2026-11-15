#include "ghidra_types.h"
uint32_t checksum(const World *w) {
    uint32_t h = 0x811c9dc5;
    for (int i = 0; i < w->nboats; i++) {
        h = (h ^ w->boats[i].x) * 0x01000193;
        h = (h ^ w->boats[i].y) * 0x01000193;
        h = (h ^ w->boats[i].dx) * 0x01000193;
        h = (h ^ w->boats[i].dy) * 0x01000193;
    }
    h = (h ^ w->beam) * 0x01000193;
    h = (h ^ w->width) * 0x01000193;
    h = (h ^ w->rng) * 0x01000193;
    h = (h ^ w->saved) * 0x01000193;
    h = (h ^ w->lost) * 0x01000193;
    h = (h ^ w->ticks);
    return h;
}
