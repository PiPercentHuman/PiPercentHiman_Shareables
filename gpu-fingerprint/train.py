"""Rung 5: does REAL training erase the fingerprint? A small byte-level model, born on our card from a known seed,
trained for real, then scored against every chip layout - at birth and after training.

  python train.py          (torch + CUDA) -> runs/train.jsonl, runs/trained.npz

Every weight is drawn with normal_ on the GPU in a fixed order (GPT-2 style init), so each tensor's Philox offset is
known: PyTorch advances the generator by counter_offset per call (DistributionTemplates.h line 59), rounded up to a
multiple of 4. Byte values that never occur in the training text get no gradient: their embedding rows are only
shrunk by weight decay - the "untouched weights" of the report.
"""
import json
from pathlib import Path

import numpy as np
import torch
import torch.nn as nn

import world as W

HERE = Path(__file__).resolve().parent
RUNS = HERE / "runs"
SEED, STEPS, CTX, BATCH = 7, 3000, 64, 64
TEXT = (HERE / "corpus.txt").read_text("utf8").encode("utf8")


class Tiny(nn.Module):
    def __init__(self):
        super().__init__()
        self.emb = nn.Embedding(256, 256)
        self.mix = nn.Linear(256 * 1, 1024, bias=False)
        self.out = nn.Linear(1024, 256, bias=False)
        self.pos = nn.Embedding(CTX, 256)

    def forward(self, x):
        h = self.emb(x) + self.pos(torch.arange(x.shape[1], device=x.device))
        h = torch.cumsum(h, 1) / torch.arange(1, x.shape[1] + 1, device=x.device)[None, :, None]   # causal average
        return self.out(torch.relu(self.mix(h)))


def offsets(shapes):
    """the generator offset each normal_ call starts at, in call order (layout-dependent: grid size sets it)"""
    out, off = {}, 0
    for name, n in shapes:
        out[name] = off
        stride = W.grid_blocks(n, "rtx3070-laptop") * W.BLOCK
        inc = ((n - 1) // (stride * W.PER_CALL) + 1) * 4
        off += -(-inc // 4) * 4
    return out


def corr(a, b):
    a, b = a.astype(np.float64).ravel(), b.astype(np.float64).ravel()
    a, b = a - a.mean(), b - b.mean()
    return float((a @ b) / np.sqrt((a @ a) * (b @ b)))


torch.manual_seed(SEED)
m = Tiny().cuda()
ORDER = ["emb", "mix", "out", "pos"]
with torch.no_grad():
    for name in ORDER:
        getattr(m, name).weight.normal_(0.0, 0.02)
shapes = [(n, getattr(m, n).weight.numel()) for n in ORDER]
OFF = offsets(shapes)
born = {n: getattr(m, n).weight.detach().cpu().numpy().copy() for n in ORDER}

data = torch.tensor(list(TEXT), dtype=torch.long, device="cuda")
opt = torch.optim.AdamW(m.parameters(), lr=3e-3, weight_decay=0.1)
g = torch.Generator(device="cpu").manual_seed(99)                       # batches drawn on the CPU: the GPU stream stays known
losses = []
for step in range(STEPS):
    ix = torch.randint(len(TEXT) - CTX - 1, (BATCH,), generator=g)
    x = torch.stack([data[i:i + CTX] for i in ix])
    y = torch.stack([data[i + 1:i + CTX + 1] for i in ix])
    loss = nn.functional.cross_entropy(m(x).reshape(-1, 256), y.reshape(-1))
    opt.zero_grad()
    loss.backward()
    opt.step()
    if step % 500 == 0 or step == STEPS - 1:
        losses.append([step, float(loss)])
        print(f"step {step:5d} loss {float(loss):.3f}")
trained = {n: getattr(m, n).weight.detach().cpu().numpy() for n in ORDER}
unseen = sorted(set(range(256)) - set(TEXT))                             # bytes the text never contains

rows = []
for tps in (1536, 2048):
    for sms in range(20, 161, 2):
        name = f"t-{sms}-{tps}"
        W.LAYOUTS[name] = {"sms": sms, "threads_per_sm": tps, "chip": "sweep"}
        for t in ORDER:
            n = born[t].size
            # the offset a DIFFERENT layout would have started this tensor at differs too: recompute it per layout
            off, o = 0, 0
            for nm, nn_ in shapes:
                if nm == t:
                    off = o
                    break
                stride = W.grid_blocks(nn_, name) * W.BLOCK
                o += ((nn_ - 1) // (stride * W.PER_CALL) + 1) * 4
            rep = W.normals(SEED, n, name, offset=off).reshape(born[t].shape) * np.float32(0.02)
            r = {"layout_sms": sms, "threads_per_sm": tps, "blocks": W.grid_blocks(n, name), "tensor": t, "numel": n,
                 "corr_born": corr(rep, born[t]), "corr_trained": corr(rep, trained[t])}
            if t == "emb" and unseen:
                r["corr_unseen_rows"] = corr(rep[unseen], trained[t][unseen])
                r["unseen_rows"] = len(unseen)
            rows.append(r)
        del W.LAYOUTS[name]
(RUNS / "train.jsonl").write_text("".join(json.dumps(r) + "\n" for r in rows), "utf8")
(RUNS / "train-meta.json").write_text(json.dumps({"seed": SEED, "steps": STEPS, "losses": losses, "offsets": OFF,
                                                   "unseen_bytes": len(unseen), "text_bytes": len(TEXT)}, indent=1), "utf8")
np.savez_compressed(RUNS / "trained.npz", **{f"born_{k}": v for k, v in born.items()}, **{f"trained_{k}": v for k, v in trained.items()})
for t in ORDER:
    ours = next(r for r in rows if r["tensor"] == t and r["layout_sms"] == 40 and r["threads_per_sm"] == 1536)
    wrong = [r for r in rows if r["tensor"] == t and r["blocks"] != ours["blocks"]]
    if not wrong:          # a tensor smaller than every layout's first pass: drawn the same on every chip (no fingerprint)
        print(f"{t:4s} {ours['numel']} values: every layout draws it identically - too small to carry a fingerprint")
        continue
    other = max(wrong, key=lambda r: r["corr_trained"])
    print(f"{t:4s} born {ours['corr_born']:.4f} trained {ours['corr_trained']:.4f} | best wrong layout trained "
          f"{other['corr_trained']:.4f}" + (f" | unseen rows {ours.get('corr_unseen_rows'):.4f} ({ours.get('unseen_rows')})" if t == "emb" else ""))
# the fair blind score is score.py: each candidate judged only past its own first pass, where layouts disagree
