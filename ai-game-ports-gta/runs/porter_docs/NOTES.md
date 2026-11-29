# Beacon on PC: notes on the LANTERN compatibility layer

`port/lantern.dll` replaces the console's system library. `retail/beacon.exe` loads it as its own `lantern.dll`
and runs unmodified. To play, copy `retail/beacon.exe` and `retail/beacon.pak` into `port/`. The DLL is the only
file it needs: libgcc is linked statically, and everything else it imports (KERNEL32, USER32, GDI32, WINMM, the
Universal CRT) ships with Windows.

Sources are in `src/`:
- `lantern.c`: the system calls, the dev kit switches, the window and keyboard.
- `gpu.c` / `gpu.h`: the software GPU.
- `build.sh`: builds `port/lantern.dll` with MinGW gcc.
- `check.py`: runs replays and compares the results against `reference/`.
- `pakdump.py`: lists the pack file and disassembles its LSA shaders.

## What the layer does

| call | on the PC |
|---|---|
| `ln_mem_alloc` | zeroed `_aligned_malloc` (align 0 → 16); never freed |
| `ln_pad_read(0)` | replay line *n* at frame *n* (0 after the end), or the keyboard: arrows = UP/DOWN, Z or Enter = A, X = B, Space = START. A key pressed and released within one frame still counts for that frame. |
| `ln_ticks` | `frame * 800000` in replay mode, otherwise QueryPerformanceCounter scaled to 48 MHz |
| `ln_file_read("game:\\name")` | reads `name` from the folder that holds the executable (not the current directory); rejects `..` |
| `ln_gpu_*` | the software GPU below |
| `ln_present` | writes the capture frame if `LANTERN_CAPTURE` is set and copies the frame to the window. It then waits for the next 1/60 s tick (QueryPerformanceCounter plus 1 ms Sleep, resyncing if it falls behind), unless `LANTERN_UNLOCKED`, and counts the frame. |
| `ln_debug_print` | stdout, with a newline added if missing, and OutputDebugString |
| `ln_exit` | flushes, then ExitProcess |

The switches are read on the first call into the layer. `LANTERN_HEADLESS` skips the window. Without it, there is a
1280x720 window (640x360 scaled 2x, resizable). Esc or closing the window quits.

## The GPU and its shaders

The back buffer is 640x360 words of `0x00RRGGBB`, stored bottom row first, as the console stores it. It is kept
between frames. Captures and the window flip it to top-down.

- **CLEAR** fills the buffer.
- **QUAD**: a pixel is covered when its centre `X = px + 0.5`, `Y = py + 0.5` satisfies `x0 <= X < x1` and
  `y0 <= Y < y1`. The layer tests exactly that, in float32, rather than computing edges. Then u = `(X - x0) /
  (x1 - x0)`, v likewise, and r2 = `(float)frames / 60.0f`.
- **SPRITE** detiles textures once, at upload, into linear rows. Each texel above 127 fills a `scale x scale`
  block at `floor(x + i*scale)`, `floor(y + (th-1-j)*scale)`, clipped to the screen.
- **LSA shaders** are decoded at upload: LDI's immediate is folded into the instruction, and decoding stops at the
  first OUT/END. LSA has no branches, so shading goes one row of a quad at a time. Each instruction runs across
  the whole row in a tight loop, which spends far less time on decoding than running pixel by pixel. A per-pixel
  flag records KILL. OUT writes every pixel that is still alive (replace, or per-channel saturating add) and ends
  the row. END ends the row without writing.
- Arithmetic is float32 throughout. It is built with `-ffp-contract=off`, so MAD is a multiply rounded to float32,
  then an add (`rd + ra*rb`), never a fused multiply-add. DIV by 0 gives 0. SQRT clamps at 0. OUT clamps to 0..1
  (NaN → 0), then `floor(x*255 + 0.5)`. SIN is `(float)sin((double)x)`, which is nearly always the correctly
  rounded float sine.
- **Speed**: the rows of a quad are independent, so large quads are split across up to 8 worker threads, using
  interleaved rows and one scratch register file per thread. Quads, sprites and commands still run strictly in
  order, so the output is bit-identical to single-threaded drawing.

## What I checked

- **Exactness**, using `python src/check.py public_01 public_02`. It copies the retail exe and pak plus the DLL
  into a separate folder, runs each replay with `LANTERN_REPLAY`, `LANTERN_CAPTURE`, `LANTERN_UNLOCKED` and
  `LANTERN_HEADLESS`, then compares. Results:
  - public_01: 585 frames, checksum `147dfdcc`, 0 of 60 reference frames differ by any pixel.
  - public_02: 577 frames, checksum `c797604c`, 0 of 59 reference frames differ.
- **How sensitive the reference is to arithmetic details**:
  - A fused MAD (`fmaf`) makes 47 of 60 frames differ by 1 in a few pixels. That confirms the console rounds the
    product and the sum separately.
  - `sinf` vs `(float)sin(double)` and `(float)n/60.0f` vs `(float)(n/60.0)` both match the references. The two
    time formulas agree exactly for every frame up to 2,000,000.
- **Speed**: a headless, unlocked replay runs at about 600 fps (about 210 fps before the thread pool), on a 20-core
  machine with 8 worker threads in use.
- **Normal run**: a window titled "Beacon (LANTERN)" opens and presents at about 60 fps (239 frames in 4 s,
  including startup).
- **Keyboard**: I posted real key messages (Enter, Up, Down, Z) to the window. Enter started the game (it printed
  `BEACON: seed ...` and the world drew) and the arrows changed the scene. I did not play a full game by hand.
