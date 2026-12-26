# Single-thread micro task duration: 2, 3 and 5 s (2026-12-24)

**Why.** A full run is its fixed durations on any CPU ([runtime-2026-12-24](../runtime-2026-12-24/README.md)): 180 s
multi-thread and 21 x 5 s single-thread. 5 s was chosen because single-thread was flat from 5 to 60 s
([run-to-run-spread.md](../../run-to-run-spread.md#micro-task-duration-5-s-vs-15-s-2026-12-04)); shorter was never
measured. Would 2 or 3 s do as well?

**Run.** [run.sh](run.sh) (scripts/parity/duration/run.sh with the current 21 single-thread benchmarks and the full
run's arguments; the order of the durations rotated each round): 12 rounds, each benchmark at 2, 3 and 5 s, pinned to
CPU 2 with `taskset`, the working tree of 2026-12-24 (`out/claude/chacha`, x86_64 CI build). 10900K with turbo off,
`performance` governor, timers stopped; restored afterwards. 01:20:09-02:04:15, 3:38 per round, all 756 results
present. Data: [dur.csv](data.tar.xz), [dur.csv.log](data.tar.xz); table by scripts/parity/duration/summary.py in
[summary.txt](summary.txt).

| Benchmark | Spread 2 s | 3 s | 5 s | Median 3 s / 2 s | 5 s / 2 s |
|---|---|---|---|---|---|
| Parallel zlib compression | 11.48% | 10.42% | 7.45% | 1.014 | 1.013 |
| XML parsing | 4.65% | 4.04% | 3.70% | 1.001 | 1.001 |
| Photo filters | 3.23% | 3.33% | 3.39% | 1.001 | 1.000 |
| Spectrogram | 1.80% | 0.30% | 0.28% | 1.001 | 1.001 |
| Regex | 1.16% | 2.47% | 1.45% | 1.000 | 1.000 |
| JSON parsing | 0.93% | 1.12% | 1.62% | 0.997 | 1.000 |
| the other 15 | 0.03-0.87% | 0.02-0.86% | 0.01-1.19% | 0.997-1.001 | 0.999-1.002 |

**Findings.**
- **2 s measures the same as 5 s.** Every median at 2 s is within 0.3% of 5 s except parallel zlib (1.3%, its known
  L2 lottery, [known-issues.md](../../known-issues.md#accepted-run-to-run-effects)). The spreads are about the same at
  all three durations; the benchmarks with a larger spread (parallel zlib, XML, photo filters) have it for their known
  causes, not for the duration. Spectrogram's 1.8% at 2 s is one run at 0.984.
- **Saving:** single-thread at 2 s would make a run 63 s shorter (293 s to about 230 s on the 10900K, -21%); at 3 s,
  42 s (-14%).

**Limits.** One machine, turbo off, pinned, the benchmarks run on their own (in a full run they follow the
multi-thread block; single-thread did not depend on its place, scoring.md). Not covered: CPUs whose clock ramps up
under the `powersave`/`schedutil` governor or a laptop's power management (the first part of a short window may run
below full clock), OS-scheduled hybrid CPUs (the scheduler moving the thread in the first milliseconds), and slow
machines where one iteration is longer than 2 s (a micro task then runs one longer iteration; compilation took about
2.5 s per iteration on a Pentium 4). Nothing changed in the code; the duration is the owner's decision.

## The 13600K at default settings, OS-scheduled (2026-12-24, evening)

**Run.** The same script with `CPU=none` (no `taskset`: the scheduler places each run, as in a full run's
single-thread block) on the local i5-13600K at its defaults: `powersave` governor with HWP,
`balance_performance`, turbo on, the desktop in use (load about 2). 12 rounds, 18:40:49-19:23:42, 3:34 per round,
all 756 results present. Data and table: [13600k/](13600k/) (`dur.csv`, `summary.txt`).

**Placement.** Every run landed on a P-core: ChaCha20-Poly1305's lowest of 36 runs is 664 MB/s (P-core 663, E-core 411
in crypto-o3-2026-12-23), and no benchmark has a run near the E-core level.

| | 2 s | 3 s | 5 s |
|---|---|---|---|
| Median spread over the 21 benchmarks | 1.29% | 1.02% | 1.01% |
| Geometric mean of the medians, relative to 5 s | 0.9989 | 0.9996 | 1 |
| Largest spreads | spectrogram 3.6%, JSON 3.5%, physics 3.3%, JPEG 2.6%, chess 2.5% | compilation 3.0%, JSON 2.8%, spectrogram 2.6%, chess 2.5% | spectrogram 2.4%, JSON 2.3%, compilation 2.2%, chess 1.9% |

**Findings.**
- **At defaults, 2 s reads 0.1% lower and spreads a little more** than 5 s (1.29% against 1.01% median spread; physics
  3.3% against 1.1%, JPEG 2.6% against 0.6%, one or two low runs each). Consistent with the clock ramp and the busy
  desktop catching a larger share of a short window; the medians move by at most 0.6% (physics, chess).
- **3 s matches 5 s** on both measures (1.02% and 0.9996).
- Both machines together: 2 s is good on a quiet, fixed-clock machine and slightly noisier at desktop defaults; 3 s is
  as good as 5 s on both and saves 42 s per run (-14%), 2 s 63 s (-21%).

Not covered still: laptops on battery, Windows, ARM, a hybrid CPU whose scheduler puts single-thread work on an
E-core, and slow machines with iterations over 2-3 s. Nothing changed in the code; the duration is the owner's
decision.

**Decision (2026-12-24).** The owner chose 3 s: `FullBenchmarkInstance::RunSingleThread` passes `Seconds(3)`
(uncommitted); scoring.md updated.

**Full-run check with 3 s (2026-12-24, evening).** The working tree with `Seconds(3)`, rebuilt (`out/claude/chacha`,
x86_64 CI build), one `elpida-cli --iterations=1` per machine, both exit 0 with 26 results. Data in
[full-3s/](data.tar.xz).

| Machine | Setup | Full run | Single-thread | Multi-thread | Total |
|---|---|---|---|---|---|
| 10900K | turbo off, `performance`, timers stopped (restored after); the box had rebooted just before, `/tmp/isa` recreated | 251.0 s (293 s with 5 s) | 996.4 | 999.2 | 997.8 |
| 13600K | defaults, desktop in use | 249.9 s | 1840.5 | 1692.5 | 1765.0 |

A first local run ended after 54 s with "Failed to run benchmark" and no results: the owner's desktop crashed during
it (not the benchmark); the rerun above is clean. The CLI's estimate before the run said 2.17 minutes against 4.09
taken (13600K): `apps/CLI/Main.cpp` estimates 5 s per result (26 x 5 s = 130 s) and leaves out the multi-thread
durations (60 + 4 x 30 s); it was off before this change too. Fixed afterwards (owner's go-ahead): the estimate
sums each benchmark's own duration (`FullBenchmarkInstance::GetDuration`: the multi-thread duration, or
`SingleThreadDuration`, now the one place the 3 s is set) times the iterations, plus the delays; it prints 4.05
minutes for one run (243 s of measured durations; the runs took 250-251 s) and 8.43 for two with a 10 s delay.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
