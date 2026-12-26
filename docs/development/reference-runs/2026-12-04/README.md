# Reference run 2026-12-04

**Base scores superseded by [2026-12-05](../2026-12-05/README.md)** (matrix inverse changed). The turbo, pause
and power-log measurements below still describe the machine.

Twenty more runs of the same build as [2026-12-03](../2026-12-03/README.md), on the same machine and setup, so the base
scores in `apps/Application/BenchmarkBaseScores.hpp` are the medians of 40 runs instead of 20. Procedure:
[../../reference-run.md](../../reference-run.md).

## Setup

| Item | Value |
|---|---|
| Machine | HP Z2 Tower G5, Intel Core i9-10900K |
| Board / firmware | HP 8750, BIOS S50 Ver. 01.04.17 (2024-06-26) |
| CPU microcode | 0x100 |
| OS | Ubuntu 26.04.1 LTS, kernel 7.0.0-43-generic, `intel_pstate` |
| Turbo | off (`no_turbo` = 1) |
| Governor | performance |
| Display manager | disabled (machine boots to `multi-user.target`) |
| DRM connector polling | off (`drm_kms_helper.poll` = 0) |
| Build | CI package `Package Cli (x86_64-linux-gnu)` of commit 49db6cb0 (pipeline 3150350248, build 1248) |
| Runs | two CLI invocations of 10 iterations each: `reference-20261204.json` (22:42-23:12) and `reference-20261204b.json` (23:12-23:43), plus the 20 runs of 2026-12-03 |

## Base scores (medians of the 40 runs)

```
python3 scripts/reference/base-scores.py --write docs/development/reference-runs/2026-12-0[34]/reference-*.json

Intel(R) Core(TM) i9-10900K CPU @ 3.70GHz, Elpida 0.0.1.1248, 40 runs
Benchmark                           single-thread  spread     multi-thread  spread
AES Decryption                   117060761.483370   0.26% 1214196565.981818   0.30%
AES Encryption                   118202572.169038   0.17% 1203543677.314797   0.32%
Base64 Decode                    1867285529.170926   1.17% 18763808946.362434   0.29%
Base64 Encode                    1601510462.132671   0.39% 16107686202.603977   0.19%
C++ Compilation                          2.601064   2.47%        32.978696   1.32%
FFT calculation in place          44991021.533173   1.03% 565273769.863910   0.61%
Json Parsing                     105621228.601445   2.15% 1152600891.230528   0.66%
Matrix inverse (4x4)              74759122.119437   2.78% 1280510097.705043   0.19%
Matrix multiplication (32x32)    441325787.357453   2.93% 5774813525.492773   0.94%
NBody Simulation                  84953036.846534   1.02% 964520333.526668   0.34%
3D Ray Tracing                     2604618.657022   0.70%  33270640.827235   0.41%
Regex (Boost)                    122908919.862904   2.02% 1298239288.146370   1.83%
RSA Decryption                       14673.462851   2.08%    177679.637857   1.70%
RSA Encryption                      500809.914029   2.45%   6002438.000904   0.51%
Svg Rasterization                   810927.024410   3.83%   8915284.900041   1.44%
XML Parsing                      216179175.632777  17.18% 2186450745.686221   1.65%
Zlib compression                  34644777.118414   1.89% 469548624.800942   1.26%
Zlib decompression                82386341.373575   4.16% 959965554.815867   0.59%
largest spread (max-min)/median: 17.18%
```

## Compared with the 20-run base scores

- The medians of the 20 new runs are within 0.22% of the 20 runs of 2026-12-03, except single-thread matrix inverse
  (+0.54%; it lands on three levels, see [../../run-to-run-spread.md](../../run-to-run-spread.md)) and matrix
  multiplication (+0.33%).
- The 40-run base scores differ from the 20-run ones by at most 0.17% (single-thread matrix multiplication); 33 of 36
  move by less than 0.1%. The 20-run base scores were already within the measurement error; the extra runs confirm them.
- The spreads of the new runs are like those of 2026-12-03: XML single-thread 14.7% (episodes, one run in 40 at 0.846),
  the other single-thread benchmarks 0.15-4%, all multi-thread benchmarks below 2%. The dips only go down, so the
  medians are not affected.

## The reference machine at its default settings

`turbo-on-20261204.json`: 5 runs of the same build with turbo on (the BIOS default), otherwise the same setup, just
before the turbo-off runs. Against the 20-run base scores (the 40-run ones differ by at most 0.17%):

| | Single-thread | Multi-thread | Total |
|---|---|---|---|
| Score (median of 5) | 1.376 | 1.249 | 1.311 |

- **Single-thread** is the clock ratio: every benchmark 1.36-1.39, and 5.1 GHz single-core turbo / 3.7 GHz = 1.378.
- **Multi-thread** splits in two: AES, Base64, FFT, JSON, matrix inverse and multiplication and NBody score 1.30
  (4.8 GHz all-core turbo / 3.7), while regex, SVG, XML, zlib, RSA and ray tracing score 1.17-1.22 and compilation 1.26. Ray
  tracing and RSA scored 1.297 in the first run and about 1.20 in the later ones: once the power budget is used up the
  long-term power limit (PL1, 125 W) lowers the clock; see [Power log](#power-log-2026-12-05). With turbo on, multi-thread base scores would depend on the order of the
  benchmarks, how long the machine has been loaded and its cooling; this is why reference runs are made with turbo off.

### Pauses between runs (2026-12-05)

Three more sessions at the machine's stock settings (turbo on, `powersave` governor after a reboot, display manager
disabled, polling on), each 5 runs of the same build with `--delay-seconds` set: `stock-delay30-20261205.json`,
`stock-delay120-20261205.json` and `stock-delay180-20261205.json`. The pause is between whole runs (the full benchmark
controller sleeps after each iteration), not between benchmarks. Scores against the 40-run base scores; the runs are
stored in execution order, all single-thread benchmarks first, then all multi-thread ones.

Multi-thread score per benchmark, by its position in the multi-thread part (runs 2-5; with 180 s, all 5 runs):

| Benchmarks | No pause | 30 s | 120 s | 180 s |
|---|---|---|---|---|
| AES ... NBody (first 10) | 1.30 | 1.30 | 1.30 | 1.30 |
| RSA decryption (11th) | 1.18-1.21 | 1.23-1.25 | 1.29-1.30 | 1.30 |
| RSA encryption (12th) | 1.20 | 1.20 | 1.18-1.30 | 1.30 |
| 3D ray tracing (13th) | 1.21 | 1.21 | 1.20-1.21 | 1.23-1.26 |
| Regex, SVG, XML, zlib (last 5) | 1.17-1.22 | 1.17-1.22 | 1.17-1.22 | 1.17-1.23 |
| **Single-thread score** (median) | 1.376 | 1.378 | 1.374 | 1.378 |
| **Multi-thread score** (median) | 1.249 | 1.253 | 1.259 | 1.264 |
| **Total** | 1.311 | 1.314 | 1.315 | 1.320 |

The no-pause column is `turbo-on-20261204.json` (`performance` governor). In the first run of each session
(the machine idle for a while before) RSA and ray tracing scored about 1.29-1.30 too. C++ compilation scores
1.26-1.27 even with full turbo.

- **The power budget.** Each multi-thread part gets about a minute of all-core turbo (4.8 GHz), then the long-term
  power limit (125 W) lowers the clock ([Power log](#power-log-2026-12-05)) and the multi-thread benchmarks score about 1.20. It takes about 3 minutes idle to
  recover fully: with 180 s pauses every run gets turbo through the 12th multi-thread benchmark and the multi-thread
  scores of the 5 runs are within 0.2% (1.263-1.265). Shorter pauses move the cutoff earlier by one to three benchmarks.
- **The last five multi-thread benchmarks** (regex, SVG, XML, zlib compression and decompression) never ran with
  turbo in any of the 20 runs: under stock settings on this machine their multi-thread result is set by the power
  limit, not the top clock.
- **Single-thread** does not depend on the pause or the governor: every benchmark scores 1.37-1.39, the clock ratio.
- **Why the reference runs with turbo off.** Under turbo, a benchmark's multi-thread result depends on its position
  in the run, the pause before the run and the cooling; reordering the benchmarks or changing the micro task duration
  would move it by up to 8%. With turbo off the clock is fixed and none of this applies.
- **For users with turbo** (most machines): repeated runs (`--iterations`) without a pause give slightly lower
  multi-thread results from the second run on. A pause of about 3 minutes (`--delay-seconds=180`) makes them as
  consistent as the first. On other machines the budget (power limits and their time window) differs.

### Power log (2026-12-05)

Package power, clock and temperature during stock runs, to check what ends the all-core turbo. Script:
[scripts/reference/power-log.sh](../../../../scripts/reference/power-log.sh) (summary: [power-summary.py](../../../../scripts/reference/power-summary.py)); every 0.5 s it reads the package energy counter
(RAPL), the clock of every CPU (`scaling_cur_freq`) and the package temperature (`coretemp`), and timestamps the
CLI's progress lines so the samples can be matched to the benchmarks. Files in [power/](data.tar.xz):
`stock-20261205*` (after 180 s idle) and `stock-20261205b*` (after about 4 minutes idle; the script's test run).
Same stock setup as the pause sessions; the energy counter was made readable with
`sudo chmod o+r /sys/class/powercap/intel-rapl:0/energy_uj`.

The machine's power limits (`/sys/class/powercap/intel-rapl:0`, the same in `intel-rapl-mmio:0`): long term (PL1)
125 W with a 56 s time window, short term (PL2) 250 W, and a third limit of 311 W. These are Intel's defaults for the
i9-10900K.

```
python3 scripts/reference/power-summary.py docs/development/reference-runs/2026-12-04/power/stock-20261205
```

| Multi-thread benchmark | Start (s into the multi-thread part) | Package | Clock | Highest temperature | Score | Clock / 3.7 GHz |
|---|---|---|---|---|---|---|
| AES ... RSA encryption (first 12) | 0-60 | 132-190 W | 4.8 GHz | 72-97 °C | 1.295-1.301 (compilation 1.245) | 1.297 |
| 3D ray tracing | 61 | 147 W | 4.6 GHz | 94 °C | 1.254 | 1.243 |
| Regex | 66 | 125 W | 4.30 GHz | 81 °C | 1.163 | 1.162 |
| SVG rasterization | 71 | 125 W | 4.38 GHz | 82 °C | 1.181 | 1.184 |
| XML parsing | 76 | 125 W | 4.35 GHz | 81 °C | 1.170 | 1.174 |
| Zlib compression | 81 | 125 W | 4.51 GHz | 83 °C | 1.219 | 1.219 |
| Zlib decompression | 86 | 125 W | 4.50 GHz | 84 °C | 1.215 | 1.216 |

The second run (`stock-20261205b`) gives the same picture (ray tracing 4.53 GHz / 1.234, the rest within 0.01).

- **PL1 ends the turbo.** For the first ~60 s of the multi-thread part the package draws 130-190 W (above PL1, below
  PL2) at 4.8 GHz; during ray tracing the budget runs out, and from regex on the package stays at 125 W. This is the
  56 s time window of PL1, and why about 3 minutes idle are needed to refill the budget.
- **Under PL1 the clock depends on the workload** (4.3 GHz for regex, 4.5 GHz for zlib at the same 125 W), and **the
  scores follow the clock** to within 0.4%: the last five benchmarks scale fully with the clock; they are limited by
  power, not by memory. C++ compilation is the exception: 1.245 at a mean of 4.76 GHz (part of it does not scale with
  the core clock).
- **Temperature:** up to 97 °C (RSA, at 4.8 GHz all-core; the limit is 100 °C) without lowering the clock. With
  turbo on, the cooling is close to its limit, so on a warmer day thermal throttling could add to the spread.
- **Single-thread:** 22-31 W package (24 W idle), one core at 5.1 GHz, far from any limit; single-thread scores are
  the clock ratio. The single-thread XML run of `stock-20261205` dipped (1.272, a misprediction episode; see
  [../../run-to-run-spread.md](../../run-to-run-spread.md)).

### Power log with turbo off (2026-12-05)

The same script in the reference setup (turbo off, `performance` governor, display manager disabled), after the
machine was frozen and trimmed (packages held, automatic upgrades, snapd, cups, avahi, bluetooth, ModemManager, fwupd and
sysstat disabled; see the setup record in [../../reference-run.md](../../reference-run.md)). 300 s idle before the run, so
that `anacron` (14:33:39, "0 jobs run" in the journal) fired before the benchmarks started (14:35:45); nothing else
in the journal during the run. Files: [power/turbooff-20261205*](data.tar.xz).

| Part | Package | Clock | Highest temperature | Score (40-run base scores) |
|---|---|---|---|---|
| Idle | 9.3 W | | | |
| Single-thread | 9-12 W | 3.7 GHz (one core) | 28 °C | 0.979-1.018 |
| Multi-thread | 56-81 W | 3.7 GHz (all cores, every benchmark) | 52 °C | 0.983-1.002 |

- **No limit is reached.** Every multi-thread benchmark runs at 3.70 GHz on all cores from start to end; the highest
  package power (JSON parsing, 81 W) is two thirds of PL1 (125 W) and the temperature stays far below the limit. The
  base scores therefore do not depend on the order of the benchmarks, the time idle before a run or the cooling.
- The scores are those of an ordinary reference run: the lowest are the known dips (single-thread RSA encryption
  0.979, single-thread matrix inverse 0.983 on its low level, multi-thread SVG 0.983).
- With turbo on (above) the same benchmarks drew up to 190 W and reached 97 °C.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
