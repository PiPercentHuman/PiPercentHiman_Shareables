/* gpu.h - the software LANTERN GPU used by the compatibility layer. */
#ifndef GPU_H
#define GPU_H
#include <stdint.h>
void gpu_init(void);
void gpu_load_shader(uint32_t id, const uint32_t *code, uint32_t nwords);
void gpu_load_texture(uint32_t id, const uint8_t *texels, uint32_t w, uint32_t h);
void gpu_submit(const uint32_t *cmds, uint32_t nwords, float time);
const uint32_t *gpu_framebuffer(void);   /* 0x00RRGGBB, row 0 = the bottom of the screen */
#endif
