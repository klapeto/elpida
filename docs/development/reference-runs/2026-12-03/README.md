# Reference run 2026-12-03

Base scores in `apps/Application/BenchmarkBaseScores.hpp` measured after the chunk-based multi-thread benchmarks were
abandoned (SVG rasterization back to the original direct rasterizer, 3D ray tracing back to one frame per thread).
Procedure: [../../reference-run.md](../../reference-run.md).

**Superseded by [2026-12-04](../2026-12-04/README.md)**, which adds 20 runs: the base scores are now the medians of
these 20 runs and the 20 of 2026-12-04.

## Setup

| Item | Value |
|---|---|
| Machine | HP Z2 Tower G5, Intel Core i9-10900K |
| Board / firmware | HP 8750, BIOS S50 Ver. 01.04.17 (2024-06-26) |
| CPU microcode | 0x100 |
| OS | Ubuntu 26.04.1 LTS, kernel 7.0.0-43-generic, `intel_pstate` |
| Turbo | off (`no_turbo` = 1) |
| Governor | performance |
| Display manager | stopped |
| Build | CI package `Package Cli (x86_64-linux-gnu)` of commit 49db6cb0 (pipeline 3150350248, build 1248) |
| Runs | two CLI invocations of 10 iterations each: `reference-20261203.json` (22:54) and `reference-20261203b.json` (23:34) |

Before the second run, DRM connector polling was turned off (`drm_kms_helper.poll` = 0): the headless machine logged
`output_poll_execute` / `i915_hpd_poll_init_work hogged CPU for >10000us`. The second run's spread was not better, so
polling was not the cause of the spread below.

## Base scores (medians of the 20 runs)

```
Intel(R) Core(TM) i9-10900K CPU @ 3.70GHz, Elpida 0.0.1.1248, 20 runs
Benchmark                           single-thread  spread     multi-thread  spread
AES Decryption                   117047693.928168   0.26% 1214241962.150650   0.28%
AES Encryption                   118201361.064922   0.15% 1203705614.956113   0.15%
Base64 Decode                    1867285529.170926   1.17% 18757302702.319572   0.26%
Base64 Encode                    1601396977.785176   0.38% 16106027626.053421   0.19%
C++ Compilation                          2.604647   1.35%        32.985297   0.98%
FFT calculation in place          44970221.123952   1.03% 565223452.215820   0.30%
Json Parsing                     105568947.000150   1.88% 1152286994.968769   0.64%
Matrix inverse (4x4)              74754619.017701   2.76% 1280388648.646316   0.16%
Matrix multiplication (32x32)    440554887.837671   2.93% 5773206223.003985   0.94%
NBody Simulation                  84908168.268556   1.02% 964576761.420097   0.34%
3D Ray Tracing                     2604914.801908   0.67%  33281689.036241   0.41%
Regex (Boost)                    122765976.113335   2.02% 1297329873.779320   1.72%
RSA Decryption                       14680.063320   0.93%    177675.598738   1.69%
RSA Encryption                      501161.989861   2.16%   5999974.565907   0.50%
Svg Rasterization                   810927.024410   0.19%   8915600.697707   0.88%
XML Parsing                      216038816.239086  16.35% 2185280263.614592   1.48%
Zlib compression                  34637655.666224   1.89% 469837695.514676   1.08%
Zlib decompression                82405335.524930   3.73% 960149735.740394   0.59%
largest spread (max-min)/median: 16.35%
```

The medians of the two runs differ by at most 0.66% (single-thread matrix multiplication), XML 0.63%, the rest less.

## Spread above the expected 1% single-thread / 2% multi-thread

Both runs were above the expected spread for several single-thread benchmarks. Investigated on the same machine
(single-thread, 5 s micro task duration, as in a full run):

- **Matrix inverse (4x4)** lands on three levels (about 0.983, 1.000 and 1.011 of the median) in every run, pinned or
  not, in this build and in the 2026-11-20 build. With address randomization off (`setarch -R`) 12 runs spread 0.03%:
  the level depends on where code, stack and data land. Users see the same variation; the median is the base score.
- **XML Parsing** drops by 3 to 16% in roughly one run out of four to ten. Under `perf stat` (pinned runs) the dips
  have the same task clock and cycles and normal context switches; instructions per cycle fall in proportion and branch
  misses rise (1.97x at 0.853, 1.52x at 0.918); cache and TLB misses do not. Counted every 250 ms, the dips are
  episodes of 0.25 to 1 s in which the branch miss rate rises 1.5 to 4x and then returns to normal, at random points of
  the run. Still there with each of these changed:
  - pinned to one core, and the sibling logical CPU idle during an episode (per-CPU counters on CPU 12);
  - address randomization off (`setarch -R`);
  - mimalloc's random start of aligned allocations fixed, with ASLR off (test build);
  - mimalloc purging off (test build; no page faults during the timed part either way);
  - the 2026-11-20 build;
  - turbo on (5.0 to 5.1 GHz: 5 of 20 runs with episodes, worst 0.964).

  No SMIs on that core during the runs (MSR 0x34, 7 dips in 20 runs). The input is a fixed embedded document. The same
  binary on an i3-330M (20 runs) spread 2.9% with no dips (worst 0.975). The episodes are a property of this CPU running
  this code, not of the machine's setup; the cause inside the core is not known. The dips only go down, so the median is
  not affected.
- Other single-thread spreads of 1 to 3.7% (zlib decompression, matrix multiplication, RSA encryption, regex, JSON) come
  from one or two lower runs each.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
