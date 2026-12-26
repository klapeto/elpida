# i9-10900K on Linux, turbo on (2026-12-25)

The reference machine at its default settings, running the final set. The set has five multi-thread benchmarks and
21 single-thread benchmarks at 3 s each. The scores use the base scores of
[reference-runs/2026-12-24](../../reference-runs/2026-12-24/README.md). This record updates the default-settings
figures of [2026-12-08](../2026-12-08-10900k-linux-turbo-on/README.md), when the multi-thread block had only
compilation and ray tracing.

## Setup

| | |
|---|---|
| CPU | Intel Core i9-10900K (10 cores / 20 threads), turbo on (`no_turbo` 0), `intel_pstate` active, `powersave`. These are its defaults; the box was powered on at 14:42. |
| OS | Ubuntu 26.04.1, kernel 7.0.0-43-generic, no desktop (gdm inactive) |
| Build | CI package of f220a798 (pipeline 3244744371, job 19297071099, Elpida 0.0.1.1267), the same as the reference session |
| Command | [run.sh](run.sh): 120 s idle, then `elpida-cli --iterations=10 --format=json --quiet`, 14:45:28 to 15:26:33 |
| During the run | Stopped, because they were due in the window: `cron`, `anacron.timer` (14:45), `systemd-tmpfiles-clean.timer` (14:56) and the user timer `launchpadlib-cache-clean.timer` (14:48). All were started again at 15:27. No logins: one check after 43 minutes, then every 5 minutes. |

The first attempt to start the run failed before anything ran: sudo got no password over the backgrounded ssh. The
second attempt started the only instance (checked with `ps`).

Files:

- [t10900k-turbo-on.json](data.tar.xz): the results.
- [spread.txt](spread.txt): the output of `scripts/reference/full-run-spread.py`.
- `session.start`, `session.end` and `run.log`: the session's own logs.

## Scores (median of 10)

The base scores built into the package are the committed ones except the three provisional crypto scores.
`scripts/reference/rescore.py` recomputes every run with the committed base scores (8f7d3ed2):

| | As run (package) | With the committed base scores | Spread (max−min) | 2026-12-08 |
|---|---|---|---|---|
| Single-thread | 1374.2 | **1372.8** | 0.59% | 1374 |
| Multi-thread | 1192.9 | **1193.6** | 3.07% | 1229 |
| Total | 1279.2 | **1278.9** | 1.49% | 1299 |

- **Single-thread** is unchanged from 2026-12-08: the clock ratio of 5.1 to 3.7 GHz.
- **Multi-thread is 3% lower than on 2026-12-08** because the set changed. All-core turbo gains less on the three
  benchmarks added since. Median ratio of each multi-thread benchmark to its base score (turbo off):

  | Benchmark | Ratio |
  |---|---|
  | Compilation | 1.250 |
  | Parallel zlib | 1.216 |
  | Ray tracing | 1.185 |
  | Spectrogram | 1.161 |
  | SVG | 1.158 |

  The two benchmarks that were in the 2026-12-08 set, compilation and ray tracing, score 0.995 and 0.987 of their
  2026-12-08 results.
- **The first run's multi-thread is 1.025 of the median.** The turbo power budget is still full after the idle
  start, as on 2026-12-08: ray tracing 1.057, SVG 1.023, parallel zlib 1.021, compilation 1.017. Runs 2 to 10 are
  within 1.5% of each other.
- **Single-thread spreads** match the reference session:
  - parallel zlib 10.1%, the accepted L2 lottery;
  - XML 5.2%, the accepted layout cause;
  - everything else 2.7% or less.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
