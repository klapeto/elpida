# Spread of the 2026-12-18 reference session (2026-12-19)

The reference session of [2026-12-18](../../reference-runs/2026-12-18/README.md) (CI build 1265, 40 full runs)
spread more than the one of 2026-12-15 in two results: **Tiled SVG Rasterization single-thread 8.73%** (0.97%; runs 1,
28 and 39 at 0.915-0.933) and **SQLite 4.14%** (1.12%; run 40 at 0.963). FLAC decoding stayed at 6.2% (runs 7 at
0.966 and 15 at 0.939). The other results spread as before or less. This looks for the causes.

**Setup** (all batches): the 10900K, booted at 14:48, turbo off and the `performance` governor, `perf_event_paranoid`
0, `cron`, `anacron`, `man-db` and `systemd-tmpfiles-clean` stopped for the tests (no timer or job due during them),
CI build 1265's benchmark executables (`~/ref20261218/bin`), the full run's configurations and 5 s micro tasks unless
noted. No logins while a batch ran. Restored after (turbo on, `powersave`, paranoid 4, the timers and `cron` started).

## The session's low runs

The low runs (below 0.985 of the median) are one or two results per full run, different benchmarks each time, except
run 40 with five (SQLite 0.963, parallel zlib single- and multi-thread, AES-256-GCM, Regex 0.980). Those five are not
consecutive in the run (positions 3, 4, 13, 16 and 19 of 25), and apart from SQLite they are results that are low in
many runs anyway (parallel zlib single-thread 14 of 40, AES 8 of 40) or just below the line. So no disturbance of
the whole machine; per-process effects.

## Address randomisation on and off, pinned and unpinned

[`scripts/parity/dips/aslr.sh`](../../../../scripts/parity/dips/aslr.sh), 40 rounds, each benchmark once with
address randomisation on and once off (`setarch -R`), `perf stat -I 250`; summaries with `aslr-summary.py`
(events per 1000 instructions; `min-interval` is the smallest 250 ms interval's instructions over the median
interval's, well below 1 means preempted).

- **Pinned to CPU 2** (`--affinity=2`, 14:49-15:18): [summary-aslr40.txt](summary-aslr40.txt), data `aslr40.tar.xz`.
- **Unpinned as the full run** (no affinity, `--concurrency-mode=0`, `taskset -c 0-19`; also context switches and
  CPU migrations, 15:19-15:48): [summary-unpinned40.txt](summary-unpinned40.txt), data `unpinned40.tar.xz`.

| | Session | Pinned, on | Pinned, off | Unpinned, on | Unpinned, off |
|---|---|---|---|---|---|
| Tiled SVG single-thread | 8.73% | 0.80% (lowest 0.994) | 0.22% | **9.09% (0.911)** | 0.37% |
| FLAC decoding | 6.17% | 0.72% (0.993) | 0.20% | **3.57% (0.965)** | 0.18% |
| SQLite | 4.14% | 2.33% (0.980) | 1.15% | 1.46% (0.988) | 1.09% |

- The Tiled SVG low run (0.911) has 4K aliasing at 8.0 per 1000 instructions (other runs 1.8-3.0), the FLAC one
  (0.965) 24.9 (0.6-6). Neither was preempted (`min-interval` 0.999), neither changed CPU. With randomisation off no
  run is low. **Layout, through 4K aliasing**, as AES-256-GCM and the original SVG benchmark
  ([run-to-run-spread.md](../../run-to-run-spread.md#svg-rasterization-the-low-runs-2026-12-06)). Pinned or not
  makes no difference beyond chance: 1 such run in 40.
- **SQLite has no layout low**: within 1-2% in every batch. The pinned batch's lowest run (0.980) lost 2% of one
  interval (`min-interval` 0.981): preempted. The session's 0.963 is most likely the same, something else briefly on
  its CPU; not found in the journal.

## Main-stack position

Method of [stack-offset-10900k-2026-12-14](../stack-offset-10900k-2026-12-14/README.md): randomisation off, the
main stack moved by an environment variable of 0-4080 characters in steps of 16 (every position the kernel gives).

- **Sweep** ([stack-sweep.sh](stack-sweep.sh), 2 s micro tasks, pinned to CPU 2, 15:48-16:07):
  [stack-results.csv](data.tar.xz), [stack-summary.txt](stack-summary.txt) (`stack-summary.py`, positions below
  0.99). Tiled SVG: 5 of 256 low, **one band, padding 2960-3072** (0.872-0.983). FLAC: 10 of 256 low (0.878-0.987),
  scattered.
- **Repeats** ([stack-repeat.sh](stack-repeat.sh), 5 s, 5 rounds, 16:08-16:19): [repeat-results.csv](data.tar.xz),
  [repeat-summary.txt](repeat-summary.txt) (`repeat-summary.py`, relative to the median of the control paddings).

| Padding | Tiled SVG, 5 rounds | | Padding | FLAC, 5 rounds |
|---|---|---|---|---|
| 2960 | 0.983-0.984 | | 0, 912, 928, 1568, 2528, 3072, 3424 | 0.998-1.000 every round |
| 2992 | 0.911 | | 48 | **0.965**, then 1.000 x4 |
| 3008 | 0.916-0.917 | | 2608 | **0.966**, then 1.000 x4 |
| 3024 | 0.932-0.934 | | controls 1000, 2000, 3000 | 0.999-1.000 |
| 3072 | 0.872 | | | |
| controls 1000, 2000 | 0.999-1.000 | | | |

## FLAC: where the buffers are

The stack sweep left FLAC unexplained: its low positions were normal when repeated, so something moves between runs
that `setarch -R` and a fixed environment do not fix. [flac-pointers.sh](flac-pointers.sh) records, on every
iteration, the addresses of FLAC's hot buffers with uprobes on the CI binary (it has symbols):
`drflac_open_memory`'s `pData` (the input) and `drflac_read_pcm_frames_s16`'s `pFlac` (dr_flac's state with its
decode buffers, `malloc`'d each iteration) and `pBufferOut` (the output), plus 4K aliasing with `perf stat`. 100 runs,
randomisation off, the same environment (`env -i`), pinned to CPU 2, 5 s, as root (16:29-16:42; the setup above, the
probes removed after). Data `flac-pointers.tar.xz`, summary [flac-pointers.txt](data.tar.xz)
(`flac-pointers.py`).

- **The addresses differ in every run, page offsets included.** Within a run all iterations get the same three
  addresses (the state block is freed and `malloc`'d again at the same place). Between runs the high part moves in
  MiB steps and the offset within the 4 KB page in 128-byte steps, independently per buffer.
- **The two low runs (0.9876, 0.9879) are the two runs with the state block at page offset 0xe80**, with 4K aliasing
  at 15.3 and 12.6 per 1000 instructions. No other run is below 0.998, and no other offset has aliasing above 4.5
  (normal 0.6). The input and output offsets of the two differ (e80/780 and 800/c80).

The source is mimalloc 3.6's cache offset (`MI_PAGE_CACHE_OFFSET`, `src/Mimalloc/arena/arena-page.c`,
`mi_page_block_cache_offset`; upstream's spreading of blocks over cache sets, its issue #1121): the first block of a
page starts at `index x 128` bytes, the index a Fibonacci hash of the page's address over up to 32 offsets. The page
addresses come from `_mi_os_get_aligned_hint`, whose start is randomised with mimalloc's own random numbers
(`getrandom`, not the kernel's address randomisation). So every run draws an offset for dr_flac's state block, 1 in
32 is the one that aliases, about 3% of runs, as seen. With the stack fixed, the block most likely aliases with the
hot locals on the stack, which would also explain the sweep: each stack position has its own bad offset and loss
(0.878-0.987); not checked (the stack pointer was not recorded). Same mimalloc and the same code on every target,
so the same lottery everywhere.

## Findings

- **Tiled SVG single-thread: decided by the main stack's position**, like AES-256-GCM's. Inside a band of 5 of the
  256 positions (about 2% of runs) the result is 2-13% low, the same in every round (within 0.2%); outside it
  1.000. The session had 3 such runs of 40, the batches 1 of 80 randomised runs. Its multi-thread result runs on
  worker threads, whose stacks the main stack's position does not move: 0.56%.
- **FLAC decoding: mimalloc's cache offset.** About one run in 25-30 is 1-12% low with high 4K aliasing, whatever
  the kernel's randomisation does: mimalloc puts the first block of each page at one of 32 offsets (128-byte steps)
  derived from the page's address, and starts its arenas at an address from the OS's random numbers, so dr_flac's
  state block lands at a different page offset in every run. One offset in 32 (0xe80 with this stack position)
  aliases: [FLAC: where the buffers are](#flac-where-the-buffers-are).
- **SQLite: a disturbance, not the benchmark.** Its only low runs (session 0.963, pinned 0.980) look like preemption.
- **Nothing in the harness**: no low run was preempted except SQLite's, none migrated, and every one is downwards only,
  so medians (base scores) are unaffected: the medians of the 2026-12-18 session are within 0.03% of 2026-12-15's for
  all three. As decided on 2026-12-14 for stack-position lotteries, accepted as they are.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
