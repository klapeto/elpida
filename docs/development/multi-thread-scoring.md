# Multi-thread results: how threads are combined

A multi-thread benchmark runs one copy of the timed task on every logical processor (`CopyInput`, or `ShareInput`
where the shared input is only read), unpinned. Each thread runs its own timed loop (`MicroTask::Run`: one warm-up
iteration, then iterations until its own 5 s window has passed) and returns its time per operation.
`Benchmark::ExecuteConcurrent` combines them into one result.

## The harmonic mean (2026-11-20)

The combined throughput is the sum of the per-thread throughputs. With every thread processing the same data size per
operation, that is N × size / the **harmonic** mean of the per-thread times, and that is what `ExecuteConcurrent`
returns now.

Before, it returned the **arithmetic** mean of the times. The two are equal only if all threads run at the same speed;
otherwise the arithmetic mean is larger and the result too low. Machines it under-scored:

| Machine | Example | Estimated loss with the arithmetic mean |
|---|---|---|
| Phone, big.LITTLE | 1 prime + 3 big (0.83x) + 4 little (0.33x) | 15-20% |
| Intel hybrid | 8 P + 8 E cores, E at about half speed | about 11% |
| Uneven Hyper-Threading, background load, two-CCD parts with different clocks | | smaller, varies |
| Homogeneous CPU, all logical processors used | i9-10900K, i3-330M | none |

Check on the i9-10900K (Base64 encode, which gains nothing from Hyper-Threading, so 11 threads on 10 cores should equal
10 threads):

| | 10 threads | 11 threads (two on core 0) | 20 threads | 11 / 10 |
|---|---|---|---|---|
| Arithmetic mean, 3 rounds | 20.3-20.9 G/s | 18.9-19.2 | 20.9 | 0.91-0.93 |
| Harmonic mean, 6 rounds | 18.3-20.5 G/s | 18.7-20.3 | 18.7-19.5 | 0.99-1.05, median 1.00 |

The arithmetic mean predicts 0.931 for this case (9 threads at speed 1, 2 at speed 0.5: 11 / 11.8 against 10). The two
rows are different builds, so their absolute values differ by code layout.

The base scores come from a homogeneous CPU (the i9-10900K, see [reference-run.md](reference-run.md)), so they don't
change; hybrid CPUs and phones score higher than before.

## Thread windows are not synchronised (measured, left as is)

Every thread starts its window after its own warm-up and stops at the end of the iteration running when its 5 s are
up, so threads finish at different moments, and the last ones run with less competition (an idle SMT sibling, more
shared cache). Measured with a test build that logged every thread's window (CLOCK_MONOTONIC start and end), one full
run on the i9-10900K, 20 threads:

| Benchmark | Iteration | End spread | Thread time outside the common overlap |
|---|---|---|---|
| Clang compilation | about 0.5 s | 0.1-0.5 s | 1-8% |
| Svg Rasterization | about 0.1 s | 74 ms | 0.8% |
| The other 16 | under 23 ms | 3-13 ms | 0.03-0.27% |

Only compilation is worth a closer look. Compilation with 20 threads, 5 s against 50 s windows (a 50 s window makes
the tail about ten times smaller), 5 interleaved rounds:

- **Turbo on:** 5 s higher by 2.5-4.9%, but the 50 s runs hit the power limit (4.8 GHz for about 35 s, then 4.3-4.5
  GHz), so this does not isolate the tail.
- **Turbo off** (clock constant in every 4 s sample): 5 s higher by 1.3-3.2%, median 1.6%. The difference does not
  follow the tail: the round with a 1.0% tail had the largest difference (3.2%), the rounds with a 7.4-8.1% tail had
  1.3-2.6%. So compilation gets slower over a long window for another reason (not investigated), and the
  unsynchronised tail does not measurably inflate the result.

A shared start barrier and stop flag would not remove compilation's tail anyway: threads can only stop at the end of
an iteration, and an iteration takes about 0.5 s. So the windows stay as they are.
