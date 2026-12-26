# Reference run 2026-12-15

Base scores of the 20-benchmark set (20 single-thread and 4 multi-thread results) in
`apps/Application/BenchmarkBaseScores.hpp`: the medians of 40 runs from one session. They are new because FLAC decoding
changed: dr_flac's leading-zero count is now the same source on every target, so it uses BSR on x86 instead of dr_flac's
C table ([flac-clz-10900k-2026-12-15](../../spread-sweep-results/flac-clz-10900k-2026-12-15/README.md)). All 24 were
written from this session, so every base score comes from one build.

Procedure: [../../reference-run.md](../../reference-run.md). Build: CI package `Package Cli (x86_64-linux-gnu)` of
commit 7ba79110 (pipeline 3203790697, job 19008293164, build 1263; Elpida 0.0.1.1263). `audio-benchmarks` has 74 `bsr`.

## Setup

The 10900K was booted at 19:32. Turbo off and the `performance` governor were set at 19:48 (for the FLAC test before
this session). Checked after the session, as in the setup record: BIOS S50 01.04.17, microcode 0x100, kernel
7.0.0-43-generic, `multi-user.target`, `drm_kms_helper.poll=0` on the kernel command line, the held packages
(`intel-microcode`, `linux-headers-generic`, `linux-image-7.0.0-43-generic`, `linux-image-generic`), `snapd` inactive.
At the start: load 0.00, `no_turbo` 1, governor `performance` on every CPU ([session.log](data.tar.xz)).

## Session (21:09-23:59)

[run-session.sh](run-session.sh) starts four CLI invocations of 10 runs each, after a 60 s wait:
`reference-20261215a.json` to `reference-20261215d.json`. Each 10 runs took 42.3 minutes (4.2 minutes per run). The
session was started over ssh with `setsid nohup`. The ssh connection stayed open until the end, without a shell or any
commands (session 28 in the journal). There were no logins during the runs.

The journal from 21:09:30 to 23:59:28 shows:

- the hourly `cron` at 21:17, 22:17 and 23:17;
- `anacron` at 21:31, 22:34 and 23:32, each "0 jobs run";
- the user timer `launchpadlib-cache-clean` at 21:14 (skipped, unmet condition);
- two kernel messages: "perf: interrupt took too long" at 22:02 (run 12) and "hrtimer: interrupt took 5919 ns" at
  22:59 (run 26).

The `dpkg-db-backup` timer at 00:00 fell after the end (23:59:27).

## Results

```
python3 scripts/reference/base-scores.py --write docs/development/reference-runs/2026-12-15/reference-20261215{a,b,c,d}.json

Intel(R) Core(TM) i9-10900K CPU @ 3.70GHz, Elpida 0.0.1.1263, 40 runs
Benchmark                           single-thread  spread     multi-thread  spread
C++ Compilation                          2.601548   0.97%        32.630578   0.78%
Json Parsing                     101565980.155943   1.90%                -        
Tiled 3D Ray Tracing               3265450.596159   0.98%  38330319.114223   0.80%
Regex (Boost)                    122746068.517006   3.13%                -        
Tiled Svg Rasterization            1333132.832904   0.97%  14622888.801382   0.52%
XML Parsing                      189328434.117005   6.97%                -        
Parallel zlib compression         18096807.776514  13.84% 249102792.967381   6.29%
Zlib decompression                73313999.061933   0.76%                -        
SHA-256                           93417980.675251   1.34%                -        
AES-256-GCM                       52492870.047770   5.68%                -        
ECDSA P-256 signing                    320.623417   1.06%                -        
PNG decoding                      70951880.300865   0.40%                -        
JPEG decoding                     23794351.414194   1.03%                -        
Photo filters                     38516344.273683   2.34%                -        
Spectrogram                       16030170.287479   2.45%                -        
Physics simulation                     157.986525   1.99%                -        
Route finding                         2945.422077   2.85%                -        
FLAC decoding                    114401442.339646   6.24%                -        
SQLite                               14066.258003   1.12%                -        
JavaScript                          355282.843756   0.96%                -        
largest spread (max-min)/median: 13.84%
```

Results below 0.985 of the median (run number 1-40,
[lows.py](lows.py)):

| Result | Low runs |
|---|---|
| Parallel zlib compression (single-thread) | 11, 12, 13, 19 (0.884), 20, 25, 26, 30, 33, 35, 39, 40 |
| Parallel zlib compression (multi-thread) | 11, 12, 20, 23, 39 (lowest 0.966) |
| AES-256-GCM | 8, 16 (0.944), 20, 27, 35 |
| XML Parsing | 4, 9, 16, 26 (0.946), 30, 39 |
| Photo filters | 14, 40 (both 0.98) |
| FLAC decoding | 24 (0.938) |
| Regex (Boost) | 13 (0.980) |
| Route finding | 14 (0.978) |
| Spectrogram | 33 (0.979) |

Parallel zlib, AES-256-GCM and XML have low runs, as in both 2026-12-13 sessions. These are the accepted
layout effects ([known-issues.md](../../known-issues.md)). Parallel zlib single-thread has a lower worst run than
before (0.884 against 0.946). The FLAC run at 0.938 is a single run (about 22:48-22:52), with nothing in the journal at
that time. The other single low runs are at most 2.2% low. These are medians of 40 runs, so none of them moves a base
score.

## Against the 2026-12-13 base scores

| Result | 2026-12-15 / 2026-12-13 |
|---|---|
| FLAC decoding | **1.1357** |
| XML Parsing | 1.0028 |
| Photo filters | 1.0014 |
| Spectrogram | 1.0013 |
| Regex (Boost) | 1.0010 |
| Parallel zlib compression (multi-thread) | 1.0009 |
| Tiled Svg Rasterization (multi-thread) | 1.0008 |
| Tiled 3D Ray Tracing (single-thread) | 1.0007 |
| JavaScript | 1.0006 |
| Other 13 | 0.9989-1.0004 |
| Json Parsing | 0.9980 |
| C++ Compilation (multi-thread) | 0.9984 |

- **FLAC decoding is 13.6% higher**, matching the FLAC test (BSR 1.134× the C table, measured pinned with 5 s
  micro tasks).
- **The other 23 agree with 2026-12-13 within 0.3%**, a different build (1260) on another day: those benchmarks'
  code did not change.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
