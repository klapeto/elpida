# C++ compilation multi-thread, unpinned vs pinned, Threadripper 1920X (2026-12-07)

Why: in the first full run on the 1920X ([machine-runs/2026-12-07-threadripper-1920x](../../machine-runs/2026-12-07-threadripper-1920x/README.md)),
C++ Compilation multi-thread spread 8.4% while Tiled 3D Ray Tracing spread 0.07%. The guess was thread placement:
compilation gives every thread its own work (CopyInput), so a thread sharing a CPU for a while would lower the result,
while ray tracing balances through its shared tile counter.

Setup: the 1920X with default settings (boost on, `schedutil`), CI build 1256, run right after the full run,
nobody logged in. Script: [scripts/parity/compilation/pinning.sh](../../../../scripts/parity/compilation/pinning.sh)
`~/pinning 6` from the package's `bin`: 6 rounds, 60 s each, unpinned (as the full run) and `--pin-threads`,
alternating order, back to back. `monitor.csv` holds the mean `cpu MHz` of /proc/cpuinfo and k10temp Tctl (27 °C
above the die on Zen 1 Threadripper) every second.

| | Median | Min | Max | Spread | CV |
|---|---|---|---|---|---|
| Unpinned | 32.665 | 32.044 | 33.266 | 3.74% | 1.25% |
| Pinned | 33.484 | 32.603 | 34.135 | 4.57% | 1.68% |

- With boost on, pinning does not remove the spread. Pinned is 2.5% faster in the median. (With boost off, below,
  it does.)
- Tctl is 75–79 °C in every run and does not follow the results. The mean `cpu MHz` reads 3693 in 695 of 699
  samples, including between runs, so on this driver it does not show the real clock; the frequency is not ruled out.
  Tiled ray tracing's 0.07% spread in the full run still argues against it.
- These back-to-back runs are lower than the full run's compilation (median 35.0, 33.3–36.2), where each compilation
  run follows the previous iteration's single-thread block. Not explained yet.

## Boost off, with counters

The same test again right after, with boost off (`/sys/devices/system/cpu/cpufreq/boost` 0), the `performance`
governor and `perf_event_paranoid` -1, run as `PERF=1 pinning.sh ~/pinning-noboost 6`. Files in
[boost-off/](data.tar.xz): `results.csv`, `monitor.csv`, `perf-<variant>-<run>.txt` (perf stat of the whole process,
including the setup before the 60 s).

| | Median | Min | Max | Spread | CV |
|---|---|---|---|---|---|
| Unpinned | 31.359 | 30.399 | 32.804 | 7.67% | 2.50% |
| Pinned | 32.186 | 31.884 | 32.434 | 1.71% | 0.51% |

| Variant | Run | Result | GHz | IPC | Cache misses / 1000 instr. | Page faults | Context switches | Migrations |
|---|---|---|---|---|---|---|---|---|
| unpinned | 1 | 32.804 | 3.493 | 0.584 | 32.96 | 220440 | 7175 | 98 |
| pinned | 1 | 32.168 | 3.493 | 0.573 | 36.48 | 227749 | 10079 | 71 |
| pinned | 2 | 32.097 | 3.493 | 0.572 | 35.89 | 223626 | 10574 | 72 |
| unpinned | 2 | 31.852 | 3.493 | 0.568 | 36.73 | 216601 | 8980 | 97 |
| unpinned | 3 | 31.018 | 3.493 | 0.552 | 42.43 | 223666 | 7330 | 108 |
| pinned | 3 | 32.233 | 3.493 | 0.574 | 35.94 | 225192 | 11917 | 72 |
| pinned | 4 | 32.205 | 3.493 | 0.573 | 35.85 | 217170 | 9150 | 71 |
| unpinned | 4 | 30.855 | 3.493 | 0.550 | 43.34 | 215617 | 7054 | 111 |
| unpinned | 5 | 31.700 | 3.493 | 0.564 | 38.04 | 216243 | 7606 | 108 |
| pinned | 5 | 31.884 | 3.493 | 0.568 | 37.09 | 234730 | 9291 | 73 |
| pinned | 6 | 32.434 | 3.493 | 0.577 | 34.99 | 230381 | 10676 | 73 |
| unpinned | 6 | 30.399 | 3.493 | 0.541 | 44.92 | 193865 | 7029 | 111 |

GHz is cycles / task-clock; the counters are summed over all threads.

- At a fixed clock, pinning does matter: unpinned spreads 7.7%, pinned 1.7%.
- The unpinned results follow the cache misses: 33 per 1000 instructions in the best run (32.80), 45 in the worst
  (30.40). The pinned runs stay at 35–37. The unpinned runs have about 100–111 migrations against 71–73 pinned.
  A thread moved to another CCX leaves its data in the old CCX's L3 (each CCX has its own 8 MB), so where the
  scheduler puts and moves threads changes the misses. Page faults and context switches do not follow the results.
- With boost on (the first test), pinned spread 4.6% as well, so boost adds its own variation on top.

So the full run's 8.4% on this machine comes from two sources: thread placement across the four L3s (unpinned) and
boost. The full run deliberately pins nothing; whether multi-thread should pin is a design decision, not made here.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
