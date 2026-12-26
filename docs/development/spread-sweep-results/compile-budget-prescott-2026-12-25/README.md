# C++ Compilation budget on a Pentium 4 (2026-12-25)

**Question.** [compilation-benchmark.md](../../compilation-benchmark.md) sets the benchmark's source to a budget of
about 2.5 s per compile on a Pentium 4 Northwood. The TODO there asks for a check on a real Pentium 4.

**Machine.** Pentium 4 Prescott, 3.0 GHz, with HT, running Debian 12 i386. It was powered on at 12:57, and the runs
started 3 minutes later. The thermal throttle counters were 0 before and after on both logical CPUs ([log](data.tar.xz)).

**Builds.** Both are i386 builds made with `ci-build.sh i386-linux-gnu`:

- **old**: the build of 2026-12-14 (`~/elpida/bin`), used for the full runs in
  [prescott-2026-12-14](../prescott-2026-12-14/README.md).
- **new**: the working tree of 2026-12-24 (`~/elpida/bin-chacha`), used for
  [runtime-2026-12-24](../runtime-2026-12-24/README.md).

The compilation benchmark's code and source are the same in both.

## Runs

Each run is the full run's single-thread benchmark started on its own:
`compilation-benchmarks --index=0 --microtask-duration=D --format=json`. The CLI also passes its measured timer and
loop overheads; these runs leave them out.

- **[run.sh](run.sh)** ([results.csv](data.tar.xz)): 15 rounds with a 3 s window (13:00-13:11). Each round runs both
  builds, in alternating order, in three modes:
  - unpinned, as in a full run;
  - unpinned without address-space randomization (`setarch -R`);
  - pinned to CPU 0 with `taskset`.
- **[run-window.sh](run-window.sh)** ([window.csv](data.tar.xz)): 2 rounds over windows of 2, 3, 4, 5, 6 and 8 s,
  both builds, unpinned.

## Results

Each row is the median of 15 runs, in files per second.

| Build | Mode | Median | Seconds per compile | Spread (max-min)/median |
|---|---|---|---|---|
| old | unpinned | 0.4445 | 2.25 | 1.4% (one run 0.439, the rest within 0.4%) |
| old | `setarch -R` | 0.4448 | 2.25 | 0.4% |
| old | pinned | 0.4451 | 2.25 | 0.4% |
| new | unpinned | 0.4473 | 2.24 | 0.5% |
| new | `setarch -R` | 0.4471 | 2.24 | 0.4% |
| new | pinned | 0.4477 | 2.23 | 0.4% |

The window sweep gives 2.23-2.26 s per compile for every window from 2 to 8 s.

**Findings.**

- **One compile takes 2.24 s on a 3.0 GHz Prescott, within the budget of about 2.5 s.** That budget was an estimate
  for a Northwood, scaled from the E5200. Northwood shares Prescott's NetBurst design, and Prescott's longer pipeline
  gives it no edge on branchy compiler code. So a Northwood at a similar clock should also be near the budget. A
  Northwood was not measured, and neither was the E5200, which the TODO also asks for.
- **Stable on the Pentium 4.** The spread is 0.4% in every mode. There is no address-layout effect, unlike Json on
  this CPU ([prescott-2026-12-14](../prescott-2026-12-14/README.md)). Pinning gains nothing, and the window length
  does not matter.
- **The full run of 2026-12-14 agrees.** Its three runs gave a single-thread median of 0.4445-0.4457, the same as
  this check. Multi-thread (two HT threads) gave 0.567-0.568, 1.28× the single-thread rate, so about 3.5 s per
  compile per thread. Both fit the 3 s single-thread and 60 s multi-thread windows.
- **The 2026-12-24 full run was slow throughout, because of the test script.** In
  [runtime-2026-12-24](../runtime-2026-12-24/README.md), compilation gave 0.398 single-thread and 0.472 multi-thread.
  The other benchmarks were low too: 0.83-0.96 of the 2026-12-14 run, except ECDSA and SHA-256, which are faster
  since OpenSSL went to -O3, and Json, whose speed depends on memory layout. The two boots' kernel logs match, and
  nothing else ran during that run.

  The cause was that record's own [run-timed.sh](../runtime-2026-12-24/run-timed.sh). Alongside the full run, it ran
  a monitor loop that read every process's command line once a second, starting a `tr` process for each of the 83
  processes. On a single-core Pentium 4 with HT, that work shares the core with the benchmark.

  [run-poller.sh](run-poller.sh) ([poller.csv](data.tar.xz), [poller.csv.log](data.tar.xz)) runs the same loop and
  measures its effect:

  - The loop alone keeps the machine 15.2% busy (about 30% of one logical CPU), against 0.0% idle (`/proc/stat`
    over 60 s each).
  - With it running, compilation single-thread drops from 0.4473 to 0.3668 (0.82×), in all 6 alternating rounds
    (spread 0.3% each).

  So that run's scores measure the machine plus the monitor loop. Its run time is unaffected, because a full run's
  length is set by its fixed durations.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
