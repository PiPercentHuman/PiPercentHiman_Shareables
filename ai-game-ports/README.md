# ai-game-ports

Can a decompiler, or a local AI model, turn a game's machine code back into C that compiles to the *same* machine
code, the "matching" rule the big decompilation and recompilation projects hold themselves to? And does code that
matches, or nearly matches, play the same game?

**Beacon** (`game/`) is a small original game written for this test: a lighthouse beam steers boats past reefs into
a harbour, in 11 functions (199 lines). It is built twice with MinGW-w64 gcc 16.2 for x86-64, at `-O0` and `-O2`,
then stripped. Every contender gets one function's machine code at a time.

| Contender | What it is | Handed |
|---|---|---|
| `ghidra` | Ghidra 12.2's decompiler, raw (the baseline, no model) | the machine code |
| `llm4decompile` | LLM4Decompile-9B-v2 (Q4_K_M, llama.cpp), trained to refine Ghidra's output | Ghidra's C |
| `qwen` | Qwen3.5-9B (Q4_K_M), a general model | the machine code, Ghidra's C and the header |
| `qwen-retry` | the same model, shown the compiler error or the instruction diff of its answer, up to 3 more tries | its last answer and the diff |

Everything runs locally, with greedy decoding. `match.py` is the referee: compile the candidate with the same
compiler and flags, disassemble, compare instruction by instruction (relocations by kind, not address).

## Results (22 cases = 11 functions × 2 builds)

| | matched exactly | compiled | mean share of the original's instructions (O0 / O2) |
|---|---|---|---|
| Ghidra | 3 | 6 | 0.20 / 0.24 |
| LLM4Decompile | 4 | 22 | 0.78 / 0.53 |
| Qwen3.5 | 2 | 17 | 0.44 / 0.38 |

- Qwen never finished two answers (`make_world -O0`, `play -O2`): it repeated itself up to the 12,000-token cap.
- The retry loop: 60 more tries on the 20 cases Qwen missed matched none. The best try beat the first answer 7 times
  and did worse 4 times, and 12 cases got the same answer three times in a row.
- Behaviour: swapping one LLM4Decompile function into the original game and playing 20 recorded games, 7 of the 11
  `-O0` functions play exactly right (2 match exactly). With all 11 swapped in at once, 0 of 20 games are the same.
  The four that play wrong are `spawn_boats`, `beam_hits`, `steer` and `checksum`.

## Run it again

```bash
python build.py      # compile Beacon at -O0 and -O2, strip, list the functions -> build/
python match.py      # the referee's self-test: the original source against itself scores 100% everywhere
python run.py        # every contender (needs Ghidra and two llama.cpp servers) -> runs/<contender>.jsonl
python replay.py     # re-judge every recorded answer: 126 of 126 must reproduce
python show.py       # play()'s instructions side by side, then the whole rebuilt game on the 20 recorded games
```

The tools are found on PATH (`gcc`, `objdump`, `nm`, `strip`, `llama-server`); set `GCC`, `OBJDUMP`, `NM`, `STRIP`, `LLAMA_SERVER`, `LLM4DECOMPILE_GGUF` or `QWEN_GGUF` to point at them elsewhere. `replay.py` and `show.py` need only gcc and objdump.

`runs/replies/` keeps every prompt and raw reply, so each answer can be re-judged without a model.
