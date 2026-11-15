"""The fair blind test: which chip layout drew these weights? (rungs 4 and 5, scored properly)

  python score.py          -> runs/blind.jsonl  (no GPU: reads runs/gpu-draws.npz and runs/trained.npz)

Every layout draws the FIRST pass identically: thread i's first number goes to element i on every chip, as long as
i is below that chip's stride (blocks x 256). So a candidate is judged only on the elements past its OWN first pass
(i >= its stride), where a wrong layout puts different numbers. A tensor smaller than a candidate's stride cannot
test it at all (recorded as "too small"). sigma = correlation x sqrt(elements judged).
"""
import json
from pathlib import Path

import numpy as np

import world as W

HERE = Path(__file__).resolve().parent
RUNS = HERE / "runs"
TRUE = (40, 1536)


def corr(a, b):
    a, b = a.astype(np.float64).ravel(), b.astype(np.float64).ravel()
    a, b = a - a.mean(), b - b.mean()
    d = np.sqrt((a @ a) * (b @ b))
    return float((a @ b) / d) if d else 0.0


def candidates():
    for tps in (1536, 2048):
        for sms in range(20, 161, 2):
            yield sms, tps


def judge(target, seed, offset_of, label, extra):
    """score every candidate layout on target (flat float32), offset_of(name) = that layout's generator offset"""
    out = []
    n = target.size
    for sms, tps in candidates():
        name = f"b-{sms}-{tps}"
        W.LAYOUTS[name] = {"sms": sms, "threads_per_sm": tps, "chip": "sweep"}
        stride = W.grid_blocks(n, name) * W.BLOCK
        row = {"what": label, "sms": sms, "threads_per_sm": tps, "blocks": stride // W.BLOCK, "numel": n, **extra}
        if stride >= n:
            row.update(judged=0, corr=None, sigma=None, note="too small: this layout's first pass covers it all")
        else:
            rep = W.normals(seed, n, name, offset=offset_of(name)).ravel()
            c = corr(rep[stride:], target[stride:])
            row.update(judged=n - stride, corr=c, sigma=c * np.sqrt(n - stride))
        out.append(row)
        del W.LAYOUTS[name]
    return out


rows = []
G = np.load(RUNS / "gpu-draws.npz")
gpu = G[f"gpu_{1 << 20}_0"]
rng = np.random.default_rng(1234)                         # the same training-like change as run.py's rung 4b
for noise in [0.0, 0.5, 1.0, 2.0, 4.0]:
    seen = gpu + np.float32(noise) * rng.standard_normal(gpu.size).astype(np.float32)
    rows += judge(seen, 0, lambda name: 0, "randn 2^20, seed 0", {"noise": noise, "rung": "4"})

meta = json.loads((RUNS / "train-meta.json").read_text("utf8"))
T = np.load(RUNS / "trained.npz")
order = [("emb", 65536), ("mix", 262144), ("out", 262144), ("pos", 16384)]


def offset_for(tensor):
    def f(name):
        o = 0
        for nm, n in order:
            if nm == tensor:
                return o
            stride = W.grid_blocks(n, name) * W.BLOCK
            o += ((n - 1) // (stride * W.PER_CALL) + 1) * 4
    return f


for state in ("born", "trained"):
    for t, n in order:
        w = T[f"{state}_{t}"].ravel() / np.float32(0.02)
        rows += judge(w, meta["seed"], offset_for(t), f"tiny model {t} ({state})", {"state": state, "tensor": t, "rung": "5"})
if __name__ == "__main__":
    (RUNS / "blind.jsonl").write_text("".join(json.dumps(r) + "\n" for r in rows), "utf8")

for what in (dict.fromkeys if __name__ == "__main__" else (lambda x: []))(r["what"] + (f" noise {r['noise']}" if "noise" in r else "") for r in rows):
    rs = [r for r in rows if r["what"] + (f" noise {r['noise']}" if "noise" in r else "") == what and r["corr"] is not None]
    if not rs:
        print(f"{what:34s} too small for every layout")
        continue
    best = max(rs, key=lambda r: r["sigma"])
    true = next((r for r in rs if (r["sms"], r["threads_per_sm"]) == TRUE), None)
    wrong = max((r for r in rs if r["blocks"] != true["blocks"]), key=lambda r: r["sigma"]) if true else None
    print(f"{what:34s} best {best['sms']}x{best['threads_per_sm']} {best['sigma']:7.1f} sigma | ours "
          f"{true['sigma'] if true else float('nan'):7.1f} | best wrong {wrong['sigma'] if wrong else float('nan'):6.1f} "
          f"({wrong['sms'] if wrong else '-'}x{wrong['threads_per_sm'] if wrong else '-'}) | judged {true['judged'] if true else 0}")
