"""Build the 'release': beacon.exe at -O0 and -O2, named and stripped, and the map of where each function lives.

  python build.py          -> build/beacon_<opt>.exe, build/beacon_<opt>_stripped.exe, build/functions.json

The stripped exe is what a porter starts from: machine code, no names. functions.json (from the NAMED build, the
same addresses: strip removes names, it moves no code) tells the harness which address is which function - it is
the answer key's index, never shown to a contender. With -O2 some functions are inlined away into their callers
and have no address of their own; they are recorded as inlined.
"""
import os
import json
import re
import subprocess
from pathlib import Path

from match import FUNCS, GAME, GCC

HERE = Path(__file__).resolve().parent
OUT = HERE / "build"
OUT.mkdir(exist_ok=True)
NM = Path(os.environ.get("NM", "nm"))
STRIP = Path(os.environ.get("STRIP", "strip"))
FMAP = {}
for opt in ("O0", "O2"):
    exe = OUT / f"beacon_{opt}.exe"
    subprocess.run([str(GCC), f"-{opt}", "-fno-asynchronous-unwind-tables", "-fno-ident", "-ffunction-sections", "-w",
                    "-I", str(GAME), str(GAME / "beacon.c"), str(GAME / "main.c"), "-o", str(exe)], check=True)
    stripped = OUT / f"beacon_{opt}_stripped.exe"
    subprocess.run([str(STRIP), "-s", str(exe), "-o", str(stripped)], check=True)
    syms = subprocess.run([str(NM), str(exe)], capture_output=True, text=True).stdout
    addr = {}
    for fn in FUNCS:
        m = re.search(rf"^([0-9a-f]+) T {fn}$", syms, re.M)
        addr[fn] = m.group(1).lstrip("0") if m else None
    FMAP[opt] = addr
    probe = subprocess.run([str(exe), "7", "bb+b-bbb+++b"], capture_output=True, text=True).stdout.strip()
    print(f"{opt}: {exe.name} {exe.stat().st_size} bytes, stripped {stripped.stat().st_size}; play(7, ...) = {probe}; "
          f"functions with an address: {sum(1 for a in addr.values() if a)}/{len(FUNCS)}")
(OUT / "functions.json").write_text(json.dumps(FMAP, indent=1), "utf8")
