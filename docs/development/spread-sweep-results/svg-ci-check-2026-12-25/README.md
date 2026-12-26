# Tiled SVG base scores: CI package against the local build (2026-12-25)

**Why.** The tiled SVG base scores of [svg-groups-2026-12-25](../svg-groups-2026-12-25/README.md) came from a local
build of the working tree. [reference-run.md](../../reference-run.md) asks for the CI package, the binaries users run.
This checks that the CI package of the commit gives the same results.

**Builds:**
- **CI:** build 1271, `Package Cli (x86_64-linux-gnu)` of f39f6ecc (pipeline 3247622076, job 19313627166), SHA-256
  checked against the package's `SHA256SUMS`.
- **Local:** the build that measured the base scores, made with `scripts/docker/ci-build.sh x86_64-linux-gnu` from the
  same tree (Elpida 0.0.1.1000). It is the copy on the box, the same file as the local install (same MD5).

## Code comparison

[funcdiff.py](../review-fixes-2026-12-25/funcdiff.py) over all 12 benchmark executables: every function is identical,
instruction for instruction.

The executables are not byte-identical, though:
- **`image-benchmarks` (tiled SVG):** the same size, and every function at the same address. The version string
  (0.0.1.1271 against 0.0.1.1000) moves one libpng read-only symbol by 11 bytes. The `.text` bytes that differ are the
  RIP-relative offsets to that data.
- **The other executables** except encryption: every symbol at the same address.
- **`encryption-benchmarks`:** OpenSSL embeds its install paths (`/builds/dev-hood/...` in CI, `/src/out/...` locally),
  so its functions sit at other addresses. Its base scores come from a CI package (2026-12-24), so this does not
  affect them.

## Runs (10900K, reference settings)

**Settings.** Turbo off, `performance` governor. Stopped: `cron`, `anacron` and its timer, `man-db.timer`,
`systemd-tmpfiles-clean.timer` and the user timer `launchpadlib-cache-clean.timer`. Load 0.14 at the start. Started
22:09:28, ended 22:18:47 ([start](data.tar.xz), [end](data.tar.xz), [log](data.tar.xz)). Restored at 22:19 (turbo on, `powersave`, timers
started). No logins during the run, and no kernel messages.

**Script.** [run.sh](run.sh), 8 rounds, with the builds' order alternated per round. Each build ran tiled SVG with the
full run's configuration (shape count 1, scale 0.25, 32 sub samples, 16x16 tiles, 64 threads per image):
- single-thread: 3 s, unpinned;
- multi-thread: 20 threads pinned, `ChunkInput`, 30 s.

**Results.** [results.csv](data.tar.xz); [analyze.py](analyze.py) in [summary.txt](summary.txt):

| | CI (median of 8) | Local (median of 8) | CI / local | CI / base score |
|---|---|---|---|---|
| Single-thread | 1,333,813 (spread 1.33%) | 1,333,873 (0.34%) | **1.0000** | 1.0001 |
| Multi-thread | 14,664,989 (0.39%) | 14,676,643 (0.62%) | **0.9992** | 1.0000 |

The CI single-thread spread comes from one low run in round 6 (0.990 of local). The other rounds' ratios are within
0.33% (single-thread) and 0.47% (multi-thread).

**Finding.** The CI package measures the same as the local build, and both match the new base scores within 0.1%. The
base scores from the local build stand.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
