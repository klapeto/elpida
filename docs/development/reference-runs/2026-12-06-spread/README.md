# Spread of all benchmarks, display polling off (2026-12-06)

A spread test, not a base score measurement: the base scores stay those of [2026-12-05](../2026-12-05/README.md).
Same machine, build and procedure as 2026-12-05 (CI build 1251, turbo off, `performance` governor,
`multi-user.target`, packages held, two CLI invocations of 10 full runs: `spread-20261206.json` 00:33-01:04 and
`spread-20261206b.json` 01:04-01:35), with one difference: the machine now boots with `drm_kms_helper.poll=0`
(no display connector polling; see
[../../run-to-run-spread.md](../../run-to-run-spread.md#matrix-inverse-the-low-runs-2026-12-06)).

| Benchmark | Threads | Spread 2026-12-05 (polling on) | Spread 2026-12-06 (polling off) | Median 12-06 / 12-05 | Worst run 12-06 |
|---|---|---|---|---|---|
| 3D Ray Tracing | single | 1.66% | 0.68% | 1.0002 | 0.996 |
| AES Decryption | single | 0.20% | 0.20% | 1.0001 | 0.999 |
| AES Encryption | single | 0.66% | 0.22% | 0.9997 | 0.999 |
| Base64 Decode | single | 1.14% | 0.39% | 1.0007 | 0.997 |
| Base64 Encode | single | 0.93% | 0.76% | 1.0002 | 0.994 |
| C++ Compilation | single | 3.10% | 0.97% | 1.0001 | 0.995 |
| FFT calculation in place | single | 0.88% | 0.64% | 1.0004 | 0.997 |
| Json Parsing | single | 2.66% | 1.48% | 1.0035 | 0.988 |
| Matrix inverse (4x4) | single | 0.70% | 0.01% | 1.0000 | 1.000 |
| Matrix multiplication (32x32) | single | 2.56% | 1.61% | 1.0041 | 0.985 |
| NBody Simulation | single | 1.19% | 0.80% | 0.9990 | 0.997 |
| RSA Decryption | single | 2.11% | 0.96% | 0.9996 | 0.992 |
| RSA Encryption | single | 1.59% | 1.43% | 1.0001 | 0.989 |
| Regex (Boost) | single | 2.65% | 2.82% | 1.0008 | 0.981 |
| Svg Rasterization | single | 1.77% | 5.45% | 0.9999 | 0.946 |
| XML Parsing | single | 18.41% | 12.05% | 1.0011 | 0.893 |
| Zlib compression | single | 1.07% | 1.36% | 0.9993 | 0.989 |
| Zlib decompression | single | 1.46% | 0.99% | 0.9986 | 0.994 |
| 3D Ray Tracing | multi | 0.33% | 0.44% | 1.0001 | 0.997 |
| AES Decryption | multi | 0.41% | 0.30% | 0.9992 | 0.998 |
| AES Encryption | multi | 0.86% | 0.30% | 1.0002 | 0.998 |
| Base64 Decode | multi | 0.97% | 0.85% | 1.0005 | 0.992 |
| Base64 Encode | multi | 0.23% | 0.06% | 1.0006 | 1.000 |
| C++ Compilation | multi | 1.51% | 1.10% | 1.0013 | 0.995 |
| FFT calculation in place | multi | 0.62% | 0.52% | 0.9994 | 0.997 |
| Json Parsing | multi | 0.56% | 0.65% | 1.0013 | 0.996 |
| Matrix inverse (4x4) | multi | 0.17% | 0.15% | 1.0001 | 0.999 |
| Matrix multiplication (32x32) | multi | 0.96% | 0.87% | 1.0000 | 0.994 |
| NBody Simulation | multi | 0.57% | 0.32% | 1.0022 | 0.997 |
| RSA Decryption | multi | 0.28% | 0.31% | 1.0003 | 0.998 |
| RSA Encryption | multi | 0.60% | 0.46% | 1.0005 | 0.997 |
| Regex (Boost) | multi | 0.85% | 1.05% | 1.0013 | 0.993 |
| Svg Rasterization | multi | 1.38% | 1.28% | 1.0003 | 0.989 |
| XML Parsing | multi | 1.14% | 1.23% | 1.0015 | 0.994 |
| Zlib compression | multi | 1.09% | 1.27% | 1.0006 | 0.995 |
| Zlib decompression | multi | 0.48% | 0.48% | 0.9995 | 0.997 |

**Result.** The median spread falls from 1.52% to 0.96% single-thread and from 0.61% to 0.50% multi-thread; no
median moves by more than 0.41% (single-thread matrix multiplication), so the base scores stand.

- **Matrix inverse single-thread: 0.70% -> 0.01%.** No low runs.
- **Most single-thread spreads fall,** compilation (3.10% -> 0.97%), RSA decryption, ray tracing, Base64 decode and
  Json the most, as expected if polling (70 ms of a CPU now and then) lowered whatever ran there; one session each,
  so single benchmarks can also differ by chance.
- **XML single-thread 18.4% -> 12.1%** (worst run 0.893): its misprediction episodes, unchanged by polling.
- **SVG single-thread 1.77% -> 5.45%:** 18 of 20 runs within 0.01%, one at 0.985 (run 7) and one at 0.946 (run 13).
  The guess at the time: something took the CPU in those two runs; with about 3 minutes per run, run 7 falls near a NetworkManager event in
  the journal (00:51:54) and run 13 near an ssh login to check progress (about 01:10:35). Neither is confirmed (the
  results have no per-benchmark times).
  *Measured afterwards: not so. Nothing else runs on the CPU in a low SVG run; the process's memory layout (4K
  aliasing) makes about one run in 25 slow for its whole duration, see
  [run-to-run-spread.md](../../run-to-run-spread.md#svg-rasterization-the-low-runs-2026-12-06).*
- **Multi-thread** spreads are within 0.2 points of 2026-12-05 except AES encryption, compilation and NBody (lower).

Journal during the session, besides ssh logins: `ubuntu-insights-upload` (a user service, 00:34:51), the
`systemd-tmpfiles-clean` timer (00:41:51), NetworkManager reporting connectivity (00:51:54), the hourly `cron`
run (01:17:01).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
