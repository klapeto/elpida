# Candidate benchmarks for a more diverse set, 2026-12-16

**Why.** [overlap-2026-12-16](../overlap-2026-12-16/README.md) found little redundancy in the 20-benchmark set.
The question here is what kinds of work it does not cover yet. The owner chose nine single-thread candidates and one
multi-thread candidate:

- modern compression codecs (zstd, xz);
- video (H.264 decoding and encoding);
- a chess engine search;
- text shaping;
- ML inference (image classification);
- Opus audio encoding;
- WebP image encoding;
- multi-threaded H.264 encoding.

Nothing here is in the repository's code.

**State:** built, checked and measured on five cores: the 10900K, the 13600K's P-core and E-core (x86_64 build),
its P-core with the i386 build, and the Prescott (i386 build). Findings: [Findings](#findings).

## Setup

**Test-only build.** `out/claude/src-cand2` is a copy of the working tree at 2691fb30 with one added plugin,
`src/Benchmarks/Candidates2` (`candidate2-benchmarks`). Each workload is one MicroTask, and its inputs are read at
Prepare from `$ELPIDA_CAND_DIR`. Sources: [candidates/](candidates/). The libraries are not copied here; their commits
are in [inputs/libraries.txt](inputs/libraries.txt). The build uses the CI images (`scripts/docker/ci-build.sh`,
x86_64-linux-gnu and i386-linux-gnu, Qt off), with musl-lite and mimalloc like the real benchmarks.

Every library is built as plain C/C++ on every target: no assembly, no SIMD intrinsics, no runtime CPU detection
([code-parity.md](../../code-parity.md)).

| # | Candidate | Library | One iteration | Unit |
|---|---|---|---|---|
| 0 | zstd decompression | zstd 1.5.7: `ZSTD_DISABLE_ASM`, `DYNAMIC_BMI2=0`, `ZSTD_NO_INTRINSICS` | Decompress `files.tar.zst` (the 1.25 MB tar of real files of the zlib decompression input, `zstd -19`, 296 KB), reused context | B (decompressed) |
| 1 | xz decompression | liblzma 5.8.1 (xz): decoders only, no threads, table CRC (no CLMUL/ARM CRC), `LZMA_RANGE_DECODER_CONFIG=0` (no x86-64 assembly range decoder) | `lzma_stream_buffer_decode` of `files.tar.xz` (`xz -6`, CRC64, 291 KB) | B (decompressed) |
| 2 | Chess search | Stockfish 11 (classical evaluation, no NNUE net), C++11, no POPCNT/PEXT (its software popcount), `IS_64BIT` on 64-bit | Its 42 bench positions (from real games, the Chess960 ones left out) to depth 10, one search thread, 4 MB hash cleared each iteration | positions |
| 3 | Text shaping | HarfBuzz 11.2.1 amalgamation, `HB_NO_MT` | Shape 102 paragraphs of the Wikipedia article "Earth" (about 16 KB each in English, Greek, Russian, Vietnamese with Noto Sans; Arabic with Noto Sans Arabic; Hindi with Noto Sans Devanagari; 100 KB) at 16 px and break them into 600 px lines at spaces | B (UTF-8) |
| 4 | H.264 decoding | openh264 2.6.0 decoder, no `X86_ASM`/`HAVE_NEON` | 4 s of Big Buck Bunny 1280x720, 24 fps, 96 frames, Constrained Baseline (the video-call profile), NAL by NAL, new decoder per iteration | frames |
| 5 | H.264 encoding | x264 stable (0.165): `--disable-asm` config, 8 bit, 4:2:0, `HAVE_THP 0` (no Linux huge-page madvise) | Encode 48 raw frames of the same clip, preset veryfast (the streaming default), CRF 23, High profile, 1 thread, new encoder per iteration | frames |
| 6 | H.264 encoding (multi-threaded) | same | 96 frames, x264's frame threads, one per logical processor, unpinned | frames |
| 7 | Opus encoding | libopus 1.5.2: float, no intrinsics or RTCD, no DNN features | Encode the FLAC decoding input (Figaro overture, 10 s) resampled to 48 kHz stereo, 128 kbit/s, application audio, complexity 10, 20 ms frames | B (PCM) |
| 8 | WebP encoding | libwebp 1.5.0 encoder, `HAVE_CONFIG_H` with no `WEBP_HAVE_*` (no SSE2/SSE4.1/NEON) | `WebPEncodeRGB` of the image benchmarks' photo (1024x1030 RGB), quality 75 (method 4) | B (RGB) |
| 9 | Image classification | MobileNetV2 1.0 224 (ONNX model zoo `mobilenetv2-12`, float, 14 MB weights) compiled to C by onnx2c 1154edb | One inference on the photo, scaled and center-cropped to 224x224, ImageNet-normalized | inferences |

Inputs: [inputs/make-inputs.sh](inputs/make-inputs.sh) (how each was made), checksums in
[inputs/sha256.txt](inputs/sha256.txt). The Wikipedia revisions are en 1391194814, el 11644923, ru 156556430,
ar 78557222, hi 6655725 and vi 75896307. The inputs are not kept here.

**Checks of the outputs:**

- **H.264 decoding:** openh264's output was compared frame by frame with ffmpeg's decode of the same stream.
  - The first stream, High profile with B-frames (x264 preset medium), decoded inexactly: 12 of 96 frames identical, the
    others differing in 200-450 luma pixels.
  - Without B-frames (`-bf 0`) it was identical. With B-frames it was never identical, whether or not weighted
    prediction, weighted bi-prediction or the B-pyramid was on, or the direct mode was temporal.
  - openh264 is made for WebRTC video calls (Constrained Baseline), so the candidate uses a Constrained Baseline
    stream. Its decode is identical to ffmpeg's.
- **Image classification:** onnx2c cannot compile the export's run-time flatten shape (Shape/Gather/Unsqueeze/Concat
  into Reshape). [inputs/fix-reshape.py](inputs/fix-reshape.py) makes it the constant `[1, -1]` and fixes the batch to
  1. The generated C's output matches ONNX Runtime 1.32 on the original model within 1.5e-5 (outputs up to 9.1), with
  the same top 5. The photo is outside ImageNet's classes (top 1: English springer); the network has no data-dependent
  control flow.
- **Chess:** the search runs on Stockfish's own thread, created on the measured thread at the first iteration, so it
  inherits the pinning. Its UCI output is discarded.
- **The other workloads** check their return codes and output sizes.

## Results: 10900K

Turbo off, `performance` governor (both set again at 19:59: the machine had been rebooted, and a first start with turbo
on was stopped). CPU 2, 5 s per run, 5 rounds ([run-candidates.sh](run-candidates.sh)), 2026-12-16 20:32-20:37. No
logins during the run.

| Candidate | Median | Spread |
|---|---|---|
| zstd decompression | 813.8 MB/s | 0.75% |
| xz decompression | 90.62 MB/s | 0.02% |
| Chess search | 83.49 positions/s | 0.41% |
| Text shaping | 7.771 MB/s | 0.58% |
| H.264 decoding | 386.4 frames/s | 0.26% |
| H.264 encoding | 45.47 frames/s | 0.14% |
| H.264 encoding (multi-threaded, 20 threads) | 252.8 frames/s (5.6x single-thread) | 0.83% |
| Opus encoding | 19.33 MB/s | 0.04% |
| WebP encoding | 14.99 MB/s | 0.14% |
| Image classification | 4.660 inferences/s | 0.45% |

Data: [10900k-x64](data.tar.xz). An earlier run of the build before image classification was added
([10900k-x64-first](data.tar.xz), 19:59-20:04) agrees within 0.4% for every candidate. Adding the 14 MB model to
the executable did not move the others.

## Results: all cores

Same script and settings: 5 rounds, 5 s per run, pinned, the multi-threaded H.264 encoding unpinned on all logical
processors. The 13600K was run at default settings with the desktop idle, 2026-12-17 11:59-12:14 ([run-13600k.sh](run-13600k.sh),
[13600k](data.tar.xz)). The Prescott ran on CPU 0 (its HT sibling idle), 11:59-12:06 ([prescott-i386](data.tar.xz)). The
13600K's three passes each run the multi-threaded encoding: the E-core pass is the same measurement as the P-core pass.

| Candidate | 10900K | P-core | E-core | P-core i386 | Prescott |
|---|---|---|---|---|---|
| zstd decompression (MB/s) | 813.8 | 1442 | 1005 | 1085 | 123.2 |
| xz decompression (MB/s) | 90.62 | 136.1 | 101.5 | 125.1 | 25.29 |
| Chess search (positions/s) | 83.49 | 137.5 | 102.7 | 105.6 | 13.76 |
| Text shaping (MB/s) | 7.771 | 13.62 | 8.28 | 10.45 | 1.758 |
| H.264 decoding (frames/s) | 386.4 | 719.6 | 467.8 | 577 | 64.41 |
| H.264 encoding (frames/s) | 45.47 | 85.81 | 54.64 | 74.28 | 9.195 |
| H.264 encoding MT (frames/s) | 252.8 | 407.7 | 408.5 | 351.9 | 10.48 |
| Opus encoding (MB/s) | 19.33 | 36.39 | 21.43 | 31.72 | 4.452 |
| WebP encoding (MB/s) | 14.99 | 25.7 | 16.87 | 21.3 | 3.808 |
| Image classification (inferences/s) | 4.66 | 14.27 | 6.588 | 14.14 | 1.198 |

Run-to-run spread (max-min over median): at most 1.7% for every single-thread candidate on every core (zstd on the
E-core and with i386 on the P-core), most under 0.6%. The multi-threaded encoding spreads 0.5-4.8%.

## Overlap with the 20-benchmark set

[analyze.py](analyze.py) uses the method of [overlap-2026-12-16](../overlap-2026-12-16/README.md) and that record's
data for the 20 current benchmarks on the same cores. There are three comparisons: 10900K / P-core, E-core / P-core
(x86_64) and Prescott / P-core (i386). The Celeron M is not in this test. The deviations are taken against the geometric
mean of the 20 current benchmarks' ratios, so the candidates do not move the reference. Output: [analyze.txt](analyze.txt).

| Candidate | 10900K / P | E / P | Prescott / P i386 | Nearest current benchmark | Nearest candidate |
|---|---|---|---|---|---|
| Image classification | 0.632 | 0.772 | 0.636 | ECDSA 22.4 | H.264 decoding 38.3 |
| xz decompression | 1.288 | 1.247 | 1.518 | PNG decoding 9.8 | WebP encoding 12.8 |
| Chess search | 1.175 | 1.249 | 0.978 | FLAC decoding 8.0 | zstd 9.8 |
| WebP encoding | 1.129 | 1.098 | 1.342 | Route finding 7.9 | Text shaping 5.8 |
| H.264 decoding | 1.039 | 1.087 | 0.838 | FLAC decoding 5.9 | zstd 5.1 |
| Opus encoding | 1.028 | 0.985 | 1.054 | SQLite 5.2 | H.264 encoding 8.5 |
| Text shaping | 1.104 | 1.017 | 1.263 | Route finding 4.1 | WebP encoding 5.8 |
| H.264 encoding | 1.025 | 1.065 | 0.929 | SQLite 3.7 | H.264 decoding 6.1 |
| zstd decompression | 1.092 | 1.166 | 0.852 | FLAC decoding 2.6 | H.264 decoding 5.1 |

For comparison, the nearest-neighbour distance of the 20 current benchmarks among themselves on the same three
comparisons: median 7.3%, range 3.3-17.9%.

**Multi-thread scaling** ([mt-scaling.py](mt-scaling.py), [mt-scaling.txt](mt-scaling.txt); full runs of each machine
for the current four: 10900K the 2026-12-15 reference session, 13600K hybrid-13600k-2026-12-14, Prescott
prescott-2026-12-14):

| Multi-thread / single-thread | C++ Compilation | Tiled RT | Tiled SVG | Parallel zlib | H.264 encoding |
|---|---|---|---|---|---|
| 10900K (20 threads) | 12.54 | 11.74 | 10.97 | 13.77 | 5.56 |
| 13600K (20 threads) | 11.37 | 11.32 | 9.68 | 14.13 | 4.75 |
| Prescott (2 threads, i386) | 1.28 | 1.31 | 1.47 | 1.37 | 1.14 |

## Findings

- **Image classification ranks cores differently from everything in the set**, but mostly through how onnx2c writes
  the network, not through ML as real runtimes run it. Its nearest current benchmark is 22.4% away, further than any
  current benchmark is from its own nearest (at most 17.9%). The P-core is 3.1x the 10900K here against 1.5-1.9x on the
  other candidates. The memory check below shows that this is not memory on the 10900K and the 13600K. The cause is
  in the generated code: each output value is one running sum (up to 960 multiply-adds in a row), so the loops are
  bound by the latency of the floating-point add (no `-ffast-math`, so the compiler keeps the order). Real ML kernels,
  including the plain-C ones portable runtimes ship, keep many independent sums and are bound by throughput. The i386
  build is as fast as x86_64 on the P-core (14.14 against 14.27), the only candidate with no 64-bit gain.
- **xz decompression, chess search and WebP encoding add moderately** (8-10% from their nearest current benchmark,
  about the set's median of 7.3%). xz is above average on every older core, more than zlib decompression on the 10900K
  and the E-core, less on the Prescott.
- **zstd decompression nearly duplicates FLAC decoding on these cores** (2.6%). **H.264 encoding** (3.7% from SQLite)
  and **text shaping** (4.1% from route finding) are also close to current benchmarks. **H.264 decoding** (5.9%) and
  **Opus encoding** (5.2%) are in between. Close on these Intel cores does not mean close everywhere: AES-256-GCM and
  SHA-256 are 4.5% apart here but differ by 7-10% on an Ice Lake and a Zen core ([overlap-2026-12-16](../overlap-2026-12-16/README.md)).
- **Multi-threaded H.264 encoding scales much less than the current multi-thread benchmarks:** 5.6x on the 10900K and
  4.8x on the 13600K against 9.7-14.1x. x264's frame threads wait on each other's reference rows, and 720p limits how
  many frames are in flight. That is how real encoders behave at this size, but as a multi-thread benchmark it would
  mostly add another single-thread speed measurement. On the Prescott (one core, HT) it gains 14%.
- **Limits:** three comparisons, all Intel cores. No AMD or ARM core is reachable from this office. The libraries run
  without their SIMD code, so real software is faster, and by different amounts per core.

## Image classification: memory check (2026-12-17)

The 224x224 network reads about 25 MB per inference: 14 MB of weights and three activation buffers of 4.8, 4.8 and
1.8 MB (onnx2c's static unions). That is more than the 10900K's 20 MB L3 and about the 13600K's 24 MB.

**Test.** The same network was generated for 160x160 and 112x112 inputs ([inputs/resize-input.py](inputs/resize-input.py),
then onnx2c with another function name): the same 14 MB of weights, with activations and compute scaling with the image
area. Indices 10 and 11 of the test plugin (memory check only). [run-ml-memory.sh](run-ml-memory.sh): 3 rounds of the
three sizes, pinned, 5 s. On the 10900K (turbo off and `performance` set again at 12:45: it had been rebooted;
`perf_event_paranoid` 0 for the run, 4 again after) with perf counters. On the 13600K P-core and E-core and on the
Prescott, timings only. 2026-12-17 12:45-12:48. Data: [ml-memory](ml-memory/), summary:
[ml-memory/summary.py](ml-memory/summary.py), [ml-memory/summary.txt](ml-memory/summary.txt).

| Core | 224: inferences/s | Per-pixel speed 160 / 224 | Per-pixel speed 112 / 224 |
|---|---|---|---|
| 10900K (L3 20 MB) | 4.660 | 0.997 | 0.869 |
| 13600K P-core (L3 24 MB) | 14.24 | 1.001 | 0.878 |
| 13600K E-core | 6.578 | 0.993 | 0.871 |
| Prescott (L2 1 MB, no L3) | 1.197 | 1.131 | 1.182 |

10900K counters: IPC 1.49 at every size. Cycles stalled on L3 misses 0.08% (224), 0.08% (160), 0.03% (112). On L2
misses 1.6%, 0.7%, 0.3%. L3 demand misses 0.003 per 1000 instructions.

- **No memory dependence on the 10900K and the 13600K.** The working set stays in their L3, almost no cycle waits on
  DRAM, and the three cores scale the same way with size. The 112 network is about 13% slower per pixel on all three
  (work that does not shrink with the image: the classifier layer and the passes over the weights).
- **On the Prescott the 224 network depends on memory.** It gets 13% (160) and 18% (112) faster per pixel where the
  other cores stay level or get 13% slower: against the 10900K, 1.135 at 160 and 1.360 at 112. At 224 about a quarter
  of its time goes to activations that do not fit its 1 MB L2. That is more than Box2D's 30-row scene lost on the
  Raspberry Pi 4 (12.6%) in the 2026-12-12 candidates, which was made smaller for that reason.
- **What it would take:** a smaller activation footprint for small caches (a smaller image or a narrower network),
  and plain-C kernels that compute the way real runtimes do (several independent sums, GEMM tiles) instead of onnx2c's
  single running sum. The kernels were tried next (below).

## Image classification with runtime-style kernels (2026-12-17)

The same MobileNetV2, computed the way portable inference runtimes compute it without SIMD, to see whether the distinct
ranking of the onnx2c version survives realistic code. Test plugin index 12 (224), with 13 (160) and 14 (112) for the
memory check; source [candidates/BatchD.cpp](candidates/BatchD.cpp).

- **Weights:** [inputs/export-weights.py](inputs/export-weights.py) (onnx 1.23.2 in ubuntu:24.04) writes the
  reshape-fixed model as an op list (`mobilenet-ops.txt`, 64 ops) and raw floats (`mobilenet-weights.f32`, 13.95 MB).
  Batch norm is already folded in the export; each ReLU6 (Clip 0-6) is fused into its convolution.
- **Kernels**, modelled on XNNPACK's scalar microkernels: 1x1 convolutions as a 4x4 GEMM tile (16 independent sums),
  the first 3x3 convolution as a 4x4 indirect GEMM, the depthwise 3x3 convolutions as 9 taps with two sums per channel
  (9p1c acc2), the classifier as a 1x4 GEMM. NHWC activations, weights packed once at setup, indirection buffers for
  the 3x3 convolutions (padding through a zero row), activations in one arena placed by tensor lifetime (first fit):
  6.8 MB at 224 (onnx2c: 11.4 MB in static unions), 3.5 MB at 160, 1.7 MB at 112.
- **Output check:** at 224 the largest difference from the ONNX reference output is 1.5e-5 (logits up to 9.1), same
  top 5. At 160 and 112 it differs from onnx2c's output for the same sizes by 1.8e-5 and 4.0e-5.
- **Runs:** [run-ml-memory.sh](run-ml-memory.sh) with `IDX="12 13 14"`, 5 rounds, pinned, 5 s per run. 10900K (turbo
  off, `performance`, with perf counters; `perf_event_paranoid` 0 for the run, 4 again after) and Prescott,
  2026-12-17 14:27-14:29. 13600K P-core x86_64 (CPU 0), E-core x86_64 (CPU 12), P-core i386 (CPU 0), 14:28-14:33,
  desktop idle. Run-to-run spread at most 0.5%. Data: [ml-runtime](ml-runtime/), summary
  [ml-runtime/summary.py](ml-runtime/summary.py), [ml-runtime/summary.txt](ml-runtime/summary.txt), distances
  [ml-runtime/analyze.txt](ml-runtime/analyze.txt) (analyze.py with each core's candidate CSV plus the ml-runtime CSV).

| Core | Runtime kernels, inferences/s | onnx2c | Speed-up | Per-pixel 160 / 224 | Per-pixel 112 / 224 |
|---|---|---|---|---|---|
| 10900K | 23.75 | 4.660 | 5.10x | 0.978 | 0.912 |
| 13600K P-core | 45.42 | 14.24 | 3.19x | 0.982 | 0.917 |
| 13600K E-core | 29.50 | 6.578 | 4.49x | 0.985 | 0.921 |
| 13600K P-core, i386 | 41.71 | | | 0.987 | 0.921 |
| Prescott | 4.794 | 1.197 | 4.00x | 0.982 | 0.918 |

10900K counters at 224: IPC 3.85 (onnx2c: 1.49), cycles stalled on L3 misses 0.31%, on L2 misses 0.81%.

| | 10900K / P | E / P | Prescott / P i386 | Nearest current benchmark | Nearest candidate |
|---|---|---|---|---|---|
| Runtime kernels | 1.012 | 1.086 | 0.863 | FLAC decoding 6.1 (SQLite 7.9, C++ compilation 9.1) | H.264 decoding 2.3 |
| onnx2c | 0.632 | 0.772 | 0.636 | ECDSA 22.4 | H.264 decoding 38.3 |

- **The distinct ranking does not survive realistic code.** Written the way runtimes compute it, the network ranks
  these cores like the integer-and-branch benchmarks already in the set: 6.1% from FLAC decoding, inside the current
  set's own nearest-neighbour range (median 7.3%), and 2.3% from H.264 decoding. The onnx2c version's 22% distance came
  from its one running sum per output, which measures floating-point add latency. Its speed-ups of 3.2-5.1x show how
  far it was from what real software does, and they differ by core (5.1x on the 10900K, 3.2x on the P-core).
- **No memory dependence on any core, the Prescott included.** All five scale the same way with image size (per-pixel
  112 / 224 between 0.912 and 0.921; the Prescott against the 10900K 1.005 at 160, 1.007 at 112). The onnx2c version's
  memory dependence on the Prescott came from its loop order over NCHW tensors, not from the activation size: the
  runtime arena at 224 (6.8 MB) is still far above the Prescott's 1 MB L2, and NHWC tiles reuse what they load. So a
  smaller image is not needed.
- **Limit:** real ML inference is dominated by SIMD width and FMA, which the code-parity rule leaves out here. Without
  them the network is one more scalar floating-point workload, and on these Intel cores it adds little the set lacks.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
