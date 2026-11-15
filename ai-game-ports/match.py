"""The referee: does a piece of C compile back to the same machine code as the original?

  python match.py            self-test: the original source against itself (every function must score 100%)

How decompilation projects measure a "matching" decompilation: compile the candidate with the SAME compiler and
flags, disassemble, compare instruction by instruction. Here: MinGW-w64 gcc 16.2 (x86-64, the original Xbox's chip
family), -O0 or -O2, one object per candidate, objdump -d -r. Relocations are compared by KIND, not by address (the
candidate's object has its own layout), so only the code itself is judged.

match(fn, c_source, opt) -> {"compiled", "error", "exact", "score", "target_n", "cand_n", "diff"}
  exact = every instruction the same; score = difflib ratio over the instruction lists (decomp.me-style, 0..1)
"""
import os
import difflib
import re
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
GAME = HERE / "game"
GCC = Path(os.environ.get("GCC", "gcc"))
OBJDUMP = Path(os.environ.get("OBJDUMP", "objdump"))
FLAGS = {"O0": ["-O0"], "O2": ["-O2"]}
COMMON = ["-c", "-fno-asynchronous-unwind-tables", "-fno-ident", "-ffunction-sections", "-w"]
FUNCS = ["rng_next", "clampi", "sign", "make_world", "spawn_boats", "beam_hits", "steer", "move_boat", "step",
         "checksum", "play"]


def compile_obj(src_text, opt, out):
    with tempfile.TemporaryDirectory() as t:
        c = Path(t) / "cand.c"
        c.write_text('#include "beacon.h"\n' + src_text, "utf8")
        r = subprocess.run([str(GCC), *COMMON, *FLAGS[opt], "-I", str(GAME), "-I", str(HERE / "ghidra"), str(c), "-o", str(out)],
                           capture_output=True, text=True)
    return r.returncode == 0, r.stderr[-1200:]


def disasm(obj, fn):
    """the instruction list of one function: mnemonic + operands, addresses and relocation targets normalised"""
    r = subprocess.run([str(OBJDUMP), "-d", "-r", "--no-show-raw-insn", "-M", "intel", f"--disassemble={fn}", str(obj)],
                       capture_output=True, text=True)
    out, inside = [], False
    for line in r.stdout.splitlines():
        if re.match(rf"^[0-9a-f]+ <{re.escape(fn)}>:", line):
            inside = True
            continue
        if inside and re.match(r"^[0-9a-f]+ <", line):
            break
        if not inside or not line.strip():
            continue
        m = re.match(r"^\s*[0-9a-f]+:\s+(R_\w+)\s+(\S+)", line)
        if m:                                        # a relocation: keep its kind and the symbol's base name
            out.append(f"reloc {m.group(1)} {re.sub(r'[+-]0x[0-9a-f]+$', '', m.group(2)).split('.')[-1]}")
            continue
        m = re.match(r"^\s*[0-9a-f]+:\s+(.*)$", line)
        if m:
            ins = re.sub(r"\s+", " ", m.group(1).split("#")[0]).strip()
            ins = re.sub(r"\b[0-9a-f]+ <[^>]+>", "<target>", ins)         # jump/call targets: position-free
            if ins and ins != "nop" and not ins.startswith("xchg ax,ax") and not ins.startswith("cs nop") \
                    and not ins.startswith("data16"):
                out.append(ins)
    return out


_TARGET = {}


def target(fn, opt):
    if (fn, opt) not in _TARGET:
        obj = HERE / "build" / f"beacon_{opt}.o"
        if not obj.exists():
            obj.parent.mkdir(exist_ok=True)
            ok, err = compile_obj((GAME / "beacon.c").read_text("utf8").replace('#include "beacon.h"', ""), opt, obj)
            assert ok, err
        _TARGET[(fn, opt)] = disasm(obj, fn)
    return _TARGET[(fn, opt)]


def candidate_def(fn, c_source):
    """the candidate's definition of fn only (a model may also write helpers or the header again: dropped)"""
    m = re.search(rf"^[\w \t]*?\**\s*\b{fn}\s*\([^;{{]*?\)\s*\{{.*?^\}}", c_source, re.S | re.M)
    return m.group(0) + "\n" if m else None


def match(fn, c_source, opt):
    """compiled the way decompilation projects do it: the whole file, with this one function replaced by the
    candidate (callees stay visible to the compiler, so inlining happens as in the original build)"""
    want = target(fn, opt)
    mine = candidate_def(fn, c_source)
    if mine is None:
        return {"compiled": False, "error": f"no definition of {fn} in the candidate", "exact": False, "score": 0.0,
                "target_n": len(want), "cand_n": 0, "diff": []}
    whole = (GAME / "beacon.c").read_text("utf8").replace('#include "beacon.h"', "")
    whole = '#include "ghidra_types.h"\n' + whole.replace(split_functions(whole)[fn], mine)   # Ghidra's type names, for everyone
    with tempfile.TemporaryDirectory() as t:
        obj = Path(t) / "cand.o"
        ok, err = compile_obj(whole, opt, obj)
        if not ok:
            return {"compiled": False, "error": err, "exact": False, "score": 0.0, "target_n": len(want), "cand_n": 0, "diff": []}
        got = disasm(obj, fn)
    sm = difflib.SequenceMatcher(a=want, b=got, autojunk=False)
    diff = [l for l in difflib.unified_diff(want, got, "original", "candidate", lineterm="", n=1)][:80]
    return {"compiled": True, "error": "", "exact": got == want, "score": round(sm.ratio(), 4),
            "target_n": len(want), "cand_n": len(got), "diff": diff}


def split_functions(src):
    """the original source cut into one top-level function per name (for the self-test and the answer key)"""
    out = {}
    for fn in FUNCS:
        m = re.search(rf"^[\w ]+?\**\b{fn}\(.*?^}}\n", src, re.S | re.M)
        out[fn] = m.group(0)
    return out


if __name__ == "__main__":
    src = (GAME / "beacon.c").read_text("utf8")
    parts = split_functions(src)
    bad = 0
    for opt in FLAGS:
        for fn in FUNCS:
            r = match(fn, parts[fn], opt)
            bad += not r["exact"]
            print(f"{opt} {fn:12s} {len(target(fn, opt)):4d} instructions  exact={r['exact']}  score={r['score']}")
    sys.exit(1 if bad else 0)
