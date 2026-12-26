# Reference run 2026-12-07

Base scores in `apps/Application/BenchmarkBaseScores.hpp` measured after the full run changed: the multi-thread block
comes first and has only C++ compilation (60 s) and Tiled 3D Ray Tracing (30 s), which replaces 3D Ray Tracing; the
other 16 benchmarks run single-thread only ([../../scoring.md](../../scoring.md)). All 20 base scores come from the
20 runs of this session. Procedure: [../../reference-run.md](../../reference-run.md).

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
| DRM connector polling | off (`drm_kms_helper.poll=0`) |
| Build | CI package `Package Cli (x86_64-linux-gnu)` of commit d78af9cb (pipeline 3163772577, build 1255) |
| Runs | two CLI invocations of 10 iterations each: `reference-20261207.json` (13:36-14:07) and `reference-20261207b.json` (14:07-14:37), about 3 minutes per run |

Started from a scheduled background job after the user timers due at the time had run; no logins during the session.
The journal shows the hourly `cron` run (14:17) and `anacron` (14:31, "0 jobs run"); nothing else.

## Base scores (medians of the 20 runs)

```
python3 scripts/reference/base-scores.py --write docs/development/reference-runs/2026-12-07/reference-*.json

Intel(R) Core(TM) i9-10900K CPU @ 3.70GHz, Elpida 0.0.1.1255, 20 runs
Benchmark                           single-thread  spread     multi-thread  spread
AES Decryption                   117026478.741501   0.21%                -        
AES Encryption                   118199788.712554   0.18%                -        
Base64 Decode                    1864934868.728190   1.43%                -        
Base64 Encode                    1601678707.353792   0.25%                -        
C++ Compilation                          2.605495   1.12%        32.557421   1.25%
FFT calculation in place          44971511.147611   1.53%                -        
Json Parsing                     105749789.349996   1.67%                -        
Matrix inverse (4x4)             647971270.667194   0.01%                -        
Matrix multiplication (32x32)    442827866.671676   1.60%                -        
NBody Simulation                  84978646.357367   0.72%                -        
Tiled 3D Ray Tracing               3268349.281311   0.99%  38382764.213735   1.00%
Regex (Boost)                    123249905.603648   4.36%                -        
RSA Decryption                       14679.671846   0.87%                -        
RSA Encryption                      501037.370108   1.56%                -        
Svg Rasterization                   810848.353899   0.26%                -        
XML Parsing                      216248383.762354  16.27%                -        
Zlib compression                  34619870.664125   2.20%                -        
Zlib decompression                82385911.093533   1.91%                -        
largest spread (max-min)/median: 16.27%
```

The multi-thread entries of the single-thread-only benchmarks are not used and were left as they were.

## Compared with the 2026-12-05 base scores

- **The 18 single-thread base scores** that existed before are within 0.5% of the 2026-12-05 ones (largest: XML
  1.0049, Json 1.0035, matrix multiplication 1.0029); 14 of them within 0.2%. Running after the multi-thread block
  instead of before it does not change them, as measured on 2026-12-07 (`mt-first-summary.txt` in
  [../../spread-sweep-results/ray-tracing-fixed-frame-2026-12-06/](../../spread-sweep-results/ray-tracing-fixed-frame-2026-12-06/)).
- **C++ compilation multi-thread:** 0.9917 of the 5 s value (32.557 vs 32.830; 60 s and first now). Spread 1.25%
  (1.51% at 5 s).
- **Tiled 3D Ray Tracing:** new; single-thread spread 0.99%, multi-thread 1.00%.
- **Spreads** as in earlier sessions: XML single-thread 16.3% (its misprediction episodes; lowest runs 0.851, 0.887),
  Regex 4.36% (one run at 0.958, the next lowest 0.996), Zlib compression 2.20% (two runs at 0.98). The medians do not
  move: the two halves of the session agree within 0.68% (XML), all others within 0.3%.
- The totals of the runs (computed with the old base scores) are 993.2-999.7; with these base scores the reference
  machine scores about 1000 single-thread, multi-thread and total again.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
