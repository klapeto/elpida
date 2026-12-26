# Tiled SVG: one canvas per group of threads (2026-12-25)

**Why.** Tiled SVG's shared image has a fixed number of tiles, each handed out from one shared counter. On a machine
with many threads this limits the benchmark in two ways:

- **Collisions:** when the threads come close to the tile count, they find the next tile still busy and spin.
- **Counter traffic:** every tile is one update of the shared counter's cache line. An 8x8 tile takes 0.047 ms on one
  10900K core (turbo off), so 256 threads would update the counter about 5 million times a second, near what one cache
  line can take across sockets.

See [svg-tiles-2026-12-25](../svg-tiles-2026-12-25/README.md) for the tile size.

**Prototype.** The image keeps what all threads share and only read: the fragments (the tiles) and the order of the
tiles.

- **Canvases:** what threads write moved into a new class, `TiledSvgCanvas`: the backdrop (pixels), the tile busy
  flags and the counter.
- **Groups:** `TiledSvgImageData::Split`, which knows the thread count, makes one canvas per group of at most "threads
  per image" threads and spreads the threads evenly over the groups.
- **Per-thread work is unchanged:** every thread rasterizes the same tiles of the same image, so the work per tile is
  the same on every machine.
- **No change on small machines:** a machine with no more threads than "threads per image" has one canvas, as before.
- **Two new configurations** of the benchmark, so the test can vary them:
  - "Tile size", default 8 in the prototype, 16 in the final code;
  - "Threads per image", default 64.

  The prototype's full run set them to 8 and 64; the final code's full run sets 16 and 64.
- **Hot loop:** `TiledSvgCanvas::RasterizeNextTile`. It compiles to the same instructions as the old
  `TiledSvgImage::RasterizeNextTile`, 198 against 200, with the tile order inlined in both. Only the registers and the
  field offsets differ.

## Test (10900K, reference settings)

**Builds:**
- **Old:** build 1267, the CI package of f220a798, with one image and 16x16 tiles.
- **New:** the prototype, built with `scripts/docker/ci-build.sh` on the working tree with the review fixes.

**Settings:** turbo off, `performance` governor. `cron`, `anacron` and its timer, `man-db.timer`,
`systemd-tmpfiles-clean.timer` and the user timer `launchpadlib-cache-clean.timer` were stopped, and everything was
restored at 18:57.

**Load at the start.** The load was 2.7, left over from a 1-second dry run of the script a minute before. The script
waits 30 s before its first run.

**Script.** [run.sh](run.sh) ran 4 rounds, 18:34:39 to 18:52:48. Each round, in a rotated order, ran build 1267 and
the prototype at seven combinations of tile size and threads per image:

| Tile size | Threads per image | Canvases at 20 threads |
|---|---|---|
| 8 | 64, 4, 1 | 1, 5, 20 |
| 16 | 64, 4 | 1, 5 |
| 64 | 64, 4 | 1, 5 |

Every variant ran single-thread (3 s, unpinned) and multi-thread (20 threads pinned, 30 s) on the full run's image.

**Tile size 64** gives 16 tiles for 20 threads. It is there to create the collisions this machine cannot otherwise
show.

**Journal.** One kernel message during the run: "hrtimer: interrupt took 1460 ns" at 18:42:21.

**Results.** [results.csv](data.tar.xz); table by [analyze.py](analyze.py) in [summary.txt](summary.txt). Medians of 4,
relative to build 1267:

| Variant | Single-thread | Multi-thread (20 threads) |
|---|---|---|
| Build 1267: one image, 16x16 | 1 | 1 |
| 16x16, one canvas (64 per image) | 1.0014 | 1.0044 |
| 16x16, 5 canvases (4 per image) | 1.0017 | 1.0062 |
| 8x8, one canvas (64 per image) | 1.0131 | 1.0181 |
| 8x8, 5 canvases (4 per image) | 1.0155 | 1.0194 |
| 8x8, 20 canvases (1 per image) | 1.0150 | 1.0145 |
| 64x64, one canvas: 16 tiles for 20 threads | 0.8989 | **0.6852** |
| 64x64, 5 canvases | 0.9000 | **0.8934** |

**Findings:**

- **One canvas measures what one image did.**
  - With 16x16 tiles, single-thread is within 0.2% of build 1267, the same within the spread.
  - Multi-thread is 0.4% higher in every round (1.002-1.006). That is a small effect of the restructured code; it was
    not profiled.
- **Extra canvases cost nothing measurable.**
  - With 5 canvases instead of one, both modes are within 0.2% at either tile size.
  - Even a canvas per thread (20 of them, 40 MB of backdrops) is within 0.4%.
- **Groups remove the collision loss.**
  - With 16 tiles for 20 threads, one canvas loses 24% against its own single-thread ratio: 0.685 against 0.899.
  - With 5 canvases, each a group of 4 threads with 16 tiles, multi-thread comes back to 0.893, the same ratio as
    single-thread (0.900). The threads no longer wait for tiles.
- **Tile size and groups do separate jobs.**
  - The tile size changes the work: 8x8 tiles were about 1.5% faster than 16x16 in both modes.
  - Groups change only how many threads share a canvas.
  - With groups, the tile count no longer has to exceed the thread count, so 16x16 tiles would do on any machine.

**Not tested.** Counter traffic needs far more than 20 threads, so this machine cannot show it. With groups of 64, the
counter traffic per canvas is bounded on any machine: 64 threads at most per counter, about 1.4 million updates a
second with 8x8 tiles. That is an estimate from the tile time, not a measurement.

## Final: 16x16 tiles, groups of 64, base scores

**Decision.** The owner kept groups and went back to 16x16 tiles ("Back to 16x16"). With groups, the tile count no
longer limits the thread count, so the 8x8 tiles had no job left but their 1.5% speed-up, which would have changed the
work the benchmark measures.

**Build.** The final working tree: canvas groups, "Tile size" and the full run's tile size 16, "Threads per image" 64,
built with `scripts/docker/ci-build.sh x86_64-linux-gnu` (Elpida 0.0.1.1000). `elpida-affinity-test` confirmed the full
run's instance runs before the session.

**Session.** Reference settings as above (turbo off, `performance`, the same timers stopped), set at 19:08 and
restored at 20:33. [run-full.sh](run-full.sh) ran two `elpida-cli --iterations=10` invocations from 19:09:18
([full.start](data.tar.xz)) to 20:32:13 ([full.end](data.tar.xz)); both exited 0 ([full.log](data.tar.xz)). Their output
was empty and was not kept. No logins during the session, and no kernel messages.

**Results.** [full-20261225a.json](data.tar.xz) and [full-20261225b.json](data.tar.xz); medians of the
20 runs by `scripts/reference/base-scores.py` in [base-scores-full.txt](base-scores-full.txt).

**Tiled SVG's new base scores:**

| Tiled SVG | Before (2026-12-24, build 1267) | Now (groups, 16x16, 20 runs) | Ratio |
|---|---|---|---|
| Single-thread | 1333545.819402 | **1333741.850305** (spread 0.59%) | 1.0001 |
| Multi-thread | 14614961.067548 | **14665094.057177** (spread 0.39%) | 1.0034 |

Both agree with the A/B above: single-thread unchanged, multi-thread 0.4% higher with one canvas.

These come from a local build. The CI package of the commit (build 1271) measures the same, within 0.1%: see
[svg-ci-check-2026-12-25](../svg-ci-check-2026-12-25/README.md).

**The other 24 base scores stay as they were on [2026-12-24](../../reference-runs/2026-12-24/README.md).** Their code
is identical to build 1267's. This session reproduces them with a geometric mean of 1.0020; 16 of the 24 come within
0.5%. The rest:

| Benchmark | Ratio | Spread this session |
|---|---|---|
| JPEG decoding | 1.021 | 7.9% |
| Regex | 1.020 | 1.9% |
| Parallel zlib, multi-thread | 1.008 | 4.3% |
| XML parsing | 1.007 | 6.6% |
| Parallel zlib, single-thread | 1.006 | 12.6% |
| Json parsing | 0.993 | 1.5% |
| Zlib decompression | 0.985 | 0.5% |

- **Regex and zlib decompression** moved the same way in the 8x8 session ([svg-tiles-2026-12-25](../svg-tiles-2026-12-25/README.md)):
  the address-layout effects of a relinked executable, accepted in [known-issues.md](../../known-issues.md).
- **The others** have a spread of 1.5% to 12.6% this session, wider than their difference.

The 2026-12-24 values, from a CI package, stay.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
