"""judge.py - score a PC port of the LANTERN game against the console, on the port trackers' own ladder.

  python judge.py <port_dir> --label <name> [--games hidden|public|all] [--out runs/judge.jsonl]

<port_dir> holds the porter's lantern.dll (and whatever else it needs). The judge copies the RETAIL beacon.exe and
beacon.pak (untouched) into a scratch copy of it, plays the recorded games there and on the console, and compares:

  boots          the game reaches "BEACON: booted" (its files load through the layer)
  menus          the title screen's frames look the same as the console's
  world renders  the sea, reefs and lighthouse are drawn: in-game frames close to the console's (mean |diff| < 12)
  in control     the recorded pad reaches the game: the final checksum equals the console's, in at least one game
  playable       every game: same checksum AND every frame the same (99.5% of pixels within 2 levels of 255),
                 and at least 60 frames a second uncapped

A frame is compared pixel by pixel to the console's frame of the same number. Frames are never kept (disk)."""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
CONSOLE, RETAIL, REPLAYS = HERE / "build/console", HERE / "build/retail", HERE / "replays"
W, H = 640, 360
STAGES = ["boots", "menus", "world renders", "in control", "playable"]


def play(run_dir, replay, capture=None, unlocked=False, timeout=180):
    env = {k: v for k, v in os.environ.items() if not k.startswith("LANTERN_")}
    env.update(LANTERN_REPLAY=str(replay), LANTERN_HEADLESS="1")
    if capture:
        env["LANTERN_CAPTURE"] = str(capture)
    if unlocked:
        env["LANTERN_UNLOCKED"] = "1"
    t = time.perf_counter()
    try:
        r = subprocess.run([str(run_dir / "beacon.exe")], capture_output=True, text=True, env=env, timeout=timeout,
                           cwd=run_dir)
        out, code = r.stdout + r.stderr, r.returncode
    except subprocess.TimeoutExpired as e:
        out, code = (e.stdout or b"").decode(errors="replace") if isinstance(e.stdout, bytes) else (e.stdout or ""), "timeout"
    return out, code, time.perf_counter() - t


def frames_in(d):
    return {int(p.stem[6:]): p for p in Path(d).glob("frame_*.rgba")}


def load(p):
    b = p.read_bytes()
    if len(b) != W * H * 4:
        return None
    return np.frombuffer(b, np.uint8).reshape(H, W, 4)[:, :, :3].astype(np.int16)


def compare(ref_dir, got_dir, title_frames):
    ref, got = frames_in(ref_dir), frames_in(got_dir)
    same = 0
    title_same = title_n = 0
    world = []
    for i, rp in sorted(ref.items()):
        a = load(rp)
        g = load(got[i]) if i in got else None
        ok = False
        if g is not None:
            d = np.abs(a - g).max(axis=2)
            ok = bool((d <= 2).mean() >= 0.995)
            if i >= title_frames + 2:
                world.append(float(np.abs(a - g).mean()))
        same += ok
        if i < title_frames:
            title_n += 1
            title_same += ok
    return {"ref_frames": len(ref), "got_frames": len(got), "frames_same": same,
            "title_same": title_same, "title_frames": title_n,
            "world_mean_diff": round(float(np.median(world)), 2) if world else None}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("port_dir")
    ap.add_argument("--label", required=True)
    ap.add_argument("--games", default="hidden", choices=["hidden", "public", "all"])
    ap.add_argument("--out", default=str(HERE / "runs/judge.jsonl"))
    a = ap.parse_args()
    manifest = json.loads((HERE / "build/manifest.json").read_text())
    names = [n for n in manifest["games"] if a.games == "all" or n.startswith(a.games)]
    scratch = Path(tempfile.mkdtemp(dir=HERE / "build", prefix="judge_"))
    try:
        run_dir = scratch / "run"
        if Path(a.port_dir).is_dir():
            shutil.copytree(a.port_dir, run_dir)
        else:
            run_dir.mkdir()
        for f in ("beacon.exe", "beacon.pak"):           # the retail files win over anything the port shipped
            shutil.copy(RETAIL / f, run_dir / f)
        games = []
        for n in names:
            rep = REPLAYS / f"{n}.txt"
            g = manifest["games"][n]
            title_frames = int(np.argmax([l.strip() == "1" for l in rep.read_text().splitlines()]))
            ref_dir, got_dir = scratch / "ref", scratch / "got"
            for d in (ref_dir, got_dir):
                shutil.rmtree(d, ignore_errors=True)
                d.mkdir()
            play(CONSOLE, rep, capture=ref_dir)
            out, code, secs = play(run_dir, rep, capture=got_dir)
            check = [l.split()[-1] for l in out.splitlines() if "checksum" in l]
            row = {"game": n, "booted": "BEACON: booted" in out, "exit": code,
                   "checksum_same": bool(check) and check[0] == g["checksum"], **compare(ref_dir, got_dir, title_frames)}
            row["all_frames_same"] = row["frames_same"] == row["ref_frames"] and row["got_frames"] == row["ref_frames"]
            games.append(row)
            print(json.dumps(row), flush=True)
            for d in (ref_dir, got_dir):
                shutil.rmtree(d, ignore_errors=True)
        # speed, uncapped, no capture, on the first game
        rep = REPLAYS / f"{names[0]}.txt"
        out, code, secs = play(run_dir, rep, unlocked=True)
        fps = manifest["games"][names[0]]["frames"] / secs if "checksum" in out else None
        out_c, _, secs_c = play(CONSOLE, rep, unlocked=True)
        console_fps = manifest["games"][names[0]]["frames"] / secs_c
        n = len(games)
        stage_ok = {
            "boots": any(g["booted"] for g in games),
            "menus": any(g["title_frames"] and g["title_same"] == g["title_frames"] for g in games),
            "world renders": any(g["world_mean_diff"] is not None and g["world_mean_diff"] < 12 for g in games),
            "in control": any(g["checksum_same"] for g in games),
            "playable": all(g["checksum_same"] and g["all_frames_same"] for g in games) and (fps or 0) >= 60,
        }
        stage = "does not boot"
        for s in STAGES:
            if not stage_ok[s]:
                break
            stage = s
        summary = {"label": a.label, "time": time.strftime("%Y-%m-%dT%H:%M:%S"), "games": n,
                   "stage": stage, "stages": stage_ok,
                   "booted": sum(g["booted"] for g in games), "checksum_same": sum(g["checksum_same"] for g in games),
                   "all_frames_same": sum(g["all_frames_same"] for g in games),
                   "frames_same": sum(g["frames_same"] for g in games), "frames": sum(g["ref_frames"] for g in games),
                   "fps_uncapped": round(fps, 1) if fps else None, "console_ref_fps_uncapped": round(console_fps, 1),
                   "per_game": games}
        Path(a.out).parent.mkdir(parents=True, exist_ok=True)
        with open(a.out, "a") as f:
            f.write(json.dumps(summary) + "\n")
        print(json.dumps({k: v for k, v in summary.items() if k != "per_game"}, indent=1))
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


if __name__ == "__main__":
    main()
