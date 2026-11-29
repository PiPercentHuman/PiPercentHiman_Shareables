"""Run the port on a replay with capture and compare against reference frames and checksum.
usage: python src/check.py public_01 [public_02 ...]"""
import os, sys, json, subprocess, shutil, tempfile
import numpy as np
from PIL import Image
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
run = os.path.join(tempfile.gettempdir(), 'lantern_check')
os.makedirs(run, exist_ok=True)
for f in ('beacon.exe', 'beacon.pak'): shutil.copy(os.path.join(root, 'retail', f), run)
shutil.copy(os.path.join(root, 'port', 'lantern.dll'), run)
sums = json.load(open(os.path.join(root, 'reference', 'public_checksums.json')))
ok = True
for name in sys.argv[1:]:
    cap = os.path.join(run, 'cap_' + name)
    shutil.rmtree(cap, ignore_errors=True)
    env = dict(os.environ, LANTERN_REPLAY=os.path.join(root, 'replays', name + '.txt'), LANTERN_CAPTURE=cap,
               LANTERN_UNLOCKED='1', LANTERN_HEADLESS='1')
    out = subprocess.run([os.path.join(run, 'beacon.exe')], env=env, capture_output=True, text=True, timeout=600).stdout
    lines = out.strip().splitlines()
    nframes = len([f for f in os.listdir(cap) if f.endswith('.rgba')]) if os.path.isdir(cap) else 0
    want = sums[name]
    print(name, 'last line:', lines[-1] if lines else None, '| want checksum', want['checksum'],
          '| frames', nframes, 'want', want['frames'])
    if not lines or want['checksum'] not in lines[-1] or nframes != want['frames']: ok = False
    refdir = os.path.join(root, 'reference', name)
    bad = 0
    for f in sorted(os.listdir(refdir)):
        ref = np.asarray(Image.open(os.path.join(refdir, f)).convert('RGB'))
        p = os.path.join(cap, f.replace('.png', '.rgba'))
        if not os.path.exists(p): print('  missing', f); bad += 1; continue
        got = np.fromfile(p, np.uint8).reshape(360, 640, 4)[:, :, :3]
        diff = np.any(got != ref, axis=2)
        if diff.any():
            bad += 1
            ys, xs = np.nonzero(diff)
            if bad <= 8:
                print('  %s: %d px differ, max %d, e.g. (x=%d,y=%d) got %s want %s' % (f, diff.sum(),
                      np.abs(got.astype(int) - ref).max(), xs[0], ys[0], got[ys[0], xs[0]], ref[ys[0], xs[0]]))
    print('  %d / %d reference frames differ' % (bad, len(os.listdir(refdir))))
    if bad: ok = False
print('ALL OK' if ok else 'MISMATCH')
