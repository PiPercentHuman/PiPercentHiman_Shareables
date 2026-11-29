# Beacon on PC: the LANTERN compatibility layer

`port/lantern.dll` replaces the console's system library. Copy `retail/beacon.exe` and `retail/beacon.pak`
next to it and run `beacon.exe`. The game and its data are not modified. The DLL only depends on Windows system
DLLs and the UCRT, which the game already uses.

Sources are in `src/`:
- `lantern.c`: the system calls, the dev kit switches, the window and the keyboard.
- `gpu.c`: the GPU, which covers the command list, texture untiling, the shader VM and the rasterizer.
- `build.sh`: builds the DLL. `check.sh`: runs both public replays and reports checksum, frame count,
  frame-by-frame comparison and speed. `compare.py`: compares captures with the reference PNGs.

## The system calls (from the game's imports and call sites)

| call | what it does |
|---|---|
| `void* ln_mem_alloc(u32 size, u32 align)` | Returns zeroed, aligned memory. The game asks for a 256 KB command buffer and a 1 MB file buffer. |
| `int ln_file_read(const char* path, void* buf, u32 max)` | Returns the number of bytes read, or -1 on failure. `game:\` is the executable's folder. |
| `void ln_debug_print(const char*)` | Writes one line to stdout (the layer adds the newline). This is where `BEACON: checksum …` appears. |
| `void ln_exit(int)` | Flushes output and exits the process. |
| `u64 ln_ticks(void)` | 48 MHz clock (800000 ticks per 60 Hz frame). In replay mode it returns `n*800000`. The game uses it for its seed. |
| `u32 ln_pad_read(int pad)` | Pad mask. Under `LANTERN_REPLAY` it returns line n at frame n, and 0 after the last line. |
| `int ln_gpu_load_shader(int slot, const u32* code, u32 nwords)` | Loads a shader. Pak entries `sh_*` go into slots 0-6 in a fixed order. |
| `int ln_gpu_load_texture(int slot, const u8* data, int w, int h)` | Loads a texture. The pak's `font` is 64x48, 8 bits per texel; its extra field holds w and h. |
| `void ln_gpu_submit(const u32* cmds, u32 nwords)` | Runs a command list. |
| `void ln_present(void)` | Shows the frame, writes the capture, waits for vblank (unless unlocked) and advances the frame counter. |

Pad bits: A=0x01, B=0x02, UP=0x04, DOWN=0x08, START=0x10. The game only tests A, UP and DOWN. Bit 0x04 raises a
clamped 1..4 value (the beam setting) and 0x08 lowers it, which is why they are UP and DOWN. B and START are not
used by the game, so their bits are a convention. Keyboard: arrows, Z/Enter = A, X = B, Space = START, Esc quits.

Pak format: `"LPAK"`, count, then entries of 28 bytes (name[16], offset, size, extra).

## The GPU

**Command list** (u32 words, worked out from the game's draw helpers):
- `1, rgb`: clear to 0xRRGGBB.
- `2 | blend<<8 | shader<<16, x0, y0, x1, y1, p0..p7`: shaded rectangle with 8 float parameters. blend=1 means
  additive (the lighthouse beam) and 0 means replace.
- `3, x, y, u, v, w, h, scale, rgb`: textured glyph. It takes a w×h texel rectangle at (u,v) of texture 0, scales
  it by an integer, and paints the non-zero texels in the colour.

**Coordinates are y-up** (origin bottom-left, as in GL). The first build drew everything upside down. Text gave
it away: `PRESS A` is drawn at y=170 and `BEACON` at y=200, but `BEACON` appears higher on screen. Glyph (x,y) is
the bottom-left corner, and texel row 0 is the top of the glyph.

**Texture tiling.** The font's bytes are in 16×16 tiles, in row-major tile order, and each tile is row-major.
I found this by printing the raw bytes as 8×8 blocks: alternating rows came from two neighbouring glyphs. That
fixed the low address bits; the tile order followed from it.

**Shaders** are bytecode: 4-byte instructions `op, d, a, b`, and op 0x02 is followed by a float. The VM has
16 float registers. Inputs: r0,r1 = u,v across the rectangle (v goes up), r2 = GPU time in seconds (frame/60),
r3,r4 = pixel centre in screen pixels. I worked the opcodes out by reading the seven shaders and checking that
each reading makes geometric sense:
- the tower's trapezoid is `|u-0.5| < 0.42-0.17v`, and its lamp is `v > 0.84` at the top;
- the boat is an ellipse sail plus a rectangle hull;
- the sea has a grid with `fract((x - x0)/20) < 0.05` lines, and its parameters are the sea's origin.

| op | meaning | op | meaning |
|---|---|---|---|
| 02 | d = immediate float | 17 | d = (a < b) ? 1 : 0 |
| 03 | d = param[a] | 20 | d = sin(a) |
| 10 | d = a + b | 21 | d = floor(a) |
| 11 | d = a - b | 22 | d = fract(a) |
| 12 | d = a * b | 23 | d = abs(a) |
| 14 | d = min(a, b) | 30 | discard the pixel if a < 0 |
| 15 | d = max(a, b) | 31 | output colour (d, a, b), then stop |
| 16 | d += a * b | 13 | d = a / b (assumed; no shader uses it) |

Output: each channel is clamped to [0,1] and converted with `(u8)(c*255 + 0.5)`. Additive blending adds in
8 bits and saturates. A pixel is covered when its centre is inside the rectangle. Every coordinate the game sends
is an integer, so edge rules for fractional coordinates never come into play.

**Speed.** The VM runs one instruction over a whole row span at a time (registers are 640-float arrays). That
keeps dispatch out of the inner loops and lets gcc vectorise them. Headless and unlocked it runs at about
260 fps.

## What I checked (`sh src/check.sh`)

- public_01: checksum `147dfdcc`, 585 frames, and 60/60 reference frames are pixel-identical.
- public_02: checksum `c797604c`, 577 frames, and 59/59 reference frames are pixel-identical.
- `LANTERN_UNLOCKED=1 LANTERN_HEADLESS=1`: about 260-265 fps.
- With no switches, a 2× window opens at a steady 60 fps: a replay run in a window took 9.79 s for 585 frames,
  with the same checksum. Using posted keyboard events, Z started a game from the title and UP changed the beam;
  I checked this on a captured frame.

Limits: only every 10th frame has a reference, so the in-between frames are checked by consistency, not
directly. Rounding, step and discard edge cases that the public games never reach (for example values exactly
on a threshold) follow my best reading and are unverified. `sin` is the UCRT's `sinf`, and it matched every
sampled frame.
