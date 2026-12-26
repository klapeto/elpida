# Tiled Svg Rasterization: one shared image, 2026-12-12

Why: a third shared-job multi-thread benchmark, to lower compilation's weight in the multi-thread score
([mt-design-old-vs-new-2026-12-11](../mt-design-old-vs-new-2026-12-11/README.md), estimate section). SVG was the
candidate that helped the Pi most in the estimate, which used the copy-per-thread results; this measures a real
shared version.

## The benchmark (not in the full run)

New, next to Svg Rasterization (unchanged): `src/Benchmarks/Image/TiledSvg*` (image-benchmarks index 6, appended, so
the other indices are unchanged). Built like Tiled 3D Ray Tracing:

- The existing document tasks (generation, XML parse, SVG parse, calculate) make one calculated document; config
  shape count 1, scale 0.25 (a 256x256 image; the full run's Svg Rasterization uses 0.06, 62x62), 32 sub samples.
- `TiledSvgSetupTask` (one thread) builds `TiledSvgImage`: the shared backdrop and its 16x16 tiles
  (`SvgDirectRasterizer::Fragment`, 256 tiles).
- `TiledSvgRasterizationTask` (`ChunkInput`) rasterizes one tile per iteration; all threads share the image. Tiles are
  handed out from a shared counter round after round, in the ray tracer's interleaved order (a 16x16 power-of-two
  grid), a busy flag per tile on its own cache line; rasterizing a tile clears it first, so every round gives the same
  image. Each thread has its own rasterizer and super sampler. Result: pixels per second (average tile = 256 pixels).
- One frame takes 36 ms on one 10900K core, 140 µs per tile. The backdrop is 2 MB (256x256 colours of 4 doubles),
  written 16 rows of 512 bytes per tile; per pixel the work is 32 sub samples over the shape's edges.

Built locally (llvm-mingw, clang 21.1.8) on top of df580c38 for x86_64 and aarch64 Linux (`build.sh` of the
mt-design record, `install-new-*`).

## Test

[run.sh](run.sh): tiled (index 6, `ChunkInput`) and copy-per-thread Svg Rasterization (index 2, the full run's
0.06 / 32, `CopyInput`), each on one thread (CPU 0, 10 s) and on all CPUs (pinned, 30 s); 3 rounds, the order of the
four runs rotated each round, 10 s pause after each. Default machine settings: i9-10900K (turbo on, `powersave`,
20 CPUs), i3-330M (`ondemand`, 4 CPUs), Raspberry Pi 4 (`ondemand`, 4 CPUs; at most 70.1 °C, throttle flags 0x0,
[tpi/monitor.csv](data.tar.xz)). 2026-12-12 00:24-00:30 (last run started 00:29:41). Data `<machine>/results.csv`, table by
[summarize.py](summarize.py) in [summary.txt](summary.txt).

| Machine | Benchmark | 1 thread (pixels/s) | All threads | Scaling | Spread 1 / all | All threads rel. 10900K | 1 thread rel. 10900K |
|---|---|---|---|---|---|---|---|
| i9-10900K | tiled | 1,836,845 | 18,874,913 | 10.28 | 0.0% / 3.5% | 1 | 1 |
| i9-10900K | copy | 1,116,218 | 11,534,795 | 10.33 | 0.4% / 1.4% | 1 | 1 |
| i3-330M | tiled | 439,870 | 997,948 | 2.27 | 0.5% / 0.1% | 0.0529 | 0.2395 |
| i3-330M | copy | 269,317 | 590,055 | 2.19 | 0.7% / 0.7% | 0.0512 | 0.2413 |
| Pi 4 | tiled | 387,305 | 1,526,580 | 3.94 | 0.2% / 0.2% | 0.0809 | 0.2109 |
| Pi 4 | copy | 249,130 | 981,724 | 3.94 | 1.5% / 0.1% | 0.0851 | 0.2232 |

- **The shared version scales as the copies do:** 3.94x on the Pi, 2.27x on the 330M, 10.3x on the 10900K. Sharing
  the image costs nothing measurable; the Pi's 4 cores stay busy.
- Per pixel the tiled image is faster (1.84 against 1.12 M pixels/s on one 10900K core): larger shapes have more
  pixels per edge. Single-thread it is a little weaker on the Pi (0.211 against 0.223 of the 10900K).
- Relative to the 10900K the Pi gets 0.081 (the estimate, from the old build's 5 s unpinned copies, said 0.092).
- The 10900K's all-thread spread is 3.5% (turbo on, 3 runs), more than the copy version's 1.4%.

**The multi-thread score with it** (geometric mean of the per-benchmark ratios to the 10900K; compilation and tiled
ray tracing from the mt-design record):

| Multi-thread set | 330M | Pi | Pi / 330M |
|---|---|---|---|
| Old design, 18 | 0.0619 | 0.0858 | 1.386 |
| Compilation + tiled ray tracing (now) | 0.0554 | 0.0501 | 0.904 |
| + tiled SVG (measured) | 0.0546 | 0.0588 | 1.077 |
| + tiled SVG + zlib + matrix multiplication (the two still estimated) | 0.0613 | 0.0658 | 1.072 |

The test files were deleted from the three machines afterwards.

## i7-1065G7 and Threadripper 1920X (2026-12-12)

The same run.sh, started by [../parallel-zlib-2026-12-12/more-machines.sh](../parallel-zlib-2026-12-12/more-machines.sh)
(120 s idle first; both machines had just booted), default settings: i7-1065G7 (Surface Book 3, Ubuntu, AC power,
`powersave`, 4 cores / 8 threads, RAPL 30 W / 61 W), Threadripper 1920X (`schedutil`, 12 cores / 24 threads, four
L3s). 13:19-13:25 and 11:19-11:25 local time. Data `t1065g7/`, `t1920x/`.

| Machine | Benchmark | 1 thread (pixels/s) | All threads | Scaling | Spread 1 / all | All threads rel. 10900K | 1 thread rel. 10900K |
|---|---|---|---|---|---|---|---|
| i7-1065G7 | tiled | 1,662,105 | 5,253,235 | 3.16 | 8.4% / 8.3% | 0.278 | 0.905 |
| i7-1065G7 | copy | 1,035,251 | 3,293,912 | 3.18 | 0.1% / 1.1% | 0.286 | 0.928 |
| Threadripper 1920X | tiled | 1,316,626 | 17,453,768 | 13.26 | 0.8% / 0.0% | 0.925 | 0.717 |
| Threadripper 1920X | copy | 852,662 | 10,902,962 | 12.79 | 0.5% / 0.0% | 0.945 | 0.764 |

- The shared image scales as the copies on both (3.16x against 3.18x; 13.26x against 12.79x, the 1920X's four L3s
  do not hurt it).
- The 1065G7's tiled runs vary 8% (first one-thread run 1.53 M against 1.66 M after; all threads 5.10-5.53 M): its
  power budget (28 s window) and the order.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
