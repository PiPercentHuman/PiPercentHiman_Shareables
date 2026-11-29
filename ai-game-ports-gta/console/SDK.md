# LANTERN SDK (public documentation)

LANTERN is a small games console. Its CPU is x86-64, the same family as a PC's. A LANTERN game is a
Windows-format x86-64 executable (PE) that imports every service from the console's system library, `lantern.dll`
(header: `lantern.h`). The game's data (shaders, textures) ships beside it in a pack file, read through `game:\`.

## System calls

| call | what it does on the console |
|---|---|
| `ln_mem_alloc(size, align)` | zeroed memory, `align` a power of two (0 means 16); never freed |
| `ln_pad_read(port)` | the buttons held on pad `port` (0 only) at this frame, a mask of `LN_A`, `LN_B`, `LN_UP`, `LN_DOWN`, `LN_START` |
| `ln_ticks()` | the console clock, 48,000,000 ticks a second since power-on |
| `ln_file_read("game:\\name", buf, max)` | reads the file `name` from the game's own folder into `buf`, at most `max` bytes; returns the byte count or -1 |
| `ln_gpu_load_shader(id, code, nwords)` | uploads LSA bytecode as shader `id` (0..63) |
| `ln_gpu_load_texture(id, texels, w, h)` | uploads an 8-bit texture `id` (0..15) in the console's TILED layout (below) |
| `ln_gpu_submit(cmds, nwords)` | runs a command buffer, drawing into the back buffer in order |
| `ln_present()` | shows the back buffer and waits for the next 60 Hz vertical blank |
| `ln_debug_print(text)` | prints a line to the dev kit's console |
| `ln_exit(code)` | ends the game |

## The GPU

The screen is 640 x 360 pixels, RGB with 8 bits a channel. **Pixel (0, 0) is the bottom-left corner; y grows
upward.** The back buffer keeps its contents between frames unless cleared.

Command buffer: a list of 32-bit words. The low 8 bits of a command's first word are the command.

- `CLEAR`: 2 words. `[0x01] [0x00RRGGBB]`. Fills the back buffer.
- `QUAD`: 13 words. `[0x02 | blend << 8 | shader << 16] [x0] [y0] [x1] [y1] [c0] ... [c7]`. x0..y1 and the eight
  constants c0..c7 are IEEE-754 float32 bit patterns. Every pixel whose centre `(px + 0.5, py + 0.5)` lies in
  `x0 <= X < x1` and `y0 <= Y < y1` runs the shader once. `blend` 0 replaces the pixel; 1 adds the shader's colour
  to it, per 8-bit channel, saturating at 255.
- `SPRITE`: 9 words. `[0x03 | texture << 16] [x] [y] [tx] [ty] [tw] [th] [scale] [0x00RRGGBB]`. x and y are float32,
  the rest integers. Draws the texel rectangle at (tx, ty), tw x th texels (texture row 0 is the TOP row), with its
  bottom-left corner at (x, y), each texel `scale` x `scale` pixels. A texel above 127 paints `RRGGBB`; others leave
  the pixel. Texel (i, j) of the rectangle covers the pixels from `x + i*scale` and from `y + (th - 1 - j)*scale`
  (floored to whole pixels).

### Tiled textures

Textures are stored in 16 x 16 texel tiles. Tiles are in row-major order across the texture; inside a tile, texels
are row-major. Texel (x, y) of a `w`-wide texture is at byte
`((y / 16) * (w / 16) + (x / 16)) * 256 + (y % 16) * 16 + (x % 16)`. Width and height are multiples of 16.

### LSA shader bytecode

A shader is a little program run once per pixel. It has 16 float32 registers r0..r15. On entry:

| register | value |
|---|---|
| r0 | u: `(X - x0) / (x1 - x0)`, 0 at the quad's left edge to 1 at its right |
| r1 | v: `(Y - y0) / (y1 - y0)`, 0 at the bottom to 1 at the top |
| r2 | time in seconds: the number of frames presented so far / 60 |
| r3 | X, the pixel centre (px + 0.5) |
| r4 | Y, the pixel centre (py + 0.5) |
| r5..r15 | 0 |

Each instruction is one 32-bit word: `op | d << 8 | a << 16 | b << 24` (d, a, b are register numbers 0..15, or
a constant index for LDU). LDI is followed by one extra word, the float32 to load. All arithmetic is float32.

| op | name | effect |
|---|---|---|
| 0x01 | MOV d, a | rd = ra |
| 0x02 | LDI d, imm | rd = the next word, as float32 |
| 0x03 | LDU d, k | rd = quad constant ck (k = the a field) |
| 0x10 | ADD d, a, b | rd = ra + rb |
| 0x11 | SUB d, a, b | rd = ra - rb |
| 0x12 | MUL d, a, b | rd = ra * rb |
| 0x13 | DIV d, a, b | rd = ra / rb, or 0 when rb is 0 |
| 0x14 | MIN d, a, b | rd = min(ra, rb) |
| 0x15 | MAX d, a, b | rd = max(ra, rb) |
| 0x16 | MAD d, a, b | rd = rd + ra * rb |
| 0x17 | SLT d, a, b | rd = 1 if ra < rb, else 0 |
| 0x20 | SIN d, a | rd = sin(ra) |
| 0x21 | FLR d, a | rd = floor(ra) |
| 0x22 | FRC d, a | rd = ra - floor(ra) |
| 0x23 | ABS d, a | rd = abs(ra) |
| 0x24 | SQRT d, a | rd = sqrt(max(ra, 0)) |
| 0x30 | KILL a | if ra < 0 the pixel is left unchanged and the shader ends |
| 0x31 | OUT d, a, b | the pixel's colour is (rd, ra, rb), each clamped to 0..1 and written as floor(x * 255 + 0.5); the shader ends |
| 0x3F | END | the shader ends without a colour: the pixel is left unchanged |

## The dev kit

Dev kits have two switches the retail console lacks, read from the environment when the game starts:

- `LANTERN_REPLAY=<file>`: replay mode. The file has one line per frame, the pad 0 mask in hexadecimal (`0`,
  `1`, `4`, ...); `ln_pad_read(0)` returns line n at frame n (frames counted by `ln_present`), 0 after the last line.
  In replay mode the clock is locked to the frame: `ln_ticks()` returns `n * 800000` at frame n.
- `LANTERN_CAPTURE=<folder>`: every `ln_present` also writes the frame shown as `<folder>/frame_NNNNN.rgba`
  (NNNNN from 00000): 640 x 360 x 4 bytes, R G B A (A = 255), rows from the TOP of the screen down.
- `LANTERN_UNLOCKED=1`: `ln_present` does not wait for the vertical blank (for timing).
- `LANTERN_HEADLESS=1`: no window.
