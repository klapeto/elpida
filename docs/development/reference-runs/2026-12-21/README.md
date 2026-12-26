# Reference run 2026-12-21

Spectrogram became multi-thread on 2026-12-21 (the parallel spectrogram of
[candidates-2026-12-19](../../spread-sweep-results/candidates-2026-12-19/README.md#decision-2026-12-21)): its task now
analyses the recording in chunks of 16 frames taken from a shared counter, and it is fifth in the multi-thread block.
Its two base scores in `apps/Application/BenchmarkBaseScores.hpp` are the medians of these 20 runs:

| Spectrogram | Before | 2026-12-21 | Ratio |
|---|---|---|---|
| Single-thread | 16022291.521612 (2026-12-18, the unchunked task) | 15971994.124727 (spread 1.47%) | 0.9969 |
| Multi-thread | 191600000 (provisional, the 2026-12-19 candidate run) | 191788353.661217 (spread 0.23%) | 1.0010 |

The other 24 base scores are left from [2026-12-18](../2026-12-18/README.md) (40 runs of a CI package): their code did
not change, and this session reproduces them (below).

Procedure: [../../reference-run.md](../../reference-run.md), except the build and the number of runs: a local build of
the uncommitted working tree in the CI image (`scripts/docker/ci-build.sh x86_64-linux-gnu`, the CI toolchain; Elpida
0.0.1.1000), and 20 runs (the minimum), not 40. The next reference session from a CI package replaces all 26.

## Setup

The 10900K was booted at 14:10 (it had been off; unreachable earlier that day). Checked: microcode 0x100, kernel
7.0.0-43-generic, `drm_kms_helper.poll=0`, the held packages, `gdm` inactive, load 0.11 at the start. Turbo off and the
`performance` governor on every CPU set at 14:14. Stopped for the session (not waited for): `cron`, `anacron` and its
timer, `systemd-tmpfiles-clean.timer` (due 14:25), `fstrim.timer` (15:13), `man-db.timer` (20:41) and the user timer
`launchpadlib-cache-clean.timer` (14:18). All restored afterwards (turbo on, `powersave`, timers and `cron` started).

## Session (14:14:19-15:50:56)

[run.sh](run.sh): two CLI invocations of 10 runs each (`--iterations=10 --format=json --quiet`), started over ssh with
`setsid nohup`; no logins until the end. Each 10 runs took 48 minutes (4.8 minutes per run; 4.3 with the
four-benchmark multi-thread block: Spectrogram adds 30 s). The journal for the session shows only two kernel messages:
"hrtimer: interrupt took 1896 ns" (15:25:02) and "perf: interrupt took too long" (15:37:18).

## Results

[base-scores.txt](base-scores.txt) (`scripts/reference/base-scores.py`, median and spread of 20 runs). Ratio of each
median to the base score in the header (2026-12-18 for all but Spectrogram):

| | Ratio | | Ratio |
|---|---|---|---|
| C++ Compilation ST / MT | 0.9986 / 0.9970 | Zlib decompression | 0.9997 |
| Json Parsing | 0.9993 | SHA-256 | 1.0024 |
| Tiled 3D Ray Tracing ST / MT | 0.9988 / 1.0000 | AES-256-GCM | 1.0003 |
| Regex (Boost) | 0.9992 | ECDSA P-256 signing | 1.0008 |
| Tiled Svg Rasterization ST / MT | 1.0005 / 1.0000 | PNG decoding | 1.0000 |
| XML Parsing | 0.9944 | JPEG decoding | 0.9997 |
| Parallel zlib compression ST / MT | 1.0044 / 1.0066 | Photo filters | 0.9956 |
| **Spectrogram ST / MT** | **0.9969 / 1.0010** (against the old values) | Physics simulation | 0.9990 |
| | | Route finding | 1.0035 |
| | | FLAC decoding | 1.0003 |
| | | SQLite | 1.0000 |
| | | JavaScript | 0.9993 |
| | | Chess search | 0.9990 |

Geometric mean of the 24 others: 0.9999, every one within 0.7%. The spreads are those of earlier sessions (Parallel
zlib single-thread 11.7%, Photo filters 8.6%, AES 5.3%, XML 4.9%: the accepted causes in
[spread-2026-12-19](../../spread-sweep-results/spread-2026-12-19/README.md)). So this local build measures the same as
the 2026-12-18 CI package, and the two Spectrogram scores are on the same scale as the rest.

- **Spectrogram single-thread 0.997:** the chunked task is 0.3% slower than the whole-recording loop on the 10900K
  (0.991-1.001 in the candidate runs).
- **Spectrogram multi-thread:** 12.0x its single-thread, spread 0.23%, the lowest of the multi-thread block.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
