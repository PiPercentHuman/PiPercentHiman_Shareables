"""replay.py - every recorded verdict, reproduced from the archived runs.

  python replay.py            (about 20 minutes: 2 ports x 20 hidden games, each also played on the console)

The porter's two sessions are archived as git bundles (runs/porter_docs.bundle, runs/porter_nodocs.bundle). Each is
cloned to a scratch folder and judge_commits.py judges every commit again. The verdicts (stage, games with the same
checksum, games and frames identical) must equal runs/timeline*.jsonl. Speed (fps) depends on the machine and its
load, so it is printed beside the recorded value but not compared."""
import json
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
RUNS = HERE / "runs"
KEYS = ("commit", "stage", "booted", "checksum_same", "all_frames_same", "frames_same", "frames")


def rows(p):
    return [json.loads(l) for l in Path(p).read_text().splitlines() if l.strip()]


def main():
    ok = True
    for bundle, timeline in (("porter_docs.bundle", "timeline.jsonl"), ("porter_nodocs.bundle", "timeline_nodocs.jsonl")):
        with tempfile.TemporaryDirectory(dir=HERE / "build") as tmp:
            repo = Path(tmp) / "repo"
            subprocess.run(["git", "clone", "-q", str(RUNS / bundle), str(repo)], check=True)
            out = Path(tmp) / "timeline.jsonl"
            subprocess.run([sys.executable, str(HERE / "judge_commits.py"), str(repo), "--out", str(out)],
                           check=True, capture_output=True)
            want, got = rows(RUNS / timeline), rows(out)
            for w, g in zip(want, got):
                same = all(w.get(k) == g.get(k) for k in KEYS)
                ok &= same
                print(f"{bundle:22s} {w['commit']} {w.get('stage'):14s} recorded fps {w.get('fps_uncapped')} "
                      f"now {g.get('fps_uncapped')}  {'SAME' if same else 'DIFFERENT'}")
            ok &= len(want) == len(got)
    print("every verdict reproduced" if ok else "MISMATCH")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
