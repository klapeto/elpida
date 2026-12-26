# Reference run 2026-12-05

Base scores in `apps/Application/BenchmarkBaseScores.hpp` measured after matrix inverse changed to the closed-form
4x4 inverse ([../../run-to-run-spread.md](../../run-to-run-spread.md#matrix-inverse-store-forwarding-2026-12-05)).
All 36 base scores come from the 20 runs of this session; the earlier runs are not used. Procedure:
[../../reference-run.md](../../reference-run.md).

## Setup

| Item | Value |
|---|---|
| Machine | HP Z2 Tower G5, Intel Core i9-10900K |
| Board / firmware | HP 8750, BIOS S50 Ver. 01.04.17 (2024-06-26) |
| CPU microcode | 0x100 |
| OS | Ubuntu 26.04.1 LTS, kernel 7.0.0-43-generic, `intel_pstate`; packages held and services disabled as in the setup record of [../../reference-run.md](../../reference-run.md) |
| Turbo | off (`no_turbo` = 1) |
| Governor | performance |
| Display manager | disabled (boots to `multi-user.target`) |
| DRM connector polling | on (the boot default; it made no difference on 2026-12-03) |
| Build | CI package `Package Cli (x86_64-linux-gnu)` of commit 38d24594 (pipeline 3158016990, build 1251) |
| Runs | two CLI invocations of 10 iterations each: `reference-20261205.json` (17:59-18:29) and `reference-20261205b.json` (18:29-18:59) |

During the session the journal shows the hourly `cron` run (18:17), `anacron` (18:33, "0 jobs run") and a snap user
service that failed to start (18:00, snapd is disabled); nothing else.

## Base scores (medians of the 20 runs)

```
python3 scripts/reference/base-scores.py --write docs/development/reference-runs/2026-12-05/reference-*.json

Intel(R) Core(TM) i9-10900K CPU @ 3.70GHz, Elpida 0.0.1.1251, 20 runs
Benchmark                           single-thread  spread     multi-thread  spread
AES Decryption                   117027911.234804   0.20% 1214261300.317479   0.41%
AES Encryption                   118217889.559296   0.66% 1203324573.965304   0.86%
Base64 Decode                    1866074663.613122   1.14% 18754556201.089821   0.97%
Base64 Encode                    1601034843.106704   0.93% 16098936983.402740   0.23%
C++ Compilation                          2.601786   3.10%        32.830119   1.51%
FFT calculation in place          44938614.405448   0.88% 565032744.989430   0.62%
Json Parsing                     105383651.434769   2.66% 1150522879.996039   0.56%
Matrix inverse (4x4)             647970433.398136   0.70% 6433452494.195914   0.17%
Matrix multiplication (32x32)    441564979.578027   2.56% 5776083762.865887   0.96%
NBody Simulation                  84958888.948811   1.19% 962002688.927547   0.57%
3D Ray Tracing                     2605632.609443   1.66%  33248026.737082   0.33%
Regex (Boost)                    123211861.516910   2.65% 1295960755.766355   0.85%
RSA Decryption                       14686.236007   2.11%    177619.777316   0.28%
RSA Encryption                      501102.492521   1.59%   5998869.126241   0.60%
Svg Rasterization                   810877.075023   1.77%   8916886.016231   1.38%
XML Parsing                      215204486.100918  18.41% 2182565866.831201   1.14%
Zlib compression                  34667461.263319   1.07% 468941201.789289   1.09%
Zlib decompression                82403141.922845   1.46% 960758077.135268   0.48%
largest spread (max-min)/median: 18.41%
```

## Compared with the 2026-12-04 base scores

- **Matrix inverse (4x4):** 8.667x single-thread, 5.024x multi-thread, the closed-form inverse. Single-thread spread
  0.70% (18 of 20 runs within 0.03%, one at 0.9997, one at 0.993); it was 2.8% with the old code.
- **The other 34 base scores** are within 0.45% of the 2026-12-04 ones (largest: single-thread XML and multi-thread
  compilation, both 0.9955); 29 of them within 0.2%. The two halves of the session agree within 0.61% except single-thread XML
  (-1.48%, its misprediction episodes).
- **Spreads** as before: single-thread XML 18.4% (episodes; the dips only go down, so the median holds), the other
  single-thread benchmarks 0.2-3.1%, all multi-thread benchmarks below 1.6%.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
