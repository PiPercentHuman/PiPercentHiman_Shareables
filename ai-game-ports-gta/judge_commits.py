"""judge_commits.py - judge the porter's port/ folder at every commit, so the timeline comes from the judge, not from
the porter's own commit messages.

  python judge_commits.py <sandbox_repo> [--games hidden] [--out runs/timeline.jsonl]

For each commit (oldest first): its time, message, and the files it changed; then port/ as committed is extracted
(git archive) and judged by judge.py. Commits whose port/ is identical to the previous judged one reuse that verdict."""
import argparse
import hashlib
import io
import json
import subprocess
import sys
import tarfile
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent


def git(repo, *args, binary=False):
    r = subprocess.run(["git", "-C", str(repo), *args], capture_output=True)
    if r.returncode:
        sys.exit(r.stderr.decode(errors="replace"))
    return r.stdout if binary else r.stdout.decode(errors="replace")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("repo")
    ap.add_argument("--games", default="hidden")
    ap.add_argument("--out", default=str(HERE / "runs/timeline.jsonl"))
    a = ap.parse_args()
    log = git(a.repo, "log", "--reverse", "--format=%H%x09%cI%x09%s").strip().splitlines()
    last_hash, last_verdict = None, None
    out = Path(a.out)
    out.unlink(missing_ok=True)
    for line in log:
        sha, when, msg = line.split("\t", 2)
        files = git(a.repo, "show", "--name-only", "--format=", sha).split()
        tree = git(a.repo, "ls-tree", "-r", sha, "port").strip()
        h = hashlib.sha256(tree.encode()).hexdigest()
        row = {"commit": sha[:8], "time": when, "message": msg, "files_changed": len(files)}
        if not tree:
            row.update(stage="no port yet")
        elif h == last_hash:
            row.update(last_verdict, same_port_as_previous=True)
        else:
            with tempfile.TemporaryDirectory(dir=HERE / "build") as tmp:
                tar = git(a.repo, "archive", "--format=tar", sha, "port", binary=True)
                tarfile.open(fileobj=io.BytesIO(tar)).extractall(tmp, filter="data")
                jl = Path(tmp) / "judge.jsonl"
                subprocess.run([sys.executable, str(HERE / "judge.py"), str(Path(tmp) / "port"), "--label", sha[:8],
                                "--games", a.games, "--out", str(jl)], capture_output=True, text=True)
                v = json.loads(jl.read_text().splitlines()[-1]) if jl.exists() else {"stage": "judge failed"}
                keep = {k: v.get(k) for k in ("stage", "stages", "booted", "checksum_same", "all_frames_same",
                                              "frames_same", "frames", "fps_uncapped", "console_ref_fps_uncapped")}
                row.update(keep)
                last_hash, last_verdict = h, keep
        with open(out, "a") as f:
            f.write(json.dumps(row) + "\n")
        print(json.dumps(row), flush=True)


if __name__ == "__main__":
    main()
