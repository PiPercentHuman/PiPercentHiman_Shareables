"""Re-judge every recorded answer without any model: recompile the stored C and compare it again.

  python replay.py         exits 1 on the first record whose verdict does not reproduce

Each record keeps the exact C a contender gave (runs/<contender>.jsonl, field "c"); the referee is match.py
(the same compiler, flags and comparison). The whole replies, prompts included, are in runs/replies/.
"""
import json
import sys
from pathlib import Path

import match as M

HERE = Path(__file__).resolve().parent
total = 0
for f in sorted((HERE / "runs").glob("*.jsonl")):
    if f.stem in ("game", "each"):
        continue
    rows = [json.loads(l) for l in f.read_text("utf8").splitlines() if l.strip()]
    for r in rows:
        got = M.match(r["fn"], r["c"], r["opt"])
        if (got["compiled"], got["exact"], got["score"]) != (r["compiled"], r["exact"], r["score"]):
            sys.exit(f"{f.stem} {r['opt']} {r['fn']} try {r['try']}: recorded {(r['compiled'], r['exact'], r['score'])}, "
                     f"replayed {(got['compiled'], got['exact'], got['score'])}")
    total += len(rows)
    print(f"{f.stem:14s} {len(rows)} answers re-judged  OK")
print(f"{total} of {total} answers reproduce their verdicts")
