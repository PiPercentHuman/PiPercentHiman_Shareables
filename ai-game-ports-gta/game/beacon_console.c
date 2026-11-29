/* beacon_console.c - Beacon's LANTERN front end: the same game (beacon.c, unchanged from the first test) with a
   title screen, a pad, and pictures drawn by the console GPU from the shaders in beacon.pak.
   One game step every 4 frames; 120 steps a game; the final checksum is printed like the PC build's. */
#include <stdio.h>
#include <string.h>
#include "lantern.h"
#include "beacon.h"

#define STEPS 120
#define FRAMES_PER_STEP 4
#define END_FRAMES 45
#define GX 80.0f        /* the sea grid's bottom-left corner, 20 px cells */
#define GY 20.0f
#define CELL 20.0f

enum { SH_SEA, SH_REEF, SH_HARBOUR, SH_BOAT, SH_BEAM, SH_TOWER, SH_PANEL, SH_COUNT };
static const char *SHADER_NAMES[SH_COUNT] = {"sh_sea", "sh_reef", "sh_harbour", "sh_boat", "sh_beam", "sh_tower",
                                              "sh_panel"};
static const char GLYPHS[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:-.";

static uint32_t *cmd;
static uint32_t ncmd;

static uint32_t fbits(float f)
{
    uint32_t u;
    memcpy(&u, &f, 4);
    return u;
}

static void clear(uint32_t rgb)
{
    cmd[ncmd++] = LN_CMD_CLEAR;
    cmd[ncmd++] = rgb;
}

static void quad(int shader, int blend, float x0, float y0, float x1, float y1, float c0, float c1, float c2, float c3)
{
    float c[8] = {c0, c1, c2, c3, 0, 0, 0, 0};
    int i;
    cmd[ncmd++] = LN_CMD_QUAD | (uint32_t)blend << 8 | (uint32_t)shader << 16;
    cmd[ncmd++] = fbits(x0);
    cmd[ncmd++] = fbits(y0);
    cmd[ncmd++] = fbits(x1);
    cmd[ncmd++] = fbits(y1);
    for (i = 0; i < 8; i++)
        cmd[ncmd++] = fbits(c[i]);
}

static void text(const char *s, float x, float y, uint32_t scale, uint32_t rgb)
{
    for (; *s; s++, x += 6.0f * scale) {
        const char *p = strchr(GLYPHS, *s);
        uint32_t g = p ? (uint32_t)(p - GLYPHS) : 0;
        if (!g)
            continue;
        cmd[ncmd++] = LN_CMD_SPRITE | 0u << 16;
        cmd[ncmd++] = fbits(x);
        cmd[ncmd++] = fbits(y);
        cmd[ncmd++] = (g % 8) * 8;      /* glyph cells are 8 x 8 texels, 8 to a row, 5 x 7 used */
        cmd[ncmd++] = (g / 8) * 8;
        cmd[ncmd++] = 5;
        cmd[ncmd++] = 7;
        cmd[ncmd++] = scale;
        cmd[ncmd++] = rgb;
    }
}

static float cell_x(int x) { return GX + x * CELL; }
static float cell_y(int y) { return GY + (H - 1 - y) * CELL; }   /* Beacon's row 0 is the top */

static void draw_sea(const World *w, float t)
{
    int x, y, i;
    quad(SH_SEA, 0, GX, GY, GX + W * CELL, GY + H * CELL, 1.0f, GX, GY, 0);
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            if (w->map[y][x] == REEF)
                quad(SH_REEF, 0, cell_x(x), cell_y(y), cell_x(x) + CELL, cell_y(y) + CELL, (float)((x * 7 + y * 3) % 5), 0, 0, 0);
            else if (w->map[y][x] == HARBOUR)
                quad(SH_HARBOUR, 0, cell_x(x), cell_y(y), cell_x(x) + CELL, cell_y(y) + CELL, 0, 0, 0, 0);
        }
    quad(SH_TOWER, 0, GX - 26.0f, cell_y(H / 2) - 10.0f, GX - 4.0f, cell_y(H / 2) + 50.0f, t, 0, 0, 0);
    {   /* the beam: the rows beam_hits() lights, out to its reach */
        int centre = (w->beam < 8) ? w->beam * 2 : (15 - w->beam) * 2;
        int reach = 6 + w->beam % 4 * 3;
        int lo = centre - w->width, hi = centre + w->width;
        if (lo < 0) lo = 0;
        if (hi > H - 1) hi = H - 1;
        if (lo <= hi)
            quad(SH_BEAM, LN_BLEND_ADD, GX, cell_y(hi), cell_x(reach) + CELL, cell_y(lo) + CELL, (float)w->width, 0, 0, 0);
    }
    for (i = 0; i < w->nboats; i++) {
        const Boat *b = &w->boats[i];
        if (!b->alive)
            continue;
        quad(SH_BOAT, 0, cell_x(b->x) + 1.0f, cell_y(b->y) + 3.0f, cell_x(b->x) + CELL - 1.0f, cell_y(b->y) + CELL - 3.0f,
             (float)b->dy, (float)(i % 3), 0, 0);
    }
}

static int load_pack(void)
{
    uint8_t *pak = ln_mem_alloc(1 << 20, 16);
    int32_t n = ln_file_read("game:\\beacon.pak", pak, 1 << 20);
    uint32_t count, i;
    if (n < 8 || memcmp(pak, "LPAK", 4) != 0)
        return 0;
    memcpy(&count, pak + 4, 4);
    for (i = 0; i < count; i++) {
        const uint8_t *e = pak + 8 + i * 28;     /* name[16] offset size extra */
        uint32_t off, size, extra, s;
        memcpy(&off, e + 16, 4);
        memcpy(&size, e + 20, 4);
        memcpy(&extra, e + 24, 4);
        for (s = 0; s < SH_COUNT; s++)
            if (strncmp((const char *)e, SHADER_NAMES[s], 16) == 0)
                ln_gpu_load_shader(s, (const uint32_t *)(pak + off), size / 4);
        if (strncmp((const char *)e, "font", 16) == 0)
            ln_gpu_load_texture(0, pak + off, extra & 0xffff, extra >> 16);
    }
    return 1;
}

int main(void)
{
    World w;
    enum { TITLE, PLAY, END } state = TITLE;
    uint32_t prev = 0, frame = 0, pending = 0, end_frames = 0;
    char line[64];

    cmd = ln_mem_alloc(64 * 1024 * 4, 64);
    if (!load_pack()) {
        ln_debug_print("BEACON: cannot read game:\\beacon.pak");
        ln_exit(2);
    }
    ln_debug_print("BEACON: booted");
    memset(&w, 0, sizeof w);
    for (;;) {
        uint32_t pad = ln_pad_read(0), edge = pad & ~prev;
        float t = frame / 60.0f;
        prev = pad;
        ncmd = 0;
        clear(0x0a1420);
        if (state == TITLE) {
            quad(SH_SEA, 0, 0, 0, LN_W, LN_H, 0.0f, 0, 0, 0);
            quad(SH_PANEL, 0, 140, 150, 500, 290, 0, 0, 0, 0);
            text("BEACON", 182, 200, 8, 0xffe6a8);
            if ((frame / 30) % 2 == 0)
                text("PRESS A", 278, 170, 2, 0xffffff);
            if (edge & LN_A) {
                uint32_t seed = (uint32_t)(ln_ticks() / 800000ull) + 1u;
                make_world(&w, seed);
                spawn_boats(&w, 4);
                snprintf(line, sizeof line, "BEACON: seed %u", seed);
                ln_debug_print(line);
                state = PLAY;
            }
        } else {
            if (state == PLAY) {
                if (edge & LN_A) pending = 'b';
                else if ((edge & LN_UP) && !pending) pending = '+';
                else if ((edge & LN_DOWN) && !pending) pending = '-';
                if (frame % FRAMES_PER_STEP == 0) {
                    step(&w, (char)pending);
                    pending = 0;
                    if (w.ticks >= STEPS) {
                        snprintf(line, sizeof line, "BEACON: checksum %08x", checksum(&w));
                        ln_debug_print(line);
                        state = END;
                    }
                }
            }
            draw_sea(&w, t);
            snprintf(line, sizeof line, "SAVED %d  LOST %d  STEP %03d", w.saved, w.lost, w.ticks);
            text(line, GX, GY + H * CELL + 4.0f, 2, 0xe8f0ff);
            if (state == END) {
                quad(SH_PANEL, 0, 160, 130, 480, 240, 0, 0, 0, 0);
                snprintf(line, sizeof line, "SAVED %d", w.saved);
                text(line, 200, 190, 4, 0xffe6a8);
                snprintf(line, sizeof line, "%08X", checksum(&w));
                text(line, 224, 150, 3, 0xffffff);
                if (++end_frames >= END_FRAMES) {
                    ln_gpu_submit(cmd, ncmd);
                    ln_present();
                    ln_exit(0);
                }
            }
        }
        ln_gpu_submit(cmd, ncmd);
        ln_present();
        frame++;
    }
}
