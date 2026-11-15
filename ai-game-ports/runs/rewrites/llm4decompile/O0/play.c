#include "ghidra_types.h"
uint32_t play(uint32_t seed, const char *inputs) {
    World w;
    make_world(&w, seed);
    spawn_boats(&w, 4);
    while (*inputs) {
        step(&w, *inputs++);
    }
    return checksum(&w);
}
