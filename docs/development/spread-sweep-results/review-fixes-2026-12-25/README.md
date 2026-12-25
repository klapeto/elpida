# Fixes from the review of MR !62, and how they were checked (2026-12-25)

A code review of `final-benchmark-set` against `staging` (MR !62) reported correctness issues, leftovers and departures
from the repo's code standards. This record lists what changed and how each change was checked, so it is clear which
results the fixes can and cannot move.

## Changes

**Structs to classes.** The repo uses classes, not structs. The MR's structs became classes with private `_members`
and getters, following `include/Elpida/Core/TaskInfo.hpp`:

| Was a struct | Now |
|---|---|
| `CpuAvailability` | A class in its own `CpuAvailability.hpp/.cpp` |
| `StartGate` | A class in its own `StartGate.hpp`, with `CheckIn`, `WaitUntilOpen`, `WaitForCheckIns` and `Open` |
| The parallel zlib and spectrogram counters | Classes with `TakeNext()` |
| The tiled ray tracing and SVG tile states | Classes with `TryTake()` and `Release()` |
| `Base64DecodeTable` | A class |
| Windows `CpuRateControlInformation` | A class, same layout, with a size `static_assert` |
| `CpuidRegisters` | A class |
| `elpida-affinity-test`'s `Options`, `Stats` and `Row` | Classes |

Two sets of structs were left as they are:
- the structs in `CompilationBenchmarkSource.cpp`, which is the compilation benchmark's input;
- the structs that were already on `staging`.

**Correctness fixes:**
- **Harmonic-mean guard:** `Benchmark::ExecuteConcurrent` throws if a thread measured no time. Before, a time of 0 or
  below made a rate of infinity or below zero.
- **Start gate:** a duplicated `ThreadTask` is no longer part of the start gate, which it could outlive.
- **SQLite:** `SqliteTask::Prepare` now finalizes its two insert statements if an insert throws. Before, a failure
  there left them open, and the database leaked because `sqlite3_close` fails while a statement is open.
- **Route finding:** `RouteFindingTask::Prepare` parses a NUL-terminated copy of the road network. Before, it relied
  on the embedded document ending in a newline.
- **Typo:** "processes" became "processed" in the XML result description.

**Leftovers removed:**
- the unused full-run instance files `AesGcm`, `RayTracing`, `SvgRasterization` and `ZlibCompression`, which the
  CMake glob still compiled;
- the empty `CancellationToken.cpp`;
- the commented-out gcc-9 lines in the top `CMakeLists.txt`;
- a commented-out `return` in `Benchmark.cpp`.

**Code standards:**
- **Naming:** `BUFFER_SIZE` became `BufferSize`, and `enable_lfh_all_heaps(void)` became
  `EnableLowFragmentationHeaps()`.
- **Type aliases:** the new tiled, parallel zlib and spectrogram headers use the project's `Vector`, `SharedPtr` and
  `UniquePtr` aliases.
- **One class per file:** chess's `NullBuffer` and `CoutRedirect` moved to their own headers.
- **Duplicate code:** the CPU-list parser that the Android glue duplicated is now one function,
  `CpuAvailabilityLoader::CountCpuListFile`.
- **License headers:** added to six SVG files that had none.
- **Stray line:** removed a separator line from `StringBuffer.hpp`.
- **Doc-comment styles:** left mixed. `staging` itself uses both `///` (18 places) and `/** @brief */` (14 places), so
  there is no single convention to follow.

**Repository:**
- **Personal files:** seven files the MR had changed are back to their `staging` content in the MR: `.idea/cmake.xml`,
  `editor.xml`, `vcs.xml`, `runConfigurations/elpida_qt.xml`, the Mobile `DotSettings.user`,
  `deploymentTargetSelector.xml` and `problems.md`. The owner's working copies are unchanged.
- **`docker/cross.patch`:** new in the MR; untracked and ignored.
- **`elpida-affinity-test`:** no longer installed, so the release packages don't ship it. See
  [single-thread-affinity.md](../../single-thread-affinity.md#measuring-the-difference-elpida-affinity-test).

**Tiled SVG on many threads:** each group of up to 64 threads now gets its own canvas of the image, so no machine runs
out of free tiles or crowds one counter. The tiles stay 16x16. 8x8 tiles were tried first and dropped; see
[svg-tiles-2026-12-25](../svg-tiles-2026-12-25/README.md) and
[svg-groups-2026-12-25](../svg-groups-2026-12-25/README.md), which also has the new base scores.

## Checks

**Builds:** in the CI images (`scripts/docker/ci-build.sh`), x86_64 Linux and x86_64 Windows. Neither added any
warning outside vendored code.

**Android:** the local Android image cannot build the app: its MAUI .NET workload is missing, which also failed the
builds of 2026-12-17 and 2026-12-21. The changed native file
(`apps/Elpida.Mobile/.../Native/Elpida.cpp`) was compiled on its own with the CI compiler and flags
(`-fsyntax-only`), and passed. The first full Android build of these changes will be CI's.

**Same code: function by function against the CI package of build 1267.** The benchmark sources of build 1267 are
those of HEAD before these fixes. Every function of every benchmark executable was compared after `objdump -d`, keyed
on its mangled name, with addresses normalised. The script is [funcdiff.py](funcdiff.py).

Keying on mangled names matters. The first version keyed on demangled names, and so compared only one of each
constructor and destructor variant. It reported the SQLite destructor as identical when it was not.

Only these functions differ:

- **The two start-gate call sites:** `Benchmark::ExecuteConcurrent` and `ThreadTask::ThreadProcedure`.
  - Both make the same atomic operations with the same ordering. In both, a loop now reads its pointer or thread count
    once instead of on every spin.
  - Both run before the threads are released, so none of it is timed.
  - `ExecuteConcurrent` also carries the new zero-time check.
- **`ThreadTask::DoDuplicate`:** the duplicate is not part of the gate.
- **`TiledSvgImage::TiledSvgImage`:** the tile size. This was the 8x8 build; the canvas groups that replaced it
  restructured the tiled SVG classes and were compared separately ([svg-groups-2026-12-25](../svg-groups-2026-12-25/README.md)).
- **`RouteFindingTask::Prepare`:** the NUL-terminated copy.
- **`SqliteTask::Prepare`:** finalizing on the error path.
- **One new exception string.**

Everything else is identical, instruction for instruction: every benchmark task, all the struct-to-class changes in
benchmark code, the chess helpers, the XML parser and Base64.

**OpenSSL in the local build.** The comparison exposed a stale library: the local build directory still had the
OpenSSL built on 2026-12-14 at `-O0`, which the incremental build never rebuilt after the fix. Local SHA-256 ran at
about 208 MB/s. Deleting `extern/openssl-install` and `extern/openssl-prefix` and rebuilding made the encryption
executable identical to CI's, OpenSSL included: 9207 functions, none different. CI builds from scratch and was never
affected.

**Runs (local 13600K, old build 1267 against new):**
- **Multi-thread:** spectrogram, parallel zlib, tiled SVG and tiled ray tracing on 12 pinned threads were within 0.4%
  of each other (before the tile change).
- **Single-thread:** SQLite, route finding, chess, SHA-256 and XML were within run-to-run noise.
- **Tools:**
  - `elpida-affinity-test` parses its options, rejects bad ones and writes its CSV.
  - The CPU restriction warning still fires under `taskset -c 0-3` ("4 of the 20 logical processors").

## A fix that was wrong: finalizing every SQLite statement

The first SQLite fix changed the destructor: finalize every statement of the connection
(`sqlite3_next_stmt`), then close. The new build's SQLite benchmark then printed its result but never exited. Run
under gdb and interrupted after 15 s, it was spinning in mimalloc's heap cleanup at exit (`mi_process_done`,
`mi_theap_collect_ex`).

`sqlite3_next_stmt` also returns the statements SQLite's FTS5 full-text table prepares for itself. The destructor
finalized those behind FTS5's back, and `sqlite3_close` then had FTS5 free them a second time. That corrupted the
heap.

The fix that shipped leaves the destructor as it was and finalizes the two local statements in `Prepare` where an
exception would skip them. With it, the benchmark exits normally (2.0 s for a 2 s run) and gives the same result as
build 1267.
