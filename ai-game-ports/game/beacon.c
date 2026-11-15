/* Beacon - see beacon.h. One function per job, so a decompiler can be judged function by function. */
#include "beacon.h"

uint32_t rng_next(uint32_t *s)
{
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}

int clampi(int v, int lo, int hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

int sign(int v)
{
    return (v > 0) - (v < 0);
}

void make_world(World *w, uint32_t seed)
{
    int x, y;
    w->rng = seed ? seed : 1u;
    w->nboats = 0;
    w->beam = 0;
    w->width = 2;
    w->saved = w->lost = w->ticks = 0;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
            w->map[y][x] = (rng_next(&w->rng) % 11 == 0) ? REEF : SEA;
    for (y = H / 2 - 1; y <= H / 2 + 1; y++)
        w->map[y][0] = HARBOUR;
}

void spawn_boats(World *w, int n)
{
    int i;
    for (i = 0; i < n && w->nboats < MAX_BOATS; i++) {
        Boat *b = &w->boats[w->nboats++];
        b->x = (int16_t)(W - 1 - (int)(rng_next(&w->rng) % 4));
        b->y = (int16_t)(rng_next(&w->rng) % H);
        b->dx = -1;
        b->dy = (int8_t)((int)(rng_next(&w->rng) % 3) - 1);
        b->alive = 1;
        b->home = 0;
        w->map[b->y][b->x] = SEA;
    }
}

int beam_hits(const World *w, int x, int y)
{
    /* the lighthouse stands at the harbour's mouth; the beam is a wedge of rows that sweeps up and down */
    int centre = (w->beam < 8) ? w->beam * 2 : (15 - w->beam) * 2;
    int reach = 6 + w->beam % 4 * 3;
    if (x > reach)
        return 0;
    return y >= centre - w->width && y <= centre + w->width;
}

void steer(World *w, Boat *b)
{
    if (beam_hits(w, b->x, b->y)) {
        b->dx = -1;
        b->dy = (int8_t)sign(H / 2 - b->y);
    } else if (rng_next(&w->rng) % 5 == 0) {
        b->dy = (int8_t)((int)(rng_next(&w->rng) % 3) - 1);
    }
}

void move_boat(World *w, Boat *b)
{
    int nx, ny;
    if (!b->alive)
        return;
    steer(w, b);
    nx = clampi(b->x + b->dx, 0, W - 1);
    ny = clampi(b->y + b->dy, 0, H - 1);
    b->x = (int16_t)nx;
    b->y = (int16_t)ny;
    switch (w->map[ny][nx]) {
    case REEF:
        b->alive = 0;
        w->lost++;
        break;
    case HARBOUR:
        b->alive = 0;
        b->home = 1;
        w->saved++;
        break;
    default:
        break;
    }
}

void step(World *w, char input)
{
    int i;
    switch (input) {
    case '+':
        w->width = clampi(w->width + 1, 1, 4);
        break;
    case '-':
        w->width = clampi(w->width - 1, 1, 4);
        break;
    case 'b':
        spawn_boats(w, 2);
        break;
    default:
        break;
    }
    w->beam = (w->beam + 1) & 15;
    for (i = 0; i < w->nboats; i++)
        move_boat(w, &w->boats[i]);
    w->ticks++;
}

uint32_t checksum(const World *w)
{
    uint32_t h = 2166136261u;
    int i;
    for (i = 0; i < w->nboats; i++) {
        h = (h ^ (uint32_t)(uint16_t)w->boats[i].x) * 16777619u;
        h = (h ^ (uint32_t)(uint16_t)w->boats[i].y) * 16777619u;
        h = (h ^ w->boats[i].alive) * 16777619u;
    }
    h = (h ^ (uint32_t)w->saved) * 16777619u;
    h = (h ^ (uint32_t)w->lost) * 16777619u;
    return h ^ (uint32_t)w->ticks;
}

uint32_t play(uint32_t seed, const char *inputs)
{
    World w;
    make_world(&w, seed);
    spawn_boats(&w, 4);
    while (*inputs)
        step(&w, *inputs++);
    return checksum(&w);
}
