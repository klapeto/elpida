# Tiled SVG: 8x8 tiles instead of 16x16 (2026-12-25)

**Superseded the same day.** The tile count's limit was solved instead by one canvas per group of 64 threads, and the
owner chose to go back to 16x16 tiles. The 8x8 base scores below were not kept. See
[svg-groups-2026-12-25](../svg-groups-2026-12-25/README.md). This record stays as the measurement of 8x8 against 16x16.

**Why.** The review of MR !62 found that the full run's tiled SVG image had only 256 tiles: a 256x256 image cut into
16x16 tiles. On a machine with more than 256 threads, the extra threads find every tile busy and spin on the shared
counter, so the multi-thread score cannot grow past 256 threads. Tiled ray tracing has 4096 tiles.

**Options.** The owner considered two ways to get more tiles:
- **A larger image** (scale 0.5: 512x512, 16x16 tiles). This makes the backdrop 8 MB instead of 2 MB, which goes
  against the [CPU-only rule](../../web-benchmark-inputs.md#keeping-the-footprint-in-cache).
- **Smaller tiles in the same image.**

The owner chose 8x8 tiles. That gives 1024 tiles, keeps the same 256x256 image and the same 2 MB backdrop, and takes
about 35 µs per tile on one 10900K core.

**Change.** `TiledSvgImage::TileSize` went from 16 to 8. The grid stays a square power of two (32x32), so the
interleaved tile order still applies.

The function-by-function comparison against build 1267 shows that only the `TiledSvgImage` constructor changed
([review-fixes-2026-12-25](../review-fixes-2026-12-25/README.md)). The rasterizer and the per-tile code are identical
instruction for instruction. Only the size of the tiles they get differs.

## Session (10900K, reference settings)

**Builds:**
- **16x16 (old):** the CI package of build 1267 (f220a798).
- **8x8 (new):** the working tree of 2026-12-25 with every review fix (Elpida 0.0.1.1000). It was built with
  `scripts/docker/ci-build.sh x86_64-linux-gnu` from a fresh OpenSSL. Apart from the functions listed in the review
  record, its benchmark executables are identical to build 1267's.

**Setup.** Reference settings (`reference-run.md`): turbo off, `performance` governor on every CPU. Stopped during the
session: `cron`, `anacron` and its timer, `man-db.timer`, `systemd-tmpfiles-clean.timer` and the user timer
`launchpadlib-cache-clean.timer`. The box had been up 1:54 with load 0.15. Everything was restored at 18:07 (turbo on,
`powersave`, timers started). No logins during the session.

**Script.** [run.sh](run.sh) ran 16:36:33 to 18:06:05 ([session.log](data.tar.xz)):

1. **A/B, 6 rounds**, with the builds' order alternated per round. Each round ran tiled SVG with the full run's
   configuration (shape count 1, scale 0.25, 32 sub samples) twice per build:
   - single-thread: 3 s, unpinned;
   - multi-thread: 20 threads pinned, `ChunkInput`, 30 s.
2. **20 full runs** of the new build: two `elpida-cli --iterations=10` invocations, both exit 0.

**A quirk in run.sh's output.** Its `grep -o '[0-9.e+]*'` also matched the "e" of "result". So in
[ab.csv](data.tar.xz) every row ends in "e", and its value is on the line after. [analyze.py](analyze.py) reads that
layout; nothing was lost.

**Kernel journal.** One message during the session: "perf: interrupt took too long" at 17:13:01. The 2026-12-21 and
2026-12-24 sessions logged the same message.

## A/B: 8x8 against 16x16 tiles

From [ab-summary.txt](ab-summary.txt):

| | 16x16 (median of 6) | 8x8 (median of 6) | 8x8 / 16x16 | Per round |
|---|---|---|---|---|
| Single-thread (pixels/s) | 1,331,977 (spread 9.3%) | 1,353,206 (0.75%) | **1.016** | 1.010-1.017 |
| Multi-thread, 20 threads | 14,612,606 (0.43%) | 14,832,624 (0.21%) | **1.015** | 1.014-1.019 |

The 16x16 single-thread spread of 9.3% comes from one low run in round 3. That round's ratio was 1.116.

- **Speed:** 8x8 tiles are 1.5% faster in both modes, in every round.
- **Overhead:** more tiles add per-tile work (clipping the shape to each tile, one counter update per tile), but that
  cost is smaller than the gain. Smaller tiles appear to suit the rasterizer's working set slightly better, though
  this was not profiled.
- **Scaling:** multi-thread over single-thread is 10.96x with 8x8 tiles and 10.97x with 16x16, so the tiles don't
  change how the benchmark scales on 20 threads.

## Base scores

[base-scores.txt](base-scores.txt) (`scripts/reference/base-scores.py`) holds the medians of the 20 full runs.

**Tiled SVG's new base scores:**

| Tiled SVG | Before (2026-12-24, 16x16) | Now (8x8, 20 runs) | Ratio |
|---|---|---|---|
| Single-thread | 1333545.819402 | **1352645.686027** (spread 9.9%: one run at 0.902, the other 19 within 0.3%) | 1.0143 |
| Multi-thread | 14614961.067548 | **14838178.926184** (spread 0.25%) | 1.0153 |

**The other 24 base scores stay as they were on [2026-12-24](../../reference-runs/2026-12-24/README.md).** Their code
is identical. This session reproduces them with a geometric mean of 1.0009, and 22 of the 24 come within 0.5%. The
two exceptions:

- **Regex:** 1.018, with a spread of 4.6%.
- **Zlib decompression:** 0.985, with a spread of 0.7%.

Their code is instruction-identical to build 1267's. These are the address-layout effects of a relinked executable,
described as accepted in [known-issues.md](../../known-issues.md). The 2026-12-24 values, from a CI package, stay.

**The low tiled SVG run.** One full run's tiled SVG single-thread came in at 0.902, and a 16x16 run in the A/B was low
too. This matches the SVG low runs recorded before ([2026-12-06-spread](../../reference-runs/2026-12-06-spread/README.md)). The median is
unaffected.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
