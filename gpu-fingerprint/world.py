"""How a GPU draws a model's first weights, rebuilt in plain code.

PyTorch fills a float32 tensor with torch.randn / normal_ on CUDA through ONE kernel
(ATen/native/cuda/DistributionTemplates.h, torch 2.6.0, lines 49-61 and 66-87):

    grid.x  = min(SMs * (maxThreadsPerSM / 256), ceil(numel / 256))      # how many blocks of 256 threads
    thread  idx = block * 256 + lane, its own Philox stream: curand_init(seed, subsequence=idx, offset)
    each loop the thread draws curand_normal4 -> 4 normals and writes them to
            li = idx + stride * ii   (ii = 0..3),   then moves on by stride * 4,   stride = grid.x * 256

So the SAME seed puts the SAME numbers in DIFFERENT places on chips with a different number of streaming
multiprocessors (SMs). That is the fingerprint (Will DePue, "Checkpoint forensics", 2026-11-12).

This file is the replica: Philox4x32-10 and curand's Box-Muller in NumPy, for any chip layout. run.py checks it
against a real draw on our card and records every trial; replay.py rebuilds every recorded number without a GPU.
"""
import numpy as np

BLOCK = 256                       # block_size_bound
PER_CALL = 4                      # curand_normal4: four float32 normals per draw (unroll_factor)

# chip layouts: SMs and max resident threads per SM (vendor specs; ours is measured by run.py)
LAYOUTS = {
    "rtx3070-laptop": {"sms": 40, "threads_per_sm": 1536, "chip": "GeForce RTX 3070 Laptop (ours)"},
    "h100-sxm": {"sms": 132, "threads_per_sm": 2048, "chip": "H100 (Hopper)"},
    "b200": {"sms": 148, "threads_per_sm": 2048, "chip": "B200 (Blackwell)"},
    "gb200": {"sms": 152, "threads_per_sm": 2048, "chip": "GB200 (Blackwell)"},
}

M0, M1 = np.uint64(0xD2511F53), np.uint64(0xCD9E8D57)
W0, W1 = np.uint32(0x9E3779B9), np.uint32(0xBB67AE85)
MASK = np.uint64(0xFFFFFFFF)
TWO32_INV = np.float32(2.3283064e-10)               # CURAND_2POW32_INV
TWO32_INV_2PI = np.float32(2.3283064e-10 * 6.2831855)  # CURAND_2POW32_INV_2PI


def grid_blocks(numel, layout):
    L = LAYOUTS[layout]
    return int(min(L["sms"] * (L["threads_per_sm"] // BLOCK), -(-numel // BLOCK)))


def philox(ctr, key):
    """Philox4x32-10 on arrays: ctr (4, n) uint32, key (2,) uint32 -> (4, n) uint32"""
    c = [x.astype(np.uint64) for x in ctr]
    k0, k1 = np.uint64(key[0]), np.uint64(key[1])
    for _ in range(10):
        p0, p1 = M0 * c[0], M1 * c[2]
        hi0, lo0 = p0 >> np.uint64(32), p0 & MASK
        hi1, lo1 = p1 >> np.uint64(32), p1 & MASK
        c = [hi1 ^ c[1] ^ k0, lo1, hi0 ^ c[3] ^ k1, lo0]
        k0 = (k0 + np.uint64(W0)) & MASK
        k1 = (k1 + np.uint64(W1)) & MASK
    return [x.astype(np.uint32) for x in c]


def box_muller(x, y):
    """curand's _curand_box_muller in float32: (sin, cos) * sqrt(-2 log u)"""
    u = x.astype(np.float32) * TWO32_INV + TWO32_INV / np.float32(2)
    v = y.astype(np.float32) * TWO32_INV_2PI + TWO32_INV_2PI / np.float32(2)
    s = np.sqrt(np.float32(-2.0) * np.log(u, dtype=np.float32), dtype=np.float32)
    return np.sin(v, dtype=np.float32) * s, np.cos(v, dtype=np.float32) * s


def normals(seed, numel, layout, offset=0):
    """the float32 tensor torch.randn(numel) gives on this layout right after torch.manual_seed(seed)"""
    blocks = grid_blocks(numel, layout)
    stride = blocks * BLOCK
    out = np.empty(numel, np.float32)
    idx = np.arange(stride, dtype=np.uint64)
    key = (np.uint32(seed & 0xFFFFFFFF), np.uint32((seed >> 32) & 0xFFFFFFFF))
    calls = -(-numel // (stride * PER_CALL))
    for k in range(calls):                                     # the k-th curand_normal4 of every thread
        ctr = [np.full(stride, (offset // 4 + k) & 0xFFFFFFFF, np.uint32), np.zeros(stride, np.uint32),
               (idx & MASK).astype(np.uint32), (idx >> np.uint64(32)).astype(np.uint32)]
        r = philox(ctr, key)
        a, b = box_muller(r[0], r[1])
        c, d = box_muller(r[2], r[3])
        for ii, vals in enumerate((a, b, c, d)):
            li = idx.astype(np.int64) + k * stride * PER_CALL + stride * ii
            ok = li < numel
            out[li[ok]] = vals[ok]
    return out


def who_drew(i, numel, layout):
    """(thread, draw, slot) that wrote element i on this layout"""
    stride = grid_blocks(numel, layout) * BLOCK
    k, rem = divmod(i, stride * PER_CALL)
    ii, thread = divmod(rem, stride)
    return int(thread), int(k), int(ii)
