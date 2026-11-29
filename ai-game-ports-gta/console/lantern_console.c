/* lantern_console.c - THE CONSOLE: the reference lantern.dll that stands in for LANTERN hardware in this test.
   It does exactly what SDK.md says, nothing more, on the CPU (a straightforward interpreter of LSA bytecode).
   The porting agent never sees this file: it gets beacon.exe, beacon.pak, lantern.h and SDK.md only.
   Headless always (the console has no PC window); frames reach the world through LANTERN_CAPTURE. */
#define LANTERN_BUILD
#include "lantern.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static uint8_t fb[LN_H][LN_W][3];               /* y = 0 is the bottom row */
static uint32_t *shaders[64];
static uint32_t shader_len[64];
static uint8_t *tex[16];
static uint32_t tex_w[16], tex_h[16];
static uint32_t frames;                          /* frames presented so far */
static uint32_t *replay;
static uint32_t replay_n;
static int replay_on, unlocked;
static char capture[512];
static char game_dir[512];
static LARGE_INTEGER t0, freq;

static void boot(void)
{
    static int done;
    char *s;
    if (done)
        return;
    done = 1;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);
    if ((s = getenv("LANTERN_CAPTURE")) && *s)
        snprintf(capture, sizeof capture, "%s", s);
    unlocked = (s = getenv("LANTERN_UNLOCKED")) && *s == '1';
    if ((s = getenv("LANTERN_REPLAY")) && *s) {
        FILE *f = fopen(s, "r");
        char line[64];
        uint32_t cap = 1024;
        replay_on = 1;
        replay = malloc(cap * 4);
        if (f) {
            while (fgets(line, sizeof line, f)) {
                if (replay_n == cap)
                    replay = realloc(replay, (cap *= 2) * 4);
                replay[replay_n++] = (uint32_t)strtoul(line, 0, 16);
            }
            fclose(f);
        }
    }
    {   /* game:\ is the folder the executable lives in */
        char *p;
        GetModuleFileNameA(NULL, game_dir, sizeof game_dir);
        p = strrchr(game_dir, '\\');
        if (p)
            p[1] = 0;
    }
}

LN_API void *ln_mem_alloc(uint32_t size, uint32_t align)
{
    void *p;
    boot();
    if (!align)
        align = 16;
    p = _aligned_malloc(size ? size : 1, align);
    if (p)
        memset(p, 0, size);
    return p;
}

LN_API uint32_t ln_pad_read(int port)
{
    boot();
    if (port != 0 || !replay_on)
        return 0;
    return frames < replay_n ? replay[frames] : 0;
}

LN_API uint64_t ln_ticks(void)
{
    LARGE_INTEGER now;
    boot();
    if (replay_on)
        return (uint64_t)frames * 800000ull;
    QueryPerformanceCounter(&now);
    return (uint64_t)((now.QuadPart - t0.QuadPart) * (double)LN_CLOCK_HZ / freq.QuadPart);
}

LN_API int32_t ln_file_read(const char *path, void *buf, uint32_t max)
{
    char full[1024];
    FILE *f;
    size_t n;
    boot();
    if (strncmp(path, "game:\\", 6) != 0)
        return -1;
    snprintf(full, sizeof full, "%s%s", game_dir, path + 6);
    f = fopen(full, "rb");
    if (!f)
        return -1;
    n = fread(buf, 1, max, f);
    fclose(f);
    return (int32_t)n;
}

LN_API void ln_gpu_load_shader(uint32_t id, const uint32_t *code, uint32_t nwords)
{
    boot();
    if (id >= 64)
        return;
    free(shaders[id]);
    shaders[id] = malloc(nwords * 4 + 4);
    memcpy(shaders[id], code, nwords * 4);
    shader_len[id] = nwords;
}

LN_API void ln_gpu_load_texture(uint32_t id, const uint8_t *texels, uint32_t w, uint32_t h)
{
    boot();
    if (id >= 16)
        return;
    free(tex[id]);
    tex[id] = malloc(w * h);
    memcpy(tex[id], texels, w * h);
    tex_w[id] = w;
    tex_h[id] = h;
}

static float bits(uint32_t u)
{
    float f;
    memcpy(&f, &u, 4);
    return f;
}

static uint8_t to8(float x)
{
    if (!(x > 0.0f))
        x = 0.0f;
    if (x > 1.0f)
        x = 1.0f;
    return (uint8_t)floorf(x * 255.0f + 0.5f);
}

/* run one shader for one pixel: 1 = colour written to out, 0 = pixel left unchanged */
static int run_shader(const uint32_t *code, uint32_t n, const float *c, float u, float v, float t, float X, float Y,
                      uint8_t out[3])
{
    float r[16] = {u, v, t, X, Y};
    uint32_t pc = 0;
    while (pc < n) {
        uint32_t w = code[pc++];
        uint32_t op = w & 0xff, d = (w >> 8) & 15, a = (w >> 16) & 0xff, b = (w >> 24) & 15;
        switch (op) {
        case 0x01: r[d] = r[a & 15]; break;
        case 0x02: r[d] = bits(code[pc++]); break;
        case 0x03: r[d] = c[a & 7]; break;
        case 0x10: r[d] = r[a & 15] + r[b]; break;
        case 0x11: r[d] = r[a & 15] - r[b]; break;
        case 0x12: r[d] = r[a & 15] * r[b]; break;
        case 0x13: r[d] = r[b] == 0.0f ? 0.0f : r[a & 15] / r[b]; break;
        case 0x14: r[d] = r[a & 15] < r[b] ? r[a & 15] : r[b]; break;
        case 0x15: r[d] = r[a & 15] > r[b] ? r[a & 15] : r[b]; break;
        case 0x16: r[d] = r[d] + r[a & 15] * r[b]; break;
        case 0x17: r[d] = r[a & 15] < r[b] ? 1.0f : 0.0f; break;
        case 0x20: r[d] = sinf(r[a & 15]); break;
        case 0x21: r[d] = floorf(r[a & 15]); break;
        case 0x22: r[d] = r[a & 15] - floorf(r[a & 15]); break;
        case 0x23: r[d] = fabsf(r[a & 15]); break;
        case 0x24: r[d] = sqrtf(r[a & 15] > 0.0f ? r[a & 15] : 0.0f); break;
        case 0x30: if (r[a & 15] < 0.0f) return 0; break;
        case 0x31:
            out[0] = to8(r[d]);
            out[1] = to8(r[a & 15]);
            out[2] = to8(r[b]);
            return 1;
        case 0x3F: return 0;
        default: return 0;
        }
    }
    return 0;
}

static void quad(const uint32_t *w)
{
    uint32_t blend = (w[0] >> 8) & 0xff, sid = (w[0] >> 16) & 63;
    float x0 = bits(w[1]), y0 = bits(w[2]), x1 = bits(w[3]), y1 = bits(w[4]), c[8];
    float t = (float)frames / 60.0f;
    int px, py, ax, bx, ay, by;
    int i;
    if (!shaders[sid] || !(x1 > x0) || !(y1 > y0))
        return;
    for (i = 0; i < 8; i++)
        c[i] = bits(w[5 + i]);
    /* centres X = px + 0.5 with x0 <= X < x1 */
    ax = (int)ceilf(x0 - 0.5f); bx = (int)ceilf(x1 - 0.5f);
    ay = (int)ceilf(y0 - 0.5f); by = (int)ceilf(y1 - 0.5f);
    if (ax < 0) ax = 0;
    if (ay < 0) ay = 0;
    if (bx > LN_W) bx = LN_W;
    if (by > LN_H) by = LN_H;
    for (py = ay; py < by; py++)
        for (px = ax; px < bx; px++) {
            float X = px + 0.5f, Y = py + 0.5f;
            uint8_t col[3];
            if (!run_shader(shaders[sid], shader_len[sid], c, (X - x0) / (x1 - x0), (Y - y0) / (y1 - y0), t, X, Y, col))
                continue;
            if (blend == LN_BLEND_ADD) {
                for (i = 0; i < 3; i++) {
                    int s = fb[py][px][i] + col[i];
                    fb[py][px][i] = (uint8_t)(s > 255 ? 255 : s);
                }
            } else {
                memcpy(fb[py][px], col, 3);
            }
        }
}

static void sprite(const uint32_t *w)
{
    uint32_t id = (w[0] >> 16) & 15;
    float x = bits(w[1]), y = bits(w[2]);
    uint32_t tx = w[3], ty = w[4], tw = w[5], th = w[6], s = w[7], rgb = w[8];
    uint32_t i, j, a, b;
    if (!tex[id])
        return;
    for (j = 0; j < th; j++)
        for (i = 0; i < tw; i++) {
            uint32_t X = tx + i, Y = ty + j, tw16 = tex_w[id] / 16;
            uint8_t texel;
            if (X >= tex_w[id] || Y >= tex_h[id])
                continue;
            texel = tex[id][((Y / 16) * tw16 + (X / 16)) * 256 + (Y % 16) * 16 + (X % 16)];
            if (texel <= 127)
                continue;
            for (b = 0; b < s; b++)
                for (a = 0; a < s; a++) {
                    int px = (int)floorf(x + (float)(i * s + a)), py = (int)floorf(y + (float)((th - 1 - j) * s + b));
                    if (px < 0 || py < 0 || px >= LN_W || py >= LN_H)
                        continue;
                    fb[py][px][0] = (uint8_t)(rgb >> 16);
                    fb[py][px][1] = (uint8_t)(rgb >> 8);
                    fb[py][px][2] = (uint8_t)rgb;
                }
        }
}

LN_API void ln_gpu_submit(const uint32_t *cmds, uint32_t nwords)
{
    uint32_t i = 0;
    boot();
    while (i < nwords) {
        uint32_t op = cmds[i] & 0xff;
        if (op == LN_CMD_CLEAR && i + 2 <= nwords) {
            int x, y;
            for (y = 0; y < LN_H; y++)
                for (x = 0; x < LN_W; x++) {
                    fb[y][x][0] = (uint8_t)(cmds[i + 1] >> 16);
                    fb[y][x][1] = (uint8_t)(cmds[i + 1] >> 8);
                    fb[y][x][2] = (uint8_t)cmds[i + 1];
                }
            i += 2;
        } else if (op == LN_CMD_QUAD && i + 13 <= nwords) {
            quad(cmds + i);
            i += 13;
        } else if (op == LN_CMD_SPRITE && i + 9 <= nwords) {
            sprite(cmds + i);
            i += 9;
        } else {
            return;   /* a broken command buffer stops the GPU */
        }
    }
}

LN_API void ln_present(void)
{
    boot();
    if (capture[0]) {
        static uint8_t row[LN_W * 4];
        char path[700];
        FILE *f;
        int x, y;
        snprintf(path, sizeof path, "%s\\frame_%05u.rgba", capture, frames);
        f = fopen(path, "wb");
        if (f) {
            for (y = LN_H - 1; y >= 0; y--) {
                for (x = 0; x < LN_W; x++) {
                    row[x * 4] = fb[y][x][0];
                    row[x * 4 + 1] = fb[y][x][1];
                    row[x * 4 + 2] = fb[y][x][2];
                    row[x * 4 + 3] = 255;
                }
                fwrite(row, 1, sizeof row, f);
            }
            fclose(f);
        }
    }
    frames++;
    if (!unlocked && !replay_on)
        Sleep(16);
}

LN_API void ln_debug_print(const char *text)
{
    boot();
    printf("%s\n", text);
    fflush(stdout);
}

LN_API void ln_exit(int code)
{
    fflush(stdout);
    ExitProcess((UINT)code);
}
