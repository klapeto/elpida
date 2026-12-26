# Celeron M on Windows XP (2026-12-14)

The oldest CPU and OS the 20-benchmark set has run on so far: one full run by the user on a laptop with an Intel
Celeron M 1.40 GHz (Pentium M core, Banias or Dothan: SSE2, no SSE3, one core, no Hyper-Threading), 480 MB of RAM,
Windows XP SP3 with the Legacy Update updates. Build: CI package of `i386-w64-mingw32`, Elpida 0.0.1.1262 (clang
21.1.0), default settings. The user first reported the laptop as a Celeron Northwood; the result's CPU name says
Celeron M.

- [full-run-1262.json](data.tar.xz): the result as `elpida-cli` wrote it.
- [relative.py](relative.py): per-benchmark scores against the base scores (10900K = 1000) and their ratio to the
  geometric mean of the block; [relative.txt](relative.txt) is its output.

## Result

All 24 results present, no failure. Single-thread score **169**, multi-thread **12.5**, total 45.9.

| Single-thread | Score | / geomean |
|---|---|---|
| Physics simulation | 83 | 0.49 |
| Tiled Svg Rasterization | 87 | 0.52 |
| Tiled 3D Ray Tracing | 109 | 0.65 |
| Spectrogram | 119 | 0.70 |
| FLAC decoding | 131 | 0.77 |
| Photo filters | 149 | 0.88 |
| JPEG decoding | 150 | 0.89 |
| SQLite | 160 | 0.95 |
| ECDSA P-256 signing | 177 | 1.05 |
| C++ Compilation | 182 | 1.08 |
| Route finding | 184 | 1.09 |
| Json Parsing | 192 | 1.14 |
| JavaScript | 193 | 1.14 |
| PNG decoding | 202 | 1.20 |
| AES-256-GCM | 211 | 1.25 |
| XML Parsing | 212 | 1.26 |
| Regex (Boost) | 216 | 1.28 |
| SHA-256 | 222 | 1.32 |
| Zlib decompression | 271 | 1.61 |
| Parallel zlib compression | 315 | 1.87 |

Multi-thread (one thread on one core against the 10900K's 20): Tiled SVG 8.0, Tiled RT 9.2, C++ Compilation 14.4,
parallel zlib 22.9; the same order as their single-thread results.

## Reading

- **Floating-point and vector work is lowest, integer and branchy work highest** (a factor of 3.8 between physics and
  parallel zlib). This fits the Pentium M: its SSE units are 64 bits wide (a 128-bit SSE2 instruction takes two
  passes) with a low double-precision throughput, while its integer IPC at its clock was high (it matched 3 GHz
  Pentium 4s on integer work).
- **No x87 fallback in the build:** a disassembly of the `i386-w64-mingw32` benchmark executables of the working tree
  (`scripts/docker/ci-build.sh i386-w64-mingw32`, the same tree as 1262 apart from uncommitted docs) counts
  x87 arithmetic (`fadd`/`fsub`/`fmul`/`fdiv`/`fsqrt`) against SSE2 scalar double (`addsd`/`subsd`/`mulsd`/`divsd`/
  `sqrtsd`): math-benchmarks 3 / 505 (plus 1849 packed), image-benchmarks 19 / 621, audio-benchmarks 4 / 171. The
  x87 instructions are only in hwloc (`hwloc_compare_values`, XML export), libunwind and the SVG path parser
  (`SvgPathGenerator::ParsePathData`, while building the input, not in the measured loop); physics, spectrogram and
  ray tracing are SSE2 only. So the low floating-point results are the CPU, not the build.
- A Pentium 4 (Prescott) has the same instruction sets (plus SSE3, unused by the build) on a different core: its run
  would show whether the pattern follows the core, as expected, or the build. Done later the same day with the Linux
  i386 build ([prescott-2026-12-14](../prescott-2026-12-14/README.md)): the pattern follows the core.

## Earlier run on the same laptop

`CeleronM.json` in the repository root (not tracked): a local build (0.0.1.1000) of the previous set of 36 results,
scores on the scale before ×1000. Not comparable result by result with this run.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
