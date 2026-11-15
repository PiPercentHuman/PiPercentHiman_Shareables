# gpu-fingerprint

Does a model's starting weights record which GPU drew them? This is a small, fully replayable test of the effect
behind Will DePue's [Checkpoint forensics](https://unemploymentlabs.com/checkpoint-forensics) (2026-11-12).

PyTorch fills a CUDA tensor with `torch.randn` through one kernel
([DistributionTemplates.h, v2.6.0](https://github.com/pytorch/pytorch/blob/v2.6.0/aten/src/ATen/native/cuda/DistributionTemplates.h)).
The number of thread blocks it launches depends on the chip's count of streaming multiprocessors. So the same seed puts
the same numbers in different places on differently shaped chips. `world.py` rebuilds that kernel in plain NumPy
(Philox4x32-10 + curand's Box-Muller) for any chip layout.

## What was run

| Rung | What changes | Result |
|---|---|---|
| 1 | same seed, CPU vs GPU | two different generators, unrelated numbers |
| 2 | the plain-code replica at the measuring card's layout (40 SMs × 6 blocks = 240) vs that card's real draw | 11,141,120 of 11,141,120 values in the same place, largest difference 2.9e-6 |
| 3 | the replica at other layouts (H100 SXM 1,056 blocks, B200 1,184, GB200 1,216) | about 6% of a million numbers land in the same slot |
| 4 | blind test: 142 chip layouts scored on the numbers alone | the right layout scores 993.5 sigma, the best wrong one 2.4 |
| 4b | the same after heavy noise (W + 4× noise) | 240.4 against 2.3 |
| 5 | a small byte-level model, dealt from a known seed and trained 3,000 steps on *The Time Machine* | one trained layer 36.0 sigma (wrong layouts under 3), the output layer 20.1; the 178 byte values the novel never uses keep their rows as dealt |

Boundaries the test shows: the pattern counts blocks, not chips (30 SMs × 8 blocks also gives 240 and an identical
deal); a tensor smaller than one pass (blocks × 256 values) carries nothing; and the starting weights name only the
chips that drew them, not the chips that trained the model or who owned them.

## Run it again

```bash
python run.py        # torch + CUDA: rungs 1-4 -> runs/draws.jsonl, runs/scores.jsonl, runs/gpu-draws.npz
python train.py      # torch + CUDA: rung 5 -> runs/train.jsonl, runs/trained.npz
python score.py      # no GPU: the blind test on every layout -> runs/blind.jsonl
python replay.py     # no GPU: rebuilds every recorded number and exits 1 on the first that does not reproduce
python check_replica.py --sms 40   # torch + CUDA, read-only: your card's draw beside the replica at that SM count
```

`corpus.txt` is *The Time Machine* by H. G. Wells (public domain, Project Gutenberg).
