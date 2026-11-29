"""Compare captured .rgba frames against the reference PNGs.
usage: python compare.py <capture_dir> <reference_dir> [--diff out_dir]"""
import sys, os, glob
import numpy as np
from PIL import Image

cap, ref = sys.argv[1], sys.argv[2]
diffdir = sys.argv[sys.argv.index('--diff') + 1] if '--diff' in sys.argv else None
bad = 0; total = 0
for p in sorted(glob.glob(os.path.join(ref, 'frame_*.png'))):
    n = os.path.basename(p)[:-4]
    r = np.asarray(Image.open(p).convert('RGBA')).astype(int)
    cp = os.path.join(cap, n + '.rgba')
    total += 1
    if not os.path.exists(cp):
        print(n, 'MISSING'); bad += 1; continue
    c = np.fromfile(cp, np.uint8).reshape(360, 640, 4).astype(int)
    d = np.abs(c - r).max(axis=2)
    nd = int((d > 0).sum())
    if nd:
        bad += 1
        ys, xs = np.nonzero(d)
        print(f'{n}: {nd} px differ, max {d.max()}, bbox x{xs.min()}-{xs.max()} y{ys.min()}-{ys.max()}')
        if diffdir:
            os.makedirs(diffdir, exist_ok=True)
            Image.fromarray(np.concatenate([c, r], 1).astype(np.uint8)).save(os.path.join(diffdir, n + '.png'))
print(f'{total - bad}/{total} frames identical')
