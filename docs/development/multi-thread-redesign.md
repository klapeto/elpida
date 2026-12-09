# Multi-thread redesign: tiled ray tracing, durations and order (2026-12-06/07)

How the multi-thread part of the full run became what it is: C++ compilation for 60 s, then Tiled 3D Ray Tracing for
30 s, run before the 18 single-thread benchmarks. This page tells the path, with every measurement behind it. The
short version, as it applies to scores, is in [scoring.md](scoring.md); the base scores of the result are in
[reference-runs/2026-12-07](reference-runs/2026-12-07/README.md).

Data: [ray-tracing-fixed-frame-2026-12-06](spread-sweep-results/ray-tracing-fixed-frame-2026-12-06/) and
[compilation-durations-2026-12-06](spread-sweep-results/compilation-durations-2026-12-06/). Scripts:
`scripts/parity/ray-tracing/` and `scripts/parity/compilation/`. Machines: i9-10900K (t10900k, turbo off and
`performance` unless stated; CPUs 0-9 one per core, 10-19 their siblings), i7-1065G7 Surface Book 3 (t1065g7, AC power,
`powersave`, 4 cores / 8 threads, RAPL 30 W / 61 W, window 28 s), i3-330M (t330m, `ondemand`, 2 cores / 4 threads, no
RAPL). The 10900K's RAPL limits are 125 W / 250 W with a 56 s window.

## 1. The decision

Until 2026-12-06 every one of the 18 benchmarks also ran multi-thread, 5 s, each thread on its own copy of the input
(or sharing it read-only). The multi-thread score was then mostly the single-thread results times the thread count,
and for inputs that fit a core's caches it said little about running one job on the whole machine. The decision:

- multi-thread runs only **C++ compilation** (as before: every thread compiles its own copy) and a **ray tracer where
  all threads render one frame together**, with more work per pixel;
- the other 16 benchmarks run single-thread only;
- the frame and its tiles are **fixed**, the same for any number of threads, with tiles of 1-5 ms;
- the new ray tracing is a new benchmark (Tiled 3D Ray Tracing); 3D Ray Tracing stays in the image benchmarks.

## 2. Tiled 3D Ray Tracing

A 1024x1024 frame, 6x6 rays per pixel on a regular grid inside the pixel, averaged (`Camera::RenderInterleaved`), the
scene and camera of 3D Ray Tracing. One micro task iteration renders one 16x16 tile: 4096 tiles, about 3 ms each on the
10900K (turbo off), 9216 rays. All threads share the frame (`ConcurrencyMode::ChunkInput`: every chunk refers to the
same frame); a shared counter hands out tiles round after round, a busy flag per tile (own cache line) keeps a tile to
one thread at a time, and finished rounds start again, so faster threads render more tiles and a run is never short of
work. Single-thread runs the same procedure.

### Tile layout and order

A run renders whatever part of a round fits in its duration, so the first tiles of a round must cost what the whole
round costs; otherwise the result depends on the duration. Measured as single-thread rays/s at micro task durations of
0.5-15 s (10900K, CPU 2, `compare.sh` part `order`, `interleaved.sh` part `order`, `order-check.sh`):

| Layout and order | 0.5 s | 1 s | 2 s | 5 s | 10 s | 15 s |
|---|---|---|---|---|---|---|
| Square tiles, spread order | 3.165 M | 3.250 M | 3.310 M | 3.337 M | 3.355 M | 3.349 M |
| Interleaved tiles, row order | 3.165 M | 3.175 M | 3.196 M | 3.234 M | 3.288 M | 3.268 M |
| **Interleaved tiles, spread order** | 3.274 M | 3.275 M | 3.278 M | 3.276 M | 3.276 M | 3.277 M |

- **Square tiles** cost very different amounts (sky against geometry): per-tile times from 0.39x to 1.44x of the
  median (`costs-1..3.txt`, from `tile-costs.cpp`). Even handed out in the spread order, a 0.5 s run is 6% below a 10 s
  one.
- **Interleaved tiles:** tile (a, b) is the pixels (a + 64i, b + 64j), i, j < 16, so every tile samples the whole
  picture. Per-tile times 0.93x-1.09x of the median (`interleaved/costs-interleaved-*.txt`). In row order the tiles of
  the first rows are still a strip of the picture, 3-4% off.
- **Spread order:** the n-th tile of a round takes its column from the even bits of n and its row from the odd bits,
  each reversed; the first 4 tiles are the corners of the four quadrants, the first 16 cover the sixteenths, and so on.
  With interleaved tiles the result is flat from 0.5 to 15 s (0.999-1.000).
- A fixed pseudo-random shuffle of the tiles was also tried: 2.5-3.7% between durations. Its data was not kept.

### Memory

Interleaved tiles touch pixels all over the 16 MB framebuffer. It does not matter: per pixel, 36 rays of
intersections are computed and one 16-byte colour is written. Measured with `perf stat` (`interleaved.sh` part
`memory`, 5 runs each, 5 s):

| Variant | 1 thread | 20 threads |
|---|---|---|
| Interleaved, 1024 frame (16 MB) | 3.218 M | 38.05 M |
| Interleaved, 256 frame (1 MB, fits in L3) | 3.248 M | 38.03 M |
| Square tiles, 1024 frame | 3.334 M | 38.58 M |

The full frame against one that fits in L3: the same at 20 threads, 0.9% single-thread. Last-level cache misses: about
0.003 per 1000 instructions at 20 threads (`interleaved/perf-1-1024-20-1.txt`: 1.9 M misses in 571 G instructions).
Square tiles are 3.5% faster single-thread (neighbouring rays share more of the scene), but their order bias rules
them out.

### Scaling and spread

Scaling from `interleaved.sh` part `scaling` (5 runs, interleaved tiles in row order: the order does not change the
work); spread from `order-check.sh` with the final spread order (`interleaved-spread-order.csv`, 20 runs, no affinity,
as the full run); the old 3D Ray Tracing (one frame per thread) from `compare.sh` part `spread`:

| | Tiled 3D Ray Tracing | Old 3D Ray Tracing |
|---|---|---|
| 1 thread | 3.278 M (spread 0.25%) | 2.518 M (spread 0.91%) |
| 10 threads (one per core) | 10.13x of 1 thread | |
| 20 threads | 38.29 M, 11.83x (spread 0.70%) | 32.65 M (spread 0.38%) |

### Image identity

Every pixel depends only on its coordinates, so the frame must be the same whatever order and whichever threads
render it. A test-only build dumped the framebuffer and the rendered tiles after the run (`compare-images.py`): with 1,
2, 4, 8, 16 and 32 threads on x86_64, and with 8 threads on i386, aarch64, armv7 and riscv64 (qemu), every rendered
tile is bit-identical to the single-thread reference (SHA-256 `400675e6...`), both for the test build and for the repo
build (`image-identity/comparison.txt`, `comparison-repo-build.txt`). Windows was not run.

## 3. Durations

### Compilation at 5, 15, 30 and 60 s

`durations.sh`, 3 runs each, the 1065G7 and 330M rested before each run:

| Machine | Single-thread 5 / 60 s | Multi-thread 5 s | 15 s | 30 s | 60 s |
|---|---|---|---|---|---|
| i9-10900K | 2.668 / 2.662 | 32.82 | 32.71 | 32.67 | 32.64 |
| i7-1065G7 | 3.232 / 3.226 | 13.03 | 12.87 | 11.63 | 10.57 |
| i3-330M | 0.925 / 0.922 | 2.380 | 2.271 | 2.218 | 2.235 |

Single-thread is flat from 5 to 60 s on all three. Multi-thread on the 1065G7 falls by 19% from 5 to 60 s: its power
limit. On the 330M (no power budget) it falls 6%, and on the 10900K 0.6%.

### Why the 330M falls: the thread windows' edges

A compilation iteration takes up to about a second, and every thread times its own window. A per-iteration log
(`window-log.sh`, `window-log.py`, the test-only `ELPIDA_ITER_LOG`) shows that at 5 s the iterations that begin or end
near the windows' edges inflate the result: 3.4% on the 330M, 0.3% on the 10900K; at 30 s 0.5% and 0.1%. The 10900K
also has a within-run slowdown of about 1.2% (the last third of a 30 s window against the first third); its cause is
not known.

### Memory growth of compilation

The compilation benchmark's memory grows by about 13 MB per 60 s single-thread (84 MB to 97 MB,
`st-60-*.rss`): the reused `clang::EmitObjAction` owns its LLVM context, which keeps what every compile adds. A test
build that makes a new action per compile (`ELPIDA_TEST_FRESH_ACTION`) stays at about 85 MB with the same results
(`context-creuse/`, `context-cfresh/`: 32.49 vs 32.46 multi-thread at 60 s). Not the cause of any drop; the benchmark
still reuses the action.

### The two multi-thread benchmarks in sequence

The proposed run approximated (`full-sequence.sh`: 18 single-thread runs of 5 s, then compilation and ray tracing
multi-thread back to back), 30 s against 5 s, 10 runs each:

| Machine | Compilation 30 s / 5 s | Ray tracing 30 s / 5 s | Spreads at 30 s |
|---|---|---|---|
| i7-1065G7 | 0.791 | 0.845 | 3.9%, 1.0% |
| i3-330M | 0.945 | 1.000 | 4.2%, 0.2% |

With 5 s, the 1065G7's multi-thread score is its boost; the 30 s duration was chosen to show what it holds.

## 4. Boost and order

The 30 s results raised the next question: how much of a machine's boost does a result get, and what decides it?

### A pause between the two (gap test)

`gap-sequence.sh`, 20 runs per machine, a 30 s pause between compilation and ray tracing in every second run
(`gap-summary.txt`):

| Machine | Ray tracing, no pause | After a 30 s pause | Ratio |
|---|---|---|---|
| i7-1065G7 | 11.91 M | 14.11 M | **1.185** |
| i3-330M | 2.606 M | 2.606 M | 1.000 |

Compilation (before the pause) and all single-thread results did not change (within 0.9% and 0.1%).

### Swapped order (1065G7)

`order-sequence.sh`, 20 runs, the two multi-thread benchmarks in alternating order (`order-summary.txt`):

| | First (after the single-thread block) | Second | First / second |
|---|---|---|---|
| Compilation | 10.37 | 9.74 | 1.064 |
| Ray tracing | 12.91 M | 11.90 M | 1.084 |

Whichever runs first gets part of the boost; with a pause before it, more. Single-thread did not change (0.03%).

### How long the boost lasts (warm-up test)

`warmup-sequence.sh`: after the single-thread block, 24 back-to-back ray tracing runs of 5 s, 5 times per machine; the
10900K with turbo on (`warmup-summary.txt`). Results relative to the level each run settles at:

| Seconds | i7-1065G7 | i9-10900K, turbo on |
|---|---|---|
| 0-10 | 1.29, 1.26 | 1.08 |
| 10-20 | 0.99, 1.00 | 1.08 |
| 20-50 | 1.00 | 1.08 |
| 50-100 | 1.00 | 1.01 falling to 1.00 |

The boost lasts about 10 s on the 1065G7 and about 50 s (65 s in one run) on the 10900K. Both agree with the RAPL
model: a load drawing P may exceed the long-term limit PL1 until the power averaged over the window (tau) reaches PL1,
about tau x ln((P - P0) / (P - PL1)) from an average P0. The 10900K's boost is only 8% because at 250 W it is held by
its turbo frequencies, not by power.

The Threadripper 1920X (AMD Zen 1, boost on, 240 mm liquid cooling; `warmup-t1920x.csv`) has no boost phase at all:
every 5 s step of all 5 runs is within 0.5% of the run's last 30 s (first 30 s mean 1.000). Its all-core boost is
held for as long as the load lasts. (The 1920X has no `bc`, so its `start_seconds` column is empty; each step is one
5 s run.)

### The design: compilation first, 60 s

The two benchmarks stand for different uses. Builds during development come now and then, after some editing, with
the budget refilled: compilation should get the boost. Renders run for minutes, where the boost hardly counts: ray
tracing should run at the sustained level. So compilation runs first, for 60 s, and is ray tracing's warm-up; the
single-thread block moves after them. `mt-first-sequence.sh`, 10 runs per machine, 120 s idle before each, the two
orders alternating (`mt-first-summary.txt`):

| | i7-1065G7 | i9-10900K, turbo on | Threadripper 1920X, boost on |
|---|---|---|---|
| Single-thread after the multi-thread block / before | 0.999-1.001 | 1.000-1.001 | 0.996-0.997 |
| Compilation 60 s, first / after the single-thread block | 1.079 | 1.006 | 0.990 |
| Ray tracing 30 s after 60 s of compilation, / sustained | 1.000-1.004 | 1.019 | 0.999 |

- Single-thread does not depend on its place.
- Compilation first gets the budget the machine has when the run starts; after the single-thread block it scored
  7.9% less on the 1065G7.
- 60 s of compilation leaves ray tracing at the sustained level on the 1065G7. On the 10900K with turbo about 7 s of
  boost remain (compilation draws less power than ray tracing and uses the budget up more slowly): +1.9% over the 30 s.
  Accepted: small, Intel desktops only, the same in both orders.
- Compilation's spread at 60 s: 1.3-2.5% (2.7-6.5% at 30 s in the order test); 6.6-7.1% on the 1920X, from
  thread placement over its four L3s and boost
  ([compilation-pinning-t1920x-2026-12-07](spread-sweep-results/compilation-pinning-t1920x-2026-12-07/README.md)).
- On the 1920X, which holds its boost, the order changes nothing beyond that spread (the 0.990 is within it).

A full run now takes about 3 minutes on the 10900K (turbo off).

## 5. Open

- The 10900K's 1.2% within-run slowdown of multi-thread compilation.
- Tiled ray tracing's image on Windows, and the whole design on a hybrid CPU (P and E cores), on AMD laptops (boost
  limited by temperature and power tracking; the AMD desktop 1920X holds its boost, so it settles nothing there), on
  ARM and on phones.
- The spread of the multi-thread score over full runs: in the 2026-12-07 reference session 1.25% (compilation) and
  1.00% (ray tracing) for the two results.
- Whether the multi-thread benchmarks should pin their threads: on the 1920X, at a fixed clock, pinning cuts
  compilation's spread from 7.7% to 1.7%
  ([compilation-pinning-t1920x-2026-12-07](spread-sweep-results/compilation-pinning-t1920x-2026-12-07/README.md)).
  The full run's multi-thread block at default settings: on the 1920X pinning raises compilation 4.3% and cuts its
  spread from 10.9% to 3.7%; on the 10900K (one L3) it changes neither score (+0.1%) and narrows both spreads; ray
  tracing does not care on either ([pinning-mt-2026-12-09](spread-sweep-results/pinning-mt-2026-12-09/README.md)).
  With a background process on Linux pinned loses the same or less than unpinned (one busy process: 10900K
  compilation 6.2% against 8.1%). On Windows (10900K) pinning gains 3.2% on compilation without load, taking
  Windows' gap to Linux from 5.7% to 3.0% (about the calling convention's part), and with load pinned compilation
  loses 1–2.5 points more than unpinned but still scores higher. The 1920X in NUMA mode: no change (within
  0.8%, pinning gains the same). On an Android phone (Galaxy S23) `--pin-threads` fails from idle every time:
  the kernel pauses idle big cores and pinning to a paused core returns EINVAL, which ends the benchmark.
  With the cores woken first (a busy load just before the start) every pin took and held; pinned results spread
  3% against 44% unpinned (three unpinned runs collapsed, cause not established), +2.6% on compilation without them.
  With the wake-up inside the benchmark (test build) and the phone awake, every pin took again, no run collapsed in
  either variant, and pinned scored +1.7% (compilation) and +3.0% (ray tracing), within the thermal drift.
  Not measured: hybrid CPUs.
  **Decided 2026-12-09: always pin** (every platform and CPU, the full run's multi-thread benchmarks). Before pinning,
  wake paused processors with brief busy threads (as in
  [pinning-wake.patch](spread-sweep-results/pinning-mt-2026-12-09/pinning-wake.patch)); if a pin still fails, run that
  benchmark unpinned instead of ending it. Implemented (`ProcessorWaker`, `FullBenchmarkInstance::RunMultiThread`;
  checks in [pinning-mt-2026-12-09](spread-sweep-results/pinning-mt-2026-12-09/README.md#the-implementation-checks-2026-12-0910)).
  Not checked yet: a hybrid CPU.
- C++ Compilation multi-thread is 8.6% slower on Windows than on Linux on the 10900K (single-thread 1.9%)
  ([2026-12-08-10900k-windows](machine-runs/2026-12-08-10900k-windows/README.md)). At a fixed clock the gap grows
  from 1.8% at one thread to 5.4% at 20, not from kernel time, huge pages or
  memory: Windows runs 5–7% more instructions per compile, and its IPC falls behind with two threads per core
  ([compilation-threads-t10900k-2026-12-08](spread-sweep-results/compilation-threads-t10900k-2026-12-08/README.md)).
  The extra instructions are in the compiler's own code, spread over LLVM and Clang rather than in one function or in
  the operating system
  ([compilation-profile-t10900k-2026-12-08](spread-sweep-results/compilation-profile-t10900k-2026-12-08/README.md)).
  Under Wine (Linux schedules the threads) that code costs a constant 2.5–2.8% at every thread count; the rest, 1.1% at
  10 threads and 2.7% at 20, is Windows itself
  ([compilation-threads-wine-t10900k-2026-12-09](spread-sweep-results/compilation-threads-wine-t10900k-2026-12-09/README.md)).
  The code's part is the Windows x64 calling convention: saving `rsi`, `rdi` and `xmm6`–`xmm15`, home space frames,
  stack probes and struct passing, with the same calls on both builds
  ([compilation-abi-t10900k-2026-12-09](spread-sweep-results/compilation-abi-t10900k-2026-12-09/README.md)).
- The start gate spins with `pause` (coordinator and workers): when threads share a processor, the spinning thread
  holds it until its time slice ends. On Windows with one processor that wasted 0.23 s before a compilation run, outside
  the timed part (same record).
