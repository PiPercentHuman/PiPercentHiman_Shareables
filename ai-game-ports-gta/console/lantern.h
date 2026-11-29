/* lantern.h - the public SDK header of LANTERN, a small fictional games console made for this test.
   A LANTERN game is an x86-64 executable that imports its whole world from the console's system library,
   lantern.dll: memory, the pad, the clock, game files and the GPU. The GPU runs the console's own shader
   bytecode (LSA, see SDK.md). Nothing else is available to a game. */
#ifndef LANTERN_H
#define LANTERN_H
#include <stdint.h>

#ifdef LANTERN_BUILD
#define LN_API __declspec(dllexport)
#else
#define LN_API __declspec(dllimport)
#endif

#define LN_W 640            /* the screen, in pixels; y = 0 is the BOTTOM row */
#define LN_H 360

/* pad buttons (ln_pad_read) */
#define LN_A     0x01u
#define LN_B     0x02u
#define LN_UP    0x04u
#define LN_DOWN  0x08u
#define LN_START 0x10u

#define LN_CLOCK_HZ 48000000ull  /* ln_ticks() counts at 48 MHz */

/* GPU command words (ln_gpu_submit); see SDK.md for the exact layout */
#define LN_CMD_CLEAR  0x01u
#define LN_CMD_QUAD   0x02u
#define LN_CMD_SPRITE 0x03u
#define LN_BLEND_REPLACE 0u
#define LN_BLEND_ADD     1u

LN_API void    *ln_mem_alloc(uint32_t size, uint32_t align);
LN_API uint32_t ln_pad_read(int port);
LN_API uint64_t ln_ticks(void);
LN_API int32_t  ln_file_read(const char *path, void *buf, uint32_t max);   /* "game:\\name"; bytes read or -1 */
LN_API void     ln_gpu_load_shader(uint32_t id, const uint32_t *code, uint32_t nwords);
LN_API void     ln_gpu_load_texture(uint32_t id, const uint8_t *texels, uint32_t w, uint32_t h);
LN_API void     ln_gpu_submit(const uint32_t *cmds, uint32_t nwords);
LN_API void     ln_present(void);
LN_API void     ln_debug_print(const char *text);
LN_API void     ln_exit(int code);

#endif
