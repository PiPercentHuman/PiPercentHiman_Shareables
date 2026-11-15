"""export_rewrites.py - write each contender's best compiling answer per function as a plain .c file, so the rewrites
can be read beside Ghidra's drafts (ghidra/out_<opt>/<address>.c). No model: the recorded answers in runs/*.jsonl.

  python export_rewrites.py [contender]      default llm4decompile -> runs/rewrites/<contender>/<opt>/<function>.c
"""
import sys
from pathlib import Path

import match as M
from run import best

HERE = Path(__file__).resolve().parent
contender = sys.argv[1] if len(sys.argv) > 1 else "llm4decompile"
n = 0
for opt in ("O0", "O2"):
    out = HERE / "runs" / "rewrites" / contender / opt
    out.mkdir(parents=True, exist_ok=True)
    for fn in M.FUNCS:
        c = best(contender, fn, opt)
        if c:
            (out / f"{fn}.c").write_text(c.strip() + "\n", "utf8")
            n += 1
print(f"{n} rewrites -> runs/rewrites/{contender}/")
