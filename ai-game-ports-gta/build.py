"""build.py - make the LANTERN console, Beacon's console build, its game files, the recorded games and the reference.

  python build.py            -> build/console/  (beacon.exe + beacon.pak + lantern.dll: the game ON the console)
                                build/retail/   (beacon.exe + beacon.pak only: what the porter gets, like a dumped game)
                                replays/        (public_01..02, hidden_01..20: pad masks, one line a frame)
                                reference/      (the console's own frames of the public games, PNG, every 10th + key frames,
                                                 and the checksums of the public games)

Beacon's game logic (game/beacon.c, beacon.h) is copied unchanged from the first test (../ai-game-ports in this repository)."""
import hashlib
import json
import os
import random
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
# MinGW-w64 gcc: set MINGW_BIN to its bin folder, or have gcc on PATH
BIN = Path(os.environ["MINGW_BIN"]) if os.environ.get("MINGW_BIN") else Path(shutil.which("gcc") or "gcc").parent
GCC = BIN / "gcc.exe"
CONSOLE, RETAIL, REPLAYS, REF = HERE / "build/console", HERE / "build/retail", HERE / "replays", HERE / "reference"
W, H = 640, 360

OPS = {"mov": (0x01, "da"), "ldi": (0x02, "di"), "ldu": (0x03, "dk"), "add": (0x10, "dab"), "sub": (0x11, "dab"),
       "mul": (0x12, "dab"), "div": (0x13, "dab"), "min": (0x14, "dab"), "max": (0x15, "dab"), "mad": (0x16, "dab"),
       "slt": (0x17, "dab"), "sin": (0x20, "da"), "flr": (0x21, "da"), "frc": (0x22, "da"), "abs": (0x23, "da"),
       "sqrt": (0x24, "da"), "kill": (0x30, "a"), "out": (0x31, "dab"), "end": (0x3F, "")}

FONT = {  # 5 x 7, rows top to bottom, bit 4 = left
    "A": "0E 11 11 1F 11 11 11", "B": "1E 11 11 1E 11 11 1E", "C": "0E 11 10 10 10 11 0E", "D": "1E 11 11 11 11 11 1E",
    "E": "1F 10 10 1E 10 10 1F", "F": "1F 10 10 1E 10 10 10", "G": "0E 11 10 17 11 11 0F", "H": "11 11 11 1F 11 11 11",
    "I": "0E 04 04 04 04 04 0E", "J": "07 02 02 02 02 12 0C", "K": "11 12 14 18 14 12 11", "L": "10 10 10 10 10 10 1F",
    "M": "11 1B 15 15 11 11 11", "N": "11 11 19 15 13 11 11", "O": "0E 11 11 11 11 11 0E", "P": "1E 11 11 1E 10 10 10",
    "Q": "0E 11 11 11 15 12 0D", "R": "1E 11 11 1E 14 12 11", "S": "0F 10 10 0E 01 01 1E", "T": "1F 04 04 04 04 04 04",
    "U": "11 11 11 11 11 11 0E", "V": "11 11 11 11 11 0A 04", "W": "11 11 11 15 15 15 0A", "X": "11 11 0A 04 0A 11 11",
    "Y": "11 11 0A 04 04 04 04", "Z": "1F 01 02 04 08 10 1F", "0": "0E 11 13 15 19 11 0E", "1": "04 0C 04 04 04 04 0E",
    "2": "0E 11 01 02 04 08 1F", "3": "1F 02 04 02 01 11 0E", "4": "02 06 0A 12 1F 02 02", "5": "1F 10 1E 01 01 11 0E",
    "6": "06 08 10 1E 11 11 0E", "7": "1F 01 02 04 08 08 08", "8": "0E 11 11 0E 11 11 0E", "9": "0E 11 11 0F 01 02 0C",
    ":": "00 0C 0C 00 0C 0C 00", "-": "00 00 00 1F 00 00 00", ".": "00 00 00 00 00 0C 0C"}
GLYPHS = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:-."


def assemble(src):
    """LSA text -> {name: [words]}"""
    out, cur = {}, None
    for raw in src.splitlines():
        line = raw.split(";")[0].strip()
        if not line:
            continue
        if line.startswith(".shader"):
            cur = out.setdefault(line.split()[1], [])
            continue
        name, _, rest = line.partition(" ")
        op, form = OPS[name]
        args = [a.strip() for a in rest.split(",")] if rest.strip() else []
        assert len(args) == len(form), f"{line}: wants {form}"
        reg = lambda a: int(a.lstrip("ru"))
        d = a = b = 0
        imm = None
        for f, v in zip(form, args):
            if f == "d": d = reg(v)
            elif f == "a": a = reg(v)
            elif f == "b": b = reg(v)
            elif f == "k": a = reg(v)
            elif f == "i": imm = struct.unpack("<I", struct.pack("<f", float(v)))[0]
        if form == "a":           # KILL a: its register sits in the a field
            pass
        cur.append(op | d << 8 | a << 16 | b << 24)
        if imm is not None:
            cur.append(imm)
    return out


def font_texture():
    """the glyph atlas (8 x 8 cells, 8 to a row) stored in the console's 16 x 16 tiled layout"""
    tw, th = 64, 48
    lin = np.zeros((th, tw), np.uint8)
    for g, ch in enumerate(GLYPHS):
        if ch == " ":
            continue
        cx, cy = (g % 8) * 8, (g // 8) * 8
        for r, hx in enumerate(FONT[ch].split()):
            bits = int(hx, 16)
            for c in range(5):
                if bits & (1 << (4 - c)):
                    lin[cy + r, cx + c] = 255
    tiled = np.zeros(tw * th, np.uint8)
    for y in range(th):
        for x in range(tw):
            tiled[((y // 16) * (tw // 16) + (x // 16)) * 256 + (y % 16) * 16 + (x % 16)] = lin[y, x]
    return tiled.tobytes(), tw, th


def pack(shaders, font):
    """LPAK: magic, count, entries {name[16], offset, size, extra}, data"""
    items = [(n, struct.pack(f"<{len(w)}I", *w), 0) for n, w in shaders.items()]
    items.append(("font", font[0], font[1] | font[2] << 16))
    head = 8 + 28 * len(items)
    blob, table, off = b"", b"", head
    for n, data, extra in items:
        table += n.encode().ljust(16, b"\0") + struct.pack("<III", off, len(data), extra)
        blob += data
        off += len(data)
    return b"LPAK" + struct.pack("<I", len(items)) + table + blob


def sh(*cmd):
    r = subprocess.run([str(c) for c in cmd], capture_output=True, text=True, env={**os.environ, "PATH": f"{BIN};" + os.environ["PATH"]})
    if r.returncode:
        sys.exit(f"FAILED {' '.join(map(str, cmd))}\n{r.stdout}\n{r.stderr}")
    return r


def make_replay(rng):
    """a recorded game: wait on the title, press A, then play with A (send boats), up/down (beam width)"""
    lines = ["0"] * rng.randint(5, 90) + ["1", "1"]
    for _ in range(120 * 4 + 45 + 4):
        p = rng.random()
        if p < 0.035: lines += ["1", "1", "0"]
        elif p < 0.05: lines += ["4", "0"]
        elif p < 0.065: lines += ["8", "0"]
        else: lines.append("0")
    return "\n".join(lines) + "\n"


def run_console(replay, capture=None, unlocked=False):
    env = {**os.environ, "LANTERN_REPLAY": str(replay), "LANTERN_HEADLESS": "1"}
    if capture:
        env["LANTERN_CAPTURE"] = str(capture)
    if unlocked:
        env["LANTERN_UNLOCKED"] = "1"
    r = subprocess.run([str(CONSOLE / "beacon.exe")], capture_output=True, text=True, env=env, timeout=600, cwd=CONSOLE)
    return r


def main():
    for d in (CONSOLE, RETAIL, REPLAYS, REF):
        d.mkdir(parents=True, exist_ok=True)
    shaders = assemble((HERE / "game/shaders.lsa").read_text())
    pak = pack(shaders, font_texture())
    for d in (CONSOLE, RETAIL):
        (d / "beacon.pak").write_bytes(pak)
    sh(GCC, "-O2", "-shared", "-I", HERE / "console", HERE / "console/lantern_console.c", "-o", CONSOLE / "lantern.dll",
       f"-Wl,--out-implib,{HERE / 'build/liblantern.a'}")
    sh(GCC, "-O2", "-s", "-fno-ident", "-I", HERE / "console", "-I", HERE / "game", HERE / "game/beacon_console.c",
       HERE / "game/beacon.c", "-L", HERE / "build", "-llantern", "-o", CONSOLE / "beacon.exe")
    shutil.copy(CONSOLE / "beacon.exe", RETAIL / "beacon.exe")
    rng = random.Random(20261128)
    names = [f"public_{i:02d}" for i in (1, 2)] + [f"hidden_{i:02d}" for i in range(1, 21)]
    manifest = {"shaders": {n: len(w) for n, w in shaders.items()}, "pak_bytes": len(pak),
                "exe_sha256": hashlib.sha256((RETAIL / "beacon.exe").read_bytes()).hexdigest(), "games": {}}
    for n in names:
        (REPLAYS / f"{n}.txt").write_text(make_replay(rng))
    for n in names:
        public = n.startswith("public")
        with tempfile.TemporaryDirectory(dir=HERE / "build") as tmp:
            r = run_console(REPLAYS / f"{n}.txt", capture=tmp)
            frames = sorted(Path(tmp).glob("frame_*.rgba"), key=lambda p: int(p.stem[6:]))
            out = r.stdout.strip().splitlines()
            check = [l.split()[-1] for l in out if "checksum" in l]
            seed = [int(l.split()[-1]) for l in out if " seed " in l]
            manifest["games"][n] = {"frames": len(frames), "checksum": check[0] if check else None,
                                    "seed": seed[0] if seed else None, "exit": r.returncode}
            if public:
                dest = REF / n
                dest.mkdir(exist_ok=True)
                for i, f in enumerate(frames):
                    if i % 10 == 0 or i == len(frames) - 1:
                        a = np.frombuffer(f.read_bytes(), np.uint8).reshape(H, W, 4)[:, :, :3]
                        Image.fromarray(a).save(dest / f"frame_{i:05d}.png")
        print(n, manifest["games"][n], flush=True)
    (HERE / "build/manifest.json").write_text(json.dumps(manifest, indent=1))
    (REF / "public_checksums.json").write_text(json.dumps(
        {n: {k: manifest["games"][n][k] for k in ("frames", "checksum")} for n in names if n.startswith("public")}, indent=1))
    # what the retail exe asks of a PC (its imports): the porter's first clue
    imp = sh(BIN / "objdump.exe", "-p", RETAIL / "beacon.exe").stdout
    (HERE / "build/retail_imports.txt").write_text(imp)
    print("lantern imports:", [l.split()[-1] for l in imp.splitlines() if "ln_" in l])


if __name__ == "__main__":
    main()
