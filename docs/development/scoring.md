# Scoring: from a benchmark run to the total score

How a full benchmark run turns timings into the single-thread, multi-thread and total scores, and why each step is
done that way. The decisions were made separately (commits, [reference-run.md](reference-run.md),
[multi-thread-scoring.md](multi-thread-scoring.md)); this page puts them in order.

## 1. One benchmark result

Every benchmark runs in its own process (the `*-benchmarks` executables, started by the execution service). Its
timed task is a micro task (`src/Elpida/Core/MicroTask.cpp`):

- one **warm-up** iteration, not timed;
- then iterations until the **minimum duration** has passed: 5 s in a full run
  (`FullBenchmarkInstance::RunSingleThread` / `RunMultiThread`, `Seconds(5)`), at least 0.1 s otherwise;
- the measured time, minus the clock's overhead (`now` overhead) and the loop's overhead per iteration (both measured
  by the info dumper and passed to the benchmark process), divided by the iterations and by the operations per iteration, gives the **time per
  operation**.

The result is a **throughput**: the data processed per operation divided by the time per operation
(`Benchmark::CalculateResult`), in the benchmark's own unit per second (characters/s for the parsers, numbers/s for
matrix inverse, bytes/s for compression, ...). Higher is better for every full-run benchmark. The units differ, so
results of different benchmarks are never added or compared directly; only their ratios to the base scores are.

- **Single-thread** (`ConcurrencyMode::None`): one thread, no affinity, so the operating system can put it on its
  fastest core (Intel Thread Director, AMD preferred cores, EAS on ARM).
- **Multi-thread**: one copy of the task per logical processor, unpinned. Each thread times its own 5 s window; the
  result is the sum of the per-thread throughputs, computed with the harmonic mean of the per-thread times
  ([multi-thread-scoring.md](multi-thread-scoring.md)).

## 2. Single-thread and multi-thread scores

A full run has 18 benchmarks, each run once single-thread and once multi-thread (36 results). For each set:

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
- **A slow benchmark is not hidden and not dominant.** Halving one benchmark's result lowers the score by
  1 - 2^(-1/18), about 3.8%, whichever benchmark it is.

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

The 36 base scores in `apps/Application/BenchmarkBaseScores.hpp` are the medians of at least 20 full runs of the CI
build on the reference machine (i9-10900K, turbo off), measured with the procedure in
[reference-run.md](reference-run.md). Turbo is off so that every core runs at a fixed 3.7 GHz and a base score does not
depend on power limits, the benchmark's position in the run or the cooling.

- With the geometric mean the base scores only set the **scale** (what 1000 means); they cancel in every comparison
  between machines.
- **×1000** (2026-12-05, `ScoreCalculator::ScoreScale`): the reference machine with turbo off scores 1000 single-thread,
  multi-thread and total; at its default settings (turbo on) about 1380 single-thread, 1250 multi-thread, 1310 total.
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

Uploaded results keep the 36 raw results, so scores can be recomputed whenever the base scores or the formula change.
While Elpida is in beta, such changes do not need a benchmarks version bump.

## Where it is implemented

| Step | Code |
|---|---|
| Timing a micro task | `src/Elpida/Core/MicroTask.cpp` |
| Result from the timed task | `Benchmark::CalculateResult` (`src/Elpida/Core/Benchmark.cpp`) |
| Combining threads | `Benchmark::ExecuteConcurrent` |
| Full run: single/multi-thread runs, 5 s | `apps/Application/Controllers/FullBenchmarkInstance.cpp` |
| Collecting results, computing scores | `FullBenchmarkController::RunAsync` (`apps/Application/Controllers/FullBenchmarkController.cpp`) |
| Score formulas, scale | `apps/Shared/ScoreCalculator.{hpp,cpp}` |
| Base scores | `apps/Application/BenchmarkBaseScores.hpp` |
