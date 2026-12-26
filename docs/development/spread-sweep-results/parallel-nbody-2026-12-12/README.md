# Parallel NBody Simulation: one system advanced by all threads, 2026-12-12

Why: a shared-job multi-thread benchmark of a different kind from compilation, ray tracing and SVG: the threads must
wait for each other every step, as in a physics simulation
([mt-design-old-vs-new-2026-12-11](../mt-design-old-vs-new-2026-12-11/README.md),
[tiled-svg-2026-12-12](../tiled-svg-2026-12-12/README.md)).

## The benchmark (not in the full run)

New, next to NBody Simulation (5 bodies, unchanged): `src/Benchmarks/Math/ParallelNBody*` (math-benchmarks index 5,
appended). Config: 2048 bodies, chunks of 16 bodies.

- `ParallelNBodySystem`: 2048 bodies in single precision (`Float`), structure of arrays, 80 KB in all. A step computes
  on every body the softened gravity of all 2048 (no pair symmetry, so a body is written by one thread only) and moves
  it. Positions are double-buffered; velocities belong to their body. The bodies come from a fixed 64-bit LCG.
- One iteration advances one chunk of 16 bodies by one step (32,768 interactions; result: interactions per second).
  Chunks come from one ticket counter that runs across the steps; a chunk of step s + 1 starts only when every chunk
  of step s is done (`_doneChunks`, release add / acquire wait). Each thread stops on its own timer, so a classic
  barrier would leave the others waiting; here a thread always finishes the chunk it took, so a step is never left
  unfinished. The wait spins 1024 times (`CpuPause`), then yields the processor.
- The inner sum runs in 4 partial sums (bodies j = 4k + lane) added at the end, so the floating-point order is fixed in
  the source. The first version had one sum per body: under the parity flags (no fast-math) clang vectorized it on
  AArch64 (an ordered reduction) but not on x86, which ran `sqrtss`/`divss` one value at a time against AArch64's
  4-wide `fsqrt`/`fdiv`. Now both run 4-wide `sqrtps`/`divps` and `fsqrt`/`fdiv .4s` (SLP); the unrolling still
  differs (x86 two vectors per pass, AArch64 four plus a 2-wide tail).
- `ParallelNBodySetupTask` (one thread) creates the system; `ParallelNBodyTask` (`ChunkInput`) runs the chunks.

Built locally (llvm-mingw, clang 21.1.8) on top of df580c38 for x86_64 and aarch64 Linux (the mt-design record's
`build.sh` trees).

## Synchronisation check

[tsan-check.cpp](tsan-check.cpp) built by [tsan-check.sh](tsan-check.sh) (system clang, ThreadSanitizer, -O2), run on
the 10900K: 512 bodies, chunks of 16, 20 steps, 1 thread against 2, 20 and 40 threads, 5 times each; the final
positions must be bit-identical (each body's sums run in the same order whatever thread computes it). Result
[tsan-check.txt](tsan-check.txt): no ThreadSanitizer report, identical every time. With a pure spin wait the 40-thread
case (40 threads on 20 CPUs) did not finish in 31 minutes: the waiting threads kept the CPUs from the thread they
waited for. That led to the yield after 1024 spins; with it 40 threads pass. The check ran with the one-sum version of
the arithmetic; the synchronisation is unchanged since.

## Test

[run.sh](run.sh): one thread (CPU 0, 10 s) and all CPUs (pinned, `ChunkInput`, 30 s), 3 rounds, alternating which goes
first, 10 s pause after each run. Default machine settings: i9-10900K (turbo on, `powersave`, 20 CPUs), i3-330M
(`ondemand`, 4 CPUs), Raspberry Pi 4 (`ondemand`, 4 CPUs; at most 68.1 °C, throttle flags 0x0,
[tpi/monitor.csv](data.tar.xz)). 2026-12-12 01:52-01:56. Data `<machine>/results.csv`, table by
[summarize.py](summarize.py) in [summary.txt](summary.txt).

| Machine | 1 thread (interactions/s) | All threads | Scaling | Spread 1 / all | All threads rel. 10900K | 1 thread rel. 10900K |
|---|---|---|---|---|---|---|
| i9-10900K | 649 M | 5,983 M | 9.22 | 0.2% / 0.2% | 1 | 1 |
| i3-330M | 125 M | 250 M | 2.00 | 1.1% / 0.1% | 0.0417 | 0.192 |
| Pi 4 | 109 M | 420 M | 3.87 | 0.8% / 1.0% | 0.0702 | 0.167 |

The first build (x86 scalar) gave 10900K 465 M / 4,019 M (8.64x), 330M 61 M / 123 M (2.02x), Pi 123 M / 474 M (3.85x):
[scalar-x86/](scalar-x86/). Not valid between architectures; kept as the size of that one compiler decision (x86 1.40x
faster on the 10900K, 2.04x on the 330M once vectorized).

- **The step waits cost little where cores are equal:** 9.22x on the 10900K's 10 cores / 20 threads (ray tracing
  10.3x, SVG 10.3x), 3.87x on the Pi's 4 cores.
- **Hyper-threading gives nothing here:** the 330M scales 2.00x on 2 cores / 4 threads (ray tracing 2.37x, SVG 2.27x).
  The work is the vector square root and divide, one unit per core shared by its two threads.
- **It weighs square root and divide heavily:** single-thread the 330M is at 0.192 and the Pi at 0.167 of the 10900K,
  against 0.273 and 0.231 over all 18 benchmarks. Real N-body codes often use a reciprocal square root estimate
  instead; with the parity rules (the same instructions everywhere) this stays the exact operations.

**The multi-thread score with it** (geometric mean of the per-benchmark ratios to the 10900K; compilation and tiled
ray tracing from the mt-design record, tiled SVG from its record):

| Multi-thread set | 330M | Pi | Pi / 330M |
|---|---|---|---|
| Old design, 18 | 0.0619 | 0.0858 | 1.386 |
| Compilation + tiled ray tracing (now) | 0.0554 | 0.0501 | 0.904 |
| + tiled SVG | 0.0546 | 0.0588 | 1.077 |
| + parallel N-body | 0.0504 | 0.0561 | 1.113 |
| + tiled SVG + parallel N-body | 0.0510 | 0.0614 | 1.205 |

The test files were deleted from the three machines afterwards.

**Dropped 2026-12-12: not a real workload.** All-pairs gravity is a textbook kernel; real simulations use tree or
grid methods (astrophysics), cut-offs with neighbour lists and approximate inverse square roots (molecular dynamics),
or collision detection and constraint solving (games). The code was removed from the working tree (never committed);
this record keeps the design, the check and the data.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
