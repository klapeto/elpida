# Pentium 4 Prescott on Debian 12 i386 (2026-12-14)

The first run of the Linux i386 build on old hardware (the Celeron M, [../celeron-m-2026-12-14](../celeron-m-2026-12-14/README.md),
ran the Windows one). Same instruction sets as the build target on a NetBurst core.

**Machine:** Intel Pentium 4 3.00 GHz (family 15 model 4 stepping 9, Prescott, 1 MB L2, Hyper-Threading: 2 logical
CPUs on 1 core; no `lm`: 32-bit only; SSE3 present, not used by the build), 932 MB RAM, Debian 12 i386, kernel
6.1.0-58-686-pae, glibc 2.36. No cpufreq driver: the clock stays at 3.0 GHz. Running services: cron, dbus, gettys,
ssh, journald, logind, timesyncd, udevd, nothing else; `graphical.target` is the default but no display manager is
installed. Booted at 21:18; the user installed `libnuma1` and `sudo` (`apt update` at 21:35:26).

**Build:** `scripts/docker/ci-build.sh i386-linux-gnu` of the working tree (5bf1ac39 plus uncommitted docs and
scripts; version 0.0.1.1000 as a local build), the CLI files copied to `~/elpida/bin` (no Qt app).

## Full runs

[run-full.sh](run-full.sh): 3 full runs, 60 s idle before each, started with `nohup` (21:36:59-21:52:28, 4.5 minutes
per run): [full-1.json](data.tar.xz), [full-2.json](data.tar.xz), [full-3.json](data.tar.xz), [full.log](data.tar.xz).
The dev machine checked for completion over ssh at the times in [checks.log](data.tar.xz): 21:36:06 (before run 1),
21:46:06 (during run 2), 21:56:07 (after). The journal has nothing else in the runs (one kernel `perf` sample-rate
message at 21:51:36).

| Run | Single-thread | Multi-thread | Total |
|---|---|---|---|
| 1 | 223.2 | 19.5 | 66.0 |
| 2 | 228.2 | 19.5 | 66.7 |
| 3 | 228.2 | 19.5 | 66.7 |

All results spread at most 1.24% except physics simulation (2.82%) and **Json Parsing (39%: run 1 at 141, runs 2 and
3 at 230 and 226)**; run 1's lower single-thread score is this one result.

[compare.py](compare.py) (output [compare.txt](compare.txt)): medians against the base scores and against the
Celeron M run. Single-thread 228 (Celeron M 169, 1.35×), multi-thread 19.5 (12.5, 1.56×).

| Single-thread | Prescott | / geomean | Prescott / Celeron M |
|---|---|---|---|
| C++ Compilation | 171 | 0.75 | 0.94 |
| Parallel zlib compression | 311 | 1.36 | 0.99 |
| ECDSA P-256 signing | 176 | 0.77 | 1.00 |
| JavaScript | 213 | 0.93 | 1.11 |
| XML Parsing | 247 | 1.08 | 1.16 |
| Json Parsing | 226 | 0.99 | 1.18 |
| Route finding | 218 | 0.95 | 1.18 |
| Tiled Svg Rasterization | 111 | 0.49 | 1.28 |
| Regex (Boost) | 282 | 1.24 | 1.31 |
| SQLite | 210 | 0.92 | 1.31 |
| Zlib decompression | 373 | 1.64 | 1.38 |
| Photo filters | 216 | 0.94 | 1.44 |
| Tiled 3D Ray Tracing | 162 | 0.71 | 1.48 |
| Spectrogram | 181 | 0.79 | 1.52 |
| PNG decoding | 315 | 1.38 | 1.56 |
| FLAC decoding | 204 | 0.89 | 1.56 |
| AES-256-GCM | 336 | 1.47 | 1.60 |
| SHA-256 | 380 | 1.67 | 1.71 |
| JPEG decoding | 266 | 1.17 | 1.77 |
| Physics simulation | 179 | 0.79 | 2.16 |

Multi-thread (2 threads on one core with HT): C++ Compilation 17.4 (1.21× the Celeron M), parallel zlib 31.0
(1.35×), Tiled SVG 14.9 (1.86×), Tiled RT 18.1 (1.97×). The gain of the second HT thread, multi-thread over
single-thread throughput (medians, score × base score): compilation 1.28×, parallel zlib 1.37×, SVG 1.47×, RT 1.32×.

- **The ordering differs from the Celeron M the expected way:** the Prescott's 3.0 GHz against 1.4 GHz gains most on
  streaming, regular work (SHA-256, AES, JPEG, PNG, FLAC) and on SSE2 floating point (physics 2.16×: NetBurst's SSE2
  units are 128 bits wide, the Pentium M's 64), and least on branchy, pointer-chasing work (compilation, ECDSA, parallel
  zlib, JavaScript: NetBurst's long pipeline and mispredict cost). No result stands apart from what the two cores
  explain.
- Tiled SVG is the lowest result on both (0.49 and 0.52 of the geomean).

## Json Parsing: two levels by address layout

[json-repeat.csv](data.tar.xz): Json alone, 10 runs of `elpida-affinity-test --no-detect --processor=0
--repeats=5 --filter=Json` (the full run's arguments, pinned to CPU 0 and OS-scheduled alternating): every run at one
of two levels, **23.0 or 14.37 M chars/s (0.625×)**, 6 high and 4 low, in both modes.
[json-noaslr.csv](data.tar.xz): the same under `setarch -R` (no address-space randomization), 8 runs: all at
23.0-23.1 M. The level is decided by the process's address layout, as XML, AES-GCM and parallel zlib on the 10900K
([../dips-2026-12-13](../dips-2026-12-13/README.md)), but much larger here (37% against at most about 5%).

### Cause: an 8-byte access across a cache line, once per character

Found step by step (all on the Prescott, Json alone as in the full run without the overhead arguments):

1. **Page-level layout does not decide it.** [json-layout.sh](json-layout.sh) saved `/proc/PID/maps` of 40 runs
   ([layout/](data.tar.xz), 18 slow): the mimalloc arena is always at `ae000000`; the binary, the benchmark's 8 MB thread
   stack, libc and the main stack move by pages. [json-layout.py](json-layout.py) lists them per run and
   [json-bits.py](json-bits.py) finds no address bit (12-27) and no window of `address mod 2^k`, of a region or of the
   difference of two, that separates slow from fast; two runs with the same page-level layout were one slow, one fast.
2. **The main stack's position in a cache line does.** Without randomization (`setarch -R`) the environment size
   moves the main stack by known bytes ([json-env.sh](json-env.sh)): padding 0-4032 in steps of 64, all fast
   ([env64/](data.tar.xz)); 0-1008 in steps of 16 ([env16/](data.tar.xz)): **slow exactly at padding ≡ 32 (mod 64)**, every
   time. With randomization the kernel moves the stack start in 16-byte steps; [layout2/](data.tar.xz) (json-layout.sh
   with `/proc/PID/stat` saved too, 40 runs): **slow exactly when the stack start ≡ 0 (mod 64)**, 10 runs, all slow;
   the 30 at 16, 32 and 48 all fast. So 1 layout in 4 is slow (the 18 of 40 of the first batch was a high draw).
3. **The work runs on the main thread** (`ps -L`: the main thread at 100%, the second thread idle), so its stack
   objects are the nlohmann parser's: `parser` (callback, last_token, then the `lexer` at +28, 4-byte alignment on
   i386). The lexer's layout, from `clang -fdump-record-layouts` with the CI image's clang for i386 and the build's
   flags: `ia` 0, `current` 8, `next_unget` 12, `position` 16 (three 4-byte counters), `token_string` 28,
   `token_buffer` 40, `error_message` 52, `value_integer` 56, `value_unsigned` 64, `value_float` 72.
4. **gdb at the lexer's `scan_number`** ([json-gdb.py](json-gdb.py), gdb installed on the Prescott for this), for
   padding 0, 16, 32, 48 (stack start mod 64: 32, 16, 0, 48): the lexer at cache-line offset 12, 60, 44, 28. In the
   slow layout (44) `position` starts at offset 60.
5. **The code:** in the `i386-linux-gnu` build `lexer::get()` (every character) and `lexer::scan_string()` do
   ```
   movq   0x10(%esi), %xmm0        ; position.chars_read_total and chars_read_current_line, 8 bytes
   paddd  <{1, 1}>, %xmm0
   movq   %xmm0, 0x10(%esi)
   ```
   clang's SLP vectorizer merged `++position.chars_read_total; ++position.chars_read_current_line;` into one 8-byte
   load and store. At offset 60 both cross a 64-byte cache line, on every character: NetBurst's penalty for loads and
   stores split across cache lines is large (and the next character's load cannot be forwarded from the split
   store), hence 0.625×. In the other three layouts the 8 bytes stay in one line. (`value_unsigned` splits a line at
   padding 16, a fast layout: it is touched once per number, too rarely to matter.)

6. **Confirmed with a build without the merged access.** The SLP vectorizer is the pass that creates it (with
   `-mllvm -print-after-all` the `add <2 x i32>` first appears after `SLPVectorizerPass`). A test-only build of
   web-benchmarks with `-fno-slp-vectorize` after `-O3` (`CMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -fno-slp-vectorize"`
   in `out/ci-i386-noslp`, not committed; in `CMAKE_CXX_FLAGS` it is placed before `-O3`, which turns SLP back on)
   updates the counters with two 4-byte `incl 0x10(%esi)` / `incl 0x14(%esi)`. The same 16-byte sweep with it
   ([env16-noslp.csv](data.tar.xz), the executable in `~/elpida/noslp/Benchmarks` on the Prescott): **no slow
   position**; padding ≡ 32 (mod 64) at 23.0-23.1 M like every other (22.7-23.3 M, a small repeating pattern of
   ±1%).

So it is not the input and not the system: the stack offset the kernel randomizes per process decides, through one
compiler-merged 8-byte access in vendored code, whether the hottest counter update splits a cache line. It applies to
every CPU with a cache-line split penalty running the i386 build (on the 10900K, the x86_64 build, `size_t` is 8 bytes
and the layout differs; not checked); the size of the penalty is what makes NetBurst stand out. Per the project's
rules the vendored code is not patched and the input not tuned around one CPU; on a Prescott a full run's Json is fast
or slow by chance, 3 to 1. Decided by the user: accepted as it is
([known-issues.md](../../known-issues.md#accepted-run-to-run-effects)).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
