"""Show one contender's result side by side (no model needed: the recorded answers are used).

  python show.py [contender] [opt]      default: llm4decompile O0 -> runs/show-<contender>-<opt>.txt

1. play(): the original's instructions beside the instructions the contender's C compiles to (match.py's referee).
2. The whole game rebuilt from the contender's best compiling answer for every function (as run.py play_game does),
   played on the same 20 recorded games as the original: both checksums side by side.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

import match as M
from run import GAMES, best

HERE = Path(__file__).resolve().parent
contender = sys.argv[1] if len(sys.argv) > 1 else "llm4decompile"
opt = sys.argv[2] if len(sys.argv) > 2 else "O0"
out = []
say = lambda s="": (print(s), out.append(s))

c = best(contender, "play", opt)
r = M.match("play", c, opt)
want = M.target("play", opt)
with tempfile.TemporaryDirectory() as t:
    whole = (M.GAME / "beacon.c").read_text("utf8").replace('#include "beacon.h"', "")
    whole = '#include "ghidra_types.h"\n' + whole.replace(M.split_functions(whole)["play"], M.candidate_def("play", c))
    obj = Path(t) / "cand.o"
    M.compile_obj(whole, opt, obj)
    got = M.disasm(obj, "play")
say(f"play()  -{opt}   original | {contender}")
for a, b in zip(want, got):
    say(f"  {'=' if a == b else 'x'}  {a[:34]:34s} | {b[:34]}")
say(f"  {sum(a == b for a, b in zip(want, got))} of {len(want)} instructions the same   exact={r['exact']}")
say()

src = (M.GAME / "beacon.c").read_text("utf8")
parts = M.split_functions(src)
for fn in M.FUNCS:
    cc = best(contender, fn, opt)
    mine = M.candidate_def(fn, cc) if cc else None
    if mine:
        src = src.replace(parts[fn], mine)
orig = HERE / "build" / f"beacon_{opt}.exe"
with tempfile.TemporaryDirectory() as t:
    exe, cfile = Path(t) / "game.exe", Path(t) / "beacon.c"
    cfile.write_text('#include "ghidra_types.h"\n' + src, "utf8")
    subprocess.run([str(M.GCC), f"-{opt}", "-w", "-I", str(M.GAME), "-I", str(HERE / "ghidra"), str(cfile), str(M.GAME / "main.c"),
                    "-o", str(exe)], check=True)
    say(f"20 recorded games   original  | rebuilt from {contender}")
    same = 0
    for s, i in GAMES:
        a = subprocess.run([str(orig), str(s), i], capture_output=True, text=True).stdout.strip()
        b = subprocess.run([str(exe), str(s), i], capture_output=True, text=True, timeout=20).stdout.strip()
        same += a == b
        say(f"  seed {s:<3d} {i:14s} {a}  | {b}  {'same' if a == b else 'DIFFERENT'}")
    say(f"  {same} of {len(GAMES)} games the same")
(HERE / "runs" / f"show-{contender}-{opt}.txt").write_text("\n".join(out) + "\n", "utf8")
