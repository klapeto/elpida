# Baseline against x86-64-v3, full runs on the 10900K, 2026-12-11

Why: first step of the planned ISA-level scores (compiler flags only; the full run would run the baseline set and the
highest ISA level the CPU and OS support). This measures what `-march=x86-64-v3` (AVX2, FMA, BMI1/2, F16C, MOVBE)
does to every full-run benchmark, compared with the current x86_64 baseline.

**Builds** ([build.sh](build.sh)), local, the same llvm-mingw toolchain (clang 21.1.8) and sources (commit df580c38
plus the working tree), x86_64 Linux, Release, CLI only:
- `base`: as committed (`-march=x86-64 -mtune=generic -mno-sse3 ... -mno-cx16`).
- `v3`: the same with only that x86_64 parity line replaced by `-march=x86-64-v3 -mtune=generic` (test-only variant).
  The other parity flags stay, `-ffp-contract=off` included, so no FMA is formed from `a*b+c`.
- Affected by the flag: Elpida's code, the libc++ templates compiled into it, and the libraries built in this CMake
  project (OpenSSL `no-asm`, zlib, libpng, mimalloc, musl-lite). Not affected: the prebuilt LLVM 19.1.7 libraries of
  the Compilation benchmark and `libc++.a`/compiler-rt, at the baseline in both builds.
- Check: AVX2/FMA/BMI instructions (`%ymm`, `vfmadd*`, `shlx`, `andn`, `tzcnt`, `movbe`, ...) in every v3 benchmark
  executable (335 in StdLib to 2,983 in Compilation), none in base except LLVM's BLAKE3 (`llvm_blake3_hash_many_avx2`/
  `_avx512`, hand-written and dispatched at runtime, in both builds).
- Both without NUMA support (the local sysroot has no libnuma; the CI packages have it), so the scores compare base
  with v3, not with the CI packages or the base scores.

**Setup:** 10900K on Linux, turbo off, `performance` governor, booted to a text console, nobody logged in. Booted
18:13 EET; [ab-run.sh](ab-run.sh) waited until 20 minutes of uptime and ran 4 rounds of one full run per build,
alternating which goes first, 18:33:10-18:57:58, every run exit 0 ([runs.log](data.tar.xz)). Restored to turbo on and
`powersave` at 19:01. One ssh check of the run log at 18:24 (before the start); the wait loop on the PC checked over
ssh once during the last run (base, round 4, about 18:56:30), in its single-thread part. Results in
`result-<build>-<round>.json`, table by [summarize.py](summarize.py) in [summary.txt](summary.txt).

## Results

| Benchmark | v3 / base (median of 4) | Per round |
|---|---|---|
| Matrix multiplication ST | **1.682** | 1.727 1.665 1.708 1.655 |
| Matrix inverse ST | **1.386** | 1.386 1.386 1.386 1.386 |
| FFT ST | **1.150** | 1.144 1.151 1.146 1.152 |
| SVG rasterization ST | **1.091** | 1.091 1.092 1.092 1.088 |
| N-body ST | 1.039 | 1.038 1.041 1.039 1.039 |
| Zlib decompression ST | 1.023 | 1.021 1.031 1.018 1.022 |
| XML parsing ST | 1.012 | 1.015 1.031 1.007 0.948 |
| AES, RSA, zlib compression, C++ compilation ST and MT, JSON | 0.998-1.004 | |
| Base64 decode ST | 0.979 | 0.979 0.979 0.981 0.979 |
| Regex ST | 0.976 | 0.974 0.983 0.980 0.969 |
| Tiled ray tracing ST / MT | **0.968** / 0.982 | ST 0.970 0.968 0.964 0.973 |
| Base64 encode ST | **0.826** | 0.830 0.824 0.823 0.827 |

Single-thread geometric mean 1.050, multi-thread 0.990; scores: base 999-1002 single-thread, 996-1001 multi-thread;
v3 1045-1051 single-thread, 988-991 multi-thread.

- **Large gains only in dense float math:** matrix multiplication +68%, matrix inverse +39%, FFT +15%, SVG
  rasterization +9%, N-body +4%. Everything else within ±2.5%, apart from three losses.
- **Three benchmarks are slower with v3.** Base64 encode -17%: the compiler vectorizes the encode loop with AVX2
  (115 instructions in base, 973 in v3, 20 using `ymm`), but the four table lookups per 3 bytes stay scalar, so the
  vector code spends its time moving bytes between scalar and vector registers. Tiled ray tracing -3% (single and
  multi-thread), regex -2.4%, Base64 decode -2.1%: not looked into.
- **C++ compilation is unchanged** (single 1.000, multi 0.999), as expected with the LLVM libraries at the baseline. A
  v3 Compilation score would need v3 LLVM libraries (another LLVM build per ISA level in the Docker images).
- **Multi-thread is lower with v3 (0.990),** because its two benchmarks are compilation (unchanged) and ray tracing
  (slower).

**Decided 2026-12-11: no ISA-level score set.** Compiler flags alone give large gains in a few float math benchmarks,
change nothing in most, and make some slower (Base64 encode -17%); the separate builds per level, and LLVM builds per
level for Compilation, are not worth that.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
