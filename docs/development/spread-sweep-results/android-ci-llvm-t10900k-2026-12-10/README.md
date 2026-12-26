# The CI Android build's C++ Compilation was 31% slow: its LLVM libraries still had -fno-builtin (2026-12-10)

Why: on the Galaxy S23, a local build of the benchmarks scored about 35% higher in C++ Compilation than the CI APK
(build 1256) ([pinning-mt-2026-12-09](../pinning-mt-2026-12-09/README.md#pinning-with-the-wake-up-inside-the-benchmark-phone-awake-same-phone-same-evening)).
Ray tracing was not faster in the local build, so the difference is in what only the Compilation benchmark links: the
LLVM 19.1.7 libraries.

## Result

The CI Android image never got the LLVM libraries rebuilt after `-fno-builtin` was dropped
(55593681, 2026-11-17, [compilation-benchmark.md](../../compilation-benchmark.md#-fno-builtin-in-the-llvm-libraries)).
Its libraries call musl-lite's `memcpy` for every fixed-size copy, as before that commit. Every Android ABI in the
APK is built in that image, so every Android C++ Compilation score is about 31% low against the other platforms.

- Pipeline 3086153480 (2026-11-18) was the one to rebuild the images after that commit; its `Build Docker Image
  (Android)` job was canceled. The next pipeline (3086525327) rebuilt the other images, but its changes touched no
  path in the Android job's `rules: changes`, so the Android job did not run. No pipeline since has run it.
- The CI Linux image was rebuilt: CI Linux and the local Android build (libraries rebuilt 2026-11-17) score the same.

## Measurements

i9-10900K, Ubuntu 26.04, stock settings (turbo on, governor powersave), 1 h 55 min after boot. The Android
benchmarks are static executables and run on x86_64 Linux as they are, so the x86_64 Android builds were measured
here rather than on the phone.

| Build | Executable |
|---|---|
| CI Linux | CI build 1256, x86_64 Linux CLI package, `bin/Benchmarks/compilation-benchmarks` |
| CI Android | CI build 1257 APK (job 18853736653, SHA256 checked), `lib/x86_64/libcompilation-benchmarks.so` |
| Local Android | 8f81e8f6, llvm-mingw clang 21.1.8, sysroot `x86_64-linux-android29`, LLVM libraries rebuilt 2026-11-17 |

[run.sh](run.sh) `3`: 3 rounds, each round the three builds in turn, multi-thread (CopyInput) then single-thread
(None), 5 s microtask duration ([results.csv](data.tar.xz)). Medians:

| Mode | CI Linux | CI Android | Local Android | CI Android / local | Local / CI Linux |
|---|---|---|---|---|---|
| Multi-thread | 41.73 | 28.68 | 41.85 | 0.685 | 1.003 |
| Single-thread | 3.526 | 2.433 | 3.538 | 0.688 | 1.003 |

Every CI Android run is 28.65-29.10 (multi-thread) and 2.42-2.43 (single-thread); the other two are 41.35-42.32 and
3.52-3.54.

**Profile** ([perf-top.txt](perf-top.txt)): `perf record -F 2000`, single-thread 3 s, as root. `memcpy` takes 15.5%
of the samples in the CI Android build and 1.2% in the local one. The same `memcpy` (musl-lite, 0x4e8 bytes) is in
both, so the CI build calls it more. LBR call stacks (`--call-graph=lbr`) show calls from all over LLVM and Clang
(register allocation, instruction selection, the inliner, the parser), not from one place.

**Call sites** ([memcpy-call-sites.txt](memcpy-call-sites.txt)): 167,105 direct `memcpy` calls in the CI Android
executable, 10,412 in the local Android build and 10,368 in CI Linux.

**Disassembly** (aarch64, CI 1257 APK against a local build of 8f81e8f6, `disasm-parity.py --max-functions 200000
compare`): in `CompileWithClangTask::DoRunImpl`, 20,089 functions are the same, 17,849 changed, 2,534 only in the CI
build and 893 only in the local one. Both builds have no LLVM assertions (`LLVM_ENABLE_ABI_BREAKING_CHECKS 0` locally,
no assertion strings in either).

The CI image's compiler is clang 21.1.0 (`LLVM_VERSION` in docker/build-environment-base), the local one 21.1.8.
That was not separated from the flag; the call-site count and the profile account for the gap.

## Fix: the Android image rebuilt (pipeline 3182497652, build 1258)

The pipeline was run by hand on 8f81e8f6 (2026-12-10). The other images came from the Docker cache; the Android image
took 33 min, as `build-llvm.sh` had changed since its cached layers, so the LLVM libraries were rebuilt.

**Call sites** in the 1258 APK (job 18859577409, SHA256 checked): x86_64 10,412 (1257: 167,105), arm64-v8a 9,477
(1257: 165,801; the local aarch64 build: 9,477). On aarch64 counted as `bl`/`b` to `<memcpy>`.

**Scores:** [run.sh](run.sh) `3` again, with `ci` now the 1258 APK's `lib/x86_64/libcompilation-benchmarks.so`, the
same box and settings, 3 h 17 min after boot ([results-after-1258.csv](data.tar.xz)). Medians:

| Mode | CI Linux | CI Android 1258 | Local Android | CI Android / CI Linux |
|---|---|---|---|---|
| Multi-thread | 42.08 | 41.88 | 41.99 | 0.995 |
| Single-thread | 3.525 | 3.528 | 3.534 | 1.001 |

The CI Android build now scores the same as CI Linux. Android C++ Compilation results from APKs before 1258 are about
31% low.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
