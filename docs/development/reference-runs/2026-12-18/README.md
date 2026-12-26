# Reference run 2026-12-18

Base scores of the 21-benchmark set (21 single-thread and 4 multi-thread results) in
`apps/Application/BenchmarkBaseScores.hpp`: the medians of 40 runs from one session. They are new because Chess search
was added ([trial-xz-chess-2026-12-17](../../spread-sweep-results/trial-xz-chess-2026-12-17/README.md); its
provisional base score 82.575887 from 10 runs of a local build is now 82.698511, +0.15%). All 25 were written from this
session, so every base score comes from one build. The other 24 medians are within 0.2% of the 2026-12-15 base scores,
except Parallel zlib compression single-thread (-0.9%, spread 13% as in every session).

Procedure: [../../reference-run.md](../../reference-run.md). Build: CI package `Package Cli (x86_64-linux-gnu)` of
commit 8cc28569 (pipeline 3219151956, job 19125443687, build 1265; Elpida 0.0.1.1265). Every job of the pipeline
passed, the Android build included (the first with Chess search).

## Setup

The 10900K was booted at 21:20. Turbo off and the `performance` governor were set at 21:23. Checked: microcode 0x100,
kernel 7.0.0-43-generic, `multi-user.target`, `drm_kms_helper.poll=0` on the kernel command line, the held packages,
`snapd` and `gdm` inactive. At the start: load 0.00, `no_turbo` 1, governor `performance` on every CPU
([session.log](data.tar.xz)).

Timers: the session was first started at 21:23 to wait until 00:02, to miss `dpkg-db-backup` at midnight. At 23:12
that wait was stopped (no run had started) and, as the machine is a test machine, timers in the way are disabled
instead: `dpkg-db-backup.timer` disabled, `logrotate.timer` (due at 00:32) stopped for the session and disabled
after it. Both are in the setup record. `man-db` (03:40) fell after the end.

## Session (23:12-02:07)

[run-session.sh](run-session.sh) starts four CLI invocations of 10 runs each, after a 60 s wait:
`reference-20261218a.json` to `reference-20261218d.json`. Each 10 runs took 43.3 minutes (4.3 minutes per run;
42.3 with the 20-benchmark set). Started over ssh with `setsid nohup`; the ssh connections closed right after. No
logins during the runs.

The journal from 23:12:58 to 02:07:12 shows:

- the hourly `cron` at 23:17, 00:17 and 01:17;
- `anacron` at 23:33, "0 jobs run";
- one kernel message: "perf: interrupt took too long" at 00:15:29 (run 15).

## Results

```
python3 scripts/reference/base-scores.py --write docs/development/reference-runs/2026-12-18/reference-20261218{a,b,c,d}.json

Intel(R) Core(TM) i9-10900K CPU @ 3.70GHz, Elpida 0.0.1.1265, 40 runs
Benchmark                           single-thread  spread     multi-thread  spread
C++ Compilation                          2.604316   0.81%        32.688798   0.56%
Json Parsing                     101611666.860476   1.87%                -        
Tiled 3D Ray Tracing               3265583.579191   0.97%  38329142.626098   0.79%
Regex (Boost)                    122825916.730260   2.46%                -        
Tiled Svg Rasterization            1333025.361423   8.73%  14617938.286089   0.56%
XML Parsing                      189511507.986629   5.86%                -        
Parallel zlib compression         17930069.104182  13.03% 248520035.258831   4.78%
Zlib decompression                73310955.752025   1.39%                -        
SHA-256                           93399082.940414   1.00%                -        
AES-256-GCM                       52485568.518202   4.43%                -        
ECDSA P-256 signing                    320.901454   0.73%                -        
PNG decoding                      70937724.617640   0.38%                -        
JPEG decoding                     23796432.860231   0.71%                -        
Photo filters                     38477308.995925   2.84%                -        
Spectrogram                       16022291.521612   1.36%                -        
Physics simulation                     158.139473   2.17%                -        
Route finding                         2946.507682   2.44%                -        
FLAC decoding                    114394028.540978   6.17%                -        
SQLite                               14070.238750   4.14%                -        
JavaScript                          355241.801328   0.95%                -        
Chess search                            82.698511   0.67%                -        
largest spread (max-min)/median: 13.03%
```

Results below 0.985 of the median (run number 1-40, [lows.py](lows.py)):

| Result | Low runs |
|---|---|
| Parallel zlib compression (single-thread) | 14 runs, lowest 25 (0.897) |
| Parallel zlib compression (multi-thread) | 8 (0.980), 40 (0.983) |
| AES-256-GCM | 1, 2 (0.956), 7, 11, 16, 30, 33, 40 |
| XML Parsing | 8, 18, 22 (0.958), 35, 38 |
| Tiled Svg Rasterization (single-thread) | 1 (0.932), 28 (0.933), 34, 39 (0.915) |
| FLAC decoding | 7 (0.966), 15 (0.939) |
| Regex (Boost) | 4, 14, 16, 40 (lowest 0.980) |
| Photo filters | 12 (0.978), 32 (0.982) |
| SQLite | 40 (0.963) |
| Route finding | 10 (0.981) |

Chess search has no low run (spread 0.67%).

- **FLAC decoding run 15** (0.939) is the run of the kernel's perf message; FLAC's low run of 2026-12-15 (0.938) was
  not at its perf message.
- **Tiled Svg Rasterization single-thread** had three runs 7-9% low; the 2026-12-15 session had none (spread 0.97%,
  now 8.73%). Its multi-thread result and its median (0.9999 of the old base score) are unaffected.

Investigated in [spread-2026-12-19](../../spread-sweep-results/spread-2026-12-19/README.md): Tiled SVG's low runs are
decided by the main stack's position (a band of 5 of 256 positions), FLAC's by mimalloc's per-run page offsets (its
cache offset), SQLite's 0.963 a disturbance (preemption).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
