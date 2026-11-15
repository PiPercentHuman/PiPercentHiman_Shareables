"""Run the fingerprint test on our own card and write one record per trial.

  python run.py            (a Python with torch + CUDA) -> runs/*.jsonl, runs/gpu-draws.npz

Rungs (each changes one thing):
  1  same seed, CPU vs our GPU                      -> two different generators, unrelated numbers
  2  the plain-code replica at OUR layout vs GPU   -> the same numbers in the same places
  3  the replica at other chips' layouts vs GPU    -> the same seed, numbers in other places
  4  the reverse: score every SM count 20..160 against a GPU draw -> which layout drew it
  4b the same after a training-like change (W + noise): the score falls, the right layout still stands out
"""
import hashlib
import json
from pathlib import Path

import numpy as np
import torch

import world as W

HERE = Path(__file__).resolve().parent
RUNS = HERE / "runs"
RUNS.mkdir(exist_ok=True)
SEEDS = range(10)
SIZES = [1 << 16, 1 << 20]
OURS = "rtx3070-laptop"
NOISE = [0.0, 0.5, 1.0, 2.0, 4.0]          # training-like change, as a multiple of the starting spread


def h(a):
    return hashlib.sha256(np.ascontiguousarray(a, np.float32).tobytes()).hexdigest()[:16]


def corr(a, b):
    a, b = a.astype(np.float64), b.astype(np.float64)
    a, b = a - a.mean(), b - b.mean()
    return float((a @ b) / np.sqrt((a @ a) * (b @ b)))


def sweep_layout(sms, tps):
    W.LAYOUTS[f"sweep-{sms}-{tps}"] = {"sms": sms, "threads_per_sm": tps, "chip": "sweep"}
    return f"sweep-{sms}-{tps}"


p = torch.cuda.get_device_properties(0)
assert p.multi_processor_count == W.LAYOUTS[OURS]["sms"], f"this card has {p.multi_processor_count} SMs"
assert p.max_threads_per_multi_processor == W.LAYOUTS[OURS]["threads_per_sm"]
card = {"name": p.name, "sms": p.multi_processor_count, "threads_per_sm": p.max_threads_per_multi_processor,
        "torch": torch.__version__, "blocks": W.grid_blocks(1 << 20, OURS)}
(RUNS / "card.json").write_text(json.dumps(card, indent=1), "utf8")
print(card)

draws, keep = [], {}
for size in SIZES:
    for seed in SEEDS:
        torch.manual_seed(seed)
        gpu = torch.randn(size, device="cuda").cpu().numpy()
        torch.manual_seed(seed)
        cpu = torch.randn(size).numpy()
        if size == SIZES[0] or seed == 0:
            keep[f"gpu_{size}_{seed}"] = gpu
        row = {"rung": 1, "seed": seed, "size": size, "gpu_hash": h(gpu), "cpu_hash": h(cpu),
               "gpu_first": gpu[:8].tolist(), "cpu_first": cpu[:8].tolist(), "corr_cpu_gpu": corr(cpu, gpu)}
        draws.append(row)
        for name in [k for k in W.LAYOUTS if not k.startswith("sweep")]:
            rep = W.normals(seed, size, name)
            d = np.abs(rep - gpu)
            close = d < 1e-5
            first_off = int(np.argmax(~close)) if (~close).any() else None
            draws.append({"rung": 2 if name == OURS else 3, "seed": seed, "size": size, "layout": name,
                          "blocks": W.grid_blocks(size, name), "rep_hash": h(rep), "rep_first": rep[:8].tolist(),
                          "max_diff": float(d.max()), "exact": int((d == 0).sum()), "close": int(close.sum()),
                          "first_differs_at": first_off,
                          "who_drew_there": {"gpu": W.who_drew(first_off, size, OURS), "this": W.who_drew(first_off, size, name)}
                          if first_off is not None else None,
                          "corr_gpu": corr(rep, gpu)})
        print(f"size {size:8d} seed {seed}: cpu~gpu {row['corr_cpu_gpu']:+.4f} | " +
              " ".join(f"{r['layout']} close {r['close']}/{size}" for r in draws[-len(W.LAYOUTS):]))
(RUNS / "draws.jsonl").write_text("".join(json.dumps(r) + "\n" for r in draws), "utf8")

# rung 4: which layout drew it - every SM count 20..160 at both threads-per-SM values, scored by correlation
size, seed = SIZES[1], 0
gpu = keep[f"gpu_{size}_{seed}"]
rng = np.random.default_rng(1234)
scores = []
for noise in NOISE:
    seen = gpu + np.float32(noise) * rng.standard_normal(size).astype(np.float32)
    best = None
    for tps in (1536, 2048):
        for sms in range(20, 161):
            name = sweep_layout(sms, tps)
            blocks = W.grid_blocks(size, name)
            rep = W.normals(seed, size, name)
            c = corr(rep, seen)
            scores.append({"rung": "4" if noise == 0 else "4b", "seed": seed, "size": size, "noise": noise, "sms": sms,
                           "threads_per_sm": tps, "blocks": blocks, "corr": c, "sigma": c * np.sqrt(size)})
            del W.LAYOUTS[name]
    top = sorted([s for s in scores if s["noise"] == noise], key=lambda s: -s["corr"])
    print(f"noise {noise}: best {top[0]['sms']} SMs x {top[0]['threads_per_sm']} ({top[0]['blocks']} blocks) corr "
          f"{top[0]['corr']:.4f} = {top[0]['sigma']:.0f} sigma; next other block count: "
          f"{next(s for s in top if s['blocks'] != top[0]['blocks'])['corr']:.4f}")
(RUNS / "scores.jsonl").write_text("".join(json.dumps(r) + "\n" for r in scores), "utf8")
np.savez_compressed(RUNS / "gpu-draws.npz", **keep)
print("records ->", RUNS)
