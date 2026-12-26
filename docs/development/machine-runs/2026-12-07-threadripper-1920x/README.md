# Threadripper 1920X, Ubuntu, default settings (2026-12-07)

A new test machine (ssh host `t1920x`), the first Zen 1 and the first with four separate L3 groups. This is its first
full run, with the machine's default settings (boost on, `schedutil` governor), as a user would run it.

## Setup

| | |
|---|---|
| CPU | AMD Ryzen Threadripper 1920X (Zen 1, 12 cores / 24 threads, 2 dies, 4 CCX of 3 cores, 4 × 8 MB L3) |
| CPU numbering | CPUs 0–11 one per core, 12–23 their siblings; CCX: 0–2, 3–5 (die 0), 6–8, 9–11 (die 1) |
| Memory | 64 GB; the BIOS interleaves memory, Linux sees one NUMA node |
| OS | Ubuntu 26.04.1 LTS server (no desktop), kernel 7.0.0-48-generic |
| Frequency | `acpi-cpufreq`, governor `schedutil`, boost on (base 3.5 GHz) |
| Cooling | 240 mm liquid cooler, liquid metal paste, several case fans |
| Build | CI build 1256 (pipeline 3165379249, job 18726455839, Clang 21.1.0), SHA256 checked |
| Command | `elpida-cli --iterations=10 --format=json --quiet --output=$HOME/t1920x-full-default.json`, started 19:45:51 UTC, 4 minutes after boot, nobody logged in during the run |
| Timers | `systemd-tmpfiles-clean` ran at 19:56:12, during the run |

Files: [t1920x-full-default.json](data.tar.xz), [spread-default.txt](spread-default.txt) (the output of
[scripts/reference/full-run-spread.py](../../../../scripts/reference/full-run-spread.py)).

## Scores (median of 10)

| | Score | Spread (max−min) | CV |
|---|---|---|---|
| Single-thread | 1030 | 1.50% | 0.44% |
| Multi-thread | 1160 | 4.23% | 1.37% |
| Total | 1092 | 2.12% | 0.73% |

## Spread

- **C++ Compilation multi-thread spreads 8.4% (CV 2.72%)**, results 0.951–1.035 of the median, with no trend through
  the run. On the 10900K and the 8840HS it is 1–2.4%. Tiled 3D Ray Tracing multi-thread in the same runs spreads
  0.07%. Two causes, found in
  [compilation-pinning-t1920x-2026-12-07](../../spread-sweep-results/compilation-pinning-t1920x-2026-12-07/README.md):
  thread placement across the four separate L3s (unpinned, at a fixed clock: 7.7% spread, following the cache misses;
  pinned: 1.7%) and boost (pinned with boost on still spreads 4.6%). Ray tracing threads share one frame and take
  tiles from a shared counter, so where they run matters much less.
- Two single low points: XML Parsing iteration 7 (0.771) and Base64 Encode iteration 2 (0.923). XML Parsing also spread
  16.3% in the 2026-12-07 reference session on the 10900K
  ([reference-runs/2026-12-07](../../reference-runs/2026-12-07/README.md)); both benchmarks are among those whose
  speed depends on code and data placement ([run-to-run-spread.md](../../run-to-run-spread.md)).
- Every other single-thread benchmark spreads under 1%.

## Multi-thread scaling

Multi-thread over single-thread, both medians:

| | 1920X (12C/24T, boost on) | 10900K turbo off (10C/20T, base scores) |
|---|---|---|
| C++ Compilation | 13.96 | 12.50 |
| Tiled 3D Ray Tracing | 13.98 | 11.74 |

## Boost off (reference-style)

The same machine right after, with boost off (`/sys/devices/system/cpu/cpufreq/boost` 0, 3.49 GHz measured by
`perf`), the `performance` governor on all CPUs and `perf_event_paranoid` -1 (left from the counters test). Command
`elpida-cli --iterations=10 --format=json --quiet --output=$HOME/t1920x-full-noboost.json`, 20:44:02 to 21:14:31 UTC,
nobody logged in. Files: [t1920x-full-noboost.json](data.tar.xz), [spread-noboost.txt](spread-noboost.txt).

| Median of 10 | Boost on | Boost off | On / off | Boost off spread (CV) |
|---|---|---|---|---|
| Single-thread | 1030 | 892 | 1.155 | 0.55% (0.16%) |
| Multi-thread | 1160 | 1094 | 1.060 | 3.39% (0.92%) |
| Total | 1092 | 988 | 1.106 | 1.80% (0.48%) |
| C++ Compilation MT | 35.01 | 32.96 | 1.062 | 6.81% (1.85%) |
| Tiled 3D Ray Tracing MT | 4.800e7 | 4.541e7 | 1.057 | 0.10% (0.03%) |

- Boost is worth 15.5% single-thread and about 6% multi-thread on this machine.
- C++ Compilation MT still spreads 6.8% at a fixed clock: the thread placement part of its spread.
- Every other single-thread benchmark is under 0.5% except three single low points: Matrix multiplication iteration
  2 (0.934), Regex iteration 1 (0.962) and XML Parsing (2.9% spread).
- Per clock against the reference (10900K, turbo off, 3.7 GHz, single-thread 1000 by definition): 892 / 3.49 GHz =
  256 per GHz against 1000 / 3.7 = 270, so Zen 1 does about 5% less per clock than Comet Lake on the single-thread
  mix.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
