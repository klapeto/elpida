# Multi-thread results: how threads are combined

Multi-thread benchmarks run in one of two ways, both on every logical processor, unpinned:

- **Independent copies** (`CopyInput`, or `ShareInput` where the shared input is only read): every benchmark except
  ray tracing. Each thread runs its own timed loop (`MicroTask::Run`: one warm-up iteration, then iterations until its
  own 5 s window has passed) and returns its time per operation; `Benchmark::ExecuteConcurrent` adds up the per-thread
  rates (harmonic mean, below). This is how builds, servers and batch jobs use many cores.
- **One job shared by all threads** (`ChunkInput`): 3D ray tracing (see "Cooperative ray tracing" below). All
  threads render the tiles of one frame, taking the next free tile each iteration, so faster threads do more of the
  job. Each thread still runs its own 5 s micro task loop, and the rates add up as for copies. This is how a renderer
  uses many cores.

In both, all threads start together (start gate, below).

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

## Start gate (2026-11-20)

`ExecuteConcurrent` used to wake the threads one after another through their condition variables, so their starts
were an OS wake-up apart (0.2-13 ms in the full run). Now every woken thread checks in (`StartGate::ready`) and spins
(`CpuPause`: `pause` / `yield`, the same instruction on every OS of an architecture) until the coordinating thread,
having seen all of them check in, sets `StartGate::go`. Waiting for the wake-up stays in the OS and is not timed; the
threads leave the spin within about 100 ns of each other. Before, each thread started as soon as the OS had woken it
(a futex call per thread, one after another, and the wake-up of a possibly sleeping core), so the first thread was
already working while the last was still being woken; now the OS delays all happen before the common start. The gate
aligns the start of each thread's `Run()`: a micro task's 5 s window still begins after its own warm-up iteration, so
warm-ups of different lengths still shift the windows (one tile, about 55 us, for ray tracing; one iteration of about
0.5 s, varying by tens of ms, for compilation). Part of the 0.2-13 ms measured before the gate was that.

On the existing copy-based benchmarks it changes nothing measurable: 3 full runs with and 3 without the gate,
interleaved, i9-10900K: geometric mean 0.9996 multi-thread (every benchmark 0.990-1.007) and 0.9991 single-thread
(which the gate does not touch; 0.985-1.007), i.e. the difference between two builds.

## Cooperative ray tracing (2026-11-20)

Independent copies are the realistic model for builds, servers and batch work, but not for rendering: a renderer splits
one image between its threads. 3D Ray Tracing is now such a job, for both its single- and multi-thread entries, which
run the same procedure:

- `RayTracingSceneSetupTask` (not measured) builds a `RayTracingSceneData`: the scene, one camera (the old benchmark's
  view), a framebuffer of 16x16 tiles, a busy flag per tile (own cache line each) and a tile counter. `Split` sizes the
  frame for the threads and gives every thread a chunk that shares this job.
- **Frame size:** the smallest power of two times the minimum size (256x256, the "Minimum render size" configuration)
  with at least 16 tiles per thread: 256x256 up to 16 threads, 512x512 up to 64, 1024x1024 up to 256, 2048x2048 up to
  1024. Every size shows the same picture at a higher resolution.
- `RayTracingRenderTask` is a `MicroTask`: one iteration renders one tile (256 rays). It takes the next tile from the
  counter, which goes round and round the frame; if that tile is still busy (a slower thread is on it from the
  previous round) it takes the next one; it renders the tile and gives it back. Each thread runs the usual micro task
  loop (one warm-up tile, then tiles until its 5 s window has passed) and the per-thread rates add up (harmonic mean).
  Faster threads render more tiles, a tile is rendered by one thread at a time (no data race), and a thread's window
  ends within one tile of 5 s (about 55 us on the 10900K, 250 us on the Pi).
- With one camera every round renders the same pixels, so the framebuffer always holds the one image, whatever round
  each tile is in. `Camera::RenderTile` does exactly the arithmetic of `Render` (which now calls it): the image is
  bit-identical to a whole-frame render at any thread count (checked on x86_64 and aarch64, 1-32 threads, 256 and 512
  frames, and a 208x208 frame from a minimum of 200).

### How the design was found

First prototype: a fixed amount of work (360 frames of a camera orbit, 256x256), with tiles handed out in several
ways. Copies at the same frame size = 1.00; 5 interleaved rounds, 3 on the Pi:

| | i9-10900K | i3-330M | i7-1065G7 | Raspberry Pi 4 |
|---|---|---|---|---|
| Dynamic tiles (one tile rendered for all frames, then the next), even load | 1.00-1.03 | 1.01-1.03 | 1.01-1.04 | 1.02-1.03 |
| Dynamic tiles, one core shared / busy loop | 0.99-1.03 | 1.01-1.02 | 1.02-1.05 | 0.98 |
| Static tiles (tile i to thread i mod N), even load | 0.97-1.03 | 0.99-1.03 | 0.99-1.03 | 0.99-1.02 |
| Static tiles, one core shared / busy loop | **0.73-0.77** | 0.99-1.01 | **0.91-0.95** | **0.95** |
| Dynamic tiles with a spin barrier after every frame | 0.50-1.02, spread up to 49% | | | |

- **Static tiles** make the job wait for the slowest thread. How much that costs depends on whether the kernel moves
  threads onto the cores that finished early: the 330M's kernel 5.4 does, the 10900K's 7.0 does not. On a big.LITTLE
  phone static tiles would put the result near 8 x the little-core speed. Dropped.
- **A barrier after every frame** makes each frame wait a whole time slice when the OS preempts one thread, and the
  spinning threads cannot give their core to it: the score becomes the OS scheduler. Dropped.
- **128x128 frames** have too few tiles (64): with 16x16 tiles the job lost 9-12% at 10-20 threads on the 10900K.
  **8x8 tiles** behave like 16x16.
- **The fixed amount of work** took 5 s on a 10900K core but 21-23 s on the 330M and the Pi, and only 0.5 s with 20
  threads on the 10900K (about 80 ms would be expected at 64 threads). Replaced by recycled tiles in a 5 s micro task loop.
- **Several cameras** (an orbit) do not combine with recycled tiles: rounds overlap, so the framebuffer would mix tiles of
  two frames. With one camera the image stays consistent; the check below shows the repetition does not inflate the
  result.

### Measurements of the final design

Single camera, recycled tiles, 5 s; against copies (the old benchmark at the same 256x256 frame, which also re-renders
one camera's frame) and the orbit prototype. 5 interleaved rounds on the i9-10900K, 3 on the Raspberry Pi 4 (heatsink,
not throttled, 76.4 C at most):

| | copies | orbit prototype | **final** | final: run time |
|---|---|---|---|---|
| 10900K, 1 thread | 4.63 M rays/s | 1.027 | **0.997** | 5.0 s |
| 10900K, 5 / 10 threads | 21.5 / 42.8 M | 1.025 / 1.022 | **0.974 / 0.990** | 5.0 s |
| 10900K, 11 threads (two on core 0) | 43.5 M | 1.018 | **0.987** | 5.0 s |
| 10900K, 20 threads (512x512 frame) | 50.4 M | 1.000 | **0.993** | 5.0 s |
| 10900K, busy loop + 10 / 20 threads | 37.8 / 43.9 M | 0.979 / 0.993 | **0.975 / 0.992** | 5.0 s |
| Pi, 1 thread | 1.01 M | 1.022 | **1.002** | 5.1 s |
| Pi, 4 threads | 3.93 M | 1.004 | **1.001** | 5.1 s |
| Pi, busy loop + 3 threads | 2.25 M (spread 6.7%) | 0.991 | **0.953** (spread 2.6%) | 5.1 s |

- **No inflation from rendering the same frame again and again:** the final design runs at the rate of copies, with
  as many or more branch mispredicts (10900K 0.32 per 1000 instructions, copies 0.29). The orbit was 2-3% faster
  because its other views are cheaper to trace, also on the 10900K, where nothing misses the caches.
- **Uneven cores and background load** are handled like copies; spreads are like copies.
- **Memory:** 10900K L3 misses 0.0001-0.0003 per 1000 instructions with 20 threads (512x512, 4 MB), like copies. On the
  Pi the 256x256 framebuffer (1 MB) is the size of the L2: copies and the final design both refill about 0.1 lines per
  1000 instructions from writing it (the orbit prototype, which rendered one tile many times in a row, 0.004). Its
  effect on the result is within the 2-3% the orbit's views account for on both machines; left as is.

The measurements above were taken with a first version of the final design in which the render task was a normal task
with its own 5 s deadline and the multi-thread result was the job's wall time. The adopted version is a `MicroTask`
(the same tile procedure, the usual micro task loop, harmonic mean); against that first version, interleaved, 5 rounds
on the i9-10900K and 3 on the Pi: 1 thread 1.001 / 1.000 (10900K / Pi), all threads 1.003 / 1.003, 10-11 threads
1.002-1.003, busy loop 0.993-1.010, i.e. the same.

Single-thread rate by frame size (5 s, 1 thread):

| Frame | 256 | 512 | 1024 | 2048 |
|---|---|---|---|---|
| i9-10900K | 4.62 M rays/s | 4.68 M (+1.3%) | 4.72 M (+2.2%) | 4.74 M (+2.6%) |
| Raspberry Pi 4 | 1.015 M | 1.017 M (+0.2%) | 1.016 M (+0.1%) | 1.040 M (+2.5%) |

On the 10900K larger frames are slightly cheaper per ray (neighbouring rays are more alike, branch mispredicts fall
from 0.32 to 0.07 per 1000 instructions), so machines with 17-64 threads gain about 1.3% and 65-256 threads about 2%
from the larger frame; on the A72 nothing up to 1024. Accepted: within the run-to-run spread. Smaller tiles on a fixed
256x256 frame would remove it (the same rays, more tiles) if it ever matters.

### Caches on older CPUs

The framebuffer is 16 bytes per pixel: 1 MB at 256x256, written once per tile per round; the scene (triangles, lights)
is a few KB. The old benchmark's 32x32 frame was 16 KB per thread.

**i3-330M** (Westmere, 32 KB L1D and 256 KB L2 per core, 3 MB shared L3), 5 interleaved rounds, perf counters per 1000
instructions; "new" is the final design at a minimum size of 128, 256 (adopted) and 512 (4 MB, larger than the L3):

| 1 thread | old 32x32 | old copies 256x256 | new 128 | **new 256** | new 512 |
|---|---|---|---|---|---|
| rays/s | 0.928 M | 1.089 M | 1.079 M | **1.103 M** | 1.110 M |
| L2 misses | 0.013 | 0.111 | 0.081 | **0.102** | 0.106 |
| L3 misses | 0.0025 | 0.0057 | 0.0027 | **0.0042** | 0.082 |
| IPC | 1.34 | 1.52 | 1.52 | **1.54** | 1.56 |

| 4 threads | old 32x32 | old copies 256x256 | new 128 | **new 256** | new 512 |
|---|---|---|---|---|---|
| rays/s | 2.383 M | 2.610 M | 2.568 M | **2.601 M** | 2.600 M |
| L3 misses | 0.0013 | 0.016 | 0.0013 | **0.0026** | 0.067 |

- The 1 MB frame spills out of the 256 KB L2 (about 8x the old L2 misses) but is served from the L3: L3 misses stay at
  the old level.
- Even a frame larger than the L3 (512x512) costs nothing measurable: 20-30x the L3 misses, rays/s 0.6% higher. The
  misses are writes (about one per 12,000 instructions), which the store buffer hides. The small rate differences
  between sizes are the sampling effect above, not the cache.
- The old benchmark was 15% slower per ray (IPC 1.34): a 32x32 frame has proportionally more edge pixels and per-row
  work. Its lower rate does not come from the cache.
- One shared frame keeps the multi-thread footprint at 1 MB; copies of a 256x256 frame would put 4 MB on the 3 MB L3
  with 4 threads (L3 misses 0.016).

**Northwood Celeron** (Pentium 4 class: 8 KB 4-way L1D, trace cache, 128 KB L2, no L3), simulated with callgrind on the
i9-10900K (`--D1=8192,4,64 --I1=16384,8,64 --LL=131072,2|8,64`, collecting only in `DoRunImpl`, 1 thread, 20 s; the
L2's associativity is taken as 2-way, 8-way for comparison), per 1000 instructions:

| | old 32x32, L2 2-way | old, 8-way | **new 256x256, 2-way** | **new, 8-way** |
|---|---|---|---|---|
| L1D read misses | 0.0007 | 0.0010 | 0.041 | 0.041 |
| L1D write misses | 0.082 | 0.083 | 0.100 | 0.100 |
| L2 read misses (to RAM) | 0.00001 | 0.000002 | **0.0016** | **0.0014** |
| L2 write misses (to RAM) | 0.00004 | 0.00001 | **0.084** | **0.084** |

- The scene still runs from the caches (L2 read misses 0.0015 per 1000 instructions).
- The framebuffer writes miss the 128 KB L2: about one write miss every fourth ray (16-byte pixels, 64-byte lines),
  against none with the old 16 KB frame. 2-way and 8-way give the same counts: these are streaming writes, not
  conflicts.
- Estimated cost (not measured): a ray is about 3,000 instructions, about 2.5 us on a 2 GHz Northwood at an IPC of
  0.5-0.7. A quarter of a write miss per ray at 150-200 ns (400 MHz front-side bus) is at most about 45 ns per ray, i.e.
  at most about 2% if every miss stalled; write misses normally drain through the store buffers, so most likely well
  under 1%. Bandwidth is negligible (about 30 bytes of bus traffic per ray, about 15 MB/s).
- To check on real hardware: rays/s of the old and new benchmark on a Northwood Celeron, and a minimum size of 64
  (a 64 KB frame that fits the L2, 16 tiles, enough for one thread) against 256 on the same machine. Small frames cost
  more per ray (32x32 was 15% slower per ray than 256x256 on the 330M), so 256 stays unless the real cost turns out
  larger.

The ray tracing result changes for every machine, because the workload changed (one 256x256 frame shared by all
threads, instead of one 32x32 frame per thread). The ray tracing base scores are stale until the reference run.

### Full CLI runs

The previous build (harmonic mean, no start gate, old 32x32 ray tracing) against the final design, alternating:

| | runs | ray tracing 1 thread, old -> new | all threads, old -> new | other 17: new / old, 1 thread / all threads |
|---|---|---|---|---|
| i9-10900K (turbo on) | 3 / 1 | 3.57 -> 4.54 M | 39.8 -> 46.6 M | 0.999 / 1.013 |
| i3-330M | 2 / 2 | 0.93 -> 1.10 M | 2.37 -> 2.61 M | 1.000 / 0.996 |
| i7-1065G7 (on AC) | 2 / 2 | 3.77 -> 3.81 M | 12.6 -> 12.6 M | 0.994 / 0.993 |
| Raspberry Pi 4 (new heatsink, not throttled) | 3 / 3 | 0.91 -> 1.02 M | 3.56 -> 3.94 M | 0.997 / 1.000 |

All 36 entries ran on every machine; the run takes as long as before (186-194 s). Ray tracing changes by a different
amount per CPU (+1% Ice Lake to +27% Comet Lake), as a changed workload does; the other benchmarks stay within noise
(single entries up to about +-4% with 3 runs, up to +-10% with 2; an earlier Pi pair with RSA decryption at 0.905 had
throttled in the old build's runs and did not repeat with the new heatsink). The speed-up (all threads / 1 thread) of
ray tracing drops slightly on the 330M (2.55 -> 2.37) and the 10900K (11.1 -> 10.3): the old 32x32 frame fitted the L1,
which helped two Hyper-Threading threads sharing a core; copies of a 256x256 frame scale the same as the shared frame
(330M 2.40 against 2.35), so it is the frame size, not the cooperation. In the 10900K's full run, multi-thread ray
tracing starts after the processor's turbo time window has run out (46.6 M against 50.4 M standalone), as every late
multi-thread benchmark does with turbo on.

Not measured: hybrid CPUs and big.LITTLE phones; a real Northwood (or other 128 KB-L2) machine.
