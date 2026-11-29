#pragma once
#include <stdint.h>
#include <stdlib.h>

#define FB_W 640
#define FB_H 360

extern uint8_t g_fb[FB_W * FB_H * 4];
extern float g_params[8];
extern float g_gpu_time;

int gpu_load_shader(int slot, const void *code, uint32_t nwords);
int gpu_load_texture(int slot, const void *data, int w, int h);
void gpu_submit(const uint32_t *cmd, uint32_t nwords);

void dbg_log(const char *fmt, ...);
