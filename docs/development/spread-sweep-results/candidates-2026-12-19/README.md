# Candidate benchmarks, round 3 (2026-12-19/21)

**Why.** After the 21-benchmark set was settled, the owner asked what could add variety and completeness. Three were
proposed for the gaps not covered by the set or by the earlier candidates
([candidates-2026-12-16](../candidates-2026-12-16/README.md)):

- a **sparse linear solver** in double precision: every floating-point benchmark in the set is float32, and none
  loads through index arrays;
- **SAT solving**: hard, branchy search over a changing clause database (verification, package managers,
  scheduling);
- a **parallel spectrogram** for the multi-thread block, which is mostly integer work.

Nothing here is in the repository's code.

**State:** built, checked and measured on the 10900K and the 13600K's P-core and E-core (x86_64). The Prescott was
unreachable ("no route to host"), so the i386 build (built, `out/claude/src-cand3/out/ci-i386-linux-gnu-install`) was
not run. Findings: [Findings](#findings).

## Setup

**Test-only build.** `out/claude/src-cand3` is a copy of the working tree at fe4f8857 with one added plugin,
`src/Benchmarks/Candidates3` (`candidate3-benchmarks`); sources in [candidates/](candidates/), MiniSat not copied
here ([inputs/sources.txt](inputs/sources.txt)). Built with `scripts/docker/ci-build.sh x86_64-linux-gnu` (and
i386-linux-gnu), Qt off, musl-lite and mimalloc like the real benchmarks; no `-ffast-math`.

| # | Candidate | One iteration | Unit |
|---|---|---|---|
| 0 | Sparse linear solver | Jacobi-preconditioned conjugate gradients, double, on BCSSTK14 (Harwell-Boeing: the roof of the Omni Coliseum, Atlanta; 1806 unknowns, 63454 non-zeros as full CSR, about 0.8 MB): 100 iterations from x = 0, b = A·1 | CG iterations |
| 1 | SAT solving | MiniSat 2.2's simplifying solver (the `minisat` program's default): a new solver, the 77473 clauses of manol-pipe-c7b_i (SAT Competition 2006, hardware verification, unsatisfiable), variable elimination, search up to 40000 conflicts (past the first reduction of the learnt clauses; the full solve takes about 100000) | solves |
| 2 | Parallel spectrogram | The Spectrogram benchmark's code and input in chunks of 16 frames: each iteration takes the next chunk from a counter shared by all threads (`ShareInput`, as parallel zlib), output in each thread's own buffer | B (PCM) |

The inputs are read at Prepare from `$ELPIDA_CAND_DIR` (checksums [inputs/sha256.txt](inputs/sha256.txt), where they
came from and how the SAT instance was chosen [inputs/sources.txt](inputs/sources.txt)). The fixed budgets make the
work the same on every machine.

**Checks.** The first iteration of each run prints the solver's state: on all 30 runs (10900K, P-core, E-core) the
sparse solver's relative residual (1.2764741326025945e-05) and SAT's counts (40002 conflicts, 119098 decisions,
7240315 propagations, 16945 learnt clauses) were identical (the `log` files). The parallel spectrogram with one thread
runs at 0.991-1.001 of the Spectrogram benchmark on each core.

**Runs.** [run-candidates.sh](run-candidates.sh) `OUT PROCESSOR 5 0,...,19`: 5 rounds; in each, the three
single-thread pinned, 5 s, then the parallel spectrogram on all 20 logical processors, one pinned thread each, as the
full run's multi-thread block.

- **10900K:** turbo off, `performance` governor, `cron`, `anacron`, `man-db`, `systemd-tmpfiles-clean` stopped,
  `perf_event_paranoid` 0 (all restored afterwards). CPU 2, 2026-12-19 23:05-23:08; then [counters.sh](counters.sh),
  3 rounds of the single-thread runs under `perf stat`. Data: [10900k-x64/](data.tar.xz).
- **13600K:** default settings, desktop idle, CPU 0 (P-core) then CPU 12 (E-core), 2026-12-21 11:59-12:05. Data:
  [13600k/](data.tar.xz). A first run on 2026-12-19 was discarded: an LM Studio `llama-server` used about 4.5 cores
  throughout (load average 8-12), and the P-core results spread 24-34% between rounds. Its data was deleted before
  the rerun and is not kept.

## Results

Medians of 5 runs (spread max-min over median):

| Candidate | 10900K | P-core | E-core |
|---|---|---|---|
| Sparse linear solver (iterations/s) | 17399 (0.92%) | 54254 (12.64%) | 27887 (0.56%) |
| SAT solving (solves/s) | 0.8534 (0.15%) | 1.398 (0.40%) | 0.9650 (1.56%) |
| Parallel spectrogram, 1 thread (MB/s) | 16.09 (0.07%) | 30.17 (0.31%) | 16.48 (0.45%) |
| Parallel spectrogram, 20 threads (MB/s) | 191.6 (0.13%) | 333.6 (0.52%) | (same run) 332.3 (0.53%) |

The P-core's sparse spread is one run at 0.874 (round 4); the other four are within 0.1%.

**10900K counters** (medians of 3, user mode; [10900k-x64/counters.csv](data.tar.xz)):

| Candidate | IPC | Cycles stalled on L1D / L2 / L3 misses | L3 misses / 1000 instructions |
|---|---|---|---|
| Sparse linear solver | 1.85 | 1.7% / 1.0% / 0.00% | 0.0009 |
| SAT solving | 1.27 | 14.6% / 11.8% / 0.06% | 0.130 |
| Parallel spectrogram | 2.94 | 0.0% / 0.0% / 0.00% | 0.0002 |

None depends on DRAM. SAT waits on L2 misses served from L3 (its clause database and watch lists), as SAT solvers do.

## Overlap with the 21-benchmark set

[analyze.py](analyze.py), the method of [overlap-2026-12-16](../overlap-2026-12-16/README.md): that record's 20
benchmarks on the same cores, plus Chess search from candidates-2026-12-16 (the same search). Two comparisons,
10900K / P-core and E-core / P-core. Output: [analyze.txt](analyze.txt).

| Candidate | 10900K / P | E / P | Nearest current benchmark |
|---|---|---|---|
| Sparse linear solver | 0.616 | 0.850 | ECDSA P-256 8.8, AES-256-GCM 22.6 |
| SAT solving | 1.172 | 1.142 | PNG decoding 4.0, FLAC 5.6, Chess 5.6, zlib decompression 6.0 |
| Parallel spectrogram, 1 thread | 1.024 | 0.904 | Spectrogram 0.8 (the same code, as expected) |

The 21 current benchmarks' nearest-neighbour distance on these two comparisons: median 3.4%, range 1.3-19.3%.

**Multi-thread scaling** (20 threads over 1 thread, the current block from
[candidates-2026-12-16/mt-scaling.txt](../candidates-2026-12-16/mt-scaling.txt)):

| | Parallel spectrogram | C++ Compilation | Tiled RT | Tiled SVG | Parallel zlib |
|---|---|---|---|---|---|
| 10900K | 11.91 | 12.54 | 11.74 | 10.97 | 13.77 |
| 13600K | 11.06 | 11.37 | 11.32 | 9.68 | 14.13 |

## Findings

- **The sparse solver ranks cores unlike anything in the set**, mostly through floating-point add latency. The P-core
  runs it 3.1x the 10900K, against 1.9x for the set's average, and the 10900K counters show no cache or memory
  stalls (1% on L2 misses). Each CSR row is one running sum (about 35 multiply-adds), so the loop waits on the add's
  latency: about 4 cycles on Skylake, less on Golden Cove. This is how plain CSR code is written (no `-ffast-math`,
  so the compiler keeps the order), but optimized solvers keep several sums or use SIMD, as with onnx2c's
  MobileNet in candidates-2026-12-16. Its nearest current benchmark is ECDSA (8.8%), the other latency-bound one.
- **SAT solving is near the current set** (4.0% from PNG decoding, 5.6% from FLAC and Chess), about the set's own
  spacing here (median 3.4%). Its counters are distinct (12% of cycles on L2 misses, IPC 1.27), but that does not
  rank these three cores differently.
- **The parallel spectrogram is a good multi-thread benchmark:** it scales 11.9x on the 10900K and 11.1x on the
  13600K, in line with the current block, it is a real shared job, and it adds floating-point work to a block that is
  mostly integer (only ray tracing is FP). Single-thread it is the Spectrogram benchmark.
- **Limits:** two comparisons only, all Intel; the Prescott and any AMD or ARM core were unreachable. Distances from
  two comparisons are rougher than the three or four of earlier rounds.

## Decision (2026-12-21)

The owner took the **parallel spectrogram only**, as a change to the Spectrogram benchmark rather than a new one, the
way Parallel zlib compression is one benchmark scored both ways: `SpectrogramTask` now analyses the recording in
chunks of 16 frames taken from a shared counter (`ConcurrencyMode::ShareInput`), and Spectrogram is fifth in the
multi-thread block (30 s). The set stays 21 single-thread benchmarks; the multi-thread block has five.

- **Single-thread:** the chunked version runs at 0.991-1.001 of the old one on these
  cores. A local check of the real build on the 13600K's P-core gave 31.1 MB/s single-thread (30.2 for the candidate,
  same order of difference as the run-to-run spread there) and 3.9x on four P-cores.
- **Multi-thread base score:** first 191.6 MB/s (provisional), the 20-thread candidate run on the 10900K above (turbo off,
  pinned, as the full run), while the 10900K was unreachable. Then both Spectrogram base scores came from 20 full
  runs the same day: [reference-runs/2026-12-21](../../reference-runs/2026-12-21/README.md) (191.8 MB/s, 16.0 MB/s single-thread, 0.997 of before).
- Sparse linear solver and SAT solving: not taken.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
