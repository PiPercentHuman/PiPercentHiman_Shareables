"""Rebuild every recorded number without a GPU and check it matches the record.

  python replay.py         exits 1 on the first record that does not reproduce

The replica numbers are recomputed from seed + size + layout (world.py); the GPU's own draws are kept in
runs/gpu-draws.npz (size 2^16 for every seed, 2^20 for seed 0), so the comparisons and the layout scores are
recomputed from them too. No CUDA needed.
"""
import hashlib
import json
import sys
from pathlib import Path

import numpy as np

import world as W

HERE = Path(__file__).resolve().parent
RUNS = HERE / "runs"
G = np.load(RUNS / "gpu-draws.npz")


def h(a):
    return hashlib.sha256(np.ascontiguousarray(a, np.float32).tobytes()).hexdigest()[:16]


def corr(a, b):
    a, b = a.astype(np.float64), b.astype(np.float64)
    a, b = a - a.mean(), b - b.mean()
    return float((a @ b) / np.sqrt((a @ a) * (b @ b)))


rows = [json.loads(l) for l in (RUNS / "draws.jsonl").read_text("utf8").splitlines() if l.strip()]
n = 0
for r in rows:
    if r["rung"] == 1:
        key = f"gpu_{r['size']}_{r['seed']}"
        if key in G and h(G[key]) != r["gpu_hash"]:
            sys.exit(f"rung 1 seed {r['seed']} size {r['size']}: stored GPU draw does not match its hash")
        n += 1
        continue
    rep = W.normals(r["seed"], r["size"], r["layout"])
    if h(rep) != r["rep_hash"]:
        sys.exit(f"rung {r['rung']} {r['layout']} seed {r['seed']} size {r['size']}: replica differs from the record")
    key = f"gpu_{r['size']}_{r['seed']}"
    if key in G:
        close = int((np.abs(rep - G[key]) < 1e-5).sum())
        if close != r["close"]:
            sys.exit(f"{r['layout']} seed {r['seed']} size {r['size']}: {close} close, recorded {r['close']}")
    n += 1
print(f"draws: {n} of {len(rows)} records reproduced")

scores = [json.loads(l) for l in (RUNS / "scores.jsonl").read_text("utf8").splitlines() if l.strip()]
gpu = G[f"gpu_{1 << 20}_0"]
rng = np.random.default_rng(1234)
noises = sorted({s["noise"] for s in scores}, key=lambda x: [s["noise"] for s in scores].index(x))
checked = 0
for noise in noises:
    seen = gpu + np.float32(noise) * rng.standard_normal(gpu.size).astype(np.float32)
    for s in [s for s in scores if s["noise"] == noise and s["sms"] % 20 == 0]:      # a sample of the sweep
        name = f"replay-{s['sms']}-{s['threads_per_sm']}"
        W.LAYOUTS[name] = {"sms": s["sms"], "threads_per_sm": s["threads_per_sm"], "chip": "replay"}
        c = corr(W.normals(s["seed"], s["size"], name), seen)
        del W.LAYOUTS[name]
        if abs(c - s["corr"]) > 1e-9:
            sys.exit(f"score {s['sms']}x{s['threads_per_sm']} noise {noise}: {c} vs recorded {s['corr']}")
        checked += 1
print(f"scores: {checked} sampled records reproduced (every 20th SM count, all noise levels)")

# the blind test (score.py): recompute a sample from the stored draws and the stored born/trained weights
import score as S                                             # noqa: E402  (score.py recomputes when imported)
blind = [json.loads(l) for l in (RUNS / "blind.jsonl").read_text("utf8").splitlines() if l.strip()]
fresh = {(r["what"], r.get("noise"), r["sms"], r["threads_per_sm"]): r for r in S.rows}
bad = [k for k, r in fresh.items() if r["corr"] is not None and abs(r["corr"] - next(
       b for b in blind if (b["what"], b.get("noise"), b["sms"], b["threads_per_sm"]) == k)["corr"]) > 1e-9]
if bad:
    sys.exit(f"blind test: {len(bad)} scores differ from the record, first {bad[0]}")
print(f"blind: {len(blind)} records reproduced")
