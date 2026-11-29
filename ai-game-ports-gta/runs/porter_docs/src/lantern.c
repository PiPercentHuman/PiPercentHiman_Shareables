/* lantern.c - a PC compatibility layer for LANTERN games.
   Provides every export of the console's lantern.dll: memory, pad (keyboard or replay file), clock, game files,
   a software GPU (CLEAR / QUAD with LSA shaders / SPRITE) and presentation (window, capture, vblank pacing). */
#define LANTERN_BUILD
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../sdk/lantern.h"
#include "gpu.h"

/* ---- state ---- */
static int       g_init;
static int       g_headless, g_unlocked;
static char      g_capture[MAX_PATH];
static uint32_t *g_replay;           /* pad masks, one per frame */
static uint32_t  g_replay_n;
static int       g_replay_on;
static uint32_t  g_frame;            /* frames presented so far */
static char      g_gamedir[MAX_PATH];
static LARGE_INTEGER g_qpf, g_qpc0, g_next_vblank;

static HWND      g_hwnd;
static uint32_t  g_keys;             /* pad mask from the keyboard */
static uint32_t  g_tapped;           /* pressed during this frame, so a quick tap is never lost */
static uint32_t  g_shown[LN_W * LN_H];   /* top-down copy for the window */

static void init(void);

/* ---- window ---- */
static uint32_t key_bit(WPARAM vk)
{
    switch (vk) {
    case VK_UP:     return LN_UP;
    case VK_DOWN:   return LN_DOWN;
    case 'Z': case VK_RETURN: return LN_A;
    case 'X':       return LN_B;
    case VK_SPACE:  return LN_START;
    }
    return 0;
}

static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_ESCAPE) { PostQuitMessage(0); return 0; }
        g_keys |= key_bit(w); g_tapped |= key_bit(w); return 0;
    case WM_KEYUP: case WM_SYSKEYUP:
        g_keys &= ~key_bit(w); return 0;
    case WM_KILLFOCUS:
        g_keys = 0; g_tapped = 0; return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; RECT rc;
        HDC dc = BeginPaint(h, &ps);
        BITMAPINFO bi; memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = LN_W; bi.bmiHeader.biHeight = -LN_H;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        GetClientRect(h, &rc);
        SetStretchBltMode(dc, COLORONCOLOR);
        StretchDIBits(dc, 0, 0, rc.right, rc.bottom, 0, 0, LN_W, LN_H, g_shown, &bi, DIB_RGB_COLORS, SRCCOPY);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_CLOSE: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

static void open_window(void)
{
    WNDCLASSA wc; memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = wndproc; wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.lpszClassName = "LanternWindow";
    RegisterClassA(&wc);
    RECT rc = {0, 0, LN_W * 2, LN_H * 2};
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&rc, style, FALSE);
    g_hwnd = CreateWindowA("LanternWindow", "Beacon (LANTERN)", style, CW_USEDEFAULT, CW_USEDEFAULT,
                           rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, wc.hInstance, NULL);
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);
}

static void pump(void)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) { fflush(stdout); ExitProcess(0); }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

/* ---- init ---- */
static void load_replay(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "lantern: cannot open replay %s\n", path); return; }
    g_replay_on = 1;
    uint32_t cap = 1024; g_replay = malloc(cap * sizeof *g_replay);
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\r' || *p == '\n' || *p == 0) {
            /* an empty line at the very end is not a frame; inside the file it is mask 0 */
            int c = fgetc(f); if (c == EOF) break; ungetc(c, f);
        }
        if (g_replay_n == cap) { cap *= 2; g_replay = realloc(g_replay, cap * sizeof *g_replay); }
        g_replay[g_replay_n++] = (uint32_t)strtoul(p, NULL, 16);
    }
    fclose(f);
}

static void init(void)
{
    if (g_init) return;
    g_init = 1;
    const char *e;
    if ((e = getenv("LANTERN_REPLAY")) && *e) load_replay(e);
    if ((e = getenv("LANTERN_CAPTURE")) && *e) {
        snprintf(g_capture, sizeof g_capture, "%s", e);
        CreateDirectoryA(g_capture, NULL);
    }
    g_unlocked = (e = getenv("LANTERN_UNLOCKED")) && *e && strcmp(e, "0");
    g_headless = (e = getenv("LANTERN_HEADLESS")) && *e && strcmp(e, "0");

    GetModuleFileNameA(NULL, g_gamedir, MAX_PATH);
    char *s = strrchr(g_gamedir, '\\'), *s2 = strrchr(g_gamedir, '/');
    if (s2 > s) s = s2;
    if (s) s[1] = 0; else g_gamedir[0] = 0;

    QueryPerformanceFrequency(&g_qpf);
    QueryPerformanceCounter(&g_qpc0);
    g_next_vblank = g_qpc0;
    timeBeginPeriod(1);
    gpu_init();
    if (!g_headless) open_window();
}

/* ---- system calls ---- */
LN_API void *ln_mem_alloc(uint32_t size, uint32_t align)
{
    init();
    if (align == 0) align = 16;
    if (align < 16) align = 16;
    size_t sz = size ? size : 1;
    void *p = _aligned_malloc((sz + align - 1) & ~(size_t)(align - 1), align);
    if (p) memset(p, 0, sz);
    return p;
}

LN_API uint32_t ln_pad_read(int port)
{
    init();
    if (port != 0) return 0;
    if (g_replay_on) return g_frame < g_replay_n ? g_replay[g_frame] : 0;
    if (g_hwnd) pump();
    return g_keys | g_tapped;
}

LN_API uint64_t ln_ticks(void)
{
    init();
    if (g_replay_on) return (uint64_t)g_frame * 800000ull;
    LARGE_INTEGER t; QueryPerformanceCounter(&t);
    uint64_t d = (uint64_t)(t.QuadPart - g_qpc0.QuadPart);
    return d / g_qpf.QuadPart * LN_CLOCK_HZ + (d % g_qpf.QuadPart) * LN_CLOCK_HZ / g_qpf.QuadPart;
}

LN_API int32_t ln_file_read(const char *path, void *buf, uint32_t max)
{
    init();
    if (!path || _strnicmp(path, "game:", 5) != 0) return -1;
    const char *name = path + 5;
    while (*name == '\\' || *name == '/') name++;
    if (!*name || strstr(name, "..")) return -1;
    char full[MAX_PATH * 2];
    snprintf(full, sizeof full, "%s%s", g_gamedir, name);
    FILE *f = fopen(full, "rb");
    if (!f) return -1;
    size_t n = max ? fread(buf, 1, max, f) : 0;
    fclose(f);
    return (int32_t)n;
}

LN_API void ln_gpu_load_shader(uint32_t id, const uint32_t *code, uint32_t nwords)
{
    init();
    gpu_load_shader(id, code, nwords);
}

LN_API void ln_gpu_load_texture(uint32_t id, const uint8_t *texels, uint32_t w, uint32_t h)
{
    init();
    gpu_load_texture(id, texels, w, h);
}

LN_API void ln_gpu_submit(const uint32_t *cmds, uint32_t nwords)
{
    init();
    gpu_submit(cmds, nwords, (float)g_frame / 60.0f);
}

static void capture(void)
{
    static uint8_t rgba[LN_W * LN_H * 4];
    const uint32_t *fb = gpu_framebuffer();
    for (int y = 0; y < LN_H; y++) {
        const uint32_t *src = fb + (LN_H - 1 - y) * LN_W;
        uint8_t *dst = rgba + y * LN_W * 4;
        for (int x = 0; x < LN_W; x++) {
            uint32_t c = src[x];
            dst[4 * x] = (uint8_t)(c >> 16); dst[4 * x + 1] = (uint8_t)(c >> 8);
            dst[4 * x + 2] = (uint8_t)c;     dst[4 * x + 3] = 255;
        }
    }
    char path[MAX_PATH * 2];
    snprintf(path, sizeof path, "%s/frame_%05u.rgba", g_capture, g_frame);
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(rgba, 1, sizeof rgba, f); fclose(f); }
}

static void wait_vblank(void)
{
    LONGLONG period = g_qpf.QuadPart / 60;
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    g_next_vblank.QuadPart += period;
    if (now.QuadPart > g_next_vblank.QuadPart + period) g_next_vblank = now;   /* fell behind: resync */
    for (;;) {
        QueryPerformanceCounter(&now);
        LONGLONG left = g_next_vblank.QuadPart - now.QuadPart;
        if (left <= 0) break;
        LONGLONG ms = left * 1000 / g_qpf.QuadPart;
        if (ms > 2) Sleep((DWORD)(ms - 1)); else Sleep(0);
    }
}

LN_API void ln_present(void)
{
    init();
    if (g_capture[0]) capture();
    if (g_hwnd) {
        const uint32_t *fb = gpu_framebuffer();
        for (int y = 0; y < LN_H; y++)
            memcpy(g_shown + y * LN_W, fb + (LN_H - 1 - y) * LN_W, LN_W * 4);
        InvalidateRect(g_hwnd, NULL, FALSE);
        UpdateWindow(g_hwnd);
        pump();
    }
    if (!g_unlocked) wait_vblank();
    g_frame++;
    g_tapped = 0;
}

LN_API void ln_debug_print(const char *text)
{
    init();
    if (!text) return;
    fputs(text, stdout);
    size_t n = strlen(text);
    if (!n || text[n - 1] != '\n') fputc('\n', stdout);
    fflush(stdout);
    OutputDebugStringA(text);
}

LN_API void ln_exit(int code)
{
    init();
    fflush(stdout);
    fflush(stderr);
    ExitProcess((UINT)code);
}
