/* lantern.dll for Windows: the LANTERN console's system library, re-implemented.
   System calls: memory, files, pad, clock, debug output, exit, GPU (see gpu.c). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "lantern_int.h"

#define API __declspec(dllexport)

#define PAD_A     0x01
#define PAD_B     0x02
#define PAD_UP    0x04
#define PAD_DOWN  0x08
#define PAD_START 0x10

/* The console clock runs at 48 MHz: 800000 ticks per 60 Hz frame. */
#define TICKS_PER_SEC   48000000ull
#define TICKS_PER_FRAME 800000ull

static int s_inited;
static uint32_t s_frame;            /* number of ln_present calls so far */
static uint32_t *s_replay;          /* replay pad masks, one per frame */
static uint32_t s_replay_n;
static int s_replay_on;
static char s_capture[MAX_PATH];
static int s_unlocked, s_headless;
static LARGE_INTEGER s_qpf, s_qpc0, s_next_vblank;
static HWND s_hwnd;
static uint32_t s_keys;
static char s_basedir[MAX_PATH];

void dbg_log(const char *fmt, ...)
{
    if (!getenv("LANTERN_DEBUG")) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
}

static void load_replay(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "lantern: cannot open replay %s\n", path); return; }
    uint32_t cap = 1024;
    s_replay = malloc(cap * 4);
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '\r' || *p == '\n' || *p == 0) continue;
        if (s_replay_n == cap) s_replay = realloc(s_replay, (cap *= 2) * 4);
        s_replay[s_replay_n++] = (uint32_t)strtoul(p, NULL, 16);
    }
    fclose(f);
    s_replay_on = 1;
}

static void init(void)
{
    if (s_inited) return;
    s_inited = 1;
    const char *e;
    if ((e = getenv("LANTERN_REPLAY")) && *e) load_replay(e);
    if ((e = getenv("LANTERN_CAPTURE")) && *e) {
        snprintf(s_capture, sizeof s_capture, "%s", e);
        CreateDirectoryA(s_capture, NULL);
    }
    s_unlocked = (e = getenv("LANTERN_UNLOCKED")) && *e && strcmp(e, "0");
    s_headless = (e = getenv("LANTERN_HEADLESS")) && *e && strcmp(e, "0");
    QueryPerformanceFrequency(&s_qpf);
    QueryPerformanceCounter(&s_qpc0);
    s_next_vblank = s_qpc0;
    GetModuleFileNameA(NULL, s_basedir, MAX_PATH);
    char *slash = strrchr(s_basedir, '\\');
    if (slash) slash[1] = 0; else s_basedir[0] = 0;
    timeBeginPeriod(1);
}

/* ---------------------------------------------------------------- window */

static uint32_t key_bit(WPARAM vk)
{
    switch (vk) {
    case VK_UP: return PAD_UP;
    case VK_DOWN: return PAD_DOWN;
    case 'Z': case VK_RETURN: return PAD_A;
    case 'X': return PAD_B;
    case VK_SPACE: return PAD_START;
    }
    return 0;
}

static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_KEYDOWN: case WM_SYSKEYDOWN:
        if (w == VK_ESCAPE) { PostQuitMessage(0); return 0; }
        s_keys |= key_bit(w); return 0;
    case WM_KEYUP: case WM_SYSKEYUP:
        s_keys &= ~key_bit(w); return 0;
    case WM_KILLFOCUS: s_keys = 0; return 0;
    case WM_CLOSE: ExitProcess(0);
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        BITMAPINFO bi = {0};
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = FB_W; bi.bmiHeader.biHeight = -FB_H;
        bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        static uint8_t bgra[FB_W * FB_H * 4];
        for (int i = 0; i < FB_W * FB_H; i++) {
            bgra[i * 4 + 0] = g_fb[i * 4 + 2]; bgra[i * 4 + 1] = g_fb[i * 4 + 1];
            bgra[i * 4 + 2] = g_fb[i * 4 + 0]; bgra[i * 4 + 3] = 255;
        }
        SetStretchBltMode(dc, COLORONCOLOR);
        StretchDIBits(dc, 0, 0, rc.right, rc.bottom, 0, 0, FB_W, FB_H, bgra, &bi, DIB_RGB_COLORS, SRCCOPY);
        EndPaint(h, &ps);
        return 0;
    }
    }
    return DefWindowProcA(h, m, w, l);
}

static void open_window(void)
{
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = wndproc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "LanternWindow";
    RegisterClassA(&wc);
    DWORD style = WS_OVERLAPPEDWINDOW;
    RECT r = {0, 0, FB_W * 2, FB_H * 2};
    AdjustWindowRect(&r, style, FALSE);
    s_hwnd = CreateWindowA("LanternWindow", "Beacon (LANTERN)", style | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
}

static void pump(void)
{
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) ExitProcess(0);
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
}

static void wait_vblank(void)
{
    LARGE_INTEGER now;
    LONGLONG period = s_qpf.QuadPart / 60;
    s_next_vblank.QuadPart += period;
    QueryPerformanceCounter(&now);
    if (now.QuadPart > s_next_vblank.QuadPart + period) { s_next_vblank = now; return; }
    for (;;) {
        QueryPerformanceCounter(&now);
        LONGLONG left = s_next_vblank.QuadPart - now.QuadPart;
        if (left <= 0) break;
        DWORD ms = (DWORD)(left * 1000 / s_qpf.QuadPart);
        if (ms > 1) Sleep(ms - 1); else SwitchToThread();
    }
}

/* ---------------------------------------------------------------- system calls */

API void *ln_mem_alloc(uint32_t size, uint32_t align)
{
    init();
    if (align < 16) align = 16;
    void *p = _aligned_malloc(size ? size : 1, align);
    if (p) memset(p, 0, size);
    return p;
}

/* Paths look like "game:\beacon.pak": the game volume is the executable's folder. */
API int ln_file_read(const char *path, void *buf, uint32_t max)
{
    init();
    char full[MAX_PATH * 2];
    const char *rel = path;
    if (!strncmp(path, "game:", 5)) {
        rel = path + 5;
        while (*rel == '\\' || *rel == '/') rel++;
    }
    snprintf(full, sizeof full, "%s%s", s_basedir, rel);
    FILE *f = fopen(full, "rb");
    if (!f) return -1;
    size_t n = fread(buf, 1, max, f);
    fclose(f);
    return (int)n;
}

API void ln_debug_print(const char *s)
{
    init();
    fputs(s, stdout);
    fputc('\n', stdout);
    fflush(stdout);
}

API void ln_exit(int code)
{
    fflush(stdout);
    fflush(stderr);
    ExitProcess((UINT)code);
}

API uint64_t ln_ticks(void)
{
    init();
    if (s_replay_on) return (uint64_t)s_frame * TICKS_PER_FRAME;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    uint64_t d = (uint64_t)(now.QuadPart - s_qpc0.QuadPart);
    return d / s_qpf.QuadPart * TICKS_PER_SEC + d % s_qpf.QuadPart * TICKS_PER_SEC / s_qpf.QuadPart;
}

API uint32_t ln_pad_read(int pad)
{
    init();
    if (pad != 0) return 0;
    if (s_replay_on) return s_frame < s_replay_n ? s_replay[s_frame] : 0;
    if (s_hwnd) pump();
    return s_keys;
}

API int ln_gpu_load_shader(int slot, const void *code, uint32_t nwords)
{
    init();
    dbg_log("load_shader %d %u words\n", slot, nwords);
    return gpu_load_shader(slot, code, nwords);
}

API int ln_gpu_load_texture(int slot, const void *data, int w, int h)
{
    init();
    dbg_log("load_texture %d %dx%d\n", slot, w, h);
    return gpu_load_texture(slot, data, w, h);
}

API void ln_gpu_submit(const uint32_t *cmd, uint32_t nwords)
{
    init();
    g_gpu_time = (float)s_frame / 60.0f;
    gpu_submit(cmd, nwords);
}

API void ln_present(void)
{
    init();
    if (s_capture[0]) {
        char name[MAX_PATH * 2];
        snprintf(name, sizeof name, "%s\\frame_%05u.rgba", s_capture, s_frame);
        FILE *f = fopen(name, "wb");
        if (f) { fwrite(g_fb, 1, sizeof g_fb, f); fclose(f); }
    }
    if (!s_headless) {
        if (!s_hwnd) open_window();
        InvalidateRect(s_hwnd, NULL, FALSE);
        UpdateWindow(s_hwnd);
        pump();
    }
    if (!s_unlocked) wait_vblank();
    s_frame++;
}
