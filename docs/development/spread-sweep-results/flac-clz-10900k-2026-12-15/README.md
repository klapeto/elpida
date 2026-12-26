# FLAC decoding: dr_flac's leading-zero count on x86 (2026-12-15)

dr_flac counts leading zeros in its bit reader: in the Rice residual decoding, for most samples. Our build has
`DR_FLAC_NO_SIMD` ([DrFlac.c](../../../../src/Benchmarks/Audio/DrFlac.c)), and the count is not the same code on
every architecture ([third-party-libraries.md](../../third-party-libraries.md),
[code-parity.md](../../code-parity.md)):

- **ARM:** the CLZ instruction, chosen at compile time (`__ARM_ARCH >= 5`). armv7 uses inline `clz`. aarch64 uses an
  `x == 0` check and `__builtin_clzll`, which compiles to `clz`.
- **x86:** `drflac__clz_software`, a 4-bit table and up to four compare-and-shift steps. dr_flac uses LZCNT only after
  a `cpuid` check. `DR_FLAC_NO_SIMD` defines `DRFLAC_NO_CPUID`, so on x86 nothing ever sets
  `drflac__gIsLZCNTSupported` and LZCNT is never used. Real dr_flac (without `DR_FLAC_NO_SIMD`) uses LZCNT on every
  x86 CPU that has it: Intel since Haswell, AMD since K10.

This measures what the software count costs on x86.

**The ARM paths are not the same code either.** dr_flac's inline-assembly CLZ is limited to 32-bit ARM (its comment:
"I haven't tested 64-bit inline assembly"). On aarch64 it uses `x == 0 ? 64 : __builtin_clzll(x)` instead. Compiling
`DrFlac.c` with `-O3` in the CI images for aarch64-linux-gnu, arm-linux-gnueabihf and aarch64-w64-mingw32 (no parity
flags, only to see the instructions) gives this: on aarch64 clang drops the `x == 0` check, because AArch64's CLZ
returns 64 for 0. The hot residual loop in `drflac__decode_samples_with_residual` is then a plain `clz x, x` (37
`clz` in the object on Linux and Windows alike). On armv7 it is the inline `clz` on a 32-bit cache, with no check. So
the source differs between the two ARM targets, but both run one CLZ per count. dr_flac's bit cache is 32-bit on armv7
and i386 and 64-bit on aarch64 and x86-64 (`DRFLAC_64BIT`); that difference applies to all of its code, not only the
count.

**Setup:** the 10900K, booted 19:32. Turbo off and the `performance` governor were set at 19:48 (both reset at boot).
Pinned to CPU 2, address randomization on, 5 s micro tasks, FLAC decoding (audio 0, the full run's configuration).
No logins during the runs.

**Executables:**

| Variant | Executable |
|---|---|
| `ci1260` | CI build 1260's `audio-benchmarks` (the reference session's package, `~/ref20261213`) |
| `local` | The working tree (cc926f66) built with `scripts/docker/ci-build.sh x86_64-linux-gnu`: the same code as CI |
| `lzcnt` | `local` with `DrFlac.c.o` replaced by one compiled from [DrFlacLzcnt.c](DrFlacLzcnt.c): `DrFlac.c` plus a constructor that sets `drflac__gIsLZCNTSupported`, so dr_flac's own LZCNT path runs (`rep bsr`, the LZCNT encoding; 32 in the executable, 0 in `local`). Needs a CPU with LZCNT, which the 10900K has. |
| `bsr` | `local` with `DrFlac.c.o` compiled against a copy of `dr_flac.h` whose `drflac__clz` is the aarch64 path's code on every target ([dr_flac-bsr.diff](dr_flac-bsr.diff)). On baseline x86-64, `__builtin_clzll` is `BSR`, which every x86 CPU has. |

The test variants were built in the CI image, linked with the build's own link command and the static library with
the one object replaced. They are test-only: nothing in the repository or in `extern/` was changed.

## Results

[clz-ab.sh](clz-ab.sh) runs 20 rounds of `ci1260`, `local` and `lzcnt`, rotating the order
([results.csv](data.tar.xz)). [clz-bsr.sh](clz-bsr.sh) runs 20 rounds of `local`, `lzcnt` and `bsr`
([bsr/results.csv](data.tar.xz)). Summary: [summary.py](summary.py), [summary.txt](summary.txt).

| Variant | First test, median MB/s | Second test, median MB/s | / `local` |
|---|---|---|---|
| `ci1260` | 100.87 | | 1.000 |
| `local` | 100.86 | 100.87 | 1.000 |
| `lzcnt` | 114.32 | 114.40 | 1.134 |
| `bsr` | | 114.43 | 1.134 |

The spreads were 0.5-0.8% in the first test. In the second, each variant had one or two low runs, which raised the
spread to 3-3.6%; the medians are not affected.

## Findings

- **The software count costs 13.4% of FLAC decoding on the 10900K.** Hardware counting is 1.134× faster, with
  dr_flac's LZCNT and with plain `BSR` alike. ARM builds get the hardware count, so x86 results are about 12% low
  relative to ARM in this one benchmark (about 0.6% of the single-thread score, through the geometric mean of 20).
  The gain on ARM cores was not measured (no ARM machine is reachable).
- **`local` equals CI 1260** (1.0001): the CI image build is the reference build.
- **A baseline-x86 fix exists:** the aarch64 path's code (`x == 0` check, `__builtin_clzll`) compiles to `BSR` on
  x86-64 and i386. Every x86 CPU has `BSR`, so no minimum is raised, and on the 10900K it is as fast as LZCNT. On older
  cores `BSR` is slower (the Pentium 4's is a multi-cycle instruction); it was not measured there.

Options (for the user to decide):

1. **Accept it and document it with the number.** Nothing changes; x86 FLAC is 13% below what a hardware count
   gives.
2. **x86 uses the aarch64 path's code:** a one-replacement `elpida_copy_with_changes` of `dr_flac.h` in
   `extern/CMakeLists.txt`, like the XP changes. Every target then counts with one instruction (CLZ or BSR) from the
   same source. This changes FLAC results on x86 by +13% and needs new base scores for FLAC.
3. **ARM uses the software count:** the same mechanism the other way round. Every target runs the identical C, but
   slower than real dr_flac on any platform.

## Decision and change

Decided by the user: option 2. `extern/CMakeLists.txt` copies `dr_flac.h` into the build directory with
`drflac__clz` starting with the aarch64 code (the same text as [dr_flac-bsr.diff](dr_flac-bsr.diff)). The `dr-flac`
include directory is the copy. `elpida_copy_with_changes` now reads each find/replace pair from `ARGV<n>`: the C text
contains semicolons, which split the `ARGN` list.

Checked with the CI images (`scripts/docker/ci-build.sh`):

- **x86_64-linux-gnu:** `audio-benchmarks` is byte-identical to the measured `bsr` test executable (1.134×). The other
  copies (Box2D `timer.c`, `sqlite3.c`, QuickJS `cutils.h` and `quickjs.c`) have the same changes as before.
- **i386-linux-gnu and i386-w64-mingw32:** build. `DrFlac.c.o` has 27 `bsr`, and there is no `lzcnt`.
- **aarch64 (Linux and Windows):** `DrFlac.c` compiled with the copy gives instructions identical to upstream's.
- **armv7:** the inline-assembly `clz` is now `__builtin_clzl`, still `clz` (39 in the object, 42 before): not
  measured.

Not measured: the i386 build on the Prescott and the Celeron M, where `BSR` is slower than on current cores, and armv7.
New base scores, all 24 from CI build 1263 of this change: [reference-runs/2026-12-15](../../reference-runs/2026-12-15/README.md)
(FLAC decoding 1.136× the 2026-12-13 base score, the others within 0.3%).

## The Prescott (2026-12-16)

Measured afterwards with build 1263 on the Pentium 4 Prescott
([overlap-2026-12-16](../overlap-2026-12-16/README.md#side-finding-flac-on-the-prescott-with-bsr)): FLAC decoding with
`BSR` is 0.919× the C table of build 1000 on the same machine (18.84 against 20.52 MB/s). The other 19 benchmarks are
within 1.1%. The Pentium 4's `BSR` is slower than the table. Real dr_flac would use the table there too (no LZCNT).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
