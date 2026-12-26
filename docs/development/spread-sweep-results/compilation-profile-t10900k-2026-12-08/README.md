# C++ Compilation: per-function profile, Linux against Windows (i9-10900K, 2026-12-08)

The hardware counters ([compilation-threads-t10900k-2026-12-08](../compilation-threads-t10900k-2026-12-08/README.md#hardware-counters))
showed that Windows runs 5–7% more instructions per compile. This profile looks for where they are: one thread of
C++ Compilation (CopyInput) on core 2, sampled every 1,000,000 instructions and then every 1,000,000 cycles, on the
same CI build (1256) on both systems.

## Setup

- Machine: the i9-10900K test box, turbo off on both systems (fixed 3.7 GHz), the same build.
- Linux: `perf record -e instructions -c 1000000` (then `-e cycles`) `-- taskset -c 2 ./Benchmarks/compilation-benchmarks
  --index=0 --concurrency-mode=CopyInput --affinity=2 --microtask-duration=10`, exported with
  `perf report --stdio -n --no-children --no-demangle --sort dso,sym --percent-limit 0 -F overhead,sample,dso,sym`.
  Files in [linux/](data.tar.xz): `instructions.txt`, `cycles.txt`, `results.csv`.
- Windows: [wpr-sample-runs.ps1](../../../../scripts/parity/compilation/wpr-sample-runs.ps1) `prof-win wpr-sample.wprp 10`
  with [wpr-sample.wprp](../../../../scripts/parity/compilation/wpr-sample.wprp) (WPR samples on the counter overflow,
  `tracerpt` decodes the trace), `--affinity=4` (core 2), boost mode 0 for the test (restored to 2 after, checked:
  ray tracing single-thread 4.47 M), nobody signed in, 60 s after the previous run.
  [wpr-profile.py](../../../../scripts/parity/compilation/wpr-profile.py) maps the samples to functions with the
  executable's COFF symbols (`llvm-nm -n compilation-benchmarks.exe`). Files in [windows/](windows/):
  `instructions.txt`, `cycles.txt` (with the samples per thread at the top), `results.csv`, `traces.tar.xz` (the
  decoded traces).
  The first attempt used the `SampledProfile` keyword: WPR ignored the counter and sampled on its 1 ms timer
  (`CollectionStart` source `Timer`), so it was discarded; the `PmcProfile` keyword samples on the counter
  (`PmcCounterProf` events, source `InstructionRetired` / `UnhaltedCoreCycles`, interval 1,000,000).
- Comparison: [profile-compare.py](../../../../scripts/parity/compilation/profile-compare.py), output in
  [compare-instructions.txt](compare-instructions.txt) and [compare-cycles.txt](compare-cycles.txt). Functions are
  matched by demangled name (`long long` read as `long`: `size_t` is `unsigned long` on Linux and `unsigned long long`
  on Windows, so the mangled names differ). Events per compile are samples x 1e6 / (result x 10 s); setup is included
  on both, and the measured run is a little longer than 10 s, so the absolute numbers are approximate and only the
  differences are used.

## Results

| | Linux | Windows | W / L |
|---|---|---|---|
| Result (instructions run) | 2.637 | 2.593 | 0.983 |
| Result (cycles run) | 2.636 | 2.592 | 0.984 |
| Instructions per compile (M) | 1583.5 | 1694.5 | 1.070 |
| Cycles per compile (M) | 1484.8 | 1570.7 | 1.058 |
| Cycles per compile without the start gate (M) | 1482.9 | 1532.8 | 1.034 |

The instruction ratio is the counters' (1.072 at one thread).

By kind of code (M per compile):

| | Instructions L | W | W − L | Cycles L | W | W − L |
|---|---|---|---|---|---|---|
| LLVM, Clang | 1469.1 | 1568.2 | +99.1 | 1369.8 | 1416.3 | +46.5 |
| Allocator (mimalloc) | 40.9 | 56.4 | +15.5 | 61.0 | 67.7 | +6.7 |
| libc `mem*`, `___chkstk_ms` | 54.1 | 47.9 | −6.2 | 30.3 | 30.8 | +0.5 |
| Kernel | 0.0 | 3.4 | +3.4 | 0.0 | 3.7 | +3.7 |
| Start gate (`ExecuteConcurrent`, `ThreadProcedure`) | 0.1 | 1.9 | +1.9 | 1.9 | 37.9 | +36.0 |
| Other modules, unknown, other | 19.3 | 16.7 | −2.6 | 21.8 | 14.3 | −7.5 |

(The Linux profile has no kernel samples: `perf` recorded user space only. Windows sampled both, so the kernel row
is Windows' kernel time and not a difference; the counters showed kernel time negligible on both.)

- **The extra instructions are in the compiler itself**: +99 M of the +111 M per compile are in LLVM and Clang code.
  The functions sampled on both sides run +6.6% more instructions (1373 → 1464 M). The kernel (+3.4 M) and libc
  (−6.2 M) are small; the allocator adds +15.5 M (`mi_new` +10, `mi_free` +5, `mi_malloc_aligned`, `__h_malloc` and
  `mi_cfree` only on Windows, against `mi_free_small`, `mi_new_aligned` and `malloc` only on Linux: the two builds
  inline mimalloc's paths differently).
- **The profile is flat and the two builds inline differently, so a function-by-function answer is not possible at
  this sampling rate.** The 34 functions with 100 or more samples on both sides cover 16% of the instructions (259 of 1584 M,
  +7.8% on Windows); their W / L ratios spread from −23% to +88% (weighted 25th–75th percentile −13% to +16%),
  beyond the sampling noise (about ±10% at 100 samples), which is what differences in inlining look like. Four of them
  carry the gap of that set: `mi_new` +74%, `FoldingSetBase::FindNodeOrInsertPos` +75%, `mi_free` +88%,
  `ScalarEvolution::getRangeRef` +28%, with `FoldingSet<SCEV>::NodeEquals` 4x (0.76 → 3.16 M) and
  `hash_combine_range_impl` +3 M: longer FoldingSet bucket chains or more lookups on Windows. The static size of the
  hot functions is mostly close on both (most within ±10%; [static-size.py](../../../../scripts/parity/compilation/static-size.py), [static-size.txt](static-size.txt)), and Windows' prologues save two more registers (`rsi`, `rdi`
  are callee-saved in the Win64 ABI: 16 push/pop against 12 in most functions) and call `___chkstk_ms` for large
  frames (2.1 M instructions). That fits a gap spread over the whole compiler, but this profile does not prove it.
- **The cycles gap in the compiler is smaller than the instruction gap** (+4.1% against +6.6% in the functions on both
  sides): Windows' code runs at a slightly higher IPC at one thread, as the counters showed (IPC W / L 1.012).

## The start gate spins on a shared processor

The cycles profile shows 36 M cycles per compile on Windows in two `pause` loops with almost no instructions: the
coordinator's wait in `Benchmark::ExecuteConcurrent` (`while (startGate.ready < threads) CpuPause();`, address
`0x14005fab2`) and the workers' wait in `ThreadTask::ThreadProcedure` (`while (!startGate.go) CpuPause();`,
`0x14008ad42`). With `--affinity=4` every thread of the process runs on processor 4, so a spinning thread holds the
processor until its time slice ends while the thread it waits for cannot run. The samples per thread
([windows/cycles.txt](data.tar.xz)) show it in the first 0.23 s:

| From (s) | To (s) | Thread | Samples | Where |
|---|---|---|---|---|
| 0.002 | 0.088 | 1364 (main) | 313 | gate wait in `ExecuteConcurrent` |
| 0.088 | 0.135 | 7056 | 173 | gate wait in `ThreadProcedure` |
| 0.135 | 0.228 | 1364 (main) | 345 | gate wait in `ExecuteConcurrent` |
| 0.229 | 0.322 | 1444 (worker) | 344 | 172 in the gate wait, then the compile |
| 0.322 | 11.087 | 1444 (worker) | 39 510 | the compile |

About 0.23 s of spinning, all before the worker starts its timer (it times `_taskToRun->Run()` after the gate opens,
and the coordinator blocks in `join` once it has opened it), so **it does not change the result**. It is wasted time
when a benchmark's threads share processors (an affinity with fewer processors than threads, or a busy system); on
Linux the same waits cost 1.9 M cycles per compile (the scheduler switches sooner). Reported here only; the gate is
the user's code.

## Conclusion

At one thread on Windows the compile runs 7% more instructions, almost all in LLVM and Clang code and spread over the
compiler rather than in one place, with a small part in the allocator (mimalloc's paths are inlined differently) and
the kernel. Windows' slightly higher IPC hides most of it (result −1.7%). The cause is in the code the two builds
run, not in the operating system's services; the likely candidates are the Win64 ABI (two more callee-saved
registers, stack probes) and different inlining, with some data-dependent work in LLVM's hash tables
(`FoldingSet`), but per-function sampling at this rate cannot separate them.

Follow-up: mimalloc's fixed TLS slot on Windows (`MI_TLS_MODEL_FIXED`) removes 5 M instructions per compile and gives
+0.26% at one thread, nothing visible at 20; not worth it, not adopted
([mimalloc-fixed-tls-t10900k-2026-12-09](../mimalloc-fixed-tls-t10900k-2026-12-09/README.md)).

Verified: the extra instructions are the Windows x64 calling convention (at least 69% are instructions only it needs,
about 14% more most likely its struct passing), measured with precise samples of both builds on one machine
([compilation-abi-t10900k-2026-12-09](../compilation-abi-t10900k-2026-12-09/README.md)).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
