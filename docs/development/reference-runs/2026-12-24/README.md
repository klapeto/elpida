# Reference run 2026-12-24

This session follows the changes of f220a798:

- OpenSSL is now built at `-O3`, not `-O0`.
- ChaCha20-Poly1305 replaced AES-256-GCM in the full run.
- Single-thread benchmarks now run for 3 s, not 5 s.

See [scoring.md](../../scoring.md) for the background. Three of the base scores were provisional: ChaCha20-Poly1305, ECDSA and SHA-256. All 26 base scores in `apps/Application/BenchmarkBaseScores.hpp` are now the medians of these 40 runs.

Procedure: [../../reference-run.md](../../reference-run.md).

Build: the CI package of f220a798, from pipeline 3244744371 (all jobs passed):

| Item | Value |
|---|---|
| Job | 19297071099, `Package Cli (x86_64-linux-gnu)` |
| File | `Elpida-0.0.0.1267-x86_64-linux-gnu-Cli.tar.xz` |
| Version reported by the CLI | Elpida 0.0.1.1267 |

The package's SHA256 was checked against the job's artifact.

## Setup

The 10900K was booted at 20:44:55. Checks before the session:

- Microcode 0x100, kernel 7.0.0-43-generic, `drm_kms_helper.poll=0`.
- Held packages: intel-microcode, linux-headers-generic, linux-image-7.0.0-43-generic, linux-image-generic.
- `gdm` inactive, load 0.00.

Settings for the session, applied at 21:48:33:

- Turbo off and the `performance` governor on every CPU.
- Stopped `cron`, `anacron.timer`, `anacron.service`, `man-db.timer` (due 00:40) and `systemd-tmpfiles-clean.timer`.
- Stopped the user timer `launchpadlib-cache-clean.timer` (due 21:53).

The remaining timers (e2scrub_all, fstrim, update-notifier-motd) were not due until 27 December or later.

All settings were restored at 00:34: turbo on, `powersave`, the timers and `cron` started again.

## Session (21:48:33 to 00:33:25)

[run.sh](run.sh) makes four CLI invocations of 10 runs each (`--iterations=10 --format=json --quiet`). It was started over ssh with `setsid nohup`.

- Each block of 10 runs took 41 minutes 13 s, so one full run took about 4.1 minutes. Before the 3 s change it took 4.8 minutes.
- Every invocation exited with code 0; see [session.log](data.tar.xz). The per-invocation logs `a.log` to `d.log` are empty.

One login happened during the session: the waiter's check for `session.end` at 00:18:38, during the fourth block. It was a sub-second ssh connection.

The journal for the session window shows only that login and one kernel message at 22:34:40: "perf: interrupt took too long". The 2026-12-21 session logged the same message.

## Results

[base-scores.txt](base-scores.txt) has the median and spread of the 40 runs, computed by `scripts/reference/base-scores.py` and written into the header with `--write`.

The spreads match earlier sessions, except for ECDSA:

- **Parallel zlib** single-thread: 12.1%. Accepted L2 lottery; see [known-issues.md](../../known-issues.md).
- **XML**: 8.5%. Accepted layout cause, already 4.9% to 8% in earlier sessions.
- **Parallel zlib** multi-thread: 5.9%.
- **ECDSA**: 4.35%. This comes from a single run, number 18, at 0.957 of the median. The other 39 runs fall within 0.5%, so the median is unaffected. The kernel message did not fall near that run, and nothing else explains it.
- **Every other benchmark**: within 2.7%.

Ratio of each new base score to the one committed in f220a798. ST is single-thread and MT is multi-thread; a dash means the benchmark has no multi-thread score.

| Benchmark | Ratio ST | Ratio MT |
|---|---|---|
| C++ Compilation | 0.9994 | 0.9987 |
| Json Parsing | 0.9982 | - |
| Tiled 3D Ray Tracing | 1.0001 | 1.0000 |
| Regex (Boost) | 1.0007 | - |
| Tiled Svg Rasterization | 1.0004 | 0.9998 |
| XML Parsing | 0.9952 | - |
| Parallel zlib compression | 1.0033 | 0.9987 |
| Spectrogram | 0.9992 | 0.9998 |
| Zlib decompression | 1.0000 | - |
| **SHA-256** (provisional before) | 1.0045 | - |
| **ChaCha20-Poly1305** (provisional before) | 0.9974 | - |
| **ECDSA P-256 signing** (provisional before) | 1.0252 | - |
| PNG decoding | 0.9997 | - |
| JPEG decoding | 0.9990 | - |
| Photo filters | 0.9998 | - |
| Physics simulation | 0.9966 | - |
| Route finding | 1.0025 | - |
| FLAC decoding | 1.0001 | - |
| SQLite | 0.9992 | - |
| JavaScript | 1.0010 | - |
| Chess search | 1.0000 | - |

- **Unchanged benchmarks**: 23 of the scores belong to benchmarks whose code did not change. All of them are within 0.5% of their old base scores. The 3 s duration did not move them.
- **Provisional scores**: these came from the overlap tool, which ran each benchmark for 5 s, pinned to one core ([crypto-o3-2026-12-23](../../spread-sweep-results/crypto-o3-2026-12-23/README.md)).
  - SHA-256 and ChaCha20-Poly1305 changed by less than 0.5%.
  - ECDSA is 2.5% higher. Its provisional score came from a different tool, so this is a measurement difference, not a change in the code.
- **Geometric mean** of the 26 ratios: 1.0007. On this machine, scores move by less than 0.1%.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
