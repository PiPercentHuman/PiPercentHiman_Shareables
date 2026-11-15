"""check_replica.py - rung 2 live, read-only: the card's own torch.randn beside the plain-code replica.

    python check_replica.py --sms 40 [--threads 1536]

Draws every (seed, size) of run.py on this card, rebuilds each one with world.py at the given processor count
(threads per processor as on this card), and counts the values that land in the same place. Writes nothing.
"""
import sys

import numpy as np
import torch

import world as W

SEEDS = range(10)
SIZES = [1 << 16, 1 << 20]

p = torch.cuda.get_device_properties(0)
arg = lambda k, d: int(sys.argv[sys.argv.index(k) + 1]) if k in sys.argv else d
sms, threads = arg("--sms", p.multi_processor_count), arg("--threads", p.max_threads_per_multi_processor)
W.LAYOUTS["replica"] = {"sms": sms, "threads_per_sm": threads, "chip": "replica"}
print(f"card: {p.name}, {p.multi_processor_count} processors x {p.max_threads_per_multi_processor // W.BLOCK} blocks")
print(f"replica: {sms} processors x {threads // W.BLOCK} blocks = {W.grid_blocks(1 << 20, 'replica')} arms, no graphics chip\n")

same = total = 0
worst = 0.0
for size in SIZES:
    s0, t0 = same, total
    for seed in SEEDS:
        torch.manual_seed(seed)
        gpu = torch.randn(size, device="cuda").cpu().numpy()
        rep = W.normals(seed, size, "replica")
        d = np.abs(rep - gpu)
        same, total, worst = same + int((d < 1e-5).sum()), total + size, max(worst, float(d.max()))
    print(f"  seeds 0-{len(SEEDS) - 1}, {size:>9,} numbers each:  {same - s0:>10,} of {total - t0:>10,} in the same place")

print(f"\n{len(SEEDS) * len(SIZES)} draws: {same:,} of {total:,} in the same place")
print(f"largest difference {worst:.7f}")
