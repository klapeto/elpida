# Multi-thread score: all 18 benchmarks (old) against compilation and tiled ray tracing (new), 2026-12-11

Why: the multi-thread score was reduced to two benchmarks on 2026-12-06
([multi-thread-redesign.md](../../multi-thread-redesign.md)) without measuring how that changes the scores between
machines. This compares the two designs on three machines. The designs have different base scores, so only the ratios
between machines are compared, with the i9-10900K as the reference.

**Builds** ([build.sh](build.sh)), local, the same llvm-mingw toolchain (clang 21.1.8) for both, x86_64 and aarch64
Linux, CLI only, no NUMA (the local sysroots have no libnuma); sources from `git archive`, submodules (unchanged between
the two) copied into both:
- `old`: commit ba86d435 (= CI build 1254), the last before the redesign: every benchmark runs single-thread and
  multi-thread (5 s each, one copy of the input per thread), threads not pinned. CI build 1250's packages had expired.
- `new`: commit df580c38 (code as CI build 1259): multi-thread only C++ compilation (60 s, a copy per thread) and tiled
  ray tracing (30 s, one shared frame), pinned.

**Machines**, each at its default settings (nothing changed): i9-10900K (Ubuntu 26.04, turbo on, `powersave`,
10 cores / 20 threads, 20 MB L3), i3-330M (Ubuntu 18.04, `ondemand`, 2 cores / 4 threads, 3 MB L3), Raspberry Pi 4
(Ubuntu, `ondemand`, 4 Cortex-A72, one 1 MB L2, big heatsink). The Threadripper 1920X was off. [run.sh](run.sh): 2
rounds of one full run per build, alternating which goes first, 60 s pause after each run; all three machines in
parallel, 23:47-00:04, every run exit 0 (`<machine>/runs.log`). Someone was logged in on the 330M (idle). The Pi: at
most 71.5 °C, throttle flags 0x0 throughout ([tpi/monitor.csv](data.tar.xz)). Results in
`<machine>/result-<build>-<round>.json`, table by [summarize.py](summarize.py) in [summary.txt](summary.txt).

## Results

| Machine | MT score old | MT score new | ST old | ST new | Total old | Total new |
|---|---|---|---|---|---|---|
| i9-10900K | 1257.7 | 1235.4 | 1376.2 | 1375.1 | 1315.6 | 1303.4 |
| i3-330M | 77.8 | 68.5 | 377.8 | 375.6 | 171.4 | 160.4 |
| Pi 4 | 107.9 | 61.9 | 321.4 | 317.6 | 186.2 | 140.2 |

Relative to the 10900K (medians of 2 runs; the 2 runs of each MT score are within 2%):

| Machine | MT old | MT new | New / old | ST old | ST new | Total old | Total new |
|---|---|---|---|---|---|---|---|
| i3-330M | 0.0619 | 0.0554 | **0.896** | 0.2745 | 0.2731 | 0.1303 | 0.1230 |
| Pi 4 | 0.0858 | 0.0501 | **0.584** | 0.2335 | 0.2309 | 0.1416 | 0.1076 |

Multi-thread over single-thread per benchmark (medians):

| Machine | Old: 18 benchmarks, geometric mean (range) | New: compilation | New: tiled ray tracing |
|---|---|---|---|
| i9-10900K | 10.34 (8.65-12.35) | 11.68 | 10.33 |
| i3-330M | 2.33 (1.72-2.84) | 2.41 | 2.37 |
| Pi 4 | 3.80 (2.33-3.96) | 2.13 | 3.96 |

- **The Pi loses 42% of its multi-thread score relative to the 10900K, and falls behind the 330M.** Under the old
  design the Pi was 39% ahead of the 330M in multi-thread (0.0858 against 0.0619) and 9% ahead in total; under the
  new one it is 10% behind in multi-thread and 13% behind in total.
- **Why the Pi:** compilation is one of only two multi-thread benchmarks now, and it is the Pi's weakest workload twice:
  single-thread it is at 0.162 of the 10900K (0.231 over all 18), and it scales only 2.13x on its 4 cores (its shared
  1 MB L2, [pi-mt-scaling-2026-12-11](../pi-mt-scaling-2026-12-11/README.md)). In the old design the other 17
  benchmarks scaled 3.77-3.96x on the Pi and compilation was one of 18.
- **The 330M loses 10%:** its scaling is about the same in both designs (2.33 against 2.37-2.41); the two remaining
  benchmarks are among its weaker ones single-thread (compilation 0.265, ray tracing 0.245 of the 10900K, against
  0.273 over all 18), and the 10900K scales a little better on them (11.7 and 10.3 against 10.3).
- **Single-thread is unchanged by the design** (ratios within 1.1%), as expected: the same 18 benchmarks.

## Estimate: more shared-job multi-thread benchmarks (2026-12-12)

Why: the old design was fairer between machines (one weak workload moved the score little), the new one more
realistic (one job on all cores). Middle ground considered: more than two shared-job benchmarks. Calculation only, no
new runs ([estimate.py](estimate.py), output [estimate.txt](estimate.txt)): a machine's multi-thread score relative to
the 10900K over a set of benchmarks is the geometric mean of its per-benchmark ratios (the base scores cancel).
Compilation and tiled ray tracing from the new build; the candidates zlib compression, matrix multiplication and SVG
rasterization from the old build's multi-thread results, where every thread ran its own copy: a stand-in for a
shared-job version (which would scale less where the threads share data), not the same thing. Total with the new
build's single-thread scores.

| Multi-thread set | 330M MT | 330M total | Pi MT | Pi total | Pi / 330M MT |
|---|---|---|---|---|---|
| Old design, 18 (actual) | 0.0619 | 0.1303 | 0.0858 | 0.1416 | 1.386 |
| New design, 2 (actual) | 0.0554 | 0.1230 | 0.0501 | 0.1076 | 0.904 |
| + zlib compression | 0.0641 | 0.1323 | 0.0594 | 0.1172 | 0.927 |
| + matrix multiplication | 0.0577 | 0.1255 | 0.0567 | 0.1144 | 0.983 |
| + SVG rasterization | 0.0553 | 0.1229 | 0.0613 | 0.1190 | 1.109 |
| + zlib + matmul | 0.0637 | 0.1319 | 0.0625 | 0.1201 | 0.981 |
| + zlib + matmul + SVG | 0.0618 | 0.1300 | 0.0675 | 0.1248 | 1.091 |

- With all three added the 330M is back at its old-design position (0.0618 against 0.0619); the Pi recovers about a
  third of its loss (0.0675 against 0.0501 new, 0.0858 old) and is again ahead of the 330M, by 9% instead of 39%.
- Compilation (Pi 0.0296 of the 10900K) still weighs 1/5 and keeps the Pi well below its old-design score.
- SVG helps the Pi most (3.90x scaling, 0.092 of the 10900K) and nothing for the 330M (2.18x).

The i7-1065G7 and the Threadripper 1920X ran 2 full runs of the new build only (2026-12-12, after the tiled SVG and
parallel zlib tests, [more-machines.sh](../parallel-zlib-2026-12-12/more-machines.sh)): `t1065g7/`, `t1920x/`,
used in [parallel-zlib-2026-12-12](../parallel-zlib-2026-12-12/README.md#multi-thread-score-on-five-machines).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
