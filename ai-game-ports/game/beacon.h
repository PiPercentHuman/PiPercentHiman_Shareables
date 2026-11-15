/* Beacon - a small ORIGINAL game made for this test (not a recreation of any existing game).
   A lighthouse beam sweeps a grid of sea; boats drift; a boat caught in the beam turns for the harbour;
   reefs sink boats. Headless and deterministic: a seed and a string of inputs give one final checksum.
   This header is the only help a decompiler or a model gets besides the machine code: the shared types. */
#ifndef BEACON_H
#define BEACON_H
#include <stdint.h>

#define W 24
#define H 16
#define MAX_BOATS 12

enum { SEA = 0, REEF = 1, HARBOUR = 2 };

typedef struct {
    int16_t x, y;      /* position on the grid */
    int8_t dx, dy;     /* heading, each -1..1 */
    uint8_t alive;     /* 1 afloat, 0 sunk or home */
    uint8_t home;      /* 1 reached the harbour */
} Boat;

typedef struct {
    uint8_t map[H][W];
    Boat boats[MAX_BOATS];
    int nboats;
    int beam;          /* the beam's angle step, 0..15 */
    int width;         /* the beam's width in steps */
    uint32_t rng;
    int saved, lost, ticks;
} World;

uint32_t rng_next(uint32_t *s);
int clampi(int v, int lo, int hi);
int sign(int v);
void make_world(World *w, uint32_t seed);
void spawn_boats(World *w, int n);
int beam_hits(const World *w, int x, int y);
void steer(World *w, Boat *b);
void move_boat(World *w, Boat *b);
void step(World *w, char input);
uint32_t checksum(const World *w);
uint32_t play(uint32_t seed, const char *inputs);

#endif
