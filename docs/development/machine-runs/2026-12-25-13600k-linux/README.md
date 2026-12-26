# i5-13600K on Linux, default settings (2026-12-25)

A hybrid CPU (6 P-cores with HT, 8 E-cores) running the final set at its default settings. The run uses the same
package as the reference session and the [10900K run](../2026-12-25-10900k-linux-turbo-on/README.md) of the same
afternoon.

## Setup

| | |
|---|---|
| CPU | Intel Core i5-13600K, turbo on, `intel_pstate` active with HWP, `powersave`, `balance_performance` (the defaults) |
| OS | The owner's desktop (Ubuntu, kernel 7.0.0-42-generic). The desktop session was open but kept idle; load 0.57 at the start. |
| Build | CI package of f220a798 (job 19297071099, Elpida 0.0.1.1267) |
| Command | [run.sh](run.sh): 60 s idle, then `elpida-cli --iterations=3 --format=json --quiet`, 14:44:51 to 14:57:13 |

Files: [13600k.json](data.tar.xz), `session.start`, `session.end` and `run.log`.

## Scores (median of 3)

| | As run (package) | With the committed base scores (`scripts/reference/rescore.py`) | Spread (max−min) |
|---|---|---|---|
| Single-thread | 1853.0 | **1851.1** | 0.09% |
| Multi-thread | 1761.3 | **1762.4** | 0.16% |
| Total | 1806.9 | **1806.6** | 0.10% |

Against the 10900K at defaults (1373 / 1194 / 1279), the 13600K is 1.35× single-thread, 1.48× multi-thread and
1.41× total.

**Every benchmark is steady.** Each single-thread benchmark spreads 1.2% or less, apart from XML at 2.2%. Each
multi-thread benchmark spreads 1.2% or less.

**Multi-thread scaling** is uneven, as expected on a hybrid CPU. Median ratio of each multi-thread benchmark to its
base score:

| Benchmark | Ratio |
|---|---|
| SVG | 1.967 |
| Ray tracing | 1.950 |
| Spectrogram | 1.732 |
| Compilation | 1.725 |
| Parallel zlib | 1.475 |

**Against the single run of 2026-12-24.** The full-run check in
[duration-2026-12-24](../../spread-sweep-results/duration-2026-12-24/README.md) gave 1840.5 / 1692.5 / 1765.0. That
run used the same code, but the desktop was in use (load about 2), right after the desktop had crashed and restarted.
Its multi-thread benchmarks were 1.6-2.9% lower and compilation multi-thread 12% lower. Compilation multi-thread runs
first in the full run, so it shares the CPU with whatever else is running. Single-thread was within 1.5%, apart from
compilation (3.0%) and chess (3.7%). These three runs are consistent with each other within 0.2%, so they are the
13600K's figures, and the 2026-12-24 run measured the busy desktop.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
