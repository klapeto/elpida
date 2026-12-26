# Candidates: AV1 decoding and encoding, int8 inference, double precision (2026-12-22)

**Why.** Video decoding is the largest everyday CPU job the 21-benchmark set does not cover, and AV1 is what streaming
services and browsers serve; machines without AV1 hardware (most from before about 2020) decode it in software with
dav1d. The question was whether a dav1d benchmark would rank cores differently from the set, given that the set's
code-parity rule allows only dav1d's C code (its speed in real players comes from hand-written assembly, different on
each architecture). The owner then asked about encoding: the same test with libaom, the reference encoder, which
browsers use for AV1 video calls. Last, int8 quantized image classification: the one ML form not tried in the round-2
candidates ([candidates-2026-12-16](../candidates-2026-12-16/README.md)), which tested MobileNetV2 in float only. See
[Int8 image classification](#int8-image-classification). Then double precision, the last coverage gap: every
floating-point benchmark in the set is float32. See [Double precision](#double-precision).

Nothing here is in the repository's code.

**State:** built, checked and measured on the 10900K and the 13600K's P-core and E-core (x86_64). Only the 10900K is
reachable from the temporary office, so no AMD, ARM or i386 core. Findings: [Findings](#findings).

## Setup

**Test-only build.** `out/claude/src-cand4` is `git archive` of ba6e877c plus the submodules of the working tree, with
one added plugin, `src/Benchmarks/Candidates4` (`candidate4-benchmarks`); sources in [candidates/](candidates/).
Built with `scripts/docker/ci-build.sh x86_64-linux-gnu`, musl-lite and mimalloc like the real benchmarks.

- **dav1d 1.5.5, unchanged:** its 25 C sources and 13 bit-depth templates (8-bit only) built by
  [candidates/CMakeLists.txt](candidates/CMakeLists.txt) from the lists in its `src/meson.build`, with a hand-written
  [config.h](candidates/dav1d-config.h): `HAVE_ASM` 0 and no `ARCH_*` set, so every target compiles the same C paths
  (with `ARCH_X86` set, x86 builds use a different filter-intra table layout and 32/64-byte alignments even without
  assembly). C99, `-fomit-frame-pointer`, `NDEBUG`, as its Meson build.
- **Workload** ([candidates/Av1Decode.cpp](candidates/Av1Decode.cpp)): one iteration opens a decoder (1 thread,
  `max_frame_delay` 1), sends all 96 frames of an IVF file, takes every picture and closes the decoder: a player that
  decodes but does not display. Result in frames/s.
- **libaom 3.15.3 (b141d9c), unchanged,** added the same day: its own CMake build as a subdirectory, encoder only,
  `AOM_TARGET_CPU=generic` (its C code: `HAVE_SSE2`/`HAVE_AVX2`/`HAVE_NEON` 0, nothing for its CPU detection to
  select), so every target compiles the same C code.
- **Encoding workload** ([candidates/Av1Encode.cpp](candidates/Av1Encode.cpp)): the source is the 720p clip, decoded
  with dav1d when the task is built (not timed). One iteration creates an encoder (1 thread), encodes the first N
  frames, flushes and destroys it. Result in frames/s.

| # | Candidate | Input |
|---|---|---|
| 0 | AV1 decoding 1080p | 96 frames (4 s) of the Sintel trailer, 1920x1080, 1.40 Mbit/s |
| 1 | AV1 decoding 720p | the same 4 s at 1280x720, 0.86 Mbit/s |
| 2 | AV1 encoding 720p video call | the first 30 frames of the 720p clip; `AOM_USAGE_REALTIME`, speed 8, CBR 1500 kbit/s, no lag (as WebRTC) |
| 3 | AV1 encoding 720p file | the first 12 frames; `AOM_USAGE_GOOD_QUALITY`, speed 6 (the fastest of that mode), constant quality (`AOM_Q`, cq-level 32), default lag |

The frame counts keep an iteration at 1-17 s: in C, a P-core encodes 720p at about 18 frames/s in real-time mode and
1.3 frames/s in good-quality mode (a native C-only `aomenc` gave 1080p real-time 6.4 frames/s, so 1080p was not
used).

Inputs: [inputs/](inputs/) (the two IVF files, 1.1 MB, kept because they cannot be downloaded; how they were made and
licences in [inputs/sources.txt](inputs/sources.txt)). SVT-AV1 1.7.0, preset 6, CRF 32, keyframe every 2 s: about the
bitrates streaming services use for AV1 at these sizes.

**Checks.** The first iteration of each run prints an FNV-1a hash of every decoded plane. On all 30 runs (10900K,
P-core, E-core) the hashes are the same, and the same as ffmpeg's libdav1d (with its assembly) decoding to raw video:
the C-only build is bit-exact. The encoders print the size and an FNV-1a hash of their bitstream: on all 30 runs
the same (video call 30 packets, 175278 bytes, 421f6297c89f583d; file 12 packets, 69226 bytes, fcc04bb07ff3b36d).

**Runs.** [run-av1.sh](run-av1.sh) `OUT PROCESSOR 5 [INDICES]`: 5 rounds of the candidates single-thread pinned, 5 s
(a decoding iteration is 1.3-3.2 s; an encoding one 1.7-3.2 s for the video call and 9-17 s for the file, so the file
encode is one iteration per run). Decoding first (indices 0 1), then encoding (`"2 3"`).

- **10900K:** turbo off, `performance` governor, `cron`, `anacron`, `man-db`, `systemd-tmpfiles-clean` stopped,
  `perf_event_paranoid` 0 (all restored afterwards, paranoid back to 4). CPU 2, 2026-12-22 16:30-16:32; then
  [counters.sh](counters.sh), 3 rounds under `perf stat`. Data: [10900k-x64/](data.tar.xz). Encoding the same way,
  16:46-16:51 (box restored in between): [10900k-x64-enc/](data.tar.xz).
- **13600K:** default settings, desktop idle (load 0.4 at the start), CPU 0 (P-core) 16:33-16:35, then CPU 12 (E-core)
  16:35-16:37; encoding 16:53-17:00, the same cores. Data: [13600k/](data.tar.xz) (`*-enc` for encoding).

## Results

Medians of 5 runs (spread max-min over median):

| Candidate (frames/s) | 10900K | P-core | E-core |
|---|---|---|---|
| AV1 decoding 1080p | 31.52 (0.07%) | 58.37 (0.52%) | 35.98 (0.75%) |
| AV1 decoding 720p | 77.61 (0.07%) | 142.20 (0.59%) | 89.10 (0.71%) |
| AV1 encoding 720p video call | 9.355 (0.24%) | 18.12 (0.14%) | 10.06 (0.27%) |
| AV1 encoding 720p file | 0.7003 (0.11%) | 1.317 (0.24%) | 0.7737 (0.14%) |

Even in C, one 10900K core at 3.7 GHz decodes 1080p24 in real time (1.3x). The C encoder is far from real time: a
video call at 720p30 would need about 3x the 10900K core.

**10900K counters** (medians of 3, user mode; [10900k-x64/counters.csv](data.tar.xz)):

| Candidate | IPC | Cycles stalled on L1D / L2 / L3 misses | L3 misses / 1000 instructions |
|---|---|---|---|
| AV1 decoding 1080p | 2.99 | 0.64% / 0.47% / 0.13% | 0.128 |
| AV1 decoding 720p | 2.95 | 0.59% / 0.40% / 0.02% | 0.024 |
| AV1 encoding 720p video call | 3.07 | 1.48% / 1.16% / 0.11% | 0.146 |
| AV1 encoding 720p file | 3.08 | 1.09% / 0.84% / 0.08% | 0.088 |

The 1080p decode touches DRAM (a 1080p frame is about 3 MB and AV1 keeps up to 8 reference frames) but waits on it
for 0.13% of cycles; 720p hardly at all. The encoders' motion search reads more around the reference frames (L2-miss
stalls about 1%) but waits on DRAM for 0.1% of cycles. None depends on memory performance.

## Overlap with the 21-benchmark set

[analyze.py](analyze.py), the method and baseline data of candidates-2026-12-19 (overlap-2026-12-16's 20 benchmarks
plus Chess search; 10900K / P-core and E-core / P-core). Output: [analyze.txt](analyze.txt).

| Candidate | 10900K / P | E / P | Nearest current benchmark |
|---|---|---|---|
| AV1 decoding 1080p | 1.037 | 1.020 | SQLite 0.9, JPEG decoding 2.0, XML 3.7 |
| AV1 decoding 720p | 1.048 | 1.037 | SQLite 2.2, XML 2.5, JPEG decoding 2.9 |
| AV1 encoding 720p video call | 0.991 | 0.918 | Spectrogram 2.1, C++ Compilation 3.7, Tiled RT 4.7 |
| AV1 encoding 720p file | 1.021 | 0.972 | C++ Compilation 1.0, SQLite 2.7, JPEG decoding 2.7 |

The 21 current benchmarks' nearest-neighbour distance on these two comparisons: median 3.4%, range 1.3-19.3%.

## Findings

- **AV1 decoding ranks these cores like the set as a whole.** Its deviations (1.02-1.05) are near the set's
  geometric mean, and its nearest benchmark, SQLite, is 0.9% away (720p 2.2%), closer than the set's median spacing
  (3.4%) and closer than SAT solving (4.0%), which was not taken for that reason. 1080p and 720p rank alike
  (1.3% apart); the size changes the memory traffic, not the ranking.
- **AV1 encoding is near the centre too:** the file encode is 1.0% from C++ compilation, the video call 2.1% from
  Spectrogram, both under the set's median spacing. The video call leans a little towards the P-core over the E-core
  (0.918), as Spectrogram does; nothing else separates them from the set.
- **Steady:** decoding 0.07% spread on the 10900K, 0.5-0.75% on the desktop 13600K; encoding 0.1-0.3% everywhere.
- **What C-only means here:** the decode is a broad mix (entropy decoding, prediction, transforms, loop filters) at
  IPC 3.0 with no dominant loop, which is why it sits at the centre; the encoders (motion search, transforms,
  rate-distortion decisions) likewise, at IPC 3.1. With their SIMD, dav1d's and libaom's time goes to vector kernels
  that would rank cores by vector width instead; those versions cannot be in the set under the code-parity rule.
- **Limits:** two comparisons only, all Intel x86_64. A core with a very different balance (the Prescott's long
  pipeline, the Pi's Cortex-A72, Zen) could place it elsewhere; not checked.

## Int8 image classification

**Why.** Quantized int8 inference is how runtimes (TFLite, XNNPACK, ONNX Runtime) usually run vision models on CPUs:
8-bit weights and activations, 32-bit integer accumulators. It loads integer multiply throughput, which no current
benchmark does in this form. Round 2's float version (runtime-style kernels) ranked these cores near the set's centre.

**Setup.** Index 4 of the same test plugin, [candidates/MlInt8.cpp](candidates/MlInt8.cpp); index 5 is round 2's
float version (`BatchD.cpp`, unchanged but for the namespace; not copied here again) as a same-build comparison. The
same MobileNetV2 1.0 224, op list, weights and photo as round 2 (`mobilenet-ops.txt`, `mobilenet-weights.f32`,
`mobilenet-input.f32`; how they were made in candidates-2026-12-16/inputs).

- **Quantization** (at setup, not timed): a float pass over the photo, all tensors kept, gives each tensor's range
  (calibration on that image); activations int8 asymmetric per tensor (scale and zero point from the range with 0
  included); weights int8 symmetric per output channel (max |w| / 127); bias int32 at input scale x weight scale, with
  the input zero point folded in (bias - zp_in x the channel's weight sum), as XNNPACK packs qc8w weights.
- **Kernels** modelled on XNNPACK's scalar qs8 microkernels: qs8-qc8w-gemm 4x4 (1x1 convolutions) and 1x4
  (classifier), qs8-qc8w-igemm 4x4 (first 3x3 convolution), qs8-qc8w-dwconv 9p1c (depthwise 3x3), int32 accumulators,
  fp32 "fmagic" requantization (scale per channel, clamp, add 1.5 x 2^23, read the bits); qs8-vadd with fixed-point
  multipliers (shift chosen so the larger is in [2^19, 2^20)); global average pooling as an int32 sum with fp32
  requantization; ReLU6 as the requantization clamp; input conversion f32 to int8 (fmagic) in every inference. NHWC,
  indirection buffers with a padding row of the input zero point, int8 arena planned by tensor lifetime: 1.7 MB
  (float: 6.8 MB).
- **Checks** (printed by the first inference): the float pass against the ONNX reference output, max difference
  7e-6. Int8 against the float pass: top 1 and 2 the same (217, 203), 4 of the top 5 (float 217 203 216 215 792, int8
  217 203 215 216 212), largest logit difference 0.82 with logits up to 9.09: ordinary post-training quantization
  quality for MobileNetV2 with one calibration image. Int8 output hash 96a9f4dc9f29016d on all 30 runs.
- **A per-layer check** (`CAND_ML_DEBUG`, dequantized int8 against the float pass after each op) found one bug during
  setup: the requantization limits of layers without ReLU6 came from `lround` of an infinity (undefined), which made
  every output wrong. Fixed before any measurement.
- **Code generation:** the compiler (the CI toolchain, x86_64 baseline SSE2) vectorizes the float 4x4 tile across its
  4 columns (`mulps`, `addps`) but not the int8 one, because SSE2 has no 32-bit vector multiply (`pmulld` is SSE4.1):
  the int8 kernels run scalar `imul` (148 in the object, against 34 `pmullw`). On a target with a 32-bit vector
  multiply in its baseline (AArch64) the compiler may vectorize the int8 tile too.

**Runs.** [run-av1.sh](run-av1.sh) with `"4 5"`, 5 rounds, pinned, 5 s, then [counters.sh](counters.sh) 3 rounds.
10900K as above, 17:19-17:21, box restored afterwards: [10900k-x64-ml/](data.tar.xz). 13600K CPU 0 then CPU 12,
17:21-17:24: [13600k/](data.tar.xz) (`*-ml`). Two of the owner's libvirt VMs had started on the 13600K about 10 minutes
before (about 0.35 of a core each, the machine 95% idle); not stopped. The float network serves as a control: it
gives 45.57 (P-core) and 28.97 (E-core) against round 2's 45.42 and 29.50, and 23.83 on the 10900K against 23.75.

| Inferences/s (spread) | 10900K | P-core | E-core |
|---|---|---|---|
| Int8 | 11.99 (0.34%) | 23.23 (0.61%) | 12.65 (0.17%) |
| Float, runtime kernels | 23.83 (0.74%) | 45.57 (4.13%) | 28.97 (0.69%) |

The float P-core spread is one round at 43.87 (round 5); the other four are within 0.5%.

**10900K counters** (medians of 3): int8 IPC 3.02, cycles stalled on L1D / L2 / L3 misses 0.09% / 0.08% / 0.03%;
float IPC 3.86, 0.92% / 0.69% / 0.32%. Int8 keeps its 1.7 MB arena and 3.5 MB of weights in cache; neither depends on
memory performance.

| Candidate | 10900K / P | E / P | Nearest current benchmark |
|---|---|---|---|
| Image classification int8 | 0.991 | 0.901 | Spectrogram 1.6, C++ Compilation 4.9, Tiled RT 5.8 |
| Image classification float (runtime kernels) | 1.004 | 1.052 | Json Parsing 1.9, XML 3.6, SQLite 3.7 |

**Findings.**

- **Int8 inference is not distinct on these cores either:** 1.6% from Spectrogram. The E-core is weaker at it than at
  the set's average (0.901), as at Spectrogram (0.900) and the AV1 video call (0.918).
- **Int8 and float rank the E-core differently** (0.901 against 1.052, about 15% apart), so the two forms of the same
  network measure different things; but each lands next to a current benchmark.
- **Int8 is half the speed of float here** (0.50-0.52x on the 10900K and the P-core, 0.44x on the E-core), the opposite
  of real runtimes, where int8 SIMD kernels are faster than float ones. That comes from the code-parity build: the
  float tile is vectorized with SSE, the int8 one cannot be on baseline x86_64.

## Double precision

**Why.** Every floating-point benchmark in the set uses Elpida's `Float` (float32); Route finding uses double only to
parse coordinates. Round 3's sparse CG solver ([candidates-2026-12-19](../candidates-2026-12-19/README.md)) was double
but looked distinct only through the add latency of its single running sums. Two common double-precision jobs:

| # | Candidate | One iteration | Unit |
|---|---|---|---|
| 6 | Satellite pass prediction (SGP4) | For each of the 15744 satellites in CelesTrak's active catalogue, SGP4 positions over 10 minutes at 1-minute steps from 2026-12-22 18:00 UTC, each turned into azimuth and elevation for an observer in Cambridge (UK), as a tracker's pass search does (Gpredict, Stellarium, Skyfield). Vallado's SGP4 (WGS-72, improved mode), unchanged; TLEs parsed and initialised at Prepare | positions |
| 7 | Gaussian-process regression | scikit-learn's `GaussianProcessRegressor.fit` + `predict(return_std=True)` in plain loops: RBF kernel on 256 OSM road nodes (target: each node's number of road segments), Cholesky, two triangular solves for alpha, cross-kernel to 256 query nodes, mean, V = L^-1 K* for the standard deviations | fits |
| 8 | Gaussian-process regression (BLAS-style) | The same steps as LAPACK and OpenBLAS run them: blocked dpotrf (block 32: dsyrk, dpotf2, dgemm, dtrsm) and blocked dtrsm for V, the updates through a 4x4 register-tiled GEMM (the compiler vectorizes it with `mulpd`/`addpd`); the kernel matrix filled whole, as scikit-learn's | fits |

Sources: [candidates/Sgp4Pass.cpp](candidates/Sgp4Pass.cpp), [candidates/GpRegression.cpp](candidates/GpRegression.cpp);
inputs in [inputs/sources.txt](inputs/sources.txt) (the TLE file as `inputs/active.tle.xz`).

**Checks.** SGP4: all 15744 satellites propagate without errors, 9931 of the 157440 positions are above the
horizon, and the hash is the same on every run and core (`40b18b091ee94d19`). GP: the predictions' standard deviation
averages 0.33 against a prior of 1 (the kernel links the training and query nodes); the BLAS-style version agrees
with the plain one to about 1e-14 relative (mean of predictions -0.042774417658520469 against ...519907); hashes the
same on every run and core.

**Runs.** [run-av1.sh](run-av1.sh), 5 rounds, pinned, 5 s, then [counters.sh](counters.sh) 3 rounds, on the 10900K
set up as above (restored after each session): indices `"6 7"` 18:53-18:55 ([10900k-x64-double/](data.tar.xz)),
index 8 19:01-19:02 ([10900k-x64-double-blas/](data.tar.xz)). 13600K CPU 0 then CPU 12, with index 5 (float
inference) as a load control: `"5 6 7"` 18:53-18:57, `"5 8"` 19:01-19:04 ([13600k/](data.tar.xz), `*-double`,
`*-double-blas`). Desktop load about 1.5 (Firefox, Steam), no VMs. The control gives 45.69 and 45.61 (P-core), 29.25
and 28.94 (E-core) against 45.57 and 28.97 earlier today; [analyze.py](analyze.py) leaves these control runs out.
Index 8 was built after the phase timer below was added (`CAND_GP_PHASES`, a test of one flag per phase when unset);
indices 6 and 7 were measured with the build before it.

| Throughput (spread) | 10900K | P-core | E-core |
|---|---|---|---|
| SGP4, positions/s | 2488834 (0.26%) | 4652810 (0.67%) | 2626727 (0.21%) |
| GP regression, fits/s | 265.83 (0.36%) | 609.66 (1.17%) | 317.18 (0.14%) |
| GP regression BLAS-style, fits/s | 283.47 (1.39%) | 624.25 (0.20%) | 357.42 (0.20%) |

**10900K counters** (medians of 3): SGP4 IPC 1.79, cycles stalled on L1D / L2 / L3 misses 0.2% / 0.1% / 0.03%; GP
IPC 2.98, 2.0% / 1.6% / 0.00%; BLAS-style IPC 2.64, 9.3% / 8.5% / 0.00%. None depends on memory. The BLAS-style dtrsm
streams its 512 KB right-hand side (256 x 256 doubles) through the 10900K's 256 KB L2 for each block; OpenBLAS would
also block for L2.

**Where the GP time goes** (`CAND_GP_PHASES`, ms per fit, 1000-2000 fits after the measured runs; files
`phases-7.txt`, `phases-8.txt` in the `*-double-blas` directories):

| Phase | 10900K plain / BLAS | P-core plain / BLAS | E-core plain / BLAS |
|---|---|---|---|
| Kernel matrix (exp) | 0.22 / 0.43 | 0.10 / 0.19 | 0.19 / 0.37 |
| Cholesky | 0.87 / 0.84 | 0.38 / 0.33 | 0.74 / 0.55 |
| Cross-kernel (exp) | 0.41 / 0.41 | 0.18 / 0.18 | 0.37 / 0.37 |
| V = L^-1 K* | 2.19 / 1.72 | 0.91 / 0.87 | 1.70 / 1.43 |
| Other (solves, mean, variance) | 0.09 / 0.08 | 0.04 / 0.04 | 0.06 / 0.06 |

The plain version's triangular solve is axpy rows (`r[q] -= l * s[q]`): a load, a multiply, a subtract and a store per
2 doubles, bound by stores (one per cycle on Skylake, two on Golden Cove). The BLAS-style GEMM keeps its
tile in registers and stores once per 32 steps.

| Candidate | 10900K / P | E / P | Nearest current benchmark |
|---|---|---|---|
| Satellite pass prediction (SGP4) | 1.027 | 0.934 | C++ Compilation 1.9, Spectrogram 2.8, JPEG decoding 4.8 |
| Gaussian-process regression (plain loops) | 0.837 | 0.861 | Tiled SVG 3.4, Regex (Boost) 8.0, Physics 8.6 |
| Gaussian-process regression (BLAS-style) | 0.872 | 0.947 | Regex (Boost) 1.0, Physics 2.7, Photo filters 5.5 |

**Findings.**

- **SGP4 is not distinct:** 1.9% from C++ compilation. It is branchy scalar double code with libm calls (IPC 1.79),
  and these cores run it like the set's average.
- **GP regression in plain loops looks distinct (3.4% from Tiled SVG, the set's median spacing) only by store
  throughput**, the same way round 2's onnx2c network and round 3's sparse solver looked distinct through one
  bottleneck of naive code. Written the way the libraries that real GP fits run on do it (blocked, register-tiled), it
  lands 1.0% from Regex. The E-core gains most from blocking (317 to 357 fits/s); the P-core nothing (609 to 624).
- **Double precision adds no new ranking on these cores.** Without SIMD beyond the baseline (code parity), double
  arithmetic runs on the same scalar and SSE2 units as float, at half the lanes; the set's float benchmarks already
  load them.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
