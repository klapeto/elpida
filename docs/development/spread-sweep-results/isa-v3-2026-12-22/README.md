# Baseline against x86-64-v3 on the current set, full runs on the 10900K, 2026-12-22

**Why.** The ISA-level score set (benchmarks built for the best ISA level a CPU supports, compiler flags only) was
measured once, on the old set ([isa-v3-t10900k-2026-12-11](../isa-v3-t10900k-2026-12-11/README.md)), and dropped:
its large gains were in dense float math (matrix multiplication +68%, matrix inverse +39%, FFT +15%), which is no
longer in the set. The owner asked to revisit it with the current set: 21 single-thread benchmarks and the 5-benchmark
multi-thread block of ba6e877c.

## Setup

**Builds.** Two copies of ba6e877c (`git archive` plus the `extern/` submodules), built with
`scripts/docker/ci-build.sh x86_64-linux-gnu` (the CI image's toolchain, NUMA support included, as the CI packages):
- `base` (`out/claude/isa-base`): as committed (`-march=x86-64 -mtune=generic -mno-sse3 -mno-ssse3 -mno-sse4.1
  -mno-sse4.2 -mno-popcnt -mno-cx16`).
- `v3` (`out/claude/isa-v3`): only that x86_64 parity line replaced by `-march=x86-64-v3 -mtune=generic` (AVX2, FMA,
  BMI1/2, LZCNT, MOVBE, F16C). The other parity flags stay, `-ffp-contract=off` included, so the compiler forms no FMA
  from `a*b+c` (the results stay the same bits as base; see the findings).

As in the first test, the flag reaches Elpida's code, the libc++ templates compiled into it and every library built in
the project (OpenSSL `no-asm`, zlib, libpng, SQLite, QuickJS, Box2D, Stockfish, stb_image, dr_flac, Boost.Regex,
mimalloc, musl-lite). It does not reach the prebuilt LLVM libraries of the C++ compilation benchmark or the prebuilt
`libc++.a` and compiler-rt.

**Check.** v3 instructions counted by mnemonic (`%ymm` operands, `vfmadd*`, `shlx`/`shrx`/`sarx`, `andn`, `tzcnt`,
`lzcnt`, `movbe`, `pdep`/`pext`, `rorx`, `popcnt`, `bzhi`, `blsr`/`blsi`, gathers, permutes) in each benchmark
executable:

| Executable | base | v3 |
|---|---|---|
| audio | 132 | 2426 |
| compilation | 5583 | 6541 |
| compression | 132 | 1307 |
| database | 147 | 4907 |
| encryption | 133 | 1389 |
| games | 283 | 2917 |
| image | 164 | 4542 |
| math | 227 | 2409 |
| scripting | 178 | 2766 |
| web | 135 | 1702 |

The base counts are `tzcnt` as objdump prints `rep bsf` (what compilers emit for count-trailing-zeros on baseline
x86_64; it runs as `bsf` on CPUs without BMI1), in mimalloc's bitmaps and hwloc. Compilation's are in the prebuilt
LLVM libraries (runtime-dispatched code such as BLAKE3), the same in both builds.

**Runs.** [ab-run.sh](ab-run.sh): on the 10900K, 6 rounds of one full run per build (`elpida-cli --iterations=1`),
alternating which goes first (base v3, v3 base, ...), 19:12:57-20:11:37, every run exit 0 ([runs.log](data.tar.xz)). Box
set up as for the reference sessions: turbo off, `performance` governor, `cron`, `anacron`, `man-db`,
`systemd-tmpfiles-clean` stopped; restored afterwards (turbo on, `powersave`, timers started). A wait loop on the PC
checked for `/tmp/isa/done` over ssh once a minute during the runs. Results in `result-<build>-<round>.json`, CLI
output in `cli-<build>-<round>.log`, table by [summarize.py](summarize.py) (the first test's) in
[summary.txt](summary.txt).

## Results

| Benchmark | v3 / base (median of 6) | Per round |
|---|---|---|
| Spectrogram MT | **1.152** | 1.153 1.153 1.152 1.153 1.155 1.152 |
| Spectrogram ST | **1.136** | 1.134 1.134 1.133 1.139 1.137 1.135 |
| FLAC decoding | **1.116** | 1.116 1.115 1.117 1.116 1.114 1.114 |
| Physics simulation | **1.105** | 1.082 1.111 1.104 1.110 1.102 1.094 |
| JPEG decoding | **1.069** | 1.068 1.071 1.071 1.070 1.070 1.067 |
| Tiled SVG MT / ST | 1.038 / 1.034 | |
| Zlib decompression | 1.034 | |
| Parallel zlib ST / MT | 1.029 / 1.000 | ST per round 0.944-1.092 (its usual spread) |
| PNG decoding | 1.025 | |
| JavaScript | 1.017 | |
| Route finding, Regex, Chess | 1.008-1.010 | |
| AES-GCM, SHA-256, ECDSA, JSON, C++ compilation ST and MT | 0.997-1.001 | |
| XML parsing | 0.984 | 0.948-0.995 |
| SQLite | 0.987 | 0.984-0.994 |
| Tiled ray tracing MT / ST | 0.985 / **0.970** | ST 0.968-0.976 |
| Photo filters | **0.955** | 0.952-0.963 |

Single-thread geometric mean **1.022**, multi-thread **1.034**. Scores: base 997.8-1000.8 single-thread, 995.3-1001.2
multi-thread (the CI-image build reproduces the reference base scores); v3 1017.9-1022.4 single-thread, 1026.1-1034.4
multi-thread.

## Findings

- **The gain is smaller than on the old set** (single-thread 1.022 against 1.050): the old set's big winners (matrix
  multiplication, matrix inverse, FFT) were replaced by realistic workloads in the set review.
- **Five benchmarks gain 7-15%:** Spectrogram (FFT on real audio, float), FLAC decoding, Box2D physics, JPEG decoding,
  and Spectrogram's multi-thread form. These are the float and DSP kernels the compiler can vectorize wider with AVX2
  (and FLAC's bit reader can use `lzcnt`/BMI2 shifts); not looked into instruction by instruction.
- **Integer, parsing and crypto code is unchanged** (within ±1%: AES-GCM, SHA-256, ECDSA, JSON, regex, route finding,
  chess, compilation), as on the old set.
- **Four are slower with v3:** photo filters -4.5%, tiled ray tracing -3.0% (single) and -1.5% (multi), XML -1.6%,
  SQLite -1.3%. Ray tracing was slower on the old set as well (-3.2%). Not looked into; the first test's Base64 encode
  loss (-17%) came from a vectorized loop whose table lookups stayed scalar.
- **No FMA was formed** (`-ffp-contract=off` kept), so these are the gains of wider vectors and the BMI instructions
  only. A real best-ISA build would likely contract `a*b+c` into FMA too, which changes the results' rounding (the
  results would no longer be bit-identical across builds) and may add some speed to the float benchmarks.
- **C++ compilation stays at the baseline** without v3 LLVM libraries (another LLVM build per ISA level in the build
  images), as found the first time.

## Profiles

**Why.** The owner asked where the gains and losses come from.

**Runs.** [profile.sh](profile.sh) on the 10900K (set up as above, `perf_event_paranoid` 0, restored afterwards),
20:28-20:32: each of 8 benchmarks single-thread on CPU 2 for 10 s per build under `perf record -e cycles:u`, then
`perf report` by symbol ([profiles/](data.tar.xz): `<build>-<name>.txt`, throughputs in `results.csv`) and
`perf annotate` of the hot function where the cause was not plain from the instruction mix (`ann-*.txt`).
[mix.sh](mix.sh) counts a function's instructions by kind in each build's executable. The profile runs reproduce the
full-run ratios (spectrogram 1.135, FLAC 1.115, physics 1.094, JPEG 1.070, photo filters 0.904, ray tracing 0.973,
XML 0.974, SQLite 0.986).

Time per unit of work of the hot functions (base = 100 for the whole benchmark):

| Benchmark | Function | base | v3 |
|---|---|---|---|
| Spectrogram | `SpectrogramTask::DoRunImpl` (FFT inlined) | 65.4 | 55.3 |
| | libm (`log10f`, `sinf`, `cosf`, `sincosf`; musl-lite, scalar) | 34.6 | 32.8 |
| FLAC | `drflac__decode_samples_with_residual__rice__scalar` | 95.0 | 84.7 |
| Physics | `b2SolveContacts_WideW4` | 31.8 | 22.1 |
| | `b2PushContacts_WideW4` | 18.8 | 20.6 |
| JPEG | `stbi__resample_row_hv_2` | 6.4 | 3.4 |
| | `stbi__YCbCr_to_RGB_row`, `stbi__idct_block`, `stbi__jpeg_decode_block` | 84.4 | 82.2 |
| Photo filters | `PhotoFiltersTask::BlurAndSharpen` | 96.4 | 106.9 |
| Tiled ray tracing | `Scene<float>::Intersect` / `IsBlocked` | 57.8 / 32.7 | 61.0 / 34.9 |

Instruction mix of the hot functions ([mix.sh](mix.sh); "shuffle/move" counts shuffles, inserts, extracts and
scalar-vector moves):

| Function | base | v3 |
|---|---|---|
| dr_flac rice decoding | 5125 instructions, 21 `bsr` | 5082, 0 `bsr`, 101 `lzcnt`/`shlx`/`shrx`/`bzhi`/... |
| `b2SolveContacts_WideW4` | 1930, 195 shuffle/move | 1284, 39 shuffle/move |
| `b2PushContacts_WideW4` | 1181, 141 shuffle/move | 1070, 32 shuffle/move |
| `stbi__resample_row_hv_2` | 161, 62 `xmm` | 185, 75 `ymm` |
| `BlurAndSharpen` | 636, 266 `xmm` | 589, 228 `xmm` |
| `Scene<float>::Intersect` | 311, 214 `xmm` | 270, 181 `xmm` |

**The project switches stayed off.** Only `-march` changed; every switch that keeps a library on its plain C code
is set the same way in both builds, and its guard holds with the v3 macros defined (checked in the sources): Box2D
`BOX2D_DISABLE_SIMD` (its `__AVX2__` test is inside the enabled branch), stb_image `STBI_NO_SIMD`, dr_flac
`DR_FLAC_NO_SIMD` (its `__SSE4_1__` test is inside `#if !defined(DR_FLAC_NO_SIMD)`), libpng
`PNG_HARDWARE_OPTIMIZATIONS OFF` (no `PNG_INTEL_SSE`, so its `__SSE4_1__`/`__AVX__` test is not reached), OpenSSL
`no-asm`, Stockfish without `USE_POPCNT`/`USE_PEXT`/`USE_AVX2` (no ISA macro tests in its sources), mimalloc with
`MI_OPT_SIMD` 0 (its AVX2 bitmap code needs both). SQLite, QuickJS, zlib and musl-lite test no ISA macros. What changed
in those libraries is only what the compiler generates from their C code; OpenSSL's build gets the flag too (its
Makefile has `-march=x86-64-v3`).

**Causes.**

- **Spectrogram (+13.5%): `lzcnt`, mostly.** The FFT's bit reversal (`FFTCalculator::Reverse`, a loop of one bit per
  iteration until the value is zero) took about 23% of the base profile. With `lzcnt` the compiler computes the number
  of bits left, unrolls the loop 4 times, and it drops below 1% per instruction in the v3 profile. The butterfly gains
  a little from SSE4.1 (`blendps` instead of two `shufps`). The libm calls (a third of the time) barely change; there
  are no 256-bit instructions in the hot function.
- **FLAC (+11.5%): `lzcnt` and BMI2 shifts.** Elpida replaces dr_flac's leading-zero count with `__builtin_clzll`
  (extern/CMakeLists.txt, the same source on every target): the compiler makes it `bsr` (plus the fix-up) at the
  baseline and `lzcnt` in v3. The rice decoder's variable shifts become `shlx`/`shrx`, which do not need `cl` or touch
  the flags.
- **Physics (+9-10%): SSE4.1 inserts and blends.** Box2D is built with `BOX2D_DISABLE_SIMD`: its "wide" solver
  functions are plain C over 4-float structs, which the compiler vectorizes. At SSE2 it assembles and splits those
  vectors with chains of shuffles (195 in the solver); with SSE4.1 (`insertps`, `blendps`, `extractps`) it needs 39,
  and the solver is a third shorter. A few `ymm` instructions, no wider solver.
- **JPEG (+7%): AVX2 in the chroma upsampler** (`stbi__resample_row_hv_2`, auto-vectorized to 256-bit, about half the
  time) and smaller gains spread over the rest. stb_image is built with `STBI_NO_SIMD` (its SSE2 intrinsics left
  out), so its IDCT and color conversion are plain C in both builds, vectorized only by the compiler.
- **Photo filters (-9.6% in this run, -4.5% in the full runs): a vectorizer decision.** The vertical blur + unsharp
  mask loop is not vectorized across pixels in either build: its stores go through `unsigned char*`, which may alias
  the float kernel and strip, so the kernel is reloaded at every pixel. Within a pixel, the base build packs the 9
  products into `mulps` (SLP vectorization, then a short horizontal sum); the v3 build's cost model leaves them scalar
  and sums 9 dependent `vaddss`, a longer latency chain per pixel.
- **Tiled ray tracing (-3%): if-conversion with `blendvps`.** In v3 the inlined triangle test (with its early outs)
  becomes branchless: masks (`cmpltss`) and SSE4.1 `blendvps` select the nearest hit. The select instructions take
  17.6% of `Intersect`'s samples against 4.7% for the base build's (well-predicted) branches; every triangle pays for
  the whole test, and the nearest distance carries through `blendvps` (2 uops on Skylake).
- **XML (-2.6% here) and SQLite (-1.4%):** spread over many functions by a few percent each (parsing, mimalloc,
  `memcpy`, SQLite's VDBE); not looked into further.

**What it says about an ISA-level score.** The large gains here come less from AVX2 than from the smaller
instructions between SSE2 and v3: `lzcnt` (spectrogram, FLAC) and SSE4.1 inserts and blends (Box2D). Only JPEG's
upsampler uses 256-bit vectors to any effect. Both losses come from compiler cost-model decisions (SLP packing,
if-conversion) that the new instructions change, not from anything slower in the CPU. A best-ISA build measures what
the compiler does with the extra instructions, which may differ from one compiler version to the next, as much as what
the CPU can do.

Nothing here was decided; the earlier decision (no ISA-level score set) stands until the owner revisits it.

## With the libraries' own SIMD/asm paths and musl's asm (2026-12-22, evening)

**Why.** Both builds above keep every library on its plain C code (the switches in the paragraph above), so v3 could
only show what the compiler does with the extra instructions. The owner asked to run it again with those switches
reversed, and with the x86_64 asm that musl has and musl-lite left out ("No Asm" in its CHANGES).

**Builds.** [make-lib-variants.sh](make-lib-variants.sh) copies `isa-base` and `isa-v3` to `isa-base-lib` and
`isa-v3-lib` (test-only, under `out/claude`) and changes:
- Box2D: `BOX2D_DISABLE_SIMD` removed (SSE2 4-wide solver; 8-wide AVX2 with `__AVX2__`).
- stb_image: `STBI_NO_SIMD` removed (SSE2 IDCT and color conversion).
- dr_flac: `DR_FLAC_NO_SIMD` removed (SSE2; SSE4.1 with `__SSE4_1__`). Elpida's leading-zero count stays.
- libpng: `PNG_HARDWARE_OPTIMIZATIONS` ON (Intel SSE filters; the SSE4.1 one with `__SSE4_1__`).
- OpenSSL: `no-asm` removed (perlasm, chosen at run time by cpuid: AES-NI, PCLMULQDQ, AVX2, ...).
- mimalloc: `MI_OPT_SIMD=1` (AVX2 bitmap code with `__AVX2__`).
- Stockfish: `USE_POPCNT USE_PEXT` in the v3 copy only (its Makefile's x86-64-bmi2 build).
- musl-lite: musl 1.2.5's `src/string/x86_64` and `src/math/x86_64` files (sha256 of the tarball a9a118bb...c75e4)
  replace the C files of the same name: `memcpy`/`memmove`/`memset` (`rep movsq`/`rep stosq`), `sqrt`/`sqrtf`
  (`sqrtss`/`sqrtsd`), `lrint`, `fabs`, `fma` (FMA3 with `__FMA__`), the x87 long double functions, ...

Built the same way (`ci-build.sh x86_64-linux-gnu`). Checked in the executables: both -lib builds have OpenSSL's
AES-NI/AVX2 code (148 symbols), Box2D's wide solver, stb's `idct_simd`, libpng's SSE filters and musl's
`__memcpy_fwd`; the v3-lib build also dr_flac's SSE4.1 code, Stockfish's `popcnt`/`pext` (195 instructions) and
mimalloc's `ymm` bitmap code (123).

**Runs.** [ab-run4.sh](ab-run4.sh): 5 rounds of one full run per build (`elpida-cli --iterations=1`), the order of
base, v3, base-lib, v3-lib rotated each round, 20:41-22:19, every run exit 0 ([runs4.log](data.tar.xz)). Box set up and
restored as above. Results in `r4-<build>-<round>.json`, CLI output in `cli4-<build>-<round>.log`, table by
[summarize4.py](summarize4.py) in [summary4.txt](summary4.txt) (ratios of medians of 5).

| Benchmark | base-lib / base | v3-lib / base-lib | v3-lib / base | v3 / base |
|---|---|---|---|---|
| ECDSA P-256 signing | **92.4** | 1.010 | 93.4 | 0.998 |
| AES-256-GCM | **73.8** | 1.000 | 73.8 | 0.982 |
| SHA-256 | **5.10** | 1.000 | 5.09 | 1.000 |
| Physics simulation | **1.789** | 1.021 | 1.827 | 1.100 |
| JPEG decoding | **1.350** | 1.028 | 1.388 | 1.071 |
| Route finding | **1.297** | 1.007 | 1.306 | 1.008 |
| PNG decoding | **1.186** | 1.077 | 1.277 | 1.024 |
| Parallel zlib ST | 1.038 | 0.998 | 1.036 | 1.042 |
| FLAC decoding | 1.004 | **1.358** | 1.364 | 1.116 |
| Spectrogram ST | 0.992 | 1.140 | 1.131 | 1.139 |
| Chess search | 1.000 | **1.077** | 1.077 | 1.007 |
| XML parsing | **0.917** | 1.012 | 0.928 | 0.971 |
| JSON parsing | **0.867** | 0.997 | 0.864 | 0.995 |
| SQLite | **0.827** | 1.021 | 0.844 | 0.988 |
| Photo filters | 0.999 | 0.959 | 0.958 | 0.958 |
| Tiled ray tracing ST | 0.999 | 0.971 | 0.970 | 0.969 |
| others ST (C++ compilation, JavaScript, regex, SVG, zlib decompression) | 0.989-1.003 | 1.001-1.041 | 0.990-1.041 | 0.995-1.035 |
| MT block (5) | 0.988-1.005 | 0.986-1.162 | 0.984-1.148 | 0.984-1.153 |

| Geometric mean | base-lib / base | v3-lib / base-lib | v3-lib / base | v3 / base |
|---|---|---|---|---|
| ST (21) | 1.719 | 1.034 | 1.777 | 1.021 |
| ST without the 3 crypto (18) | 1.052 | 1.039 | 1.093 | 1.025 |
| MT (5) | 0.996 | 1.035 | 1.031 | 1.031 |

Median scores: base ST 997 / MT 998, v3 1018 / 1030, base-lib 1715 / 995, v3-lib 1771 / 1031. v3 / base reproduces
the first A/B (ST 1.021 against 1.022, MT 1.031 against 1.034).

**Profiles.** [profile4.sh](profile4.sh), base and base-lib, single thread on CPU 2, 10 s each, box set up as above
with `perf_event_paranoid` 0, flat cycle profiles in [profiles4/](profiles4/):

| Benchmark | base | base-lib | Cause |
|---|---|---|---|
| JSON | 1.014e8 | 0.871e8 | `memcpy` 2.0% of samples -> 11.7% |
| XML | 1.909e8 | 1.795e8 | `memcpy` 6.7% -> 13.7% |
| SQLite | 13862 | 11619 | `memcpy` 5.0% -> 16.8% |
| Route finding | 2966 | 3830 | `sqrtf` 26.0% -> 7.4% |
| SHA-256 | 0.934e8 | 4.752e8 | `sha256_block_data_order` -> `sha256_block_data_order_avx2` |

**Findings.**
- **OpenSSL's asm is in another class: ECDSA ×92, AES-GCM ×74, SHA-256 ×5.** With `no-asm` these three measure
  portable C (table AES, table-driven GHASH, generic C bignum and P-256), and that C is built without optimization
  (see the next section), so the ratios overstate the asm; with asm they measure AES-NI with PCLMULQDQ,
  the `ecp_nistz256` P-256 code and the AVX2 SHA-256 (the 10900K has no SHA extensions; CPUs that have them would
  gain far more). AES-GCM and ECDSA were not profiled, the code is chosen by cpuid at run time. The asm paths need
  dedicated instructions and run-time dispatch, so they would make these three scores a measure of which extensions a
  CPU has (and of OpenSSL's choice of path) rather than of the CPU, and alone move the ST geomean ×1.7.
- **musl's `memcpy` asm is slower, its `sqrtf` faster.** musl's x86_64 `memcpy` is `rep movsq` with a byte loop for
  the head and tail; for the short copies of JSON, XML and SQLite (strings, records) the `rep movs` start-up costs more
  than musl-lite's C loop, by 8-17% of the benchmark. Its `sqrtf` is one `sqrtss` where musl's C `sqrtf` computes the
  root in integer arithmetic (to be correctly rounded without a hardware instruction): route finding +30%.
- **The other libraries' SIMD gains at the baseline:** Box2D's SSE2 wide solver ×1.79, stb's SSE2 IDCT and color
  conversion ×1.35, libpng's SSE filters ×1.19. These are SSE2, which every x86_64 CPU has; they are hand-written
  where the plain-C build relies on the compiler.
- **v3 on top of the library paths:** FLAC ×1.36 (dr_flac's SSE4.1 code on top of `lzcnt`, against ×1.12 without it),
  chess ×1.08 (`popcnt`/`pext` in Stockfish, nothing without them), PNG ×1.08 (the SSE4.1 filter). Box2D's 8-wide
  AVX2 solver adds only 2% over its SSE2 one. Without the three crypto benchmarks v3 brings about as much with the
  library paths as without (ST 1.039 against 1.025; MT the same).
- The MT block does not change at the baseline (0.988-1.005): none of its five benchmarks spends much time in the
  re-enabled paths.

Nothing here was decided either.

## The remaining changes, profiled (2026-12-22, night)

**Why.** Five changes of the full runs were not explained above: v3 on parallel zlib ST (+4.2%), zlib decompression
(+3.4%), tiled SVG (+3.5%) and JavaScript (+1.7%), base-lib on parallel zlib ST (+3.8%); and AES-GCM and ECDSA with
the library asm (×74, ×92) were not profiled. The SHA-256 C code ran at about 40 cycles per byte (93 MB/s at 3.7 GHz,
turbo off), twice what compiled C SHA-256 usually takes.

**Runs.** [profile5.sh](profile5.sh), single thread on CPU 2, 10 s each, the full runs' configurations, box set up
and restored as above, `perf_event_paranoid` 0; flat profiles in [profiles5/](data.tar.xz). Instruction mixes of the
hot functions from the local copies of the executables with [mix-fn.py](mix-fn.py).

| Benchmark | Builds | Result ratio | Hot functions (time per unit of work, v3 or lib against base) |
|---|---|---|---|
| Zlib decompression | v3 / base | 1.032 | `inflate_fast` -4.6%, `inflate` -5%, `adler32_z` +3% |
| Tiled SVG | v3 / base | 1.034 | `CalculateSample` -12%, the radial gradient's `CalculatePad` +12% |
| JavaScript | v3 / base | 1.017 | QuickJS regex `lre_exec` -5.6%, `JS_CallInternal` +0.8% |
| Parallel zlib ST | v3 / base | 1.021 | `longest_match` 86.5%, -1.7% |
| Parallel zlib ST | base-lib / base | 0.987 | (same code) |
| AES-256-GCM | base-lib / base | 77.3 | `gcm_ghash_4bit` 56% + `AES_encrypt` 41% -> `_aesni_ctr32_ghash_6x` 91% |
| ECDSA P-256 signing | base-lib / base | 93.5 | `bn_mul_add_words`, `BN_nist_mod_256`, ... -> `ecp_nistz256_*_montx` (MULX/ADX) |

**Findings.**
- **OpenSSL is compiled without optimization (`-O0`), in the committed build.** `cmake-modules/autotools.env.cmake`
  exports `CFLAGS` from `CMAKE_C_FLAGS` only, not from `CMAKE_C_FLAGS_RELEASE` (`-O3 -DNDEBUG`), and OpenSSL's
  `Configure` drops its own default `-O3` when `CFLAGS` is set. The generated Makefile's `CFLAGS` has the parity flags
  and no `-O` level. The base build's `sha256_block_data_order` is 2890 instructions, 1276 of them with a stack operand
  (every variable spilled) and no rotate instruction (the rotates are not recognized at `-O0`): it is `-O0` code. This
  applies to every target that builds OpenSSL through this module. hwloc's build goes through the same function and
  likely loses autoconf's default `-O2` the same way (not checked; it does not run in a benchmark). The AES-256-GCM, ECDSA and SHA-256 scores so far, the base scores included,
  measure unoptimized C. Not changed here.
- **Zlib decompression (+3.4%): BMI2 in the bit buffer.** v3's `inflate_fast` and `inflate` extract bits with `bzhi`
  and `shlx`/`shrx` (52 `shlx` in `inflate`); the code is longer but the hot paths are shorter.
- **Tiled SVG (+3.5%): two opposite changes.** The super-sampler's `CalculateSample` loses 16 `movaps` and most
  `shufps` with the VEX three-operand forms and SSE4.1 `insertps` (-12%); the radial gradient's `CalculatePad` keeps
  its 8 products scalar (`vmulss`) where the base build packs them in `mulps`, the same SLP cost-model choice as photo
  filters (+12%). The net is a gain.
- **JavaScript (+1.7%): no clear code cause.** `lre_exec` has almost the same instructions in both builds (1752 and
  1756; fewer `movabs`, 24 `vzeroupper` added); its 5.6% is in the range of a layout change.
- **Parallel zlib ST: not the ISA.** `longest_match`, 86.5% of the time, is the same 170 instructions in both builds;
  the single profile runs give +2.1% for v3 and -1.3% for base-lib where the full runs gave +4.2% and +3.8%. This is
  the benchmark's single-thread spread (an open item), not the instructions.
- **AES-GCM and ECDSA with asm:** AES-NI with PCLMULQDQ in OpenSSL's stitched 6-block CTR+GHASH loop, and the P-256
  code in its MULX/ADX ("montx") version with an AVX2 table gather, against `-O0` C.

## OpenSSL at -O3 (2026-12-22, night)

**Why.** The previous section found OpenSSL built at `-O0`; the owner asked to measure the crypto benchmarks with it
optimized.

**Build.** [make-o3-variant.sh](make-o3-variant.sh) copies `isa-base` to `isa-base-o3` (test-only) and appends
`CMAKE_<LANG>_FLAGS_<BUILD_TYPE>` to the `CFLAGS`/`CXXFLAGS` that `autotools.env.cmake` exports. Built the same way.
OpenSSL's Makefile `CFLAGS` now ends in `-O3 -DNDEBUG` after the parity flags; OpenSSL stays `no-asm`. Its
`sha256_block_data_order` is 1194 instructions, 110 with a stack operand and 176 rotates (base: 2890, 1276, 0). The
other benchmark executables are byte-identical to base (checked for image).

**Runs.** [crypto-ab.sh](crypto-ab.sh): base (`-O0`), base-o3 and base-lib (OpenSSL asm, from the section before),
AES-256-GCM, ECDSA and SHA-256, single thread on CPU 2, 3 s microtasks, 7 rounds with the build order rotated, with
`perf stat` cycles and instructions; box set up and restored as above. Data in [crypto-ab.csv](data.tar.xz), table in
[crypto-ab.txt](crypto-ab.txt).

| Benchmark | base (-O0) | base-o3 | base-lib (asm) | o3 / base | asm / o3 | IPC base, o3, asm |
|---|---|---|---|---|---|---|
| AES-256-GCM | 52.5 MB/s | 124.0 MB/s | 3875 MB/s | **2.36** | 31.3 | 2.99, 2.87, 2.82 |
| ECDSA P-256 signing | 322 /s | 1409 /s | 30366 /s | **4.37** | 21.6 | 1.85, 3.04, 2.08 |
| SHA-256 | 93.9 MB/s | 242.3 MB/s | 476.8 MB/s | **2.58** | 1.97 | 3.34, 3.86, 3.61 |

Spread over the 7 rounds at most 1.1% (max/min). SHA-256 takes 39.4 cycles per byte at `-O0`, 15.3 at `-O3` (the
usual figure for compiled C) and 7.8 with the AVX2 asm.

**Findings.**
- **Optimized, the three crypto benchmarks are 2.4-4.4 times faster.** ECDSA gains most: at `-O0` its bignum loops
  spill every limb (IPC 1.85), at `-O3` the 64x64->128 multiplies stay in registers (IPC 3.04).
- **The gap to the asm shrinks but stays large where the asm uses dedicated instructions:** AES-GCM ×31 (AES-NI and
  PCLMULQDQ against table AES and 4-bit GHASH), ECDSA ×22 (MULX/ADX P-256 against generic bignum), SHA-256 ×2 (AVX2,
  no dedicated instructions on the 10900K). The earlier ×74/×92/×5 were mostly `-O0`.
- **Effect on the score.** With the reference base scores unchanged, the three ratios would raise the single-thread
  geometric mean by (2.36 × 4.37 × 2.58)^(1/21) = ×1.17 on this CPU; new base scores would bring it back to 1000.
  What changes for comparisons between CPUs is the character of the three benchmarks: at `-O0` they are dominated by
  stack loads and stores, at `-O3` by register arithmetic. The overlap measurements made so far (distances, nearest
  neighbors) used the `-O0` versions.
- Nothing was changed in the project; the fix (and new base scores) is the owner's decision.

## Is anything else built at -O0? (2026-12-22, night)

**Check.** -O0 code keeps every variable on the stack. [o0-scan.py](o0-scan.py) takes, for each function of at least
50 instructions, the share of instructions with a `(%rsp)`/`(%rbp)` operand, and prints the median per symbol group
(name patterns) for each executable of the base-o3 build (the fixed OpenSSL); no box run. All 52 CMake targets'
`flags.make` have `-O3` (64 flag lines, none without an `-O` level).

| Group | Median stack share (functions) |
|---|---|
| OpenSSL, as committed (`-O0`) | 0.39 (844) |
| OpenSSL, base-o3 | 0.03 (823) |
| hwloc (prebuilt in the CI image) | **0.43** (312) |
| LLVM, Clang (prebuilt, compilation benchmark) | 0.04, 0.11 (27011, 26806) |
| libc++ (templates and prebuilt `libc++.a`) | 0.05-0.06 |
| Elpida, SQLite, QuickJS, zlib, mimalloc, the rest | 0.00-0.15 |

**Finding.** With OpenSSL fixed, only hwloc is `-O0`: `scripts/docker/build-autotools-based.sh` passes the sysroot-only
`CFLAGS` of `build-base.sh` to its `configure`, which then drops autoconf's `-O2` (the same mechanism as OpenSSL).
hwloc reads the topology before and around the runs and is not inside any measured loop, so no score depends on it.
Everything that runs in a benchmark is optimized; a wider audit is not needed.

## Decision (2026-12-23)

The owner keeps the single baseline build: no per-ISA-level score set. Reasons: v3 gives +2.2% ST / +3.4% MT on
average, concentrated in four benchmarks and partly set by compiler cost-model choices; the large gains need the
libraries' own SIMD/asm paths, which select code per CPU and per architecture (against code parity) and would make the
crypto scores measure which extensions a CPU has; and every level would need its own builds, base scores and checks.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
