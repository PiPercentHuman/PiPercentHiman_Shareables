"""commit_flags.py - which of VIctory's latest 300 commits credit a Claude co-author, in time order, for the picture.
  python commit_flags.py -> runs/victory_commit_flags.json   (asserts the count equals runs/repos.json)"""
import json, re, subprocess
from pathlib import Path
HERE = Path(__file__).resolve().parent
CO = re.compile(r"co-authored-by:\s*claude[^<\n]*<[^>]*anthropic\.com>", re.I)
rows = []
for page in (1, 2, 3):
    r = subprocess.run(["gh", "api", f"repos/Marvisak/VIctory/commits?per_page=100&page={page}"], capture_output=True,
                       text=True, encoding="utf-8", errors="replace")
    d = json.loads(r.stdout)
    rows += [{"time": c["commit"]["committer"]["date"], "claude": bool(CO.search(c["commit"]["message"]))} for c in d]
    if len(d) < 100: break
rows.sort(key=lambda x: x["time"])
want = json.loads((HERE / "runs/repos.json").read_text())["repos"]["Marvisak/VIctory"]
assert len(rows) == want["commits_seen"] and sum(r["claude"] for r in rows) == want["commits_crediting_claude"], "window moved"
(HERE / "runs/victory_commit_flags.json").write_text(json.dumps(rows))
print(len(rows), sum(r["claude"] for r in rows), rows[0]["time"], rows[-1]["time"])
