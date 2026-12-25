# Scoring: from a benchmark run to the total score

How a full benchmark run turns timings into the single-thread, multi-thread and total scores, and why each step is
done that way. The decisions were made separately (commits, [reference-run.md](reference-run.md),
[multi-thread-scoring.md](multi-thread-scoring.md)); this page puts them in order.

## 1. One benchmark result

Every benchmark runs in its own process (the `*-benchmarks` executables, started by the execution service). Its
timed task is a micro task (`src/Elpida/Core/MicroTask.cpp`):

- one **warm-up** iteration, not timed;
- then iterations until the **minimum duration** has passed: in a full run 3 s single-thread (5 s until 2026-12-24), 60 s for C++
  compilation multi-thread and 30 s for the other multi-thread benchmarks (`FullBenchmarkInstance::RunSingleThread`,
  `GetMultiThreadDuration`), at least 0.1 s otherwise;
- the measured time, minus the clock's overhead (`now` overhead) and the loop's overhead per iteration (both measured
  by the info dumper and passed to the benchmark process), divided by the iterations and by the operations per iteration, gives the **time per
  operation**.

The result is a **throughput**: the data processed per operation divided by the time per operation
(`Benchmark::CalculateResult`), in the benchmark's own unit per second (characters/s for the parsers, numbers/s for
matrix inverse, bytes/s for compression, ...). Higher is better for every full-run benchmark. The units differ, so
results of different benchmarks are never added or compared directly; only their ratios to the base scores are.

- **Single-thread** (`ConcurrencyMode::None`): one thread, no affinity, so the operating system can put it on its
  fastest core (Intel Thread Director, AMD preferred cores, EAS on ARM).
- **Multi-thread**: one task per logical processor, unpinned. Each thread times its own window; the result is the
  sum of the per-thread throughputs, computed with the harmonic mean of the per-thread times
  ([multi-thread-scoring.md](multi-thread-scoring.md)). C++ compilation gives every thread its own copy of the input;
  tiled ray tracing and tiled SVG rasterization give all threads the one frame or image, whose tiles they share
  (`ConcurrencyMode::ChunkInput`); parallel zlib compression gives all threads the one input, whose blocks they take
  from one counter (`ConcurrencyMode::ShareInput`, as pigz); the spectrogram (multi-thread since 2026-12-21) shares
  the one recording the same way, its chunks of 16 frames taken from one counter.
- **Order and durations** (2026-12-07). A full run starts with the multi-thread block, C++ compilation for 60 s and
  then ray tracing for 30 s (since 2026-12-12 followed by tiled SVG rasterization and parallel zlib compression, and
  since 2026-12-21 the spectrogram, 30 s each), and ends with the single-thread benchmarks (21 since 2026-12-18). Laptops and desktops may draw more than
  their sustained power for a while (Intel: PL2 until the average over a window of 28-56 s reaches PL1), and how much
  of that boost a result gets depends on what ran before it:
  - **Compilation uses the boost.** Builds during development come now and then, after some editing, with the budget
    refilled. Running first, compilation starts with the budget the machine has when the run starts; over 60 s it
    counts the boost about as a one-minute build gets it. After the single-thread block it scored 7.9% less on an
    i7-1065G7 (part of the budget spent).
  - **Ray tracing runs at the sustained level.** Renders run for minutes, where the boost hardly counts. The 60 s of
    compilation before it use up the budget: on the i7-1065G7 ray tracing then runs within 0.4% of the level it
    holds; on an i9-10900K with turbo (125/250 W, 56 s) about 7 s of boost remain, +1.9% over the 30 s. Before, with
    no fixed warm-up, ray tracing scored 8% more when run first and 18% more after a 30 s pause (i7-1065G7).
  - **Single-thread does not depend on its place:** within 0.1% after the multi-thread block on both machines.
  - Longer than 5 s multi-thread also makes the iterations cut by the threads' window edges weigh little (a compilation
    iteration takes up to about a second: 3.4% at 5 s, 0.5% at 30 s on an i3-330M). Single-thread is flat from 5 to
    60 s, so it stayed at 5 s; since 2026-12-24 it is 3 s: on the 10900K (fixed clock, pinned) and the 13600K at its
    defaults (OS-scheduled, desktop in use) 3 s gives the same medians (within 0.04% on average) and spread (1.02%
    against 1.01%) as 5 s; 2 s was 0.1% lower and spread 1.29% at defaults. A full run is 42 s shorter (about 250 s
    on the 10900K). [duration-2026-12-24](spread-sweep-results/duration-2026-12-24/README.md).

  The whole investigation: [multi-thread-redesign.md](multi-thread-redesign.md).

## 2. Single-thread and multi-thread scores

A full run has 20 benchmarks, each run once single-thread; four of them, C++ compilation, tiled 3D ray tracing,
tiled SVG rasterization and parallel zlib compression, also run multi-thread (24 results). For each set:

    score = 1000 × geometric mean over the benchmarks of (result / base score)

(`ScoreCalculator::CalculateBenchmarkScore`, `apps/Shared/ScoreCalculator.cpp`). The base scores are the reference
machine's results ([section 4](#4-base-scores-and-the-scale)).

- **Equal weights.** Every benchmark counts the same; there are no category weights. Adding or removing a benchmark
  changes every score, so the set of benchmarks is part of the score's definition.
- **Why the geometric mean** (2026-11-17, commit 741a9692). The ratio of two machines' scores is the geometric mean of
  their per-benchmark ratios, so the base scores cancel: which machine is faster, and by how much, does not depend on
  which machine the base scores come from. Before, the harmonic mean of the ratios was used; with it two CPUs with
  different strengths could swap places with another set of base scores. The geometric mean also treats a 2x gain on
  one benchmark and a 2x loss on another as cancelling, whatever their units.
- **A slow benchmark is not hidden and not dominant.** Halving one benchmark's result lowers the single-thread score
  by 1 - 2^(-1/20), about 3.4%, whichever benchmark it is; the multi-thread score by 1 - 2^(-1/4), about 16% (29% with the two multi-thread benchmarks before
  2026-12-12).
- **Why only two multi-thread benchmarks** (2026-12-06). The multi-thread score is meant to show how a machine does
  with work that really runs on all its cores together, as a build or a render does. Running the other 16 on every
  thread mostly multiplied their single-thread results by the thread count, and for small inputs that fit a core's
  caches it said little about the machine as a whole. Compilation (copies, large and branchy) and tiled ray tracing
  (one shared frame, floating point) are two different such loads.
- **Four multi-thread benchmarks** (2026-12-12). With two, compilation was half the multi-thread score, and one
  workload that suits a CPU badly moved it a lot: a Raspberry Pi 4, whose four cores share 1 MB of L2, scales 2.1x on
  compilation and fell from 39% ahead of an i3-330M (all 18 multi-thread, the old design) to 10% behind. Two more
  shared jobs of other kinds were added: tiled SVG rasterization (one image, 16x16 tiles; integer and floating point,
  branchy) and parallel zlib compression (one input in 64 KB blocks, as pigz). They replace Svg Rasterization and
  Zlib compression in the full run, single-thread too, so single-thread stays at 18. On five machines the order is
  the same with them except the Pi and the 330M, now about level; the larger machines move by 1-8%. A parallel
  N-body was built and dropped as not a real workload. Records:
  [mt-design-old-vs-new-2026-12-11](spread-sweep-results/mt-design-old-vs-new-2026-12-11/README.md),
  [tiled-svg-2026-12-12](spread-sweep-results/tiled-svg-2026-12-12/README.md),
  [parallel-zlib-2026-12-12](spread-sweep-results/parallel-zlib-2026-12-12/README.md),
  [parallel-nbody-2026-12-12](spread-sweep-results/parallel-nbody-2026-12-12/README.md). Their base scores are
  provisional (10900K at default settings) until a reference session.
- **Real content for XML, Json and Zlib decompression** (2026-12-12). XML and Json parse 64 real documents in turn
  instead of one, and Zlib decompression decompresses real files instead of generated text, because large branch
  predictors had memorized the single inputs (an i7-1065G7 decompressed at 1.44x an i9-10900K, 0.80x on real content).
  Single-thread scores relative to the 10900K move by -3.8% to +2.6% on five machines. Their base scores are
  provisional (10900K at default settings) until a reference session. See
  [web-benchmark-inputs.md](web-benchmark-inputs.md#document-sets-2026-12-12).
- **The 20-benchmark set** (2026-12-13). The single-thread set was reviewed for realism: each benchmark should be work
  people's computers do, on real data, with the libraries real programs use. Dropped from the full run (still in their
  groups): AES-256-CBC encryption and decryption, RSA encryption and decryption, Base64 encode and decode, the 4x4
  matrix inverse, the 32x32 matrix multiplication, the generated-data FFT and the 5-body N-body. Added: SHA-256 and
  AES-256-GCM in TLS 1.3 records over real files, ECDSA P-256 signing (a TLS 1.3 handshake signature), PNG and JPEG
  decoding of a photo, photo filters (blur, unsharp mask, downscale), a spectrogram of a recording (the same FFT code),
  FLAC decoding, a Box2D physics scene, A* route finding on OpenStreetMap roads, an SQLite application database and
  JavaScript (marked and acorn in QuickJS). 20 single-thread benchmarks. The measurements on five machines that chose
  them: [candidates-2026-12-12](spread-sweep-results/candidates-2026-12-12/README.md); the implementation and the
  provisional base scores of the new ones: [final-set-2026-12-13](spread-sweep-results/final-set-2026-12-13/README.md).
  All base scores of the set, including the provisional ones above, came from the reference session of 2026-12-13
  (40 runs, [reference-runs/2026-12-13](reference-runs/2026-12-13/README.md)). Since 2026-12-15 they come from the
  session after the FLAC leading-zero change (40 runs, [reference-runs/2026-12-15](reference-runs/2026-12-15/README.md)).
- **OpenSSL optimized, ChaCha20-Poly1305 for AES-256-GCM** (2026-12-24). OpenSSL had been built at `-O0`:
  `cmake-modules/autotools.env.cmake` exported only `CMAKE_C_FLAGS`, and OpenSSL's `Configure` drops its own `-O3`
  when `CFLAGS` is set; it now gets the build type's flags too
  ([isa-v3-2026-12-22](spread-sweep-results/isa-v3-2026-12-22/README.md)). At `-O3` AES-256-GCM (OpenSSL's portable
  table AES and 4-bit GHASH) became the set's outlier through one compiler-chosen instruction (`shrd`, microcoded on
  Gracemont E-cores), in a code path real TLS does not use; it was replaced in the full run by ChaCha20-Poly1305 in the
  same TLS 1.3 records over the same files, what TLS uses on processors without AES instructions (AES-256-GCM stays in
  its group) ([crypto-o3-2026-12-23](spread-sweep-results/crypto-o3-2026-12-23/README.md)). All 26 base scores come
  from the reference session of 2026-12-24 (40 runs of the CI package of f220a798,
  [reference-runs/2026-12-24](reference-runs/2026-12-24/README.md)).
- **Tiled SVG canvas groups** (2026-12-25). The full run's image has 256 tiles of 16x16, so on a machine with more
  threads than that, threads would spin waiting for a free tile, and every thread would share one counter. Each group
  of up to 64 threads now rasterizes its own canvas of the same image (`TiledSvgCanvas`); a machine with up to 64
  threads has one, as before. With too few tiles for its threads, groups recovered the 24% the threads lost to waiting
  ([svg-groups-2026-12-25](spread-sweep-results/svg-groups-2026-12-25/README.md); 8x8 tiles were tried first:
  [svg-tiles-2026-12-25](spread-sweep-results/svg-tiles-2026-12-25/README.md)).

## 3. Total score

    total = sqrt(single-thread score × multi-thread score)

(`ScoreCalculator::CalculateTotalScore`; 2026-11-17, commit 256ca41e).

- The multi-thread score already contains the per-core speed (multi ≈ single × scaling), so the total is
  single × sqrt(scaling): **doubling the single-thread speed doubles the total; doubling the cores adds about 41%**.
- It does not depend on the scale: multiplying every score by a constant multiplies every total by the same constant.
  The formula before, ST^1.1 + MT, did not have this property (ST^1.1 is about ST at 1 and about 2 × ST at 1000), so
  a new scale or new base scores could reorder machines, and on many-core CPUs MT dominated.
- `sqrt` is correctly rounded, so the total is identical on every platform for the same two scores.

## 4. Base scores and the scale

The 26 base scores in `apps/Application/BenchmarkBaseScores.hpp` are the medians of at least 20 full runs of the CI
build on the reference machine ([2026-12-24](reference-runs/2026-12-24/README.md)) (i9-10900K, turbo off), measured with the procedure in
[reference-run.md](reference-run.md). Turbo is off so that every core runs at a fixed 3.7 GHz and a base score does not
depend on power limits, the benchmark's position in the run or the cooling.

- With the geometric mean the base scores only set the **scale** (what 1000 means); they cancel in every comparison
  between machines.
- **×1000** (2026-12-05, `ScoreCalculator::ScoreScale`): the reference machine with turbo off scores 1000 single-thread,
  multi-thread and total; at its default settings (turbo on) about 1373 single-thread, 1194 multi-thread, 1279 total
  with the final set ([2026-12-25](machine-runs/2026-12-25-10900k-linux-turbo-on/README.md); 1374, 1229, 1299 on
  [2026-12-08](machine-runs/2026-12-08-10900k-linux-turbo-on/README.md), when the multi-thread block was compilation
  and ray tracing; 1380, 1250, 1310 with the full run of 2026-12-05).
  Scores are shown as whole numbers; the run-to-run spread (0.1-2%) is 1-20 points. A `double` holds every integer
  exactly up to 2^53, so precision is not a concern.
- The Android app and the website get the base scores from the info dumpers (`apps/BackEndInfoDumper`, `baseScore`),
  which read the same header.

## 5. What changes scores and what does not

| Change | Effect on scores | Effect on how machines compare |
|---|---|---|
| New base scores (same benchmarks) | all scores × the same factor per benchmark set | none |
| Another scale constant | all scores × the constant | none |
| A benchmark's code, input or configuration changes | that benchmark's results, so every score | yes: base scores must be measured again ([reference-run.md](reference-run.md#when-to-measure-again)) |
| A benchmark added or removed | every score | yes |
| Run-to-run noise | a few points | within the spread ([run-to-run-spread.md](run-to-run-spread.md)) |

Uploaded results keep the raw results, so scores can be recomputed whenever the base scores or the formula change.
While Elpida is in beta, such changes do not need a benchmarks version bump.

## Where it is implemented

| Step | Code |
|---|---|
| Timing a micro task | `src/Elpida/Core/MicroTask.cpp` |
| Result from the timed task | `Benchmark::CalculateResult` (`src/Elpida/Core/Benchmark.cpp`) |
| Combining threads | `Benchmark::ExecuteConcurrent` |
| Full run: single/multi-thread runs, durations | `apps/Application/Controllers/FullBenchmarkInstance.cpp` |
| Collecting results, computing scores | `FullBenchmarkController::RunAsync` (`apps/Application/Controllers/FullBenchmarkController.cpp`) |
| Score formulas, scale | `apps/Shared/ScoreCalculator.{hpp,cpp}` |
| Base scores, which benchmarks run multi-thread and in which order | `apps/Application/BenchmarkBaseScores.hpp` |
| Order of the full run | `apps/Application/FullBenchmarkInstancesLoader.cpp` |
