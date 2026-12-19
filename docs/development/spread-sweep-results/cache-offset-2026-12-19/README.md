# mimalloc's cache offset and single-thread spread (2026-12-19)

Question: does mimalloc's per-page cache offset (`MI_PAGE_CACHE_OFFSET`, default 1: the first block of a page starts
at one of 32 offsets × 128 B chosen from the page address) explain the layout spreads left after the main-stack and
FLAC findings of [spread-2026-12-19](../spread-2026-12-19/README.md)?

## Setup

- 10900K, turbo off, `performance` governor, `perf_event_paranoid` 0; `cron.service`, `anacron.timer`, `man-db.timer`,
  `systemd-tmpfiles-clean.timer` stopped for the run (all restored afterwards).
- Two builds of the tree at 8cc28569 (with the staged 2026-12-18 base scores), both from the x86_64-linux-gnu CI image
  (`scripts/docker/ci-build.sh`), test-only, not in the repository:
  - **on**: as is;
  - **off**: `-DMI_PAGE_CACHE_OFFSET=0` (no source change; the macro is `#ifndef`-guarded in
    `src/Mimalloc/include/mimalloc/types.h`).
- [run.sh](run.sh) `DIR out 30`: 30 rounds; in each, every benchmark once per build, the order alternating per round.
  Each run: `env -i`, `setarch -R` (kernel layout and main stack fixed), `taskset -c 2`, `--affinity=2`,
  `--microtask-duration=5`, `perf stat` for instructions and `ld_blocks_partial.address_alias`.
  With the kernel's layout fixed, what still varies is mimalloc's own placement: its arena start (random from
  `getrandom`, not affected by `setarch -R`) and, with the offset on, the block offset within each page.
- Data: [data.tar.xz](data.tar.xz) (`out/results.csv`, `log`); [summary.py](summary.py) → [summary.txt](summary.txt).
  Started 17:04:51, ended 18:12.

## Results

Spread = (max − min) / median of each benchmark's 60 runs; alias in events per 1000 instructions.

| Benchmark | spread on | spread off | <0.99 on/off | lowest on/off | alias max on/off | off/on medians |
|---|---|---|---|---|---|---|
| FLAC decoding | 3.51% | **0.07%** | 1 / 0 | 0.965 / 1.000 | 29.45 / 3.43 | 0.9994 |
| Regex | 0.67% | **0.11%** | 0 / 0 | 0.996 / 1.000 | 10.08 / 2.48 | 1.0027 |
| AES-256-GCM | 0.04% | 0.02% | 0 / 0 | 1.000 / 1.000 | 0.43 / 0.43 | 1.0000 |
| Route finding | 1.04% | 0.78% | 0 / 0 | 0.994 / 0.994 | 15.77 / 10.69 | 1.0013 |
| SQLite | 1.08% | 1.02% | 0 / 0 | 0.991 / 0.991 | 5.94 / 4.49 | 0.9921 |
| Json Parsing | 1.08% | 1.22% | 0 / 0 | 0.995 / 0.992 | 2.44 / 2.21 | 0.9908 |
| Physics simulation | 1.83% | 1.79% | 2 / 3 | 0.987 / 0.986 | 6.50 / 6.31 | 1.0003 |
| Spectrogram | 2.51% | 1.98% | 1 / 1 | 0.975 / 0.981 | 27.79 / 27.61 | 0.9946 |
| XML Parsing | 3.84% | 6.97% | 8 / 11 | 0.969 / 0.940 | 5.54 / 5.47 | 1.0001 |
| Photo filters | 7.23% | 8.20% | 11 / 11 | 0.968 / 0.946 | 22.30 / 1.83 | 1.0108 |

## Findings

- **FLAC and Regex**: the cache offset is the whole remaining spread. With it off the runs are identical within 0.1%
  and the aliasing no longer varies (FLAC's 29/1000 low run is the 0xe80 state block of the FLAC record).
- **AES-256-GCM**: no spread in either build here (pinned, fixed layout); its 4.4% in the reference session is not
  from mimalloc's placement but the main stack's position: with `setarch -R` the stack sits at padding 0, outside the
  band 1712-2208 (31 of 256 positions) where OpenSSL's stack spills alias the GCM context
  ([stack-offset-10900k-2026-12-14](../stack-offset-10900k-2026-12-14/README.md)). The reference session's 8 of 40
  runs below 0.99 (lowest 0.956) match that band's odds (9 of 60 in the 2026-12-14 randomized runs).
- **Route finding, SQLite, Json, Physics, Spectrogram**: the same with the offset off. Their ~1-2% is something else:
  the Spectrogram low (one run per build, 0.98) is a one-off, the rest is spread across rounds.
- **XML Parsing and Photo filters**: not the cache offset; the spread is as large or larger with it off. XML's is the
  10900K's branch-predictor episodes ([run-to-run-spread.md](../../run-to-run-spread.md#xml-parsing-misprediction-episodes-2026-12-03)).
  Photo filters' aliasing stops varying with the offset off (max 1.83) and its results do not, so its spread is not
  4K aliasing; it is the physical placement of its pages in L2
  ([photo-filters-2026-12-19](../photo-filters-2026-12-19/README.md)).
- Medians move by at most ~1% between the builds (SQLite, Json −0.8/−0.9%, Photo filters +1.1%): the off build also
  changes mimalloc's code, so code placement differs slightly between the builds, and a fixed offset of 0 is just one
  of the 32 placements.
- Turning the offset off in Elpida would remove the FLAC and Regex lotteries but not the larger XML and Photo filters
  ones, and layout lotteries were accepted on 2026-12-14 ([run-to-run-spread.md](../../run-to-run-spread.md)).
  **Decision (2026-12-19): mimalloc stays as it is** (offset on, no change to the vendored code).
