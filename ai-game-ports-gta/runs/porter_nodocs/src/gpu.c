/* LANTERN GPU emulation: command list, shader VM, rasterizer. Software, 640x360 RGBA8. */
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "lantern_int.h"

uint8_t g_fb[FB_W * FB_H * 4];

#define MAX_SHADERS 16
#define MAX_TEX 4
typedef struct { uint32_t *code; uint32_t n; } shader_t;
typedef struct { uint8_t *px; int w, h; } texture_t;
static shader_t g_sh[MAX_SHADERS];
static texture_t g_tex[MAX_TEX];
float g_gpu_time;

int gpu_load_shader(int slot, const void *code, uint32_t nwords)
{
    if (slot < 0 || slot >= MAX_SHADERS) return -1;
    free(g_sh[slot].code);
    g_sh[slot].code = malloc(nwords * 4 + 4);
    memcpy(g_sh[slot].code, code, nwords * 4);
    g_sh[slot].n = nwords;
    return 0;
}

/* Textures arrive tiled: 16x16 tiles in row-major order, each tile row-major. */
int gpu_load_texture(int slot, const void *data, int w, int h)
{
    if (slot < 0 || slot >= MAX_TEX) return -1;
    const uint8_t *s = data;
    free(g_tex[slot].px);
    g_tex[slot].px = calloc(w * h, 1);
    g_tex[slot].w = w; g_tex[slot].h = h;
    int tpr = w / 16;
    for (int i = 0; i < w * h; i++) {
        int t = i >> 8, x = (t % tpr) * 16 + (i & 15), y = (t / tpr) * 16 + ((i >> 4) & 15);
        if (x < w && y < h) g_tex[slot].px[y * w + x] = s[i];
    }
    return 0;
}

static inline uint8_t to8(float c)
{
    if (!(c > 0.0f)) return 0;
    if (c >= 1.0f) return 255;
    return (uint8_t)(c * 255.0f + 0.5f);
}

static void clear(uint32_t rgb)
{
    uint32_t px = 0xff000000u | ((rgb & 0xff) << 16) | (rgb & 0xff00) | ((rgb >> 16) & 0xff);
    uint32_t *p = (uint32_t *)g_fb;
    for (int i = 0; i < FB_W * FB_H; i++) p[i] = px;
}

/* Span-wise shader VM: every instruction runs over a whole row span at once. */
#define NREG 16
static float R[NREG][FB_W];
static uint8_t KILL[FB_W];

static void run_shader(const shader_t *sh, int n, int blend, int y, int xs, uint8_t *row)
{
    const uint32_t *c = sh->code, *end = c + sh->n;
    float (*r)[FB_W] = R;
    memset(KILL, 0, n);
    while (c < end) {
        uint32_t w = *c++;
        int op = w & 0xff, d = (w >> 8) & 0xff, a = (w >> 16) & 0xff, b = (w >> 24) & 0xff;
        d &= NREG - 1; a &= NREG - 1; b &= NREG - 1;
        float *D = r[d], *A = r[a], *B = r[b];
        int i;
        switch (op) {
        case 0x02: { float f; memcpy(&f, c, 4); c++; for (i = 0; i < n; i++) D[i] = f; } break;
        case 0x03: { float f = g_params[a & 7]; for (i = 0; i < n; i++) D[i] = f; } break;
        case 0x10: for (i = 0; i < n; i++) D[i] = A[i] + B[i]; break;
        case 0x11: for (i = 0; i < n; i++) D[i] = A[i] - B[i]; break;
        case 0x12: for (i = 0; i < n; i++) D[i] = A[i] * B[i]; break;
        case 0x13: for (i = 0; i < n; i++) D[i] = A[i] / B[i]; break;
        case 0x14: for (i = 0; i < n; i++) D[i] = A[i] < B[i] ? A[i] : B[i]; break;
        case 0x15: for (i = 0; i < n; i++) D[i] = A[i] > B[i] ? A[i] : B[i]; break;
        case 0x16: for (i = 0; i < n; i++) D[i] = D[i] + A[i] * B[i]; break;
        case 0x17: for (i = 0; i < n; i++) D[i] = A[i] < B[i] ? 1.0f : 0.0f; break;
        case 0x20: for (i = 0; i < n; i++) D[i] = sinf(A[i]); break;
        case 0x21: for (i = 0; i < n; i++) D[i] = floorf(A[i]); break;
        case 0x22: for (i = 0; i < n; i++) D[i] = A[i] - floorf(A[i]); break;
        case 0x23: for (i = 0; i < n; i++) D[i] = fabsf(A[i]); break;
        case 0x30: for (i = 0; i < n; i++) if (A[i] < 0.0f) KILL[i] = 1; break;
        case 0x31:
            for (i = 0; i < n; i++) {
                if (KILL[i]) continue;
                uint8_t *p = row + (xs + i) * 4;
                if (blend) {
                    int v;
                    v = p[0] + to8(D[i]); p[0] = v > 255 ? 255 : v;
                    v = p[1] + to8(A[i]); p[1] = v > 255 ? 255 : v;
                    v = p[2] + to8(B[i]); p[2] = v > 255 ? 255 : v;
                } else {
                    p[0] = to8(D[i]); p[1] = to8(A[i]); p[2] = to8(B[i]);
                }
            }
            return;
        default: break;
        }
    }
    (void)y;
}

float g_params[8];

static void quad(uint32_t hdr, const float *f)
{
    int shn = (hdr >> 16) & 0xff, blend = (hdr >> 8) & 0xff;
    if (shn >= MAX_SHADERS || !g_sh[shn].code) return;
    float x0 = f[0], y0 = f[1], x1 = f[2], y1 = f[3];
    memcpy(g_params, f + 4, 8 * 4);
    int ix0 = (int)ceilf(x0 - 0.5f), ix1 = (int)ceilf(x1 - 0.5f);
    int iy0 = (int)ceilf(y0 - 0.5f), iy1 = (int)ceilf(y1 - 0.5f);
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > FB_W) ix1 = FB_W;
    if (iy1 > FB_H) iy1 = FB_H;
    int n = ix1 - ix0;
    if (n <= 0) return;
    float w = x1 - x0, h = y1 - y0;
    /* GPU space is y-up (origin bottom-left); g_fb rows are stored top-down as captured.
       Inputs: r0,r1 = quad u,v; r2 = GPU time (s); r3,r4 = pixel centre x,y. */
    for (int y = iy0; y < iy1; y++) {
        float py = y + 0.5f;
        float v = (py - y0) / h;
        for (int i = 0; i < n; i++) {
            float px = ix0 + i + 0.5f;
            R[0][i] = (px - x0) / w;
            R[1][i] = v;
            R[2][i] = g_gpu_time;
            R[3][i] = px;
            R[4][i] = py;
        }
        run_shader(&g_sh[shn], n, blend, y, ix0, g_fb + (size_t)(FB_H - 1 - y) * FB_W * 4);
    }
}

static void glyph(const uint32_t *w)
{
    float x, y;
    memcpy(&x, w + 0, 4); memcpy(&y, w + 1, 4);
    int u = w[2], v = w[3], gw = w[4], gh = w[5], sc = w[6];
    uint32_t col = w[7];
    texture_t *t = &g_tex[0];
    if (!t->px) return;
    int bx = (int)floorf(x + 0.5f), by = (int)floorf(y + 0.5f);
    uint8_t cr = col >> 16, cg = col >> 8, cb = col;
    for (int ty = 0; ty < gh; ty++)
        for (int tx = 0; tx < gw; tx++) {
            if (u + tx >= t->w || v + ty >= t->h) continue;
            if (!t->px[(v + ty) * t->w + u + tx]) continue;
            for (int sy = 0; sy < sc; sy++) {
                int py = FB_H - 1 - (by + (gh - 1 - ty) * sc + sy);
                if (py < 0 || py >= FB_H) continue;
                for (int sx = 0; sx < sc; sx++) {
                    int px = bx + tx * sc + sx;
                    if (px < 0 || px >= FB_W) continue;
                    uint8_t *p = g_fb + ((size_t)py * FB_W + px) * 4;
                    p[0] = cr; p[1] = cg; p[2] = cb;
                }
            }
        }
}

void gpu_submit(const uint32_t *cmd, uint32_t nwords)
{
    uint32_t i = 0;
    while (i < nwords) {
        uint32_t h = cmd[i], op = h & 0xff;
        switch (op) {
        case 1: clear(cmd[i + 1]); i += 2; break;
        case 2: quad(h, (const float *)(cmd + i + 1)); i += 13; break;
        case 3: glyph(cmd + i + 1); i += 9; break;
        default: dbg_log("gpu: unknown command %u at %u\n", op, i); return;
        }
    }
}
