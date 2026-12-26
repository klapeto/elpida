# i9-10900K on Linux, turbo on (2026-12-08)

The reference machine at its default settings under the new full run (multi-thread compilation 60 s and tiled ray
tracing 30 s first, [multi-thread-redesign.md](../../multi-thread-redesign.md)), and the Linux side of the
Windows / Linux comparison with [the clean Windows run](../2026-12-08-10900k-windows/README.md).

## Setup

| | |
|---|---|
| CPU | Intel Core i9-10900K (10 cores / 20 threads), turbo on (`no_turbo` 0), `intel_pstate` active, `powersave` (the defaults after a reboot from Windows) |
| OS | Ubuntu 26.04.1, kernel 7.0.0-43-generic, no desktop (gdm inactive) |
| Build | CI build 1256 (job 18726455839, SHA256 checked), the same as the Windows run |
| Command | `elpida-cli --iterations=10 --format=json --quiet --output=$HOME/t10900k-turbo-on.json`, 19:01:07 to 19:31:27 UTC, 8 minutes after boot |
| During the run | a wait loop logged in by ssh once a minute to check for the result file (`test -s`); cron's anacron check at :30; nothing else in the journal |

Files: [t10900k-turbo-on.json](data.tar.xz), [spread.txt](spread.txt) (the output of
[scripts/reference/full-run-spread.py](../../../../scripts/reference/full-run-spread.py)).

## Scores (median of 10)

| | Score | Spread (max−min) | CV |
|---|---|---|---|
| Single-thread | 1374 | 0.51% | 0.15% |
| Multi-thread | 1229 | 2.95% | 0.77% |
| Total | 1299 | 1.49% | 0.40% |

- Close to the old full run's turbo-on figures (about 1380, 1250, 1310 on 2026-12-05).
- Ray tracing multi-thread iteration 1 is 1.038 of the median (the turbo budget is full at the start), as on Windows.
- XML Parsing spreads 6.8% (two runs at 0.949), SVG 3.4% (one at 0.966); the rest of single-thread under 2.6%.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
