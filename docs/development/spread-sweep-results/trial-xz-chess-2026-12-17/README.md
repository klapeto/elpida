# Trial of Xz decompression and Chess search (2026-12-17)

The two candidates of [candidates-2026-12-16](../candidates-2026-12-16/README.md) that differed most from the
20-benchmark set, added to Elpida as real benchmarks for a trial: whether they build and run identically on every
target, load on Windows XP, are stable, and still differ from the set once built by the project's parity rules. The
set becomes 22 single-thread benchmarks while the trial lasts. Nothing here is final.

## What was added

Choices made by the user: submodules, a new Games group, the search on the measured thread, `IS_64BIT` on every target.

- **Xz decompression** (Compression group, index 3): liblzma 5.8.1 (`extern/xz`, submodule at `v5.8.1`) decompresses
  `Assets/XzDecompressionInput.xz`, the tar of the Zlib decompression input compressed with `xz -6` (291,376 bytes,
  1,249,280 decompressed; [Assets/README.md](../../../../src/Benchmarks/Compression/Assets/README.md)). One
  `lzma_code()` call into a preallocated buffer per iteration, the decoder initialized again on the same `lzma_stream`
  (liblzma keeps its 8 MiB dictionary buffer, so the timed loop does not allocate it). Allocations go through the
  task data's allocator, as zlib's do. The rate is in compressed bytes, as Zlib decompression and FLAC decoding.
- **Chess search** (new Games group, `games-benchmarks`, index 0): Stockfish 11 (`extern/stockfish`, submodule at
  `sf_11`), the last release with only the classical evaluation. Its 42 bench positions from real games (the Chess960
  ones left out) searched to depth 10 with a 4 MB hash table; each pass clears the hash table and histories first.
  Rate in positions per second.
  - The search runs on the measured thread: the task does `ThreadPool::start_thinking()`'s setup itself (public
    members only) and calls `MainThread::search()`. Stockfish's own pool thread is created and stays idle. On Windows a
    new thread does not inherit the creating thread's affinity, so a search on Stockfish's thread would have run
    unpinned there. No change to Stockfish's source.
  - Each pass must search 1,208,996 nodes; any other count throws (different work on some target). i386 and x86_64
    match.
  - Stockfish keeps its state in globals, so a second concurrent instance (a multi-thread run of the executable)
    throws instead of racing.
  - Its `info` lines and best move go to `std::cout`, which the task points at a discarding buffer while it runs.
- Full-run entries `Xz decompression` and `Chess search` (single-thread only) with **provisional** base scores from
  this trial ([BenchmarkBaseScores.hpp](../../../../apps/Application/BenchmarkBaseScores.hpp)).
- Build and parity settings of Stockfish: [third-party-libraries.md](../../third-party-libraries.md#libraries-of-the-trial-benchmarks-2026-12-17).
  liblzma (removed with Xz decompression, 2026-12-18) was built with its own CMake (`add_subdirectory`,
  `EXCLUDE_FROM_ALL`): LZMA1/LZMA2 decoders only, `XZ_THREADS no`, no tools, NLS, docs or sandbox; the same C code on
  every target through `XZ_ASM_I386 OFF` (assembly CRC on i386 Linux/MinGW by default), `XZ_CLMUL_CRC`,
  `XZ_ARM64_CRC32` and `XZ_LOONGARCH_CRC32` off (CRC instructions chosen at runtime), `LZMA_RANGE_DECODER_CONFIG=0`
  (not the x86-64 inline assembly range decoder), `LZMA_LZ_DECODER_CONFIG=1` (`memcpy` in `dict_repeat`, not the SSE2
  copies upstream picks on x86) and `TUKLIB_FAST_UNALIGNED_ACCESS ON`; its include directory added as a
  `$<BUILD_INTERFACE:...>` (the target's install export refuses a source path). Notices and the spread sweep list had
  both while the trial lasted.

### Differences from the candidates

The candidate builds ([candidates-2026-12-16](../candidates-2026-12-16/README.md)) were not parity-clean:

- liblzma used SSE2 copies in `dict_repeat` on x86 (`LZMA_LZ_DECODER_CONFIG` 2) and `memcpy` elsewhere, and on i386
  the assembly CRC (`XZ_ASM_I386`, on by default). Now `memcpy` and the table CRC on every target.
- Stockfish was built with `IS_64BIT` on 64-bit targets only. Now on every target: the Prescott searches about 5%
  slower (13.11 positions/s against 13.76).
- The candidate xz called `lzma_stream_buffer_decode()`, which allocates the decoder every iteration.

## Checks

- **Builds** (CI images, `scripts/docker/ci-build.sh`, `-DELPIDA_ENABLE_QT=OFF`): x86_64, i386, aarch64,
  arm-linux-gnueabihf and riscv64 Linux; i386, x86_64 and aarch64 Windows. Windows needed `-UUNICODE -U_UNICODE` for
  the Stockfish target: its Windows calls pass narrow strings. The only duplicate-symbol warnings are the expected
  `__strtod`/`__mingw_strtod` (aarch64 Windows). **Android was not built**: the local Android image stops at the .NET
  workload restore before the native part.
- **Parity** (`scripts/parity/disasm-parity.py report`, all eight targets): 0 violations for both. Chess was also
  checked from `MainThread::search()` and `Thread::search()` as roots, because the task reaches them through a virtual
  call the tool cannot follow: about 400-440 functions per target, 0 violations.
- **Windows XP** (i386): the imports of `games-benchmarks.exe` and `compression-benchmarks.exe` contain no Vista or
  later API. `games-benchmarks` adds Win32 events, semaphores, file mapping (winpthreads, Stockfish's tablebase code)
  and old msvcrt functions to what `compression-benchmarks` imports, all present on XP. Run on the XP laptop
  (2026-12-18, below): all 26 results.
- **Platform code in the timed loop** (chess, perf on the 10900K, [10900k/chess-dso.txt](10900k/chess-dso.txt),
  [10900k/chess-symbols.txt](10900k/chess-symbols.txt), [10900k/chess-children.txt](data.tar.xz)): 99.4%
  of samples in the executable, 0.05% in glibc. Formatting Stockfish's output about 0.05%, clearing the hash table
  (`memset` and its thread) 0.14%.

## Runs

Build: this working tree (commit 2691fb30 plus the trial), local CI-image builds, Elpida 0.0.1.1000, clang 21.1.0.

- **10900K** ([run-10900k.sh](run-10900k.sh)): turbo off, `performance`, `perf_event_paranoid` 0 for the profile (4
  again after). 10 full CLI runs, then 15 pinned runs of each (CPU 0, 5 s), then the chess profile.
  - First session 16:26-17:13 ([10900k-first](data.tar.xz)): its CLI was built before the full-run entries were
    added, so the full runs have only the 24 existing results (medians within 1.7% of their base scores). Its pinned
    runs and profile are valid.
  - Second session 17:22-18:10 ([10900k](10900k/)), with the entries: the provisional base scores.
- **13600K** (P-core CPU 0 x86_64 and i386, E-core CPU 12 x86_64, desktop idle) and **Prescott** (i386), 16:27-16:32:
  [run-cores.sh](run-cores.sh), 5 rounds pinned, 5 s.

### Full runs on the 10900K (second session)

| Benchmark | Median of 10 | Spread (max-min over median) |
|---|---|---|
| Xz decompression | 18,221,550 B/s (compressed; 78.1 MB/s decompressed) | 0.27% |
| Chess search | 82.576 positions/s | 0.66% |

These medians are the provisional base scores. The other 24 results are within 0.7% of their base scores (largest
spread parallel zlib compression single-thread, 12.2%, as in the reference sessions), so this build matches the CI
package of the reference session. Pinned runs (15): xz 0.66% spread, chess 0.45%.

### Overlap with the 20-benchmark set

[analyze.py](analyze.py) (method of [overlap-2026-12-16](../overlap-2026-12-16/README.md), the 20 benchmarks' data
from that record; the 10900K values from the first session's pinned runs). Output: [analyze.txt](analyze.txt).

| | 10900K / P | E / P | Prescott / P i386 | Nearest current benchmark | Candidate (2026-12-16) |
|---|---|---|---|---|---|
| Xz decompression | 1.250 | 1.233 | 1.692 | PNG decoding 8.2 (zlib decompression 9.5) | PNG decoding 9.8 (zlib 15.7) |
| Chess search | 1.170 | 1.251 | 0.977 | FLAC decoding 7.9 (JavaScript 12.6) | FLAC decoding 8.0 |

Nearest-neighbour distance within the 20 current benchmarks: median 7.3%, range 3.3-17.9%. Spread of the 5 runs on
every core at most 0.66%.

## Celeron M on Windows XP (2026-12-18)

One full run by the user on the laptop of [celeron-m-2026-12-14](../celeron-m-2026-12-14/README.md) (Celeron M
1.40 GHz, Windows XP SP3), with this trial's `i386-w64-mingw32` build packaged as the CI's `Package Cli` (a Qt-enabled
build as in CI, `bin` without `libpng*`, the DLLs and `elpida-qt.exe`; zip sha256
`0e7ffeb7d3584bc0d499725c1b7d456b2eab144e519cf0a9a0cfceee57d3062c`). Result: [celeron-m/full-run-trial.json](data.tar.xz)
(its file date is the laptop's clock). All 26 results present, no failure. Single-thread score 171.5 over 22
benchmarks (169 over 20 with build 1262), multi-thread 12.4.

Against the base scores (`../celeron-m-2026-12-14/relative.py`): **Xz decompression 273.8** (1.60x the single-thread
geometric mean), next to Zlib decompression (271.4, 1.58x); **Chess search 163.8** (0.96x), between SQLite and ECDSA.
The other results match the 2026-12-14 run within about 1%, except FLAC decoding (118 against 131): its base score rose
with the BSR change of 2026-12-15, and this build has that code.

With the Celeron M as a fourth comparison (Celeron M / P-core i386; [analyze-cm.txt](analyze-cm.txt)):

| | 10900K / P | E / P | Prescott / P i386 | Celeron M / P i386 | Nearest current benchmark |
|---|---|---|---|---|---|
| Xz decompression | 1.250 | 1.233 | 1.692 | 1.890 | Zlib decompression 8.2 (parallel zlib 16.9) |
| Chess search | 1.170 | 1.251 | 0.977 | 1.328 | XML Parsing 11.6 (JavaScript 11.8) |

Nearest-neighbour distance within the 20 current benchmarks with four comparisons: median 11.0%, range 4.4-19.7%.

## Decision (2026-12-18)

The user kept **Chess search** and dropped **Xz decompression**: xz ranks the cores like Zlib decompression once the
Celeron M is included, so it repeats what the set already measures. Xz decompression was removed entirely (benchmark,
full-run entry, `extern/xz` submodule, input asset, notice). The set is 21 single-thread benchmarks. Chess search's
provisional base score (82.575887) was replaced by 82.698511 from the reference session of
[2026-12-18](../../reference-runs/2026-12-18/README.md) (CI build 1265, 40 runs). The data above stays as measured.

## Findings

- **Both are parity-clean, stable and load on XP (by imports).** The search does identical work on 32-bit and 64-bit
  x86, checked by its node count.
- **With the Celeron M, xz is the closest pair in its group and chess an average one.** xz ranks the four
  comparisons like zlib decompression (8.2%, below the set's median of 11.0%): on old cores the two LZ decompressors
  gain together. Chess is 11.6% from XML parsing, about the median.
- **They still add only moderately (three comparisons).** Built by the parity rules, xz is 8.2% from PNG decoding and chess 7.9% from FLAC
  decoding, about the set's own median of 7.3%. xz moved closer to the zlib benchmarks (9.5%, from 15.7%) mostly through
  the Prescott, which now gains more on it (1.692 against 1.518 relative to the P-core). The comparisons are all
  Intel cores; no AMD or ARM core is reachable from this office.
- **Closed (2026-12-18):** the CI built every target, Android included, and the reference session measured Chess
  search's base score.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
