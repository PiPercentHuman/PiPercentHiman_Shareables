"""The test: can a decompiler, or a local AI model, turn Beacon's machine code back into C that compiles to the SAME
machine code? Every contender, every function, both builds; then the whole game rebuilt and played.

  python run.py [--only <contender>]       -> runs/<contender>.jsonl, runs/replies/..., runs/game.jsonl

Contenders (local only, user 2026-11-13: "no external api local only"):
  ghidra        Ghidra 12.2's decompiler, raw - no model (the baseline)
  llm4decompile LLM4Decompile-9B-v2 (Q4_K_M, llama.cpp): made to refine Ghidra's C; its own prompt format
  qwen          Qwen3.5-9B (Q4_K_M), a general model: the machine code + Ghidra's C + the header, one answer
  qwen-retry    the same model, shown the compiler's diff of its answer and allowed to try again (up to 4 tries) -
                the loop that coding agents run, and the part the porting projects say made the difference
Rungs: O0 (no optimisation) -> O2 (optimised: reordered, inlined) -> the retry loop -> the whole game rebuilt
from each contender's functions and played on 20 seeded input strings against the original.
Same for everyone: the header (types and prototypes, beacon.h), the callee names (the porter's index - Ghidra's
FUN_<address> names are replaced by the names a porter would give), greedy decoding (temperature 0).
"""
import os
import json
import re
import subprocess
import sys
import tempfile
import time
import urllib.request
from pathlib import Path

import match as M

HERE = Path(__file__).resolve().parent
RUNS = HERE / "runs"
REPLIES = RUNS / "replies"
LLAMA = Path(os.environ.get("LLAMA_SERVER", "llama-server"))
MODELS = {"llm4decompile": Path(os.environ.get("LLM4DECOMPILE_GGUF", "models/llm4decompile-9b-v2-q4_k_m.gguf")),
          "qwen": Path(os.environ.get("QWEN_GGUF", "models/qwen3.5-9b-q4_k_m.gguf"))}
PORT, CTX, MAX_OUT, TRIES = 8093, 24576, 12000, 4   # 4096 cut answers off mid-code (2026-11-13)
OPTS = ["O0", "O2"]
FMAP = json.loads((HERE / "build" / "functions.json").read_text("utf8"))
HEADER = (M.GAME / "beacon.h").read_text("utf8")
GAMES = [(s, inp) for s, inp in [(1, "bbbb"), (2, "b+b+b"), (3, "bb--bb"), (5, "b" * 8), (7, "bb+b-bbb+++b"), (11, "+-+-bbbb"),
                                  (13, "b-b-b-b-"), (17, "bbbbbbbbbbbb"), (19, "++++bb"), (23, "b.b.b.b."), (29, "bb" * 10),
                                  (31, "b+" * 6), (37, "-" * 5 + "b" * 5), (41, "bbb+++bbb---"), (43, "b"), (47, "bb.."),
                                  (53, "+b+b+b+b"), (59, "bbbbbb------"), (61, "b-b+b-b+"), (67, "x" * 9 + "bbb")]]


def ghidra_c(fn, opt):
    """Ghidra's raw C for fn, with every FUN_<address> renamed to the porter's name for that address"""
    addr = FMAP[opt][fn]
    text = (HERE / "ghidra" / f"out_{opt}" / f"{addr}.c").read_text("utf8")
    names = {f"FUN_{a}": n for n, a in FMAP[opt].items() if a}
    return re.sub(r"\bFUN_[0-9a-f]+\b", lambda m: names.get(m.group(0), m.group(0)), text).strip() + "\n"


def asm(fn, opt):
    return "\n".join(M.target(fn, opt))


def proto(fn):
    return re.search(rf"^[^\n]*\b{fn}\(.*?\);", HEADER, re.M).group(0)


def prompt(contender, fn, opt):
    if contender == "llm4decompile":                         # the model card's own format (V2 refines Ghidra's C)
        return "# This is the assembly code:\n" + HEADER + "\n" + ghidra_c(fn, opt) + "# What is the source code?\n"
    return (f"Below is one function from a small game, compiled for x86-64 with gcc -{opt} "
            f"(-fno-asynchronous-unwind-tables -ffunction-sections): its machine code (objdump, Intel syntax, "
            f"relocations shown as 'reloc'), and the Ghidra decompiler's C for it. The game's header is given; "
            f"keep its types and the prototype exactly:\n    {proto(fn)}\n"
            f"Write the C definition of {fn} so that compiling the game with it produces EXACTLY the same machine "
            f"code. Reply with one C code block containing only that function.\n\n"
            f"Header (beacon.h):\n```c\n{HEADER}```\n\nMachine code of {fn}:\n```\n{asm(fn, opt)}\n```\n\n"
            f"Ghidra's C:\n```c\n{ghidra_c(fn, opt)}```\n")


def extract(text):
    m = re.search(r"```(?:c|C|cpp)?\s*\n(.*?)```", text, re.S)
    return m.group(1) if m else text


class Server:
    def __init__(self, model):
        self.p = subprocess.Popen([str(LLAMA), "-m", str(MODELS[model]), "--port", str(PORT), "-c", str(CTX), "-ngl", "99",
                                   "-ctk", "q8_0", "-ctv", "q8_0", "-fa", "on", "--no-webui", "-np", "1"],
                                  stdout=subprocess.DEVNULL, stderr=open(RUNS / f"server-{model}.log", "w"))
        for _ in range(300):
            try:
                if json.load(urllib.request.urlopen(f"http://127.0.0.1:{PORT}/health", timeout=2)).get("status") == "ok":
                    return
            except Exception:
                pass
            if self.p.poll() is not None:
                raise RuntimeError("llama-server exited; see runs/server-*.log")
            time.sleep(1)
        raise RuntimeError("llama-server did not become ready")

    def stop(self):
        self.p.terminate()
        self.p.wait(30)


def post(path, body):
    req = urllib.request.Request(f"http://127.0.0.1:{PORT}{path}", data=json.dumps(body).encode(),
                                 headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(req, timeout=3600))      # an error raises: a failed call is never a result


def ask(model, messages_or_prompt):
    t0 = time.time()
    if model == "llm4decompile":
        r = post("/completion", {"prompt": messages_or_prompt, "n_predict": MAX_OUT, "temperature": 0.0, "seed": 0,
                                 "cache_prompt": False})
        return r["content"], r["tokens_evaluated"], r["tokens_predicted"], r.get("stop_type"), round(time.time() - t0, 1)
    r = post("/v1/chat/completions", {"messages": messages_or_prompt, "max_tokens": MAX_OUT, "temperature": 0.0,
                                      "seed": 0, "chat_template_kwargs": {"enable_thinking": False}})
    u = r["usage"]
    return (r["choices"][0]["message"]["content"], u["prompt_tokens"], u["completion_tokens"],
            r["choices"][0]["finish_reason"], round(time.time() - t0, 1))


def save(contender, fn, opt, k, rec):
    d = REPLIES / contender / opt
    d.mkdir(parents=True, exist_ok=True)
    (d / f"{fn}.{k}.json").write_text(json.dumps(rec, indent=1), "utf8")


def done(contender):
    f = RUNS / f"{contender}.jsonl"
    return {(r["fn"], r["opt"], r["try"]) for r in map(json.loads, f.read_text("utf8").splitlines())} if f.exists() else set()


def write(contender, row):
    with (RUNS / f"{contender}.jsonl").open("a", encoding="utf8") as f:
        f.write(json.dumps(row) + "\n")


def judged(contender, fn, opt, k, c, extra):
    r = M.match(fn, c, opt)
    row = {"contender": contender, "fn": fn, "opt": opt, "try": k, "c": c, "compiled": r["compiled"], "exact": r["exact"],
           "score": r["score"], "target_n": r["target_n"], "cand_n": r["cand_n"], "error": r["error"][:400], **extra}
    write(contender, row)
    print(f"{contender:13s} {opt} {fn:12s} try {k}: compiled={r['compiled']!s:5s} exact={r['exact']!s:5s} "
          f"score={r['score']:.3f}", flush=True)
    return r


def run_ghidra():
    have = done("ghidra")
    for opt in OPTS:
        for fn in M.FUNCS:
            if (fn, opt, 0) not in have:
                c = ghidra_c(fn, opt).replace(f"FUN_{FMAP[opt][fn]}", fn)
                judged("ghidra", fn, opt, 0, '#include "ghidra_types.h"\n' + c, {})


def run_model(contender):
    model = "llm4decompile" if contender == "llm4decompile" else "qwen"
    have = done(contender)
    todo = [(fn, opt) for opt in OPTS for fn in M.FUNCS if (fn, opt, 0) not in have]
    if contender == "qwen-retry":
        base = {(r["fn"], r["opt"]): r for r in map(json.loads, (RUNS / "qwen.jsonl").read_text("utf8").splitlines())}
        todo = [(fn, opt) for opt in OPTS for fn in M.FUNCS
                if not base[(fn, opt)]["exact"] and not any((fn, opt, k) in have for k in range(1, TRIES))]
    if not todo:
        return
    srv = Server(model)
    try:
        for fn, opt in todo:
            p = prompt(contender, fn, opt)
            if contender == "qwen-retry":
                b = base[(fn, opt)]
                code, last = b["c"], M.match(fn, b["c"], opt)
                for k in range(1, TRIES):
                    fb = ("That did not compile:\n" + last["error"]) if not last["compiled"] else \
                         ("That compiles to different machine code. Diff of the instructions (- original, + yours):\n" +
                          "\n".join(last["diff"]))
                    # bounded, as an agent loop is: the task, the LATEST attempt (its C only) and its diff - the whole
                    # history overflowed the 24,576-token context on play -O2 (HTTP 400, 2026-11-13)
                    msgs = [{"role": "user", "content": p}, {"role": "assistant", "content": "```c\n" + code[:8000] + "```"},
                            {"role": "user", "content": fb + "\n\nFix the C so it matches exactly. Reply with one C code block."}]
                    text, tin, tout, stop, secs = ask(model, msgs)
                    save(contender, fn, opt, k, {"messages": msgs + [{"role": "assistant", "content": text}], "tokensIn": tin,
                                                 "tokensOut": tout, "stop": stop, "seconds": secs})
                    code = extract(text)
                    last = judged(contender, fn, opt, k, code, {"tokensOut": tout, "seconds": secs})
                    if last["exact"]:
                        break
                continue
            payload = p if model == "llm4decompile" else [{"role": "user", "content": p}]
            text, tin, tout, stop, secs = ask(model, payload)
            save(contender, fn, opt, 0, {"prompt": p, "reply": text, "tokensIn": tin, "tokensOut": tout, "stop": stop, "seconds": secs})
            c = extract(text)
            if model == "llm4decompile":
                c = '#include "ghidra_types.h"\n' + c
            judged(contender, fn, opt, 0, c, {"tokensOut": tout, "seconds": secs})
    finally:
        srv.stop()


def best(contender, fn, opt):
    rows = []
    for name in ([contender] if contender != "qwen-retry" else ["qwen", "qwen-retry"]):
        f = RUNS / f"{name}.jsonl"
        rows += [r for r in map(json.loads, f.read_text("utf8").splitlines()) if r["fn"] == fn and r["opt"] == opt]
    rows = [r for r in rows if r["compiled"]]
    return max(rows, key=lambda r: (r["exact"], r["score"], -r["try"]))["c"] if rows else None


def play_game():
    """the whole game rebuilt from each contender's functions (its best compiling answer per function; the
    original's where it has none - counted), linked with main.c, played on GAMES against the original exe"""
    rows = []
    for opt in OPTS:
        orig = HERE / "build" / f"beacon_{opt}.exe"
        want = [subprocess.run([str(orig), str(s), i], capture_output=True, text=True).stdout.strip() for s, i in GAMES]
        for contender in ["ghidra", "llm4decompile", "qwen", "qwen-retry"]:
            src = (M.GAME / "beacon.c").read_text("utf8")
            parts = M.split_functions(src)
            used = 0
            for fn in M.FUNCS:
                c = best(contender, fn, opt)
                mine = M.candidate_def(fn, c) if c else None
                if mine:
                    src = src.replace(parts[fn], mine)
                    used += 1
            with tempfile.TemporaryDirectory() as t:
                exe = Path(t) / "game.exe"
                cfile = Path(t) / "beacon.c"
                cfile.write_text('#include "ghidra_types.h"\n' + src, "utf8")
                r = subprocess.run([str(M.GCC), f"-{opt}", "-w", "-I", str(M.GAME), "-I", str(HERE / "ghidra"), str(cfile),
                                    str(M.GAME / "main.c"), "-o", str(exe)], capture_output=True, text=True)
                got = [subprocess.run([str(exe), str(s), i], capture_output=True, text=True, timeout=20).stdout.strip()
                       if r.returncode == 0 else None for s, i in GAMES]
            same = sum(g == w for g, w in zip(got, want))
            row = {"opt": opt, "contender": contender, "functions_used": used, "of": len(M.FUNCS),
                   "built": r.returncode == 0, "games_same": same, "games": len(GAMES), "error": r.stderr[-300:]}
            rows.append(row)
            print(f"game {opt} {contender:13s} used {used}/{len(M.FUNCS)} built={row['built']} same {same}/{len(GAMES)}", flush=True)
    (RUNS / "game.jsonl").write_text("".join(json.dumps(r) + "\n" for r in rows), "utf8")


def play_each():
    """one function at a time: the original game with ONLY that function replaced by the contender's best compiling
    answer, played on GAMES. Behaviour per function - the whole-game test fails on any single wrong function."""
    rows = []
    for opt in OPTS:
        orig = HERE / "build" / f"beacon_{opt}.exe"
        want = [subprocess.run([str(orig), str(s), i], capture_output=True, text=True).stdout.strip() for s, i in GAMES]
        for contender in ["ghidra", "llm4decompile", "qwen", "qwen-retry"]:
            for fn in M.FUNCS:
                c = best(contender, fn, opt)
                mine = M.candidate_def(fn, c) if c else None
                row = {"opt": opt, "contender": contender, "fn": fn, "has_answer": bool(mine)}
                if mine:
                    src = (M.GAME / "beacon.c").read_text("utf8")
                    src = src.replace(M.split_functions(src)[fn], mine)
                    with tempfile.TemporaryDirectory() as t:
                        exe, cfile = Path(t) / "game.exe", Path(t) / "beacon.c"
                        cfile.write_text('#include "ghidra_types.h"\n' + src, "utf8")
                        r = subprocess.run([str(M.GCC), f"-{opt}", "-w", "-I", str(M.GAME), "-I", str(HERE / "ghidra"), str(cfile),
                                            str(M.GAME / "main.c"), "-o", str(exe)], capture_output=True, text=True)
                        got = []
                        for s, i in GAMES:
                            try:
                                got.append(subprocess.run([str(exe), str(s), i], capture_output=True, text=True, timeout=10).stdout.strip()
                                           if r.returncode == 0 else None)
                            except subprocess.TimeoutExpired:
                                got.append("timeout")
                    row.update(built=r.returncode == 0, games_same=sum(g == w for g, w in zip(got, want)), games=len(GAMES))
                rows.append(row)
    (RUNS / "each.jsonl").write_text("".join(json.dumps(r) + "\n" for r in rows), "utf8")
    for opt in OPTS:
        for contender in ["ghidra", "llm4decompile", "qwen", "qwen-retry"]:
            rs = [r for r in rows if r["opt"] == opt and r["contender"] == contender]
            ok = [r["fn"] for r in rs if r.get("games_same") == len(GAMES)]
            print(f"each {opt} {contender:13s} behaves like the original in all {len(GAMES)} games: {len(ok)}/{len(rs)} {ok}", flush=True)


if __name__ == "__main__":
    RUNS.mkdir(exist_ok=True)
    only = sys.argv[sys.argv.index("--only") + 1] if "--only" in sys.argv else None
    for c in ["ghidra", "llm4decompile", "qwen", "qwen-retry"]:
        if only and c != only:
            continue
        run_ghidra() if c == "ghidra" else run_model(c)
    if not only or only == "game":
        play_game()
        play_each()
