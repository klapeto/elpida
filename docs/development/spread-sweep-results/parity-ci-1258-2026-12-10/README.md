# Parity checks on the CI packages of build 1258 (2026-12-10)

Why: the Android image kept stale LLVM libraries for three weeks without any check noticing
([android-ci-llvm-t10900k-2026-12-10](../android-ci-llvm-t10900k-2026-12-10/README.md)). Build 1258 (pipeline
3182497652, commit 8f81e8f6) is the first with every Docker image rebuilt since then, so every CI package was checked.

**Packages:** the 8 CLI packages (jobs 18859577394-18859577408) and the APK (job 18859577409), SHA256 checked.
**Script:** [check.sh](check.sh): `disasm-parity.py report` on the 8 benchmark executables of the 11 targets
([report/](data.tar.xz)), `compare` Linux against Android for x86_64, aarch64 and armv7
([compare-summary.txt](compare-summary.txt), verdict lines only), and the `memcpy` call sites of every Compilation
executable ([memcpy-call-sites.txt](memcpy-call-sites.txt)).

## Results

**No stale `-fno-builtin` anywhere.** `memcpy` call sites per Compilation executable: 9,047-10,412 on every target but
two, against about 165,000 in the stale Android build. armv7 Android has 6,934 and riscv64 Linux 17,598; there is no
other build of either to compare with, and both are far from the stale count.

**`report`: only the known items** ([known-issues.md](../../known-issues.md#found-by-the-parity-checks)):
- Compilation, every Linux and Windows target: `strerror`, and `rand`/`srand` (Linux: `strerror_r`/
  `__xpg_strerror_r`), on error paths and LLVM's temporary-file code.
- Android aarch64: bionic's outline atomics (pthread, fdsan, system properties), in every group.
- Android x86_64 Compilation: scudo's `cpuid` behind `mallinfo` (`-track-memory` only).
- Every other task: none.

**`compare` Linux against Android:**
- x86_64 and aarch64: as before, the OS layer. Compilation: 37,794 of 38,817 functions identical on x86_64, 37,762 of
  38,870 on aarch64 (CI 1257 aarch64 Android, before the image rebuild: 20,089 of 41,365). The LLVM, Clang and Elpida
  functions that differ keep their size; the ones checked differ by `bcmp` (Linux) against `memcmp` (Android),
  known. Ray tracing, FFT, matrix inverse, matrix multiplication 32, N-body and memory latency are identical.
- **armv7: the CI Linux build is ARMv6, not ARMv7.** Compilation: 3,838 of 37,350 functions identical; every math task
  differs. The CI builds Linux armhf with the triple `arm-linux-gnueabihf`, for which clang defaults to ARMv6KZ
  (`arm1176jzf-s`: VFPv2, no NEON, strict alignment, the Raspberry Pi 1/Zero baseline). The code shows it: no `dmb`
  (barriers through `mcr`), no `ubfx`/`bfi`, 1,351 `movw` against 125,681 on Android, no NEON. Android armv7 is
  ARMv7-A, VFPv3-D32, NEON. [android.md](../../android.md#armv7-float-abi) assumed `armv7-linux-gnueabihf`, which has
  the same ISA as Android; the comparison of 2026-11-12 (31,901 of 38,465 identical) used local `armv7-` builds.
  `arm-linux-gnueabihf` is in the CI since the move to clang (3e7706dc, 2026-01-29). First decided (2026-12-10) to
  keep it for ARMv6 machines; reversed 2026-12-11, see below.

## The package was ARMv7-only anyway (2026-12-11)

The Elpida, LLVM, libc++, compiler-rt, hwloc and mimalloc code is ARMv6KZ in ARM mode (the only post-ARMv6 instructions
are mimalloc's `ldrexd`/`strexd`, which ARMv6K has). But the Ubuntu 18.04 armhf sysroot's objects linked into every
executable are ARMv7-A Thumb-2 (`.comment`: "GCC: (Ubuntu/Linaro 7.3.0-16ubuntu3) 7.3.0"): `_start` (`crt1.o`),
`__libc_csu_init`/`__libc_csu_fini`, `stat`/`fstat`/`fstatat`/`lstat64` and `pthread_atfork` (`libc_nonshared.a`),
`__aeabi_read_tp`. The 13 Thumb functions of `compilation-benchmarks` are exactly these. `_start` begins with
`mov.w r11, #0` and `ldr.w`, Thumb-2 instructions that ARMv6 (ARM1176: Thumb-1 only) doesn't have, so the program
can't start there. lld merges the input attributes to the highest (`llvm-readelf -A`: "ARM v7", "Thumb-2",
"VFPv3-D16"; also on `elpida-cli`) and makes its 2,030 long-branch thunks ARMv7 (all 2,702 `movw`/`movt` of the
executable are in them). The bundled `libnuma.so.1.0.0` and `ld-2.27.so` are ARMv7 Thumb-2 as well. Checked on the
1258 CLI package (job 18859577398, SHA256 OK), by reading the binaries: no ARMv6 machine to run it on.

**Decided 2026-12-11:** build Linux armhf as ARMv7-A with VFPv3-D16 and no NEON, the Ubuntu/Debian armhf baseline
(NEON was the other option: the same ISA as Android, but it drops the few ARMv7 CPUs without it). `-march=armv7-a
-mfpu=vfpv3-d16` in the parity flags (`CMakeLists.txt` for Linux arm but not Android, `scripts/docker/parity-flags.sh`
for `arm*-linux-gnueabihf`) and appended to the CI image's `arm-linux-gnueabihf.cfg`, so hwloc, libxcb-cursor and Qt
get it too ([known-issues.md](../../known-issues.md#found-by-the-parity-checks)).

## Check of the ARMv7 build (1259, 2026-12-11)

Build 1259 (pipeline 3184686700, commit 39476116, every Docker image rebuilt) is the first with
`-march=armv7-a -mfpu=vfpv3-d16`. Packages: Linux armhf CLI (job 18875581887) and the APK (job 18875581898), SHA256
checked. Files in [armv7-1259/](armv7-1259/): [armcheck.sh](armv7-1259/armcheck.sh) (build attributes of every
executable, Thumb functions and instruction counts of `compilation-benchmarks`, `memcpy` call sites) on 1258 and 1259,
`disasm-parity.py report` of the armhf executables ([report/](data.tar.xz)) and `compare` against Android armv7
([compare-arm-linux-vs-android.txt](armv7-1259/compare-arm-linux-vs-android.txt), verdict lines only). The 1258 APK's
artifacts are gone (404), so the 1259 Android reports were compared with the committed 1258 ones instead.

| `compilation-benchmarks` | 1258 (ARMv6KZ) | 1259 (ARMv7-A, VFPv3-D16) |
|---|---|---|
| Barriers | 6,256 `mcr p15` | 6,264 `dmb` |
| `movw`/`movt` outside the linker's thunks | 0 | 130,258 / 49,218 (plus conditional forms) |
| `ubfx` / `bfi` / `rbit` | 0 | 17,052 / 7,529 / 1,048 |
| NEON (`vld1`-`vld4`, `q` registers), `d16`-`d31` | none | none |
| Thumb functions | 13 (the sysroot's) | 12 (`__aeabi_read_tp` gone: ARMv7 reads the thread pointer with `mrc`) |
| `memcpy` call sites | 10,195 | 7,542 (Android armv7: 6,934) |

- **ARMv7 without NEON**, as intended. Build attributes unchanged (ARM v7, Thumb-2, VFPv3-D16: the sysroot's objects
  already set them).
- **`report`:** the same imports and findings as 1258 in every group; only the function and instruction counts change
  (1-20% fewer instructions, one function less: the `__aeabi_read_tp` stub).
- **`compare` Linux armhf against Android armv7:** Compilation 22,651 of 36,920 functions identical (1258: 3,838 of
  37,350). Every other task except memory latency still differs: VFPv3-D16 against D32 + NEON, and the `hard` against
  `softfp` float ABI ([android.md](../../android.md#armv7-float-abi)). More functions are identical in every group
  (e.g. AES 370 of 494, 1258: 107).
- **Android:** the 1259 `report` of every Android ABI and group is byte-identical to 1258's.

## The checks missed Windows imports (fixed in disasm-parity.py)

`report` showed no `strerror`/`rand` for x86_64 and aarch64 Windows, against the 2026-11-15 record, and 1 import
(`SetConsoleMode`) for all of aarch64 Windows. Three bugs in the tool, all hiding imports:

- The CI Windows binaries' `__imp_` symbols for some imports have corrupted (non-UTF-8) names (`Fi\xef\xbf\xbd` at
  `__imp_strerror`'s IAT slot on x86_64), the names the 2026-11-15 crash came from. The tool built its IAT map from
  the `__imp_` names, so those imports were unknown. It now reads every IAT entry's name from the PE import directory.
- x86_64 `jmpq *X(%rip)` through an IAT slot: the slot address was looked up in the ELF GOT and PLT only.
- aarch64 PE (`coff-arm64`): the adrp+ldr resolution ran only for formats named `aarch64`, and `adrp` lines counted
  objdump's page label (the first symbol on the page, `__imp_SetConsoleMode` here) as a reference. `adrp` labels no
  longer count; on aarch64 Linux that removes one false import (`__fxstatat`, from `<__fxstatat@plt+0xffd0>` page
  labels) in some tasks of Encryption, Image and Web.

After the fix, x86_64, i386 and aarch64 Windows Compilation report `rand`, `srand` and `strerror` (msvcrt), as
recorded on 2026-11-15; i386 Windows had shown `strerror` only. No other task changed. The ELF reports are the same
before and after, apart from the `__fxstatat` count.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
