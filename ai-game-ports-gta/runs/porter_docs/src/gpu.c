/* gpu.c - a software implementation of the LANTERN GPU.
   The back buffer is 640 x 360 words 0x00RRGGBB, row 0 at the bottom, as on the console.
   LSA shaders have no branches, so a quad is shaded one row at a time, one instruction at a time across the
   whole row, with a per-pixel state that records KILL / OUT / END. All arithmetic is float32.
   The rows of a quad are independent, so they are split across a small pool of worker threads; quads and sprites
   still run strictly in command-buffer order, so the result is the same as drawing on one thread. */
#include <string.h>
#include <stdlib.h>
#include <math.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "gpu.h"

#define W 640
#define H 360

enum { OP_MOV = 0x01, OP_LDI = 0x02, OP_LDU = 0x03, OP_ADD = 0x10, OP_SUB, OP_MUL, OP_DIV, OP_MIN, OP_MAX,
       OP_MAD, OP_SLT, OP_SIN = 0x20, OP_FLR, OP_FRC, OP_ABS, OP_SQRT, OP_KILL = 0x30, OP_OUT = 0x31,
       OP_END = 0x3F };

typedef struct { uint8_t op, d, a, b; float imm; } insn;
typedef struct { insn *code; int n; } shader;
typedef struct { uint8_t *texels; uint32_t w, h; } texture;

static uint32_t fb[W * H];
static shader   shaders[64];
static texture  textures[16];
static float    g_time;

const uint32_t *gpu_framebuffer(void) { return fb; }

/* per-thread shading scratch */
typedef struct { float r[16][W]; uint8_t done[W]; } scratch;

static float as_float(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

void gpu_load_shader(uint32_t id, const uint32_t *code, uint32_t nwords)
{
    if (id >= 64) return;
    shader *s = &shaders[id];
    free(s->code);
    s->code = malloc((nwords + 1) * sizeof(insn));
    s->n = 0;
    for (uint32_t i = 0; i < nwords; i++) {
        uint32_t w = code[i];
        insn in;
        in.op = (uint8_t)w; in.d = (w >> 8) & 15; in.a = (w >> 16) & 0xFF; in.b = (w >> 24) & 15;
        in.imm = 0;
        if (in.op == OP_LDI) { in.imm = i + 1 < nwords ? as_float(code[i + 1]) : 0.0f; i++; }
        if (in.op != OP_LDU) in.a &= 15;
        s->code[s->n++] = in;
        if (in.op == OP_OUT || in.op == OP_END) break;
    }
}

void gpu_load_texture(uint32_t id, const uint8_t *texels, uint32_t w, uint32_t h)
{
    if (id >= 16) return;
    texture *t = &textures[id];
    free(t->texels);
    t->texels = malloc((size_t)w * h + 1);
    t->w = w; t->h = h;
    uint32_t tw = w / 16;
    for (uint32_t y = 0; y < h; y++)
        for (uint32_t x = 0; x < w; x++)
            t->texels[y * w + x] = texels[((y / 16) * tw + (x / 16)) * 256 + (y % 16) * 16 + (x % 16)];
}

static uint8_t to8(float x)
{
    if (!(x > 0.0f)) x = 0.0f;   /* also NaN */
    if (x > 1.0f) x = 1.0f;
    return (uint8_t)floorf(x * 255.0f + 0.5f);
}

static float lsa_sin(float x) { return (float)sin((double)x); }

/* shade columns cx[0..n) of row py */
static void shade_row(scratch *sc, const shader *s, int py, const int *cx, int n, const float *u, float v,
                      const float *c, int blend)
{
    float (*r)[W] = sc->r;
    uint8_t *done = sc->done;
    float Y = (float)py + 0.5f;
    for (int i = 0; i < n; i++) {
        r[0][i] = u[i]; r[1][i] = v; r[2][i] = g_time; r[3][i] = (float)cx[i] + 0.5f; r[4][i] = Y;
        done[i] = 0;
    }
    for (int k = 5; k < 16; k++) memset(r[k], 0, n * sizeof(float));
    int running = n;
    uint32_t *row = fb + py * W;
    for (int pc = 0; pc < s->n && running; pc++) {
        const insn *in = &s->code[pc];
        float *d = r[in->d], *a = r[in->a & 15], *b = r[in->b];
        int i;
        switch (in->op) {
        case OP_MOV:  for (i = 0; i < n; i++) d[i] = a[i]; break;
        case OP_LDI:  for (i = 0; i < n; i++) d[i] = in->imm; break;
        case OP_LDU:  { float k = in->a < 8 ? c[in->a] : 0.0f; for (i = 0; i < n; i++) d[i] = k; } break;
        case OP_ADD:  for (i = 0; i < n; i++) d[i] = a[i] + b[i]; break;
        case OP_SUB:  for (i = 0; i < n; i++) d[i] = a[i] - b[i]; break;
        case OP_MUL:  for (i = 0; i < n; i++) d[i] = a[i] * b[i]; break;
        case OP_DIV:  for (i = 0; i < n; i++) d[i] = b[i] == 0.0f ? 0.0f : a[i] / b[i]; break;
        case OP_MIN:  for (i = 0; i < n; i++) d[i] = a[i] < b[i] ? a[i] : b[i]; break;
        case OP_MAX:  for (i = 0; i < n; i++) d[i] = a[i] > b[i] ? a[i] : b[i]; break;
        case OP_MAD:  for (i = 0; i < n; i++) { float p = a[i] * b[i]; d[i] = d[i] + p; } break;
        case OP_SLT:  for (i = 0; i < n; i++) d[i] = a[i] < b[i] ? 1.0f : 0.0f; break;
        case OP_SIN:  for (i = 0; i < n; i++) d[i] = lsa_sin(a[i]); break;
        case OP_FLR:  for (i = 0; i < n; i++) d[i] = floorf(a[i]); break;
        case OP_FRC:  for (i = 0; i < n; i++) d[i] = a[i] - floorf(a[i]); break;
        case OP_ABS:  for (i = 0; i < n; i++) d[i] = fabsf(a[i]); break;
        case OP_SQRT: for (i = 0; i < n; i++) d[i] = sqrtf(a[i] > 0.0f ? a[i] : 0.0f); break;
        case OP_KILL:
            for (i = 0; i < n; i++) if (!done[i] && a[i] < 0.0f) { done[i] = 1; running--; }
            break;
        case OP_OUT:
            for (i = 0; i < n; i++) {
                if (done[i]) continue;
                uint32_t col = (uint32_t)to8(d[i]) << 16 | (uint32_t)to8(a[i]) << 8 | to8(b[i]);
                uint32_t *p = &row[cx[i]];
                if (blend == 1) {
                    uint32_t o = *p, rr = (o >> 16 & 255) + (col >> 16 & 255), gg = (o >> 8 & 255) + (col >> 8 & 255),
                             bb = (o & 255) + (col & 255);
                    *p = (rr > 255 ? 255 : rr) << 16 | (gg > 255 ? 255 : gg) << 8 | (bb > 255 ? 255 : bb);
                } else {
                    *p = col;
                }
            }
            running = 0;
            break;
        case OP_END:
            running = 0;
            break;
        default:
            break;   /* unknown opcodes do nothing */
        }
    }
}

/* the quad being drawn, shared with the workers */
static struct {
    const shader *s;
    int cx[W], n, blend, row0, row1;
    float u[W], y0, dy, c[8];
} job;

static void shade_rows(scratch *sc, int first, int step)
{
    for (int py = job.row0 + first; py < job.row1; py += step) {
        float Y = (float)py + 0.5f;
        shade_row(sc, job.s, py, job.cx, job.n, job.u, (Y - job.y0) / job.dy, job.c, job.blend);
    }
}

#define MAX_THREADS 16
static int      nthreads = 1;
static scratch *scratches[MAX_THREADS];
static HANDLE   start_ev[MAX_THREADS], done_ev[MAX_THREADS];

static DWORD WINAPI worker(LPVOID arg)
{
    int k = (int)(intptr_t)arg;
    for (;;) {
        WaitForSingleObject(start_ev[k], INFINITE);
        shade_rows(scratches[k], k, nthreads);
        SetEvent(done_ev[k]);
    }
    return 0;
}

void gpu_init(void)
{
    memset(fb, 0, sizeof fb);
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    nthreads = (int)si.dwNumberOfProcessors;
    if (nthreads > 8) nthreads = 8;
    if (nthreads < 1) nthreads = 1;
    for (int k = 0; k < nthreads; k++) scratches[k] = _aligned_malloc(sizeof(scratch), 64);
    for (int k = 1; k < nthreads; k++) {
        start_ev[k] = CreateEventA(NULL, FALSE, FALSE, NULL);
        done_ev[k] = CreateEventA(NULL, FALSE, FALSE, NULL);
        HANDLE t = CreateThread(NULL, 0, worker, (LPVOID)(intptr_t)k, 0, NULL);
        if (t) CloseHandle(t);
    }
}

static void quad(const uint32_t *w)
{
    int blend = (w[0] >> 8) & 0xFF, sh = (w[0] >> 16) & 0xFF;
    if (sh >= 64 || !shaders[sh].code) return;
    float x0 = as_float(w[1]), y0 = as_float(w[2]), x1 = as_float(w[3]), y1 = as_float(w[4]);
    for (int i = 0; i < 8; i++) job.c[i] = as_float(w[5 + i]);
    int n = 0;
    float dx = x1 - x0;
    for (int px = 0; px < W; px++) {
        float X = (float)px + 0.5f;
        if (x0 <= X && X < x1) { job.cx[n] = px; job.u[n] = (X - x0) / dx; n++; }
    }
    if (!n) return;
    int row0 = H, row1 = 0;
    for (int py = 0; py < H; py++) {
        float Y = (float)py + 0.5f;
        if (y0 <= Y && Y < y1) { if (py < row0) row0 = py; row1 = py + 1; }
    }
    if (row0 >= row1) return;
    job.s = &shaders[sh]; job.n = n; job.blend = blend; job.row0 = row0; job.row1 = row1;
    job.y0 = y0; job.dy = y1 - y0;
    /* small quads are not worth waking the workers for */
    if (nthreads == 1 || (long)n * (row1 - row0) * job.s->n < 20000) { shade_rows(scratches[0], 0, 1); return; }
    for (int k = 1; k < nthreads; k++) SetEvent(start_ev[k]);
    shade_rows(scratches[0], 0, nthreads);
    for (int k = 1; k < nthreads; k++) WaitForSingleObject(done_ev[k], INFINITE);
}

static void sprite(const uint32_t *w)
{
    uint32_t id = (w[0] >> 16) & 0xFF;
    if (id >= 16 || !textures[id].texels) return;
    const texture *t = &textures[id];
    float x = as_float(w[1]), y = as_float(w[2]);
    int32_t tx = (int32_t)w[3], ty = (int32_t)w[4], tw = (int32_t)w[5], th = (int32_t)w[6], sc = (int32_t)w[7];
    uint32_t rgb = w[8] & 0xFFFFFF;
    if (sc <= 0 || tw <= 0 || th <= 0) return;
    for (int j = 0; j < th; j++) {
        int sy = ty + j;
        if (sy < 0 || sy >= (int)t->h) continue;
        int py0 = (int)floorf(y + (float)((th - 1 - j) * sc));
        for (int i = 0; i < tw; i++) {
            int sx = tx + i;
            if (sx < 0 || sx >= (int)t->w) continue;
            if (t->texels[sy * t->w + sx] <= 127) continue;
            int px0 = (int)floorf(x + (float)(i * sc));
            for (int py = py0; py < py0 + sc; py++) {
                if (py < 0 || py >= H) continue;
                uint32_t *row = fb + py * W;
                for (int px = px0; px < px0 + sc; px++)
                    if (px >= 0 && px < W) row[px] = rgb;
            }
        }
    }
}

void gpu_submit(const uint32_t *cmds, uint32_t nwords, float time)
{
    g_time = time;
    uint32_t i = 0;
    while (i < nwords) {
        uint32_t op = cmds[i] & 0xFF;
        if (op == 0x01) {
            if (i + 2 > nwords) break;
            uint32_t col = cmds[i + 1] & 0xFFFFFF;
            for (int k = 0; k < W * H; k++) fb[k] = col;
            i += 2;
        } else if (op == 0x02) {
            if (i + 13 > nwords) break;
            quad(cmds + i);
            i += 13;
        } else if (op == 0x03) {
            if (i + 9 > nwords) break;
            sprite(cmds + i);
            i += 9;
        } else {
            break;   /* unknown command: the rest of the buffer cannot be parsed */
        }
    }
}
