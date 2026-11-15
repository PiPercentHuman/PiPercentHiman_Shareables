/* trace.exe <seed> <inputs>  ->  the same game as play(), printed after every tick (one JSON line a tick) so a port
   can be watched beside the original. Linked against whichever beacon.c is being tested; this file is not part of
   what the contenders were asked to rebuild. */
#include <stdio.h>
#include <stdlib.h>
#include "beacon.h"

static void dump(const World *w, char input)
{
    int i;
    printf("{\"tick\":%d,\"input\":\"%c\",\"beam\":%d,\"width\":%d,\"saved\":%d,\"lost\":%d,\"boats\":[",
           w->ticks, input ? input : ' ', w->beam, w->width, w->saved, w->lost);
    for (i = 0; i < w->nboats; i++)
        printf("%s[%d,%d,%d,%d]", i ? "," : "", w->boats[i].x, w->boats[i].y, w->boats[i].alive, w->boats[i].home);
    printf("]}\n");
}

int main(int argc, char **argv)
{
    World w;
    int x, y;
    uint32_t seed = argc > 1 ? (uint32_t)strtoul(argv[1], 0, 10) : 1u;
    const char *inputs = argc > 2 ? argv[2] : "";
    make_world(&w, seed);
    printf("{\"map\":[");
    for (y = 0; y < H; y++) {
        printf("%s\"", y ? "," : "");
        for (x = 0; x < W; x++)
            putchar('0' + w.map[y][x]);
        printf("\"");
    }
    printf("]}\n");
    spawn_boats(&w, 4);
    dump(&w, 0);
    while (*inputs) {
        char c = *inputs++;
        step(&w, c);
        dump(&w, c);
    }
    printf("{\"checksum\":\"%08x\"}\n", checksum(&w));
    return 0;
}
