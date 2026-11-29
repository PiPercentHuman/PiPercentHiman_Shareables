"""measure_repos.py - how much of the GTA VI port repos' history credits an AI co-author, read from GitHub itself.

  python measure_repos.py   -> runs/repos.json

For each repo: its stars, licence and last push, and its most recent commits (up to 300, newest first): how many
carry a Claude / Anthropic co-author line, and which model names those lines give. Needs `gh` logged in.
The count is of the commits seen (up to 300), never of the whole history; the denominator is written beside it."""
import json
import re
import subprocess
import time
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPOS = ["Marvisak/VIctory", "trustno1-coder/VIctory-NVIDIA", "fxceless/victory-fork", "readmet3xt-lab/foxhound",
         "ItsNotRexed/Leonida"]
CO = re.compile(r"co-authored-by:\s*(claude[^<\n]*)<[^>]*anthropic\.com>", re.I)


def gh(path):
    r = subprocess.run(["gh", "api", path], capture_output=True, text=True, encoding="utf-8", errors="replace")
    return (json.loads(r.stdout) if r.returncode == 0 else None), r.returncode


def main():
    out = {"measured": time.strftime("%Y-%m-%dT%H:%M:%S"), "repos": {}}
    for repo in REPOS:
        meta, code = gh(f"repos/{repo}")
        if meta is None:
            out["repos"][repo] = {"available": False, "gh_exit": code}
            print(repo, "not available")
            continue
        commits = []
        for page in (1, 2, 3):
            d, _ = gh(f"repos/{repo}/commits?per_page=100&page={page}")
            commits += d or []
            if not d or len(d) < 100:
                break
        models = Counter()
        credited = 0
        for c in commits:
            m = CO.findall(c["commit"]["message"])
            if m:
                credited += 1
                models.update(x.strip() for x in m)
        dates = [c["commit"]["committer"]["date"] for c in commits]
        out["repos"][repo] = {"available": True, "stars": meta["stargazers_count"], "forks": meta["forks_count"],
                              "license": (meta.get("license") or {}).get("spdx_id"), "pushed_at": meta["pushed_at"],
                              "created_at": meta["created_at"], "commits_seen": len(commits),
                              "commits_crediting_claude": credited, "models": dict(models),
                              "oldest_seen": min(dates) if dates else None, "newest_seen": max(dates) if dates else None}
        print(repo, out["repos"][repo], flush=True)
    (HERE / "runs").mkdir(exist_ok=True)
    (HERE / "runs/repos.json").write_text(json.dumps(out, indent=1))


if __name__ == "__main__":
    main()
