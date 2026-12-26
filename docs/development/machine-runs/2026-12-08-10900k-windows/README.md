# i9-10900K on Windows 10, clean install (2026-12-08)

The reference machine (normally Ubuntu, [reference-run.md](../../reference-run.md)) booted into Windows by the user:
the first full run of the same CPU on real Windows. Until now Linux and Windows were compared only under Wine
([parity-checks.md](../../parity-checks.md#linux-vs-windows-on-one-machine-2026-11-15)). An earlier run the same day
was discarded: it ran in a temporary Windows profile, with a broken user profile.

## Setup

| | |
|---|---|
| CPU | Intel Core i9-10900K (10 cores / 20 threads) |
| Memory | 64 GB |
| OS | Windows 10 Pro 22H2 (reported version 6.3.19045), clean install, pre-installed software removed |
| Power plan | Ultimate Performance (`powercfg /getactivescheme`: 486be9f2-…, "Κορυφαίες επιδόσεις") |
| Defender | Defender and real-time protection disabled through Group Policy |
| Before the run | `rundll32.exe advapi32.dll,ProcessIdleTasks` |
| Turbo | BIOS defaults, on (single-thread at about 5.1 GHz, below) |
| Build | CI build 1256 (Clang 21.1.0) |
| Command | `elpida-cli --iterations=10 --format=json --quiet --output=10900K.windows-clean.json` |

Files: [10900K.windows-clean.json](data.tar.xz), [windows.txt](windows.txt) (the commands' output, as
the user captured it), [spread.txt](spread.txt) (the output of
[scripts/reference/full-run-spread.py](../../../../scripts/reference/full-run-spread.py)).

## Scores (median of 10)

| | Score | Spread (max−min) | CV |
|---|---|---|---|
| Single-thread | 1370 | 0.33% | 0.11% |
| Multi-thread | 1170 | 1.99% | 0.57% |
| Total | 1266 | 1.00% | 0.27% |

- Multi-thread: iteration 1's ray tracing is 1.037 of the median, the rest within 0.3%; compilation spreads 1.0%.
  The first run starts with the turbo budget full (PL2), as in the boost tests on Linux
  ([multi-thread-redesign.md](../../multi-thread-redesign.md#4-boost-and-order)).
- Single-thread: under 1% except Regex (5.5%, 0.970–1.025, no single outlier), NBody iteration 5 (0.948) and SVG
  (2.0%).

## Against Linux, turbo on, same machine

The same build on Ubuntu with turbo on, run right after ([2026-12-08-10900k-linux-turbo-on](../2026-12-08-10900k-linux-turbo-on/README.md)).
Medians, Windows / Linux:

| | Windows | Linux | Windows / Linux | Wine, 2026-11-15 (same clock) |
|---|---|---|---|---|
| C++ Compilation MT | 37.479 | 41.0073 | 0.914 |  |
| multiThreadScore | 1169.53 | 1228.91 | 0.952 |  |
| Json Parsing ST | 1.40381e+08 | 1.45697e+08 | 0.964 | 0.950 |
| Svg Rasterization ST | 1.08241e+06 | 1.11774e+06 | 0.968 | 0.987 |
| totalScore | 1265.66 | 1299.15 | 0.974 |  |
| Regex (Boost) ST | 1.65579e+08 | 1.697e+08 | 0.976 |  |
| C++ Compilation ST | 3.45096 | 3.5169 | 0.981 | 0.96 |
| Tiled 3D Ray Tracing MT | 4.55412e+07 | 4.60062e+07 | 0.990 |  |
| RSA Decryption ST | 20122.1 | 20210.9 | 0.996 |  |
| singleThreadScore | 1369.75 | 1374.47 | 0.997 |  |
| NBody Simulation ST | 1.16461e+08 | 1.16853e+08 | 0.997 |  |
| Base64 Decode ST | 2.56533e+09 | 2.57283e+09 | 0.997 |  |
| Tiled 3D Ray Tracing ST | 4.47517e+06 | 4.48377e+06 | 0.998 |  |
| RSA Encryption ST | 689802 | 691039 | 0.998 |  |
| AES Encryption ST | 1.62737e+08 | 1.6291e+08 | 0.999 |  |
| Base64 Encode ST | 2.20484e+09 | 2.20697e+09 | 0.999 |  |
| Matrix multiplication (32x32) ST | 6.08879e+08 | 6.094e+08 | 0.999 |  |
| AES Decryption ST | 1.61166e+08 | 1.61206e+08 | 1.000 |  |
| Matrix inverse (4x4) ST | 8.93522e+08 | 8.93125e+08 | 1.000 | 0.982 |
| Zlib compression ST | 4.78232e+07 | 4.76351e+07 | 1.004 |  |
| Zlib decompression ST | 1.15762e+08 | 1.13642e+08 | 1.019 |  |
| XML Parsing ST | 3.0213e+08 | 2.95749e+08 | 1.022 | 0.991 |
| FFT calculation in place ST | 6.44668e+07 | 6.19947e+07 | 1.040 | 1.050 |

- **Single-thread is at parity overall (0.997).** Most benchmarks are within 0.5%. Windows is slower in JSON (3.6%),
  SVG (3.2%), Regex (2.4%) and compilation (1.9%), faster in FFT (4.0%), XML (2.2%) and Zlib decompression (1.9%).
  FFT and JSON agree with Wine; compilation, SVG and XML differ from it by 2–3%.
- **C++ Compilation multi-thread is 8.6% slower on Windows** (0.914), against 1.9% single-thread. Ray tracing
  multi-thread is 1.0% slower. So the gap grows with threads for compilation only. Analysed since (not the allocator,
  kernel time, huge pages or memory) — two parts:
  - **The Windows x64 calling convention**, a constant 2.5–2.8% at a fixed clock at every thread count: the Windows
    build runs 5.6% more instructions per compile, at least 69% of them code only that convention needs (saving
    `rsi`, `rdi` and `xmm6`–`xmm15`, home space frames, stack probes), about 14% more most likely its struct passing
    ([compilation-abi-t10900k-2026-12-09](../../spread-sweep-results/compilation-abi-t10900k-2026-12-09/README.md)).
    Wine shows the same part ([2026-12-09-10900k-wine](../2026-12-09-10900k-wine/README.md)).
  - **Windows itself at many threads**: 0 up to 5 threads, 1.1% at 10, 2.7% at 20, with its IPC dropping with two
    threads per core ([compilation-threads-wine-t10900k-2026-12-09](../../spread-sweep-results/compilation-threads-wine-t10900k-2026-12-09/README.md),
    [compilation-threads-t10900k-2026-12-08](../../spread-sweep-results/compilation-threads-t10900k-2026-12-08/README.md)).
  Turbo widens the total from 5.4% at a fixed clock to 8.6%. Both parts are the platform's: the source is the same,
  so the benchmark measures them as it should. mimalloc's fixed TLS slot would recover 0.26% at one thread only
  ([mimalloc-fixed-tls-t10900k-2026-12-09](../../spread-sweep-results/mimalloc-fixed-tls-t10900k-2026-12-09/README.md));
  not adopted.
- This difference makes the multi-thread score 4.8% and the total 2.6% lower on Windows.

## Against the Linux base scores

Each single-thread median over its Linux base score (turbo off, 3.7 GHz). The compute-bound benchmarks (AES, Base64,
NBody, RSA, ray tracing) are 1.369–1.377, median 1.376: the clock ratio, 5.09 GHz (5.1 GHz single-core
turbo). The others relative to that median:

| Benchmark | Windows turbo / Linux base | / 1.376 | Wine, 2026-11-15 (Windows / Linux, same clock) |
|---|---|---|---|
| C++ Compilation | 1.324 | 0.963 | 0.96 |
| Json Parsing | 1.327 | 0.965 | 0.950 |
| Svg Rasterization | 1.335 | 0.970 | 0.987 |
| Regex (Boost) | 1.343 | 0.976 | |
| Zlib compression | 1.381 | 1.004 | |
| XML Parsing | 1.397 | 1.015 | 0.973 (0.991 after the memset fix) |
| Zlib decompression | 1.405 | 1.021 | |
| FFT | 1.434 | 1.042 | 1.050 |

Two effects are mixed: Windows against Linux, and turbo against a fixed clock (cache and uncore do not scale with
the core clock in the same way for every benchmark). Compilation, JSON and FFT agree with Wine; SVG and XML differ
by 2–4%. The section above separates the two.

Multi-thread: compilation 1.151, ray tracing 1.187 of the Linux base (turbo off).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
