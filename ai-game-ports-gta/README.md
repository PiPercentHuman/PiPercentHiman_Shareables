# ai-game-ports-gta

The GTA VI PC ports run the Xbox game's own program on Windows. They don't decompile it or rewrite it: they answer
it. A **compatibility layer** takes the place of the console's system library and its graphics, and the game's code
runs untouched. Can an AI build one from what those porters had: the program, its game files and no source code?

We never touched the leaked files. We set up the same situation with a game of our own:

- **LANTERN** (`console/`) is a small games console made up for this test. Its CPU is x86-64, like an Xbox
  Series and a PC. A game calls the console through 10 system calls in `lantern.dll` (`console/lantern.h`), and draws
  with 7 shaders in the console's own bytecode, shipped in a pack file. `console/SDK.md` is the console's manual.
- **Beacon** (`game/`) is the lighthouse game from the first test ([ai-game-ports](../ai-game-ports/)), built for
  LANTERN. Its game logic is unchanged.
- **The porter** was Claude Code (Opus 5.5), alone in a sandbox, handed exactly what a GTA porter has: the retail
  `beacon.exe` and `beacon.pak` (no source), two recorded games with the console's frames, and a one-page brief:
  "Port Beacon from the LANTERN console to this Windows PC". It ran twice: once with the console's manual and once
  without. The brief is the first commit in each session's history.
- **The judge** (`judge.py`) plays 20 recorded games the porter never saw, on the console and through the port, and
  compares every frame. It uses the port trackers' own ladder: boots, menus, world renders, in control, playable.
  Playable means every game ends on the same checksum, every frame is the same, and it runs at 60 frames a second or
  more.

## Results

| | playable after | hidden games the same | frames the same | speed (the console: 60 fps) |
|---|---|---|---|---|
| with the manual | 7 minutes | 20 of 20 | 11,348 of 11,348 | about 604 fps |
| without the manual | 12 minutes | 20 of 20 | 11,348 of 11,348 | about 271 fps |

- Without the manual, it worked the shader bytecode out from the bytes: all 15 instructions the game uses.
- The game's own program ran unmodified both times. The only new file is the porter's `lantern.dll`.
- Each session's history is in `runs/porter_docs.bundle` and `runs/porter_nodocs.bundle`, and its notes are in
  `runs/porter_*/NOTES.md`. `runs/timeline*.jsonl` is the judge's verdict at every commit, so the time to "playable"
  comes from the judge and not from the porter's own messages.
- `runs/agent_session*.jsonl` are the two Claude Code sessions as recorded, with this machine's paths replaced by
  `<work>` and `<tmp>`.

Our console is tiny and was made for the test; GTA VI's is real and vast. This shows the method, not the scale.

## The GTA VI repositories

`measure_repos.py` reads the GTA VI port repositories' recent history from GitHub itself (`runs/repos.json`): for each
one, how many of its latest commits (up to 300) carry a Claude co-author line. In VIctory, 109 of the latest 300 did.
`commit_flags.py` lists which ones, in time order.

## Run it again

```bash
python build.py     # the console, Beacon's console build, the retail files, the recorded games and the reference
python replay.py    # clones both sessions and judges every commit again; every verdict must match runs/timeline*.jsonl
python judge.py <port_dir> --label <name>   # judge any port: a folder holding its lantern.dll
```

The build needs MinGW-w64 gcc on PATH, or `MINGW_BIN` set to its `bin` folder. `replay.py` takes about 20 minutes.
The speed depends on your machine, so `replay.py` prints it beside the recorded value but doesn't compare it.
