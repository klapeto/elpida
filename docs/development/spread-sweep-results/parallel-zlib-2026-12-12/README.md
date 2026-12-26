# Parallel zlib compression: one input in blocks, as pigz, 2026-12-12

Why: a shared-job multi-thread benchmark with a real counterpart (pigz, `zstd -T`: one file split into blocks
compressed on all cores), after the parallel N-body was dropped as not a real workload
([parallel-nbody-2026-12-12](../parallel-nbody-2026-12-12/README.md)). zstd was considered and not used: it would
need a new library with its intrinsics, BMI2 dispatch and assembly turned off for parity, its own thread pool would
clash with Elpida's threads, and its usual levels need about 1 MB or more of tables per compressor. zlib is vendored
and parity-checked, and pigz is zlib.

## The benchmark (not in the full run)

New, next to Zlib compression (unchanged): `src/Benchmarks/Compression/ParallelZlibCompression*`
(compression-benchmarks index 2, appended). Config: 1 MB of generated text (`GenerateLoremIpsum`), 64 KB blocks,
level 6 (gzip's and pigz's default).

- `ParallelZlibCompressionTask` (`ShareInput`: every thread gets the same input). One iteration compresses one block
  as raw deflate (32 KB window), primed with the 32 KB before it (`deflateSetDictionary`), as pigz does, into the
  thread's own buffer. Blocks come from one counter shared by the task and its per-thread duplicates, round after
  round, so faster threads compress more blocks. Result: input bytes per second (the average block).
- Every thread has its own compressor (allocated in `Prepare`, which runs on the main thread; `deflateReset` does not
  allocate).
- A block takes 2.7 ms on one 10900K core.

Built locally (llvm-mingw, clang 21.1.8) on top of df580c38 for x86_64 and aarch64 Linux (the mt-design record's
`build.sh` trees).

## Test

[run.sh](run.sh): parallel (index 2, `ShareInput`) and copy-per-thread Zlib compression (index 0, the full run's
16384 bytes at level 9, `CopyInput`), each on one thread (CPU 0, 10 s) and on all CPUs (pinned, 30 s); 3 rounds, the
order of the four runs rotated each round, 10 s pause after each. Default machine settings: i9-10900K (turbo on,
`powersave`, 20 CPUs), i3-330M (`ondemand`, 4 CPUs), Raspberry Pi 4 (`ondemand`, 4 CPUs; at most 50.6 °C, throttle
flags 0x0, [tpi/monitor.csv](data.tar.xz)). 2026-12-12 12:39-12:46. Data `<machine>/results.csv`, table by
[summarize.py](summarize.py) in [summary.txt](summary.txt).

| Machine | Benchmark | 1 thread (MB/s) | All threads | Scaling | Spread 1 / all | All threads rel. 10900K | 1 thread rel. 10900K |
|---|---|---|---|---|---|---|---|
| i9-10900K | parallel | 24.7 | 318.3 | 12.89 | 3.3% / 1.6% | 1 | 1 |
| i9-10900K | copy | 47.6 | 607.6 | 12.75 | 0.4% / 0.5% | 1 | 1 |
| i3-330M | parallel | 9.9 | 25.8 | 2.59 | 20.8% / 7.6% | 0.0810 | 0.403 |
| i3-330M | copy | 17.6 | 49.3 | 2.81 | 0.4% / 0.5% | 0.0811 | 0.369 |
| Pi 4 | parallel | 5.7 | 19.4 | 3.41 | 2.2% / 0.2% | 0.0610 | 0.230 |
| Pi 4 | copy | 12.9 | 48.8 | 3.79 | 6.2% / 3.5% | 0.0804 | 0.270 |

- **Hyper-threading helps zlib:** 12.9x on the 10900K's 10 cores (ray tracing and SVG 10.3x), 2.59x on the 330M's 2.
- **The Pi scales less than with copies** (3.41x against 3.79x). Not the input: [input-size.sh](input-size.sh) with
  1 MB and 256 KB of input, 2 rounds each ([tpi/input-size.csv](data.tar.xz)), gave 3.51x and 3.45x. The
  difference from the copy version is the compressor's working set: a 64 KB block with a 32 KB dictionary uses its
  window and hash tables in full, a 16 KB input only in part; four of them share the Pi's 1 MB L2. That is pigz on
  the Pi as it is.
- **The 330M's first parallel runs were low** (one thread 8.4 MB/s in round 1, then 9.9 and 10.2; all threads 25.0,
  25.8, 26.9): the spreads of 20.8% and 7.6% are that. Cause not established (it was the first run after the start,
  `ondemand`).
- Single-thread the parallel version is about half the copy version's rate on every machine (level 6 on 64 KB with a
  dictionary against level 9 on 16 KB), and relatively stronger on the 330M (0.40 of the 10900K).

**The multi-thread score with it** (geometric mean of the per-benchmark ratios to the 10900K; compilation and tiled
ray tracing from the mt-design record, tiled SVG from its record):

| Multi-thread set | 330M | Pi | Pi / 330M |
|---|---|---|---|
| Old design, 18 | 0.0619 | 0.0858 | 1.386 |
| Compilation + tiled ray tracing (now) | 0.0554 | 0.0501 | 0.904 |
| + tiled SVG | 0.0546 | 0.0588 | 1.077 |
| + parallel zlib | 0.0629 | 0.0535 | 0.851 |
| + tiled SVG + parallel zlib | 0.0602 | 0.0593 | 0.985 |

The test files were deleted from the three machines afterwards.

## i7-1065G7 and Threadripper 1920X (2026-12-12)

The same run.sh, after the tiled SVG test, by [more-machines.sh](more-machines.sh) (120 s idle first, then tiled SVG,
parallel zlib and 2 full runs of the current build), default settings: i7-1065G7 (AC power, `powersave`, 4 cores /
8 threads, RAPL 30 W / 61 W), Threadripper 1920X (`schedutil`, 12 cores / 24 threads, four L3s). 13:25-13:32 and
11:25-11:32 local time. Data `t1065g7/`, `t1920x/`.

| Machine | Benchmark | 1 thread (MB/s) | All threads | Scaling | Spread 1 / all | All threads rel. 10900K | 1 thread rel. 10900K |
|---|---|---|---|---|---|---|---|
| i7-1065G7 | parallel | 20.0 | 104.7 | 5.23 | 0.6% / 9.2% | 0.329 | 0.810 |
| i7-1065G7 | copy | 39.7 | 179.8 | 4.52 | 0.1% / 3.8% | 0.296 | 0.834 |
| Threadripper 1920X | parallel | 20.2 | 332.7 | 16.44 | 1.8% / 0.4% | 1.046 | 0.820 |
| Threadripper 1920X | copy | 39.2 | 628.3 | 16.02 | 0.8% / 0.0% | 1.034 | 0.823 |

- Both scale better on the shared job than with copies (1065G7 5.23x against 4.52x, 1920X 16.44x against 16.02x);
  hyper-threading helps zlib on both. The 1065G7's all-thread runs vary 9% (96.6-105.6 MB/s), its power budget.

## Multi-thread score on five machines

The full runs' compilation and tiled ray tracing (2 full runs of the current build on the 1065G7 and the 1920X,
[mt-design-old-vs-new-2026-12-11](../mt-design-old-vs-new-2026-12-11/README.md) `t1065g7/`, `t1920x/`; the others
from that record), each multi-thread result relative to the 10900K, geometric means:

| Machine | Compilation | Tiled ray tracing | Tiled SVG | Parallel zlib | Now (2) | + SVG | + zlib | + both |
|---|---|---|---|---|---|---|---|---|
| i3-330M | 0.0546 | 0.0562 | 0.0529 | 0.0810 | 0.0554 | 0.0546 | 0.0629 | 0.0602 |
| Pi 4 | 0.0296 | 0.0848 | 0.0809 | 0.0610 | 0.0501 | 0.0588 | 0.0535 | 0.0593 |
| i7-1065G7 | 0.2639 | 0.2618 | 0.2783 | 0.3290 | 0.2628 | 0.2679 | 0.2833 | 0.2820 |
| Threadripper 1920X | 0.8826 | 1.0361 | 0.9247 | 1.0455 | 0.9563 | 0.9456 | 0.9851 | 0.9697 |

- The 1065G7 and the 1920X move by 1-8% (1065G7 up to +7.8% with zlib, 1920X -1.1% to +3.0%); the order of the five machines is the same in every set except the Pi and
  the 330M, which swap (Pi ahead with SVG, behind with zlib, about level with both).

## In the full run (2026-12-12)

Decided 2026-12-12: tiled SVG rasterization and parallel zlib compression join the full run, replacing Svg
Rasterization and Zlib compression (single-thread too, so single-thread stays at 18), multi-thread 30 s each after
compilation and tiled ray tracing (`multiThreadOrder` 3 and 4, new UUIDs). Base scores provisional: the 10900K
medians above (default settings, turbo on) until a reference session. Check: one full run of the local build on the
10900K at default settings, [full-run-check/result.json](data.tar.xz): exit 0, 246 s, the four
multi-thread results first (compilation, tiled ray tracing, tiled SVG, parallel zlib), then the 18 single-thread.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
