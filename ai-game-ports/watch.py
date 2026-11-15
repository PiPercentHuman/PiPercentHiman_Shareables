"""watch.py - play the original Beacon and a port side by side, tick by tick, on the same seed and inputs.

  python watch.py [seed] [inputs] [--port llm4decompile] [--opt O0] [--speed 0.7] [--wait 1.2] [--key] [--text]

The port is assembled exactly as show.py assembles it: each function replaced by the contender's best compiling
answer. Both are linked with game/trace.c, which runs the same loop as play() and prints the world after every tick.
--text prints the ticks where the two disagree instead of opening the window.
"""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

import match as M
from run import best

HERE = Path(__file__).resolve().parent
A = sys.argv[1:]
flag = lambda k, d: A[A.index(k) + 1] if k in A else d
pos = [a for i, a in enumerate(A) if not a.startswith("--") and (i == 0 or not A[i - 1].startswith("--"))]
seed = int(pos[0]) if pos else 29
inputs = pos[1] if len(pos) > 1 else "bb" * 10
contender, opt, speed = flag("--port", "llm4decompile"), flag("--opt", "O0"), float(flag("--speed", "0.7"))
wait = float(flag("--wait", "1.2"))   # seconds on tick 0 before the game starts


def build(src_text, exe):
    with tempfile.TemporaryDirectory() as t:
        c = Path(t) / "beacon.c"
        c.write_text('#include "ghidra_types.h"\n' + src_text, "utf8")
        subprocess.run([str(M.GCC), f"-{opt}", "-w", "-I", str(M.GAME), "-I", str(HERE / "ghidra"), str(c),
                        str(M.GAME / "trace.c"), "-o", str(exe)], check=True)


def trace(exe):
    out = subprocess.run([str(exe), str(seed), inputs], capture_output=True, text=True, timeout=20).stdout
    rows = [json.loads(l) for l in out.splitlines()]
    return rows[0]["map"], rows[1:-1], rows[-1]["checksum"]


src = (M.GAME / "beacon.c").read_text("utf8")
parts = M.split_functions(src)
port = src
for fn in M.FUNCS:
    cc = best(contender, fn, opt)
    if cc:
        port = port.replace(parts[fn], M.candidate_def(fn, cc))
bdir = HERE / "build"
build(src, bdir / f"trace_original_{opt}.exe")
build(port, bdir / f"trace_{contender}_{opt}.exe")
mapA, ticksA, sumA = trace(bdir / f"trace_original_{opt}.exe")
mapB, ticksB, sumB = trace(bdir / f"trace_{contender}_{opt}.exe")
differ = [i for i, (a, b) in enumerate(zip(ticksA, ticksB)) if a["boats"] != b["boats"] or a["saved"] != b["saved"]
          or a["lost"] != b["lost"]]

if "--text" in A:
    print(f"seed {seed} inputs {inputs!r}: {len(ticksA) - 1} ticks, checksum {sumA} | {sumB}")
    print(f"  first tick that differs: {differ[0] if differ else 'none'}   ticks that differ: {len(differ)}")
    sys.exit(0)

# ------------------------------------------------------------------------------------------------- the window
import tkinter as tk

CELL, PAD, TOP = 26, 28, 242          # a caption band on top: the window is 16:9, so a 16:9 recording shows all of it
HEAD = 150
GW, GH = 24 * CELL, 16 * CELL
COL = {"sea": "#0d1b2a", "reef": "#5c4b3b", "harbour": "#c8952c", "beam": "#f2d6a8", "boat": "#e8eef5",
       "home": "#f0b43c", "sunk": "#d0574a", "ink": "#e8eef5", "dim": "#8592a3", "bad": "#ff5c4d"}
root = tk.Tk()
root.title("Beacon - original vs port")
root.geometry("+40+10")                 # top-left, clear of the taskbar
root.configure(bg="#05080d")
cv = tk.Canvas(root, width=2 * GW + 3 * PAD, height=round((2 * GW + 3 * PAD) * 9 / 16), bg="#05080d", highlightthickness=0)
cv.pack()


def beam_rows(beam, width):
    centre = beam * 2 if beam < 8 else (15 - beam) * 2
    return centre - width, centre + width, 6 + beam % 4 * 3


def panel(x0, title, sub, mp, t, other, ck):
    cv.create_text(x0, HEAD + 26, text=title, anchor="w", fill=COL["ink"], font=("Segoe UI Semibold", 20))
    cv.create_text(x0, HEAD + 56, text=sub, anchor="w", fill=COL["dim"], font=("Consolas", 12))
    for y, row in enumerate(mp):
        for x, ch in enumerate(row):
            c = {"0": "sea", "1": "reef", "2": "harbour"}[ch]
            cv.create_rectangle(x0 + x * CELL, TOP + y * CELL, x0 + (x + 1) * CELL, TOP + (y + 1) * CELL,
                                fill=COL[c], outline="#16263a")
    lo, hi, reach = beam_rows(t["beam"], t["width"])
    for y in range(max(0, lo), min(15, hi) + 1):
        cv.create_rectangle(x0, TOP + y * CELL, x0 + (reach + 1) * CELL, TOP + (y + 1) * CELL, fill=COL["beam"],
                            stipple="gray25", outline="")
    for i, (x, y, alive, home) in enumerate(t["boats"]):
        cx, cy = x0 + x * CELL + CELL / 2, TOP + y * CELL + CELL / 2
        wrong = other is not None and (i >= len(other["boats"]) or other["boats"][i] != [x, y, alive, home])
        if alive:
            cv.create_polygon(cx - 11, cy, cx + 9, cy - 8, cx + 9, cy + 8, fill=COL["boat"], outline="")
        elif home:
            cv.create_oval(cx - 7, cy - 7, cx + 7, cy + 7, fill=COL["home"], outline="")
        else:
            cv.create_line(cx - 8, cy - 8, cx + 8, cy + 8, fill=COL["sunk"], width=3)
            cv.create_line(cx - 8, cy + 8, cx + 8, cy - 8, fill=COL["sunk"], width=3)
        if wrong:
            cv.create_rectangle(cx - 14, cy - 14, cx + 14, cy + 14, outline=COL["bad"], width=2)
    foot = f"tick {t['tick']:>2}    saved {t['saved']}    lost {t['lost']}" + (f"    checksum {ck}" if ck else "")
    cv.create_text(x0, TOP + GH + 30, text=foot, anchor="w", fill=COL["ink"], font=("Consolas", 15))


def show(i, first=False):
    cv.delete("all")
    a, b = ticksA[i], ticksB[i]
    cv.create_text(PAD + GW + PAD / 2, 70, text=f"seed {seed}  ·  the same {len(inputs)} keys pressed", fill=COL["dim"], font=("Segoe UI", 22))
    last = i == len(ticksA) - 1
    panel(PAD, "ORIGINAL", f"beacon.c, -{opt}", mapA, a, None, sumA if last else "")
    panel(2 * PAD + GW, "PORT", f"rebuilt by {contender}, -{opt}", mapB, b, a, sumB if last else "")
    if i in differ:
        cv.create_text(2 * PAD + 2 * GW, HEAD + 26, text="DIFFERENT", anchor="e", fill=COL["bad"], font=("Segoe UI Semibold", 20))
    if i + 1 < len(ticksA) and not (first and "--key" in A):
        root.after(int((wait if first else speed) * 1000), show, i + 1)


# --key: hold tick 0 until Space is pressed, so a recording can start the game on a known frame
root.bind("<space>", lambda e: (root.unbind("<space>"), root.after(int(speed * 1000), show, 1)))
show(0, first=True)
root.mainloop()
