# Reference run 2026-12-13

Base scores of the 20-benchmark set (20 single-thread and 4 multi-thread results) in
`apps/Application/BenchmarkBaseScores.hpp`: the medians of 40 runs from two sessions on the same build and setup.
Procedure: [../../reference-run.md](../../reference-run.md). Setup as in the setup record there (HP Z2 G5, i9-10900K,
BIOS S50 01.04.17, microcode 0x100, kernel 7.0.0-43-generic, packages held, `drm_kms_helper.poll=0`,
`multi-user.target`), turbo off, `performance` governor. Build: CI package `Package Cli (x86_64-linux-gnu)` of commit
b973fcc9 (pipeline 3190748513, build 1260).

## First session (01:09-02:34)

`reference-20261213.json` (01:10-01:52) and `reference-20261213b.json` (01:52-02:34), 10 runs each, about 4.2 minutes
per run; [run-session.sh](run-session.sh), [session.log](data.tar.xz). The journal shows the hourly `cron` (01:17,
02:17) and status logins over ssh at 02:31-02:34 (during the last run, a mistake: no logins until the end).

Five results spread above the expected 1% single-thread and 2% multi-thread: Spectrogram 11.65% (one run at 0.887),
parallel zlib single-thread 8.26% and multi-thread 6.04%, XML 5.64% (known), AES-256-GCM 4.79%; all others at most
2.13% (physics simulation). Investigated: [../../spread-sweep-results/dips-2026-12-13](../../spread-sweep-results/dips-2026-12-13/README.md).
The base scores were not written from this session; a second session followed.

A rerun started at 13:07 (after a reboot at 11:58) was aborted at 13:37 when the machine was shut down to move it to
another location; it left no results.

## Second session (19:41-21:07, after the move)

**Setup checked after the move** (19:39): board, BIOS, microcode, kernel, held packages, boot target, kernel command
line, disabled timers and services as in the setup record; memory 2933 MT/s. One difference from the record that is
older than the move: `snapd` runs. `snapd.service` and `snapd.socket` are disabled, but `snapd.seeded.service` is
enabled and starts them at boot; the journal shows `snapd` started on every boot since at least 2026-12-11, the first
session's included (6.3 s of CPU over 14 hours on that boot). Left as it was, so both sessions have the same setup.
Turbo off and the `performance` governor set again after the boot (19:41).

**`snapd` during the sessions** (checked afterwards): at the new location `snapd` reached the store and refreshed
itself, 2.76.3 to 2.78 (`snap changes`: change 12, 19:40-19:41; restarted at 19:41:22, done at 19:41:30), about 80 s
before the first benchmark (19:42:49, after the script's 60 s wait). Its next store check was due at 01:28 (`snap
refresh --time`: 4 per day), so none fell in the session; the new `snapd` process used 2 s of CPU in its first 100
minutes, most of it at its start, and the journal has no `snapd` entry between 19:41:30 and the firmware notifier at
21:00:36. In the first session `snapd` checked the store on 2026-12-12 at 12:38 and 19:43 (no updates), not during the
session; its snap user services (`prompting-client`, `snapd-desktop-integration`) started at 01:09:02 with the user
session of the start, during the 60 s wait. No low run of either session coincides with `snapd` activity: the only
activity during a run was the notifier in run 19 of the second session, and that run has no result below 0.985.
After the session the snap auto-refresh was held and `snapd` masked so it never starts (see the setup record); a
reboot at 21:29 confirmed no snap process runs.

`reference-20261213c.json` (19:42-20:25) and `reference-20261213d.json` (20:25-21:07); [run-rerun.sh](run-rerun.sh)
(run-session.sh with other file names), [rerun.log](data.tar.xz). The journal during the session:

- 19:50 `systemd-tmpfiles-clean`, 20:17 hourly `cron`, 20:30 `anacron` ("0 jobs run").
- **21:00:36-21:00:52 (run 19):** the user timer `snap.firmware-updater.firmware-notifier` fired. With `snapd` running
  it starts (the setup record assumed it fails), activates `fwupd`, `udisks2` and `upower`, then fails on the missing
  notification service and restarts 9 times. No result of run 19 is below 0.985 of its median.
- **21:06:57 (run 20):** an ssh login of under a second, the first check of the wait loop on the dev machine (started
  too early, a mistake). Run 20's Zlib decompression, the last benchmark of the run, is at 0.970.

Results below 0.985 of the session median: parallel zlib single-thread runs 2, 7, 8, 9 (0.946), 12, 13, 18, 20 and
multi-thread 5, 6, 10; AES-256-GCM 9, 11 (0.950), 15; XML 2, 8, 17 (0.968); Photo filters 9 (0.968) and 14 (0.970), with
nothing in the journal at their times; FLAC decoding 15; Regex 11; Tiled SVG single-thread 11; Zlib decompression 20.

### The two sessions

| Result | Spread, first | Spread, second | Median, second / first |
|---|---|---|---|
| Parallel zlib compression (single-thread) | 8.26% | 7.99% | 0.9904 |
| Parallel zlib compression (multi-thread) | 6.04% | 5.51% | 0.9913 |
| Photo filters | 0.96% | 4.04% | 0.9973 |
| Physics simulation | 2.13% | 1.84% | 1.0018 |
| SQLite | 1.07% | 0.93% | 1.0013 |
| Spectrogram | 11.65% | 0.53% | 0.9988 |
| JavaScript | 0.76% | 0.99% | 1.0010 |
| XML Parsing | 5.64% | 4.65% | 1.0010 |
| ECDSA P-256 signing | 0.83% | 0.80% | 0.9991 |
| JPEG decoding | 1.36% | 1.02% | 0.9992 |
| Regex (Boost) | 1.56% | 2.16% | 0.9993 |
| SHA-256 | 0.44% | 1.34% | 0.9993 |
| Tiled 3D Ray Tracing (single-thread) | 0.84% | 0.89% | 0.9994 |
| Json Parsing | 1.80% | 1.64% | 1.0005 |
| Tiled Svg Rasterization (multi-thread) | 0.55% | 1.41% | 0.9996 |
| Tiled Svg Rasterization (single-thread) | 1.92% | 2.03% | 1.0003 |
| Zlib decompression | 0.30% | 3.21% | 0.9998 |
| C++ Compilation (single-thread) | 0.75% | 0.82% | 0.9999 |
| FLAC decoding | 1.65% | 2.19% | 0.9999 |
| Route finding | 1.45% | 1.73% | 1.0001 |
| Tiled 3D Ray Tracing (multi-thread) | 0.67% | 0.83% | 0.9999 |
| AES-256-GCM | 4.79% | 5.00% | 1.0000 |
| PNG decoding | 0.18% | 0.33% | 1.0000 |
| C++ Compilation (multi-thread) | 0.77% | 0.82% | 1.0000 |

- **The medians agree:** 21 of the 24 within 0.2%, Photo filters 0.27%, parallel zlib 0.96% (single-thread) and 0.87%
  (multi-thread), the results with the most low runs.
- **Parallel zlib, AES-256-GCM and XML spread as much as in the first session**, after a reboot and a move: their low
  runs are decided by the address layout and physical pages (the investigation above), which another session does not
  remove.
- **Spectrogram's 0.887 run did not recur** (spread 0.53%): a one-off, as concluded in the investigation.
- **New single low runs:** Photo filters (two at 0.97, cause not found) and Zlib decompression (one, at the ssh login).

## Base scores (medians of the 40 runs)

Decided by the user: the medians of both sessions (same build, same setup, the medians agree), 40 runs instead of 20.

```
python3 scripts/reference/base-scores.py --write docs/development/reference-runs/2026-12-13/reference-20261213{,b,c,d}.json

Intel(R) Core(TM) i9-10900K CPU @ 3.70GHz, Elpida 0.0.1.1260, 40 runs
Benchmark                           single-thread  spread     multi-thread  spread
C++ Compilation                          2.602483   0.88%        32.681941   0.89%
Json Parsing                     101771410.250273   1.80%                -        
Tiled 3D Ray Tracing               3263049.324697   0.90%  38327959.644772   0.83%
Regex (Boost)                    122618105.187488   2.37%                -        
Tiled Svg Rasterization            1333328.998711   2.03%  14611073.837076   1.42%
XML Parsing                      188804532.877913   5.63%                -        
Parallel zlib compression         18102242.576112   8.28% 248878603.492975   6.85%
Zlib decompression                73326580.280572   3.21%                -        
SHA-256                           93379229.420480   1.37%                -        
AES-256-GCM                       52489512.958066   5.00%                -        
ECDSA P-256 signing                    320.531685   0.84%                -        
PNG decoding                      70940809.729235   0.33%                -        
JPEG decoding                     23786585.039948   1.36%                -        
Photo filters                     38463095.979740   4.09%                -        
Spectrogram                       16008713.101925  11.66%                -        
Physics simulation                     157.923318   2.13%                -        
Route finding                         2948.640744   1.73%                -        
FLAC decoding                    100731409.128143   2.22%                -        
SQLite                               14065.947211   1.07%                -        
JavaScript                          355081.645660   0.99%                -        
largest spread (max-min)/median: 11.66%
```

The PROVISIONAL comments (10900K turbo-on medians of 3 runs) were removed; the multi-thread entries of the
single-thread-only benchmarks are not used and were left as they were.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
