# Multi-thread scaling on the Raspberry Pi 4, 2026-12-11

Why: the user's full run on the Pi 4 gave C++ Compilation multi-thread less than 2x single-thread (4 cores).

**Machine:** Raspberry Pi 4 Model B Rev 1.4 (4x Cortex-A72 at 1.8 GHz, 48 KB L1I and 32 KB L1D per core, one 1 MB
L2 shared by the 4 cores, no L3, LPDDR4), Ubuntu, `ondemand`, Pi-hole in Docker. A big heatsink was fitted on
2026-12-11 (it had reset under a 4-core load on 2026-12-09). **Build:** CI 1259 aarch64 Linux CLI (job 18882003966,
SHA256 checked), full run pinned.

## Full runs

[run.sh](run.sh): 2 full runs, 19:35:57-19:43:21, both exit 0 ([runs.log](data.tar.xz)), with temperature, ARM clock,
`vcgencmd get_throttled` and load logged every second ([monitor.csv](data.tar.xz)). Results:
[result-1.json](data.tar.xz), [result-2.json](data.tar.xz).

| Run | Single-thread score | Multi-thread score | Compilation MT / ST | Tiled ray tracing MT / ST |
|---|---|---|---|---|
| 1 | 318.5 | 62.3 | 2.16 | 3.92 |
| 2 | 319.0 | 61.3 | 2.08 | 3.92 |

- **Not heat:** throttle flags 0x0 in every sample, at most 51.1 °C, the clock at 1.8 GHz throughout the multi-thread
  block (the lower clocks in the log are `ondemand` between runs).
- Ray tracing (small working set) scales 3.92x on 4 cores; Compilation does not.

## Compilation alone on 1-4 cores

[scaling.sh](scaling.sh): `compilation-benchmarks` alone with `--affinity=0..n-1 --pin-threads
--concurrency-mode=CopyInput` (one compile per thread, as the full run), 10 s microtasks, under `perf stat` (whole
process), 2 rounds, 19:47-19:53. Results in [scaling.csv](data.tar.xz), counters in `perf-<round>-<threads>.txt`.
Means of the 2 rounds; "per ki" is per 1000 instructions:

| Threads | Result | Speedup | IPC per core | L1I refills per ki | L2 accesses per ki | L2 refills per ki | L2 miss rate | Bus accesses per ki |
|---|---|---|---|---|---|---|---|---|
| 1 | 0.572 | 1.00 | 0.435 | 39.1 | 80.7 | 9.9 | 12.2% | 47.3 |
| 2 | 0.989 | 1.73 | 0.376 | 39.4 | 83.2 | 10.8 | 13.0% | 52.7 |
| 3 | 1.212 | 2.12 | 0.311 | 39.1 | 83.7 | 14.5 | 17.3% | 69.2 |
| 4 | 1.286 | 2.25 | 0.257 | 39.3 | 84.8 | 18.7 | 22.0% | 87.3 |

- **The shared 1 MB L2 is the limit.** Per instruction, the L1 misses stay the same with more threads (L1I 39 per ki,
  L2 accesses 81-85 per ki), but the L2 misses almost double from 1 to 4 threads and every core's IPC falls from 0.435
  to 0.257. The 4 compiles compete for the L2 and go to DRAM.
- **Compilation does not fit the Pi's L2 even single-thread:** 9.9 L2 misses per 1000 instructions with one thread.
  The instruction footprint alone is large (39 L1I refills per 1000 instructions, against a 48 KB L1I). So on this
  CPU the Compilation result depends on DRAM latency and bandwidth, against the rule that full-run workloads stay in
  the CPU's caches on small CPUs too
  ([web-benchmark-inputs.md](../../web-benchmark-inputs.md#keeping-the-footprint-in-cache), budget 256 KB per core on
  this Pi). For comparison, on the same Pi with the same counter: XML 0.011 L2 refills per ki single-thread and 0.138
  with 4 threads (3.86x), Json 0.011 and 0.043 (3.91x), Regex 0.006 and 0.004 (3.97x). Compilation is about 1000
  times that, and was never checked against the budget.

## The same test on the i3-330M (2026-12-11)

[scaling-330m.sh](scaling-330m.sh): Westmere, 2 cores with Hyper-Threading (CPUs 0-1 and 2-3 are siblings), 32 KB L1I,
256 KB L2 per core, 3 MB L3 shared, no turbo; Ubuntu 18.04. CI build 1259 x86_64 Linux CLI (job 18875581883, SHA256
checked). `performance` governor and `perf_event_paranoid` 1 for the test (restored to `ondemand` and 3 afterwards).
Booted 20:14; the script waited until 20 minutes of uptime. Same method as on the Pi: CPU 0, two cores (0,2), three
threads (0,2,1) and all four (0-3), 2 rounds. Results and counters in [330m/](data.tar.xz). The counters are multiplexed
(each counted 66% of the time): good for comparing thread counts, not exact. "Memory" is `longest_lat_cache.miss` (an
L3 miss); "code from L3+" is `offcore_requests.demand.read_code` (instruction fetches that miss L2).

| CPUs | Result | Speedup | IPC per thread | L2 accesses per ki | L2 misses per ki | Memory (L3 misses) per ki | Code from L3+ per ki |
|---|---|---|---|---|---|---|---|
| 0 | 0.929 | 1.00 | 0.651 | 82.9 | 34.1 | 1.81 | 15.2 |
| 0,2 (2 cores) | 1.800 | 1.94 | 0.631 | 83.4 | 34.3 | 1.89 | 15.3 |
| 0,2,1 (3 threads) | 2.043 | 2.20 | 0.477 | 69.9 | 29.0 | 3.20 | 11.7 |
| 0-3 (4 threads) | 2.292 | 2.47 | 0.411 | 82.0 | 36.0 | 4.20 | 16.0 |

- **Two cores scale 1.94x:** with the 3 MB L3 the second compile adds almost no memory traffic (1.81 to 1.89 L3
  misses per ki). Hyper-Threading adds 27% (2.47x on 4 threads), with memory traffic up to 4.2 per ki.
- **It reaches memory on the 330M too, even single-thread:** 1.81 L3 misses per ki, against 0.005-0.006 for XML, Json
  and Regex on the same CPU ([web-benchmark-inputs.md](../../web-benchmark-inputs.md#measurements-on-the-i3-330m)),
  about 300 times more. A large share of the L2 misses are instruction fetches (15 per ki of 34): clang's code alone
  overflows the 256 KB L2.
- **The difference is the shared cache:** on the 330M a second compile adds almost no memory traffic (3 MB L3), on the
  Pi every added compile does (1 MB L2, no L3), so the Pi's cores wait on memory more with every thread. On both CPUs Compilation goes to memory far more than every
  other benchmark checked.

## Smaller compile inputs (2026-12-11)

Why: to tell whether the memory traffic comes from the compiled source (could be trimmed) or from clang itself.
[input-size/build.sh](input-size/build.sh) builds three test-only variants of `compilation-benchmarks` locally (llvm-mingw
clang 21.1.8, local LLVM libraries, no NUMA) for aarch64 and x86_64 Linux; only the embedded source differs:
`full` (as committed, 3843 lines), `geometry` (without the text part and `RunText`, 3791 lines, about 1/3 of the
compile time) and `core` (the library-like core only, 3503 lines, no entry points: almost only frontend). All three
compile without diagnostics. [input-size/run.sh](input-size/run.sh): each CPU set runs the three variants in turn
(order reversed in round 2), 2 rounds, same options and counters as above, with the `performance` governor and perf
allowed (both restored afterwards: Pi `ondemand` and 4, 330M `ondemand` and 3). Pi 20:48-20:55 (last measurement start; a first start died
after 4 measurements when its ssh session was closed; restarted from scratch), 330M 21:31-21:37 (the first start
failed: Ubuntu 18.04's `setsid` has no `-f`). Summaries by [input-size/summarize.py](input-size/summarize.py) in
[input-size/pi/summary.txt](input-size/pi/summary.txt) and [input-size/330m/summary.txt](input-size/330m/summary.txt).

| Machine | Variant | 1 thread | Speedup, 4 threads | Memory misses per ki, 1 thread | ... 4 threads | Code fetches missing L1I / L2 per ki, 1 thread |
|---|---|---|---|---|---|---|
| Pi 4 | full | 0.524 | 2.57 | 11.2 | 17.8 | 38.8 (L1I refills) |
| Pi 4 | geometry | 1.868 | 2.36 | 9.3 | 17.2 | 52.0 |
| Pi 4 | core | 4.660 | 2.86 | 10.2 | 15.5 | 84.6 |
| i3-330M | full | 0.925 | 2.43 (2 cores 1.95) | 1.83 | 4.58 | 15.3 (from L3+) |
| i3-330M | geometry | 2.861 | 2.48 (1.94) | 1.67 | 3.99 | 21.4 |
| i3-330M | core | 6.654 | 2.72 (1.96) | 1.61 | 2.45 | 36.8 |

(Pi: memory misses are `l2d_cache_refill`, the L2 being its last level; 330M: `longest_lat_cache.miss`.)

- **A smaller input does not bring Compilation into the caches.** Single-thread memory misses stay at 9-11 per ki on the
  Pi and 1.6-1.8 on the 330M for every variant, and they grow with the thread count the same way (the 330M's `core`
  grows less). Scaling on 4 threads changes by -0.2 to +0.3, no consistent direction.
- **The smaller the input, the more instruction misses:** L1I refills per ki on the Pi go from 39 (full) to 52 and 85,
  and the 330M's code fetches that miss L2 from 15 to 21 and 37. A smaller compile is a larger share of clang's
  start-up and frontend code, which is as large or larger. The footprint is clang's code and fixed state, not the
  compiled source.
- These are local builds under the `performance` governor: compare the variants with each other. The full variant
  here scales 2.57x on the Pi against 2.25x for CI build 1259 under `ondemand` above; not looked into.

**Decided 2026-12-11: Compilation stays as it is,** documented as the exception to the cache budget
([web-benchmark-inputs.md](../../web-benchmark-inputs.md#keeping-the-footprint-in-cache),
[compilation-benchmark.md](../../compilation-benchmark.md#cache-footprint-2026-12-11)).

## Older clang versions (2026-12-11)

Why: whether an older, smaller clang would fit the Pi's cache better. Release binaries for aarch64 Linux from
github.com/llvm/llvm-project ([old-clang/get.sh](old-clang/get.sh); archive SHA256 in
[old-clang/sha256.txt](old-clang/sha256.txt)): 19.1.7 (the LLVM of the benchmark), 14.0.0 and 10.0.0 (both built by
Linaro). 14 and 10 need `libtinfo.so.5`, unpacked (not installed) from Ubuntu 22.04's arm64 `libtinfo5_6.3-2ubuntu0.4`.
These are separate compiler processes with their own build flags, not the benchmark: compare the versions with each
other. [old-clang/run.sh](old-clang/run.sh) with [old-clang/worker.sh](old-clang/worker.sh): each version compiles the
benchmark's source with its driver options (`-O3 -c -target x86_64-none-none`, plus `-std=gnu++17`, clang 19's
default, and `-nostdinc`); all three without diagnostics ([old-clang/check.csv](data.tar.xz)). 1 process on
CPU 0, then 4 on CPUs 0-3, each compiling in a loop for 25 s (throughput = compiles / time to the end of the last
one), under `perf stat`; 2 rounds, version order reversed in round 2; `performance` governor, perf allowed (restored to
`ondemand` and 4 afterwards; no throttling, 54.5 °C at the end). 22:15-22:24. Summary by
[old-clang/summarize.py](old-clang/summarize.py) in [old-clang/summary.txt](old-clang/summary.txt).

| clang | Processes | Compiles/s | Speedup | IPC per core | L1I refills per ki | L2 refills (memory) per ki | Bus accesses per ki |
|---|---|---|---|---|---|---|---|
| 19.1.7 | 1 | 0.525 | | 0.471 | 37.4 | 8.3 | 38.7 |
| 19.1.7 | 4 | 1.184 | 2.25 | 0.272 | 37.5 | 18.4 | 83.9 |
| 14.0.0 | 1 | 0.532 | | 0.536 | 32.7 | 6.4 | 30.0 |
| 14.0.0 | 4 | 1.271 | 2.39 | 0.324 | 32.9 | 14.3 | 65.3 |
| 10.0.0 | 1 | 0.553 | | 0.623 | 26.1 | 4.8 | 22.4 |
| 10.0.0 | 4 | 1.335 | 2.41 | 0.382 | 26.3 | 12.1 | 55.6 |

- **Older is smaller, but not small enough.** Clang 10 misses the L1I 30% less and goes to memory 43% less than 19
  single-thread, and runs at a higher IPC. With 4 processes it still reaches memory 12 times per 1000 instructions,
  2.5 times its single-thread rate, and scales 2.41x against 2.25x for clang 19.
- **Binary sizes** (`clang-<version>` files as extracted): 10.0.0 101.9 MB, 14.0.0 150.7 MB, 19.1.7 198.6 MB. They
  include every target backend (and possibly symbols); a compile runs only a part of it, and that part grew less than
  the whole (single-thread memory misses 4.8 to 8.3 per ki while the file doubled).
- **Throughput is about the same:** 0.525-0.553 compiles/s single-thread for all three; the older versions do less
  work per compile at -O3 or run it more efficiently, which offsets.
- Going back to clang 10 would gain about 0.15 in 4-core scaling on the Pi, cost a new LLVM build for every target and
  rebased scores, and make the benchmark an old compiler.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
