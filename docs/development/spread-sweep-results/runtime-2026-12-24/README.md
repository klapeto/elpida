# How long a full run takes (2026-12-24)

**Question.** A full run takes about 293 s on the 10900K (turbo off; 4:53 per run in
[isa-v3-2026-12-22](../isa-v3-2026-12-22/data.tar.xz)). How long on the slowest machine at hand, the Pentium 4 Prescott?

**Fixed durations of the current set** ([scoring.md](../../scoring.md)): multi-thread compilation 60 s, tiled ray
tracing, tiled SVG, parallel zlib and spectrogram 30 s each (180 s); 21 single-thread benchmarks at 5 s (105 s);
285 s in all, plus whatever an iteration longer than its window, process starts and input preparation add.

**Run.** The working tree of 2026-12-24 (ChaCha20-Poly1305 in the full run, OpenSSL `-O3`, provisional base scores)
built with `ci-build.sh i386-linux-gnu` (`out/claude/chacha`), copied without the Qt app to the Prescott
(`~/elpida/bin-chacha`; Pentium 4 3.0 GHz, HT, Debian 12 i386, just powered on). [run-timed.sh](run-timed.sh): 60 s
idle, one `elpida-cli --iterations=1`, detached; the dev machine checked for completion over ssh once a minute after
the first 4 minutes. Data in [prescott/](data.tar.xz).

**Result.** 2026-12-24 01:12:18-01:17:33: **315.0 s**, exit 0, 26 results (single-thread 198.8, multi-thread 17.5,
total 58.9; not comparable to prescott-2026-12-14's scores, the set and base scores changed since). The scores
are low throughout: the benchmarks whose code did not change were 0.83-0.96 of the 2026-12-14 results. The cause is
`run-timed.sh`'s own monitor loop, which keeps the Pentium 4 about 15% busy and slows compilation to 0.82×. The run
time is still valid, because it is set by the fixed durations
([compile-budget-prescott-2026-12-25](../compile-budget-prescott-2026-12-25/README.md)).

| Machine | Full run | Over the 285 s of fixed durations |
|---|---|---|
| i9-10900K (turbo off) | about 293 s | about 8 s |
| Pentium 4 Prescott 3.0 GHz | 315 s | 30 s |

**Findings.**
- **The run's length is its fixed durations on both machines.** The Prescott, roughly 5 times slower single-thread
  than the 10900K, takes 22 s longer: the iterations fit their windows (compilation's longest included) and the
  extra is process starts and input preparation on a slow machine. A full run is 5-5.5 minutes whatever the CPU.
- So the only way to shorten it is to shorten the durations themselves (single-thread 5 s, multi-thread 60/30 s);
  a faster or slower CPU does not change it much.

**Not done.** The per-benchmark poller in `run-timed.sh` logged nothing (no `procs.log`): it looks for separate
`Benchmarks/*-benchmarks` processes, which it did not find once a second, so the split of the 30 s overhead between
benchmarks is not known.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
