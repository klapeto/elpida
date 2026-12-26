# Same input repeated against a pool of different inputs, single-thread, 2026-12-12

Why: every single-thread benchmark processes the same input over and over. The question was whether that is
unrealistic, mainly because a branch predictor can learn the branches of one small input that it sees again and
again, and whether CPUs with big predictors gain more from it than small ones.

## Files in this record

- `perf-raw.tar.xz`: the raw `perf stat` output of every run (3,012 files, `<machine>/out-*/perf-*.txt`). The
  `summarize-*.py` scripts read them at those paths: run `tar xJf perf-raw.tar.xz` here first. Checked after packing:
  `summarize-{real,dram,mem,pool32,compare,size}.py`, given the machines in the order of their summary file, reproduce
  their summaries byte for byte, except the last block of `summary-size.txt` (machine ratios at the current and the
  larger sizes), which was computed separately from the same results and appended.
- `<machine>/out-*/`: `results.csv` and the run logs of each test.
- Inputs that can be regenerated are not kept (dropped 2026-12-12 to keep the repository small): the 1024-document
  archive (`inputs/pool1024/`: order lists, candidates and `fetch-json.py`; the bills are
  `https://www.govinfo.gov/bulkdata/BILLS/119/<session>/<type>/<name>`), the first compilation variant set
  (`inputs/cpp-v1/make-variants.py`), the size-sweep documents (`inputs-size/make-inputs.py` and `make-big.py` from
  the candidates and order lists) and the real-content archive (the documents are in `src/.../Assets`, the book is
  Project Gutenberg #1342, the zlib stream is rebuilt by `inputs/real/make-zlib-archive.py`).

## Setup

**Test-only build.** In the out-of-tree copy of the sources used for the other 2026-12-12 tests
(`out/claude/mtdesign/src-new`, on top of df580c38 plus the uncommitted work of the day), never in the repository:
`include/Elpida/Core/TestPool.hpp`, and ParseXmlTask, ParseJsonTask, RegexTask (Web) and ZlibCompressionTask take
their input from `ELPIDA_TEST_POOL=<dir>` / `ELPIDA_TEST_POOL_FILES=<i,j,...>` when set: the listed files, one per
iteration, cycling. The result's data size is the average of the listed files. Built locally (llvm-mingw, clang
21.1.8) for x86_64 and aarch64 Linux.

**Inputs** ([inputs/](inputs/), with their sources): 8 of each kind, the size of the benchmark's own input (xml and
json 8-31 were added later for the 32-document pool, see the last section). File 0 of
json, xml and regex is the benchmark's embedded input, byte for byte.

| Workload | Benchmark | Inputs | Sizes |
|---|---|---|---|
| xml | XML Parsing (web-benchmarks 0) | US House bills, reported-in-House XML (govinfo.gov) | 7.9-8.2 KB |
| json | JSON Parsing (web-benchmarks 1) | Wikidata entities (Special:EntityData) | 9.3-10.1 KB |
| regex | Regex (web-benchmarks 4) | Pride and Prejudice (Project Gutenberg #1342), the embedded excerpt and the next 7 excerpts | 11.7 KB |
| zlib | Zlib compression (compression-benchmarks 0, level 9) | 8 later 16 KB slices of the same book | 16 KB |

One bill first chosen, BILLS-119hr1531rh.xml, could not be parsed: Elpida's XML parser rejects `<pagebreak/>` (a
self-closing tag without a space before the `/`, valid XML) with "Unexpected end of element name". It was replaced by
BILLS-119hr248rh.xml (`inputs/xml/sources.txt`); the parser was not changed then (fixed later, see the
1024-document section).

**Run** ([run.sh](run.sh)): single-thread on CPU 0, 3 s per run, under `perf stat` (cycles, instructions, branches,
branch-misses; the whole process, setup included). Per workload and round: each of the 8 inputs alone, repeated as the
benchmarks do now (8 runs), and the 8 cycled one per iteration (1 run); the pool first in round 2, the single inputs
first in rounds 1 and 3; 3 rounds. i9-10900K (turbo on, `powersave`) and Raspberry Pi 4 (`ondemand`), default
settings, `perf_event_paranoid` 1 during the test and 4 again after; Pi throttle flags 0x0 at the end. 14:07-14:20
(xml, json, regex, zlib; xml failed on the bad bill), then xml again 14:17-14:22 (`<machine>/out-xml/`).

**Summary** ([summarize.py](summarize.py), [summary.txt](summary.txt)): "same" is the 8 single-input results combined
as each input processed once at its own repeated rate (size-weighted harmonic mean); "pool" is the pool run. Medians
of the 3 rounds.

## Results

| Machine | Workload | Same (bytes/s) | Pool | Pool / same | Branch misses per 1000 instr., same → pool | IPC, same → pool | Pool / same per round |
|---|---|---|---|---|---|---|---|
| i9-10900K | xml | 297.0 M | 255.5 M | **0.864** | 2.78 → 5.27 | 2.41 → 2.07 | 0.864 0.874 0.842 |
| i9-10900K | json | 147.0 M | 140.6 M | **0.956** | 1.39 → 1.87 | 2.84 → 2.72 | 0.955 0.962 0.956 |
| i9-10900K | regex | 172.4 M | 170.3 M | 0.986 | 2.97 → 3.12 | 2.39 → 2.36 | 0.986 0.992 0.982 |
| i9-10900K | zlib | 43.7 M | 43.6 M | 0.996 | 13.46 → 13.61 | 1.32 → 1.31 | 0.995 0.997 0.996 |
| Pi 4 | xml | 71.7 M | 68.7 M | **0.961** | 5.79 → 6.93 | 1.53 → 1.46 | 0.961 0.971 0.947 |
| Pi 4 | json | 29.6 M | 29.4 M | 0.994 | 4.45 → 4.72 | 1.46 → 1.45 | 0.992 0.994 1.005 |
| Pi 4 | regex | 45.5 M | 45.3 M | 0.995 | 4.66 → 4.77 | 1.63 → 1.63 | 1.000 0.995 0.992 |
| Pi 4 | zlib | 11.5 M | 11.5 M | 1.006 | 13.86 → 14.05 | 0.98 → 0.98 | 1.006 1.036 0.962 |

- **The 10900K learns the repeated input; the Pi hardly does.** XML parsing on the 10900K is 13.6% faster with the
  same bill repeated than with different bills, and its branch misses nearly halve (5.27 → 2.78 per 1000
  instructions). At roughly 15-20 cycles per miss the extra 2.5 misses per 1000 instructions are about 40-50 cycles
  against the 415 cycles those instructions take: most of the 13.6%. JSON: 4.4%. The Pi's predictor (Cortex-A72)
  gains 3.9% on XML and under 1% on the rest.
- **It changes the gap between machines**, not only the level: on XML the Pi is at 0.242 of the 10900K with the input
  repeated and 0.269 with the pool, 11% closer. On JSON 3.9% closer (0.201 → 0.209).
- **Regex and zlib barely care** (0-1.4%): regex scans text where the branches depend on the characters, zlib at level
  9 does far more work per byte than there are branches to learn, and their inputs (11.7 and 16 KB) are more varied
  than a document's markup.
- Cache: the pool (64-80 KB of input) no longer fits the 10900K's 32 KB L1D, the single input does. Part of the drop
  can be that; the branch misses alone account for most of the XML drop, and zlib's 128 KB pool (16 KB x 8) costs
  nothing, so the cache share looks small.
- In the single-thread score (geometric mean of 18) XML's 13.6% is 0.8% and JSON's 4.4% 0.25% on the 10900K.

## All other single-thread benchmarks (2026-12-12, 14:28-15:12)

The same test for the other 15 single-thread benchmarks of the full run, at their full-run configurations.

**Test-only build, extended** (same out-of-tree copy, same `TestPool.hpp`; never in the repository; every test-only
change of both parts, against the working tree of the day: [test-only.diff](test-only.diff)):

| Workload | Benchmark (plugin index, config) | The 8 inputs |
|---|---|---|
| aesenc, aesdec | AES Encryption / Decryption (encryption 2 / 3, 131072) | Lorem ipsum from `GenerateLoremIpsum` with seed 12345 + i (`ELPIDA_TEST_SEEDS`; i = 0 is the benchmark's own text); decryption: their ciphertexts, same key |
| rsaenc, rsadec | RSA Encryption / Decryption (encryption 0 / 1, 224 bytes) | Same, 224 bytes; decryption: their ciphertexts |
| b64enc, b64dec | Base64 Encode / Decode (web 2 / 3, 2048) | Same, 2048 bytes; decode: their encodings |
| zlibdec | Zlib decompression (compression 1, 16384) | Same, 16 KB, compressed with `compress2` level 9 (result counted in plaintext bytes) |
| fft | FFT in place (math 0, 2048) | Normal-distributed values, seed 12345 + i |
| matmul | Matrix multiplication 32x32 (math 2) | Normal-distributed matrices, seed 12345 + i |
| matinv | Matrix inverse 4x4 (math 3) | The fixed matrix with 0.37 i added to the diagonal (it is fixed so that it stays invertible) |
| nbody | NBody 5 bodies (math 4) | The planets with every velocity x (1 + 0.01 i) |
| cpp | C++ Compilation (compilation 0) | 8 variants of the benchmark source ([inputs/cpp/make-variants.py](inputs/cpp/make-variants.py), 0 = the original): an extra sphere intersection, no matrix inverse line, top 16 words formatted `{}:{}`, all 8 combinations |
| rt | Tiled 3D Ray Tracing (image 5, 1024 / 6) | 8 tiles of the frame, 100 + 512 i (`ELPIDA_TEST_TILES`: only these tiles, cycled) |
| svg | Tiled Svg Rasterization (image 6, 1 / 0.25 / 32) | 8 tiles, 10 + 32 i |
| pzlib | Parallel zlib compression (compression 2, 1048576 / 65536 / 6), stands for the ST compression benchmark | Blocks 0, 2, ..., 14 |

"Pool" cycles the 8 inputs one per iteration. For the tiled benchmarks and parallel zlib "same" is one tile or block
over and over, which the real benchmark never does (it walks the whole image or input), so for them the test only
asks whether one tile or block is learned. Every input of a workload is the same amount of nominal work (bytes,
pixels, one file, one matrix or system), so "same" is the plain harmonic mean of the 8 single results.

**Run** ([run-all.sh](run-all.sh), [summarize-all.py](summarize-all.py), [summary-all.txt](summary-all.txt)): as
above, 3 s per run, 3 rounds, CPU 0, perf stat; i9-10900K and Pi 4, same settings, `perf_event_paranoid` 1 during
and 4 after; Pi 50-58 °C, throttle flags 0x0 throughout (`tpi/out-all/temp.log`, `tpi/out-cpp/temp-cpp.log`).
Data: `<machine>/out-all/`, compilation `<machine>/out-cpp/`.

**First compilation set discarded.** The first 8 variants ([inputs/cpp-v1/](inputs/cpp-v1/)) dropped `RunText` in
half of them; those compile 3x faster (10900K 3.5 vs 10.9-14.0 files/s), and at 3 s per run the Pi (0.6 files/s)
only got through the first 2-3 files of the pool: pool/same 0.654 there, 0.977 on the 10900K, both meaningless
(`<machine>/out-all/`, cpp rows). Re-run with variants of equal cost (within 8%) and 30 s per run
(`WORKLOADS=cpp DUR=30 OUT=out-cpp`, 14:51-15:07).

**Control: copies** ([run-copies.sh](run-copies.sh), `<machine>/out-copies/`): input 0 alone, 8 separate copies of
input 0 cycled (the pool's buffers and footprint, identical content), and the pool; 3 rounds.

| Machine | Workload | Copies / single | Pool / single |
|---|---|---|---|
| i9-10900K | zlibdec | 1.002 | 0.838 |
| i9-10900K | b64dec | 0.994 | 0.993 |
| i9-10900K | matmul | 0.997 | 0.998 |
| Pi 4 | zlibdec | 0.999 | 0.959 |
| Pi 4 | b64dec | 0.941 | 0.946 |
| Pi 4 | matmul | 0.970 | 0.976 |

### Results

Pool / same, medians of 3 rounds (per-round values, branch misses and IPC in [summary-all.txt](summary-all.txt)):

| Workload | i9-10900K | Pi 4 | Branch misses / 1000 instr., same → pool (10900K; Pi) |
|---|---|---|---|
| aesenc | 1.001 | 0.999 | 0.00 → 0.01; 0.05 → 0.09 |
| aesdec | 1.000 | 0.999 | 0.01 → 0.02; 0.06 → 0.14 |
| rsaenc | 1.000 | 1.000 | 0.04 → 0.04; 0.19 → 0.19 |
| rsadec | 1.001 | 1.000 | 0.10 → 0.10; 0.17 → 0.17 |
| b64enc | 1.000 | 0.983 | 0.06 → 0.06; 0.15 → 0.15 |
| b64dec | 0.994 | 0.945 | 0.09 → 0.09; 0.22 → 0.23 |
| **zlibdec** | **0.842** | **0.966** | **8.04 → 12.12**; 13.71 → 15.18 |
| fft | 1.000 | 1.000 | 0.80 → 0.80; 1.45 → 1.45 |
| matmul | 0.995 | 0.978 | 0.07 → 0.07; 0.15 → 0.15 |
| matinv | 1.000 | 1.001 | 0.00 → 0.00; 0.03 → 0.03 |
| nbody | 1.005 | 0.990 | 0.00 → 0.00; 0.04 → 0.33 |
| cpp | 0.999 | 1.014 | 8.53 → 8.57; 20.50 → 20.45 |
| rt | 0.999 | 1.001 | 0.27 → 0.27; 0.59 → 0.60 |
| svg | 0.998 | 0.999 | 0.18 → 0.19; 0.27 → 0.29 |
| pzlib | 1.038 | 1.006 | 11.17 → 11.16; 10.40 → 10.40 |
| *(from above)* xml | 0.864 | 0.961 | 2.78 → 5.27; 5.79 → 6.93 |
| *(from above)* json | 0.956 | 0.994 | 1.39 → 1.87; 4.45 → 4.72 |
| *(from above)* regex | 0.986 | 0.995 | 2.97 → 3.12; 4.66 → 4.77 |

- **Three benchmarks learn their input: XML parsing, zlib decompression and, less, JSON parsing.** Zlib decompression
  on the 10900K is 15.8% faster with the same 16 KB stream repeated, its branch misses 8.0 instead of 12.1 per 1000
  instructions. The copies control shows that it is the content, not the buffers: 8 copies of the same stream run as
  fast as one (1.002), 8 different streams at 0.838. The Pi gains 3.4% from the same stream (control: copies 0.999,
  pool 0.959). Decoding is driven by the Huffman codes of the stream, a branch pattern of a few thousand branches
  that the 10900K learns and the A72 mostly does not, the same as XML.
- **Everything else does not learn its input** (within ±0.6% on the 10900K): AES, RSA, Base64 and FFT run the same
  branches whatever the data; matrix, N-body and ray tracing are branch-free or nearly; compilation's 8.5 misses per
  1000 instructions are the same with different sources (the compiler's work on a 120 KB file is far more than a
  predictor holds); one tile of the tiled benchmarks is no faster than eight different ones. Parallel zlib's 1.038 is
  noise between blocks of different cost (single min/max 0.742: block 0 has no dictionary; round 3 0.981).
- **The Pi's other drops are the footprint, not learning**: Base64 decode 0.945, matrix multiplication 0.978, Base64
  encode 0.983, N-body 0.990. The copies control gives the same drop with identical content (b64dec 0.941, matmul
  0.970): cycling through 8 buffers instead of one costs the Pi's 32 KB L1D and its prefetching, the input content
  does not matter. This is an artifact of how the pool is built (8 buffers) as much as of the input.
- **Effect on the single-thread score** (geometric mean of the 18, all pool/same ratios above): 10900K 0.981, Pi
  0.991; the Pi/10900K ratio would be 1.0% higher. Counting only the learning (XML, zlib decompression, JSON, regex;
  everything else set to 1): 10900K 0.979, Pi 0.995, ratio 1.6% higher. (The all-ratio figure is the higher one
  on the 10900K because it includes parallel zlib's noisy 1.038.)

## Size sweep instead of a pool (2026-12-12, 15:26-15:29)

Question: instead of cycling different inputs, can one bigger input be too long for the predictor to learn and still
stay in the caches?

**Inputs** ([inputs-size/](inputs-size/), [inputs-size/make-inputs.py](inputs-size/make-inputs.py)): one document per
size, 8, 16, 32, 64, 128, 256 and 512 KB, each the first N real documents of a fixed order merged into one (N the
count closest to the size; a larger input contains every smaller one; `order.txt` lists the order):
- **xml:** `<bills>` around House bills without their prologue: the pool's 8 (0 = the embedded document), then
  reported-in-House bills of 6-12 KB from govinfo (119th Congress, `inputs-size/xml/candidates.txt`), sorted by
  name, skipping the 12 with `<pagebreak/>` (the parser bug above). 8 KB = the embedded bill alone.
- **json:** one `{"entities":{...}}` with the Wikidata entities merged: the pool's 8, then Q2034576-Q2034820 of
  6-14 KB. 8 KB = the embedded entity (9.5 KB).
- **zlibdec:** the benchmark's own input at the size (`--config`): `GenerateLoremIpsum` text, compressed at level 9.
  The benchmark counts compressed bytes; the summary converts to plaintext bytes
  ([lorem-compressed-sizes.cpp](lorem-compressed-sizes.cpp): 2635 ... 135801 bytes). Larger lorem compresses
  better (3.1x at 8 KB, 3.9x at 512 KB), so plaintext throughput rises with size even without any learning (the
  330M, which learns nothing, gains 28%).

**Run** ([run-size.sh](run-size.sh), [summarize-size.py](summarize-size.py), [summary-size.txt](summary-size.txt),
`<machine>/out-size/`): the test-only build, CPU 0, 3 s per run, 3 rounds (sizes descending in round 2), perf stat:
branch misses, L1D load misses, L2 data misses (10900K and 1065G7 `mem_load_retired.l2_miss`, 330M
`l2_rqsts.ld_miss`, Pi `l2d_cache_refill`, 1920X `l2_cache_misses_from_dc_misses`), LLC load misses (Intel). All
five machines, default settings. The 1065G7 first ran without perf (`<machine>/out-size/`, no perf access then), and
again with perf after the owner allowed `sysctl kernel.perf_event_paranoid=1/4` through sudoers (15:40-15:47,
`t1065g7/out-size-perf/`, `platform_profile` balanced, on AC); the tables use the perf run.
`perf_event_paranoid` 1 during, back to 4 (330M: 3, as found) after; Pi at most 58.4 °C, throttle flags 0x0.

Throughput relative to the 8 KB input, and branch misses per 1000 instructions:

| Machine | zlibdec 16 / 64 / 128 / 512 KB | Branch misses 8 → 512 KB | xml 16 / 64 / 128 / 512 | Branch misses | json 16 / 64 / 128 / 512 | Branch misses |
|---|---|---|---|---|---|---|
| i9-10900K | 0.831 / 0.789 / 0.798 / 0.807 | 3.1 → 12.4 (64 KB: 11.9) | 0.883 / 0.839 / 0.832 / 0.819 | 1.9 → 5.5 (64 KB: 5.1) | 1.000 / 0.923 / 0.939 / 0.939 | 1.3 → 1.9 |
| i7-1065G7 | 1.119 / 0.676 / 0.625 / 0.607 | **0.06** → 11.6 (64 KB: 8.6) | 1.010 / 0.853 / 0.789 / 0.752 | **0.19** → 3.6 (64 KB: 2.3) | 1.038 / 0.993 / 0.983 / 0.950 | 0.96 → 1.39 |
| TR 1920X | 1.007 / 0.999 / 0.970 / 0.970 | 5.1 → 11.9 | 0.992 / 0.989 / 0.989 / 0.977 | 3.8 → 5.4 | 1.033 / 0.997 / 0.999 / 0.986 | 3.4 → 3.6 |
| Pi 4 | 1.057 / 1.147 / 1.146 / 1.159 | 12.1 → 15.1 | 0.989 / 1.007 / 0.901 / 0.758 | 5.6 → 7.3 | 1.030 / 0.979 / 0.930 / 0.827 | 4.4 → 4.7 |
| i3 330M | 1.112 / 1.258 / 1.272 / 1.277 | 14.9 → 14.9 | 0.992 / 0.989 / 0.959 / 0.925 | 7.0 → 8.1 | 1.055 / 0.989 / 1.022 / 0.982 | 5.8 → 5.6 |

- **Learning stops by 64 KB for XML and JSON and by about 128 KB for zlib decompression.** The 10900K's branch
  misses reach the pool's level (XML 5.27, JSON 1.87, zlib decompression 12.12 per 1000 instructions, above) at
  32-64 KB and stay there. Zlib decompression is close at 64 KB (11.9) and flat from 128 KB (12.3). The 1920X
  learns zlib decompression too (5.1 → 11.9) but loses little speed from it; the 330M learns nothing (flat 14.9).
- **The 1065G7 learns the most, and learns bigger inputs.** At 8 and 16 KB it mispredicts almost nothing in zlib
  decompression, 0.06 branch misses per 1000 instructions against 11.6 at 512 KB: it has memorized the whole
  stream. It is 12% faster at 16 KB than at 8 KB, then 40% slower from 32 KB on. At the current 16 KB it is 1.45x
  the 10900K on zlib decompression, at 128 KB 0.84x. XML: 0.19 misses at 8 KB, and it is still learning at 64 KB
  (2.3) and 128 KB (3.1); the plateau (3.5-3.6) starts at 256 KB. JSON: 0.96 → 1.39, still rising at 512 KB.
- **Memory: the Pi is the limit.** Its XML and JSON throughput holds to 64 KB (1.007, 0.979; L2 refills 0.10 and
  0.12 per 1000 instructions) and drops from 128 KB (XML 0.901 → 0.758 at 512 KB, L2 refills 1.5 → 4.1; JSON 0.827
  at 512 KB): the parsed tree outgrows its 1 MB L2, and the Pi has no L3, so that is DRAM. The 330M's XML at 512 KB
  shows LLC misses (0.31 per 1000). Zlib decompression stays in cache everywhere up to 256 KB (Pi L2 refills 0.04;
  0.24 at 512 KB).
- **So the sizes that remove the learning depend on the predictor.** For the 10900K: XML 64 KB, JSON 64 KB, zlib
  decompression 128 KB. For the 1065G7 (2019) XML needs 256 KB, which is already past the Pi's L2 (XML at 256 KB:
  0.82 of its 64 KB speed, L2 refills 3.2 per 1000 instructions), and newer predictors are bigger still. The pool
  of 8 different 8 KB documents has the same limit: 64 KB of input in total. At the 10900K's sizes, machine /
  10900K, current sizes → these:

| Machine | zlibdec | xml | json | Single-thread score vs the 10900K (geometric mean of 18) |
|---|---|---|---|---|
| i3 330M | 0.297 → 0.354 | 0.253 → 0.299 | 0.237 → 0.254 | x1.023 |
| Pi 4 | 0.288 → 0.325 | 0.229 → 0.274 | 0.204 → 0.217 | x1.020 |
| TR 1920X | 0.827 → 0.830 | 0.648 → 0.763 | 0.602 → 0.650 | x1.014 |
| i7-1065G7 | 1.450 → 0.843 | 1.066 → 1.083 | 0.955 → 1.026 | x0.975 |

  The size change moves the machines 2-2.5% relative to each other, more than the pool test suggested (that one
  only had the 10900K and the Pi), and the biggest single change is the 1065G7's zlib decompression.
- Caveats: the bigger XML and JSON are several documents of the same kind merged, so they repeat the same
  structure at a larger scale. That is still too long for the predictors measured, but a future predictor could
  learn it. Older machines with a 512 KB L2 and no L3 (Pentium 4, early Atom) were not measured: a 64 KB XML
  document's parsed tree may already leave their L2.

## Memory sweep: past the caches (2026-12-12, 15:35-16:05)

Question: how memory bound are XML, JSON and zlib decompression once the data no longer fits any cache?

**Inputs:** 256 KB to 32 MB (past every L3 measured: 330M 3 MB, 1065G7 8 MB, 1920X 8 MB per CCX, 10900K 20 MB).
XML and JSON above 512 KB: the 512 KB document's content repeated to the size, made on each machine by
[inputs-size/make-big.py](inputs-size/make-big.py) (JSON copies get suffixed keys, no duplicates; not stored here,
the script makes them). Zlib decompression: the benchmark's own input at the size.

**Run** ([run-mem.sh](run-mem.sh), [summarize-mem.py](summarize-mem.py), [summary-mem.txt](summary-mem.txt)): as
the size sweep, 5 s per run, 3 rounds, with each machine's memory events (`EV`):
- 10900K, 1065G7: `cycle_activity.stalls_l3_miss` (cycles stalled with an L3 miss outstanding: the DRAM stall
  share), `cycle_activity.stalls_mem_any`, `offcore_requests.l3_miss_demand_data_rd`, `mem_load_retired.l2_miss`
- 330M: `LLC-load-misses`, `stalled-cycles-backend`, `l2_rqsts.ld_miss`; Pi: `l2d_cache_refill`, `bus_access_rd`
  (no L3: a bus read is DRAM), `bus_access_wr`; 1920X: `l2_cache_misses_from_dc_misses`, `l2_pf_miss_l2_l3`

The counters include the setup (the 32 MB zlib input's level-9 compression is about 2.4 of 7.4 s on the 10900K),
so every point was also run for 1 s (`DUR=1 OUT=out-mem-short`) and the summary uses the 5 s counts minus the 1 s
counts: 4 s of benchmark loop. Data: `<machine>/out-mem/`, `<machine>/out-mem-short/`. `perf_event_paranoid` back to
4 everywhere after (330M 3); Pi at most 59.4 °C, throttle flags 0x0.

Throughput at 32 MB relative to the in-cache 64 KB of the size sweep (1065G7: relative to 256 KB, where its
learning has stopped, see above), and the DRAM stall share of the loop:

| Machine | zlibdec | xml | json | XML / JSON start to drop at | DRAM stall share at 32 MB (xml / json / zlibdec) |
|---|---|---|---|---|---|
| i9-10900K (L3 20 MB) | 1.026 | 0.890 | 0.916 | 4 MB | 7.6% / 8.0% / 0.1% |
| i7-1065G7 (L3 8 MB) | 0.983 | 0.876 | 0.867 | 2 MB | 6.2% / 8.1% / 0.1% |
| TR 1920X (L3 8 MB / CCX) | 0.960 | 0.834 | 0.874 | 2 MB | - (L2 prefetches missing L3: 1.9 / 0.7 / 0.7 per 1000 instr.) |
| i3 330M (L3 3 MB) | 1.033 | 0.887 | 0.931 | 512 KB - 1 MB | - (LLC misses 0.71 / 0.41 / 0.01 per 1000 instr.) |
| Pi 4 (L2 1 MB, no L3) | 0.996 | 0.689 | 0.799 | 128 KB | - (bus reads 17.0 / 8.9 / 3.1 per 1000 instr.) |

- **Zlib decompression is not memory bound at all.** At 32 MB (8.6 MB compressed in, 32 MB out) it runs as fast as
  in cache on every machine (0.96-1.03), with 0.1% of the 10900K's cycles stalled on DRAM: it streams through its
  input and output once, and the prefetchers keep up. Its only cache-sensitive data is the 32 KB window, which
  always fits.
- **XML and JSON parsing lose 7-31% in DRAM.** They build a tree of nodes and strings several times the size of
  the input (the drops start when the input is about a quarter of the last-level cache: 4 MB on the 10900K's
  20 MB, 2 MB on the 8 MB L3s, 128 KB on the Pi's 1 MB L2) and touch it with dependent loads. Even so the cost is
  moderate on the x86 machines: 7-8% of the 10900K's and 1065G7's cycles stall on DRAM, and they lose 9-17%.
- **The Pi is the outlier**: XML at 32 MB runs at 0.689 of its in-cache speed, JSON 0.799. With no L3 every L2
  miss goes to LPDDR4 (17 bus reads per 1000 instructions for XML). Relative to the 10900K the Pi would lose 23%
  on XML and 13% on JSON if the inputs spilled; the 330M, with a 3 MB L3, loses about as much as the 10900K.
- So spilling would mainly measure the Pi's memory system, not its core. The sizes that remove the learning on the
  10900K (XML and JSON 64 KB) are still in cache on the Pi; the 256 KB the 1065G7 needs for XML is not (0.82 there).

## Pool against bigger input, all five machines (2026-12-12, 16:17-16:21)

[run-compare.sh](run-compare.sh), [summarize-compare.py](summarize-compare.py),
[summary-compare.txt](summary-compare.txt), `<machine>/out-compare/`: per round, one run each of today's input
repeated ("same": XML 0.xml 7.9 KB, JSON 0.json 9.5 KB, zlib decompression 16 KB), the pool of 8 different inputs of
that size ("pool", the inputs of the first test; zlib decompression: seeded lorem), and one bigger input ("big":
the size-sweep inputs, 64-512 KB). CPU 0, 3 s, 3 rounds, perf stat; 1065G7 with perf; `perf_event_paranoid`
restored after (330M 3, others 4); Pi at most 59.9 °C, throttle flags 0x0.

Branch misses per 1000 instructions (the learning left) and L2 misses per 1000 instructions (the cache cost):

| Machine | XML same / pool / big 64 / big 512 | XML L2 misses pool / big 64 | JSON same / pool / big 64 / big 512 | zlibdec same / pool / big 128 / big 512 |
|---|---|---|---|---|
| i9-10900K | 1.53 / 4.81 / 5.05 / 5.52 | 0.07 / 0.65 | 1.29 / 1.90 / 1.96 / 1.89 | 8.08 / 12.13 / 12.29 / 12.39 |
| i7-1065G7 | 0.19 / 2.22 / 2.26 / 3.57 | 0.00 / 0.17 | 0.99 / 1.06 / 1.09 / 1.39 | 0.06 / 10.71 / 10.60 / 11.60 |
| TR 1920X | 3.75 / 5.18 / 5.14 / 5.38 | 0.04 / 0.72 | 3.35 / 3.55 / 3.58 / 3.62 | 7.12 / 11.10 / 11.20 / 11.90 |
| Pi 4 | 5.60 / 7.20 / 7.39 / 7.34 | 0.02 / 0.62 | 4.38 / 4.86 / 4.83 / 4.69 | 13.77 / 15.20 / 14.95 / 15.04 |
| i3 330M | 6.94 / 8.17 / 8.17 / 8.07 | 0.15 / 1.35 | 5.79 / 5.80 / 5.72 / 5.64 | 14.63 / 14.93 / 14.87 / 14.97 |

Machine / 10900K, and the single-thread score relative to the 10900K against today (geometric mean of 18):

| Machine | Today | Pool of 8 | Big: XML 64, JSON 64, zlibdec 128 KB | Big: 128 / 128 / 256 KB | Big 512 KB (no learning) |
|---|---|---|---|---|---|
| i3 330M | 1 | x1.022 | x1.024 | x1.023 | x1.020 |
| Pi 4 | 1 | x1.019 | x1.015 | x1.013 | x0.995 |
| TR 1920X | 1 | x1.009 | x1.014 | x1.012 | x1.012 |
| i7-1065G7 | 1 | x0.971 | x0.976 | x0.968 | x0.965 |

- **The pool of 8 and the 64 KB input remove the same amount of learning.** Both are 64 KB of different content per
  cycle, and the branch misses agree within a few percent on every machine (XML on the 1065G7: 2.22 and 2.26; zlib
  decompression on the 10900K: 12.13 and 12.29). Both leave the same remainder on the 1065G7 (XML 2.2 of 3.6
  misses; about 13-17% faster than with nothing learned). The score shifts agree within 0.5%.
- **The cost differs: the big input works the caches, the pool does not.** A 64 KB document's parse tree takes L2
  misses on every machine (XML 0.6-1.4 per 1000 instructions), the pool's 8 KB documents almost none (0.0-0.15):
  each document's tree is built and freed before the next. On the Pi this already shows: XML / 10900K 0.272 with
  the pool, 0.258 with 64 KB.
- **Zlib decompression is the exception**: its working set does not grow with the input (a 32 KB window, streamed
  input and output), so the big input costs nothing and needs no new code; at 128-256 KB its learning is gone on
  every machine (the 1065G7 from 0.06 to 10.6-11.4 misses per 1000 instructions). Its plaintext MB/s differ between
  same/pool (16 KB lorem, 3.3x compression) and big (128 KB+, 3.8x), so compare its machines, not its sizes.
- So the pool separates what the predictor has to learn (all the documents) from what the caches have to hold (one
  document and its tree), and the big input ties them: to beat a bigger predictor the pool can add documents of the
  same size, the big input has to grow its tree. The pool needs code the big input does not (several inputs, one per
  iteration).

## Pools of 8, 16 and 32 documents, all five machines (2026-12-12, 16:24-16:27)

24 more documents of each kind in [inputs/](inputs/) (8-31; `sources.txt`): reported-in-House bills of 7.0-9.2 KB
without `<pagebreak/>` and Wikidata entities of 8.5-11 KB from the size-sweep downloads, in name / id order; XML
7.0-9.2 KB (257 KB for 32), JSON 8.6-11.0 KB (314 KB). Each parsed by Elpida's parsers alone first (10900K).
[run-pool32.sh](run-pool32.sh), [summarize-pool32.py](summarize-pool32.py), [summary-pool32.txt](summary-pool32.txt),
`<machine>/out-pool32/`: per round today's input, pools of 8 (0-7), 16 (0-15) and 32 (0-31) cycled, and the 512 KB
input (nothing learned). CPU 0, 3 s, 3 rounds, perf stat; `perf_event_paranoid` restored after (330M 3, others 4); Pi
at most 58.4 °C, throttle flags 0x0.

Branch misses per 1000 instructions, today / pool 8 / pool 16 / pool 32 / 512 KB input, and L2 misses per 1000
instructions with the pool of 32 against the 512 KB input:

| Machine | XML | XML L2 misses, pool 32 / 512 KB | JSON | JSON L2 misses |
|---|---|---|---|---|
| i9-10900K | 1.49 / 4.77 / 4.98 / 5.09 / 5.19 | 0.13 / 0.70 | 1.30 / 1.88 / 1.95 / 1.98 / 1.88 | 0.04 / 0.33 |
| i7-1065G7 | 0.19 / 2.21 / 3.04 / **3.48** / 3.59 | 0.01 / 0.50 | 0.95 / 1.08 / 1.19 / 1.29 / 1.39 | 0.00 / 0.28 |
| TR 1920X | 3.58 / 5.14 / 5.26 / 5.54 / 5.44 | 0.09 / 2.21 | 3.35 / 3.55 / 3.60 / 3.61 / 3.62 | 0.03 / 1.02 |
| Pi 4 | 5.60 / 7.19 / 7.28 / 7.58 / 7.34 | 0.06 / 4.14 | 4.40 / 4.87 / 4.89 / 4.89 / 4.70 | 0.08 / 1.94 |
| i3 330M | 6.99 / 8.11 / 8.12 / 8.34 / 8.08 | 0.17 / 1.67 | 5.73 / 5.80 / 5.78 / 5.75 / 5.63 | 0.11 / 0.66 |

Machine / 10900K and the single-thread score relative to the 10900K against today (XML and JSON only):

| Machine | Today (XML, JSON) | Pool 8 | Pool 16 | Pool 32 | 512 KB input |
|---|---|---|---|---|---|
| i3 330M | 0.247, 0.238 | x1.014 | x1.013 | x1.014 (0.298, 0.252) | x1.009 |
| Pi 4 | 0.225, 0.203 | x1.011 | x1.011 | x1.011 (0.267, 0.210) | x0.988 |
| TR 1920X | 0.649, 0.603 | x1.008 | x1.009 | x1.009 (0.735, 0.621) | x1.011 |
| i7-1065G7 | 1.045, 0.951 | x1.002 | x0.998 | x0.997 (0.964, 0.969) | x0.996 |

- **32 documents remove the learning on every machine measured, the 1065G7 included**: its XML branch misses go
  0.19 (today) → 2.21 (8) → 3.04 (16) → 3.48 (32), against 3.59 with nothing learned; JSON 0.95 → 1.29 against
  1.39. The other machines are at their no-learning level from 8 or 16 on.
- **And it stays in cache**: L2 misses with 32 documents are 0.01-0.17 per 1000 instructions, about what today's
  single document takes, against 0.3-4.1 for the 512 KB input. Each document's tree is built and freed in turn;
  only the documents themselves (257 / 314 KB) cycle through the L2 / L3, in order, which the prefetchers handle.
- **The machine ratios settle at 16-32**: from 16 on they move by under 0.5% except the 1065G7's XML (0.988 →
  0.964 / 10900K), whose predictor was still learning at 16. The pool's documents are not today's document, so
  part of the change against today is content (the 330M and the Pi parse the pool faster than document 0, the
  10900K slower); the branch misses show which part is learning.
- With zlib decompression at 256 KB (above: same learning removal as its pool, no cache cost) and XML and JSON with
  32-document pools, the single-thread score relative to the 10900K would move: 330M about +2.3%, Pi +1.9%, 1920X
  +0.9%, 1065G7 -3.5% (the zlib decompression ratios of the comparison above, today and 256 KB, combined with the
  pool 32 column here).

## Ryzen 9 7950X3D (Zen 4), 2026-12-12, 16:36-16:44

The size sweep (8-512 KB), the pool / big comparison and the 8/16/32-document pools, on the development desktop
(the owner asked for it; not a test box: KDE session running, load average 0.3-1.2, `powersave` governor, CPU 0 on the
96 MB V-Cache CCD; L2 1 MB per core). `perf_event_paranoid` set to 1 by the owner for the run. L2 event
`l2_cache_req_stat.ls_rd_blk_c` (data reads that miss the L2). Same scripts and test-only build; data
`t7950x3d/out-size/`, `out-compare/`, `out-pool32/`. One JSON "same" round of the pool test is low (149.3 against
182.9; the desktop), the medians are not affected.

Branch misses per 1000 instructions:

| Input | zlibdec | xml | json |
|---|---|---|---|
| 8 KB (xml, json: today) | 0.03 | 0.04 | 0.55 |
| 16 KB (zlibdec: today) | 0.03 | 0.05 | 0.57 |
| 64 KB | 0.03 | 0.09 | 0.61 |
| 128 KB | 6.79 | 1.64 | 0.74 |
| 256 KB | 11.28 | 2.38 | 0.83 |
| 512 KB | 11.73 | 2.69 | 0.95 |
| Pool of 8 / 16 / 32 | 8.53 (pool of 8 x 16 KB) | 0.09 / 1.63 / 2.34 | 0.60 / 0.71 / 0.81 |

- **Zen 4 memorizes whole 64 KB inputs**: zlib decompression and XML parsing run with practically no mispredictions
  up to 64 KB (0.03 and 0.09 per 1000 instructions). Zlib decompression at today's 16 KB runs 1.83x its speed with
  nothing learned and is 2.19x the 10900K; at 256 KB 1.25x. Its learning stops between 128 and 256 KB (11.28 of
  11.73 at 256 KB).
- **The pool of 8 is fully learned** (XML 0.09: 64 KB of documents), and makes things worse: XML / 10900K 1.65
  today, 2.04 with the pool of 8, since the 10900K stops learning and Zen 4 does not. 16 documents: 1.63, 32: 2.34
  against 2.69 with nothing learned; XML with 32 documents is still 9% faster than the 512 KB input (part of that is
  the 512 KB input's L2 misses, 1.53 per 1000 instructions, against 0.01 with the pool). XML / 10900K: 1.61 with 32,
  1.57 with the 512 KB input.
- JSON learns less here too: 0.55 → 0.95 at 512 KB, the pool of 32 at 0.81.
- Single-thread score relative to the 10900K against today: zlib decompression at 256 KB -3.1% (512 KB -3.2%), XML
  and JSON pools of 32 +0.04%; both together -3.0%.
- So the sizes from the five test machines are not enough for Zen 4: zlib decompression needs 256 KB at least (512
  KB to be safe), XML more than 32 documents (64 x 8 KB = 512 KB would match the size where its learning stops).

## 1024-document pools: DRAM use and effect (2026-12-12, 17:24-17:26)

Question: a pool of 1024 documents (about 8 MB XML, 10 MB JSON) no longer fits the caches of most machines. How much
DRAM does it use, and how much does that cost?

**Documents** ([inputs/pool1024/](inputs/pool1024/): the order lists, the candidate list, the fetch script; the
2.1 MB archive of the documents is not kept, see "Files in this record"): 0-31 the 32-document pool, then
- XML: govinfo bills of 7.0-9.2 KB of every type and version of the 119th Congress (3148 candidates; every third,
  then 60 of the next), in name order, skipping duplicates and the 81 with a self-closing tag without a space
  (`<enum/>`, `<pagebreak/>`). 7.0-9.2 KB, 8.2 MB in total.
- JSON: Wikidata items from Q2034821 on, 50 per `wbgetentities` request, kept if 8.5-11 KB, re-serialized in the
  `Special:EntityData` form (`{"entities":{"Q..":{...}}}`, compact, ASCII escapes). 8.5-11.0 KB, 10.0 MB.

**XmlParser fixes** (in the repository, `src/Elpida/Xml/XmlParser.cpp`, with the owner's go-ahead): the check of
all 1024 bills with Elpida's parser failed 69 and then 3 more, from two bugs. 1) `ParseName` read up to a space or
`>`, so `<enum/>` became an element named `enum/` that never closed ("Unexpected end of element name"); it now
also stops at `/`. 2) After skipping `<?...?>`, `<!--...-->` or `<!DOCTYPE ...>` (which leaves the stream after
the `>`), `SkipUnusableAndGetNextNodeType` called `Next()` once more and dropped the next character: a following
`<` broke the next tag (`<enum>45BB.<?LEXA-Enum 45BB.?></enum>`), a following character of text was silently
lost. Checks: the 32 XML and CharacterStream unit tests (`tests/Svg`) pass before and after; the trees of the
embedded benchmark document, all 32 pool documents, the size-sweep inputs and the app's SVG files are identical
before and after (nothing the benchmarks parse changes; the generated SVG only has self-closing tags with
attributes); 7 minimal cases that failed or lost characters now parse. All 2048 documents then parse.

**Run** ([run-dram.sh](run-dram.sh), [summarize-dram.py](summarize-dram.py), [summary-dram.txt](summary-dram.txt),
`<machine>/out-dram/`): per round, XML and JSON: pools of 32, 256 and 1024, and the control "copies": 1024 separate
buffers holding documents 0-31 (32 times each), the 1024-pool's footprint with the 32-pool's content. Copies / pool
32 is the memory effect alone, pool 1024 / copies the content (variety, learning) at the same footprint. CPU 0, 3 s,
3 rounds, perf stat with each machine's DRAM event; the five test machines (not the 7950X3D, the owner's choice).
`perf_event_paranoid` restored after (330M 3, others 4); Pi at most 57.9 °C, throttle flags 0x0.

DRAM events, as bytes per byte parsed (event x 64 / bytes parsed): 10900K and 1065G7
`offcore_requests.l3_miss_demand_data_rd` and `cycle_activity.stalls_l3_miss` (demand reads only: the prefetcher's
reads are not counted, so these understate traffic); 1920X `l2_pf_miss_l2_l3` (prefetches that missed the L3: the
other side); 330M `LLC-load-misses` (demand); Pi `bus_access_rd` (all reads past the L2; nonzero even with 32
documents, so compare it between rows).

| Machine (last-level cache) | DRAM per byte parsed, XML pool 32 → copies → pool 1024 | Copies / pool 32 (memory alone), XML / JSON | Pool 1024 / pool 32 (everything), XML / JSON |
|---|---|---|---|
| i9-10900K (L3 20 MB) | 0.001 → 0.002 → 0.005 (stalls 0.0%) | 0.987 / 0.999 | 1.030 / 0.987 |
| i7-1065G7 (L3 8 MB) | 0.001 → 0.005 → 0.009 (stalls 0.2%) | 1.000 / 0.996 | 1.002 / 0.975 |
| TR 1920X (L3 8 MB / CCX) | 0.004 → 0.63 → 0.70 (JSON 1.03) | 1.000 / 0.991 | 1.021 / 0.981 |
| i3 330M (L3 3 MB) | 0.004 → 0.09 → 0.14 | 0.998 / 1.002 | 1.029 / 0.983 |
| Pi 4 (L2 1 MB) | 0.84 → 5.3 → 5.6 (bus reads, 6x) | **0.960 / 0.984** | 0.998 / 0.945 |

- **The 1024 pool does read the documents from DRAM** where they do not fit: on the 1920X about 0.7 (XML) and 1.0
  (JSON) bytes come from DRAM per byte parsed through the prefetcher, i.e. nearly every document every cycle; the Pi's
  bus reads go up 6x. The 10900K holds the 8-10 MB in its L3.
- **It costs little: the reads are sequential and prefetched, and the trees stay in cache.** Memory alone (copies
  against pool 32) is within 1.3% on every x86 machine; the Intel L3-miss stall share is at most 0.2%. The Pi loses
  4.0% on XML and 1.6% on JSON. Compare spilling the parse tree (the memory sweep): 11-31%.
- **The content of 1024 documents moves the speed by -5.5% to +4.3%** against the copies (more and different
  bills and entities, harder or easier on average), more than the memory does, and in different directions per
  machine. Branch misses barely change from 32 to 1024 except on the 1065G7 (XML 3.70 → 4.03 per 1000
  instructions: 32 documents left it a little).
- On the score: memory alone would cost the Pi about 0.3% of its single-thread score against the x86 machines;
  the 1024 pool's content changes more than that.

## Real content (2026-12-12, 17:43-17:45)

Direction set by the owner: inputs as realistic as possible, not tuned to defeat or work around particular
processors; "staying in cache" is not a requirement, a minimal dependency on memory performance is. So: real content of
natural sizes, then measure.

**Inputs** ([inputs/real/](inputs/real/): the sample lists, the fetch and archive scripts; the 64 + 64 documents used
are `src/Benchmarks/Web/Assets/{XmlDocuments,JsonDocuments}` and the zlib stream
`src/Benchmarks/Compression/Assets/ZlibDecompressionInput.zz`):
- **XML:** 64 bills sampled at random (seed 20261212) from all 24,280 bill files of the 119th Congress on govinfo
  (all types and versions, both sessions) up to 64 KB, which is 95.6% of them (the rest, up to 9.7 MB, would put a
  parse tree of 6-8x their size out of every cache). 2.2-57 KB, median 8.2 KB (the median of all bills is 8.2 KB
  too), 753 KB in total. All 72 sampled parse with the fixed parser; the first 64 are used.
- **JSON:** 64 random Wikidata items (seeded random ids in Q1-Q135000000, `wbgetentities`, in the `Special:EntityData`
  form), up to 64 KB (3 of the 89 existing items drawn were larger). 1.6-56 KB, median 12.6 KB, 1.07 MB in total.
- **Regex:** the whole of Pride and Prejudice (Project Gutenberg #1342, 772 KB) instead of a 12 KB excerpt; the
  target is still written over its end.
- **Zlib decompression:** a 1.25 MB tar of real files (the book, 16 of the bills, 16 of the items) compressed with
  zlib level 6, gzip's default: 365 KB, 3.42x (the book alone 2.8x; today's generated text 3.3x at 16 KB, up to 3.9x
  larger). The test build gained a mode for it (`ELPIDA_TEST_POOL` with `.zz` files, `ELPIDA_TEST_PLAIN_SIZE`).

**Run** ([run-real.sh](run-real.sh), [summarize-real.py](summarize-real.py), [summary-real.txt](summary-real.txt),
`<machine>/out-real/`): per round each workload with today's input and with the real one; CPU 0, 3 s, 3 rounds,
perf stat with the DRAM events of the 1024-document test; the five test machines. `perf_event_paranoid` restored
after (330M 3, others 4); Pi at most 58.4 °C, throttle flags 0x0. One 10900K XML "today" round is low (263.8 against
298.7 and 301.4); the medians are not affected.

| Workload | Real / today, 10900K | 1065G7 | 1920X | 330M | Pi 4 | Branch misses per 1000 instr., today → real (10900K; 1065G7) |
|---|---|---|---|---|---|---|
| XML | 0.875 | 0.778 | 1.033 | 1.048 | 1.012 | 1.71 → 5.31; 0.28 → 4.37 |
| JSON | 0.956 | 0.974 | 1.001 | 1.005 | 0.974 | 1.31 → 1.60; 0.99 → 1.16 |
| Regex | 0.985 | 0.975 | 1.037 | 1.041 | 1.004 | 2.91 → 3.11; 1.24 → 2.04 |
| Zlib decompression | 0.903 | 0.502 | 0.883 | 1.078 | 0.989 | 8.69 → 13.27; 0.26 → 12.47 |

| Machine | Single-thread score relative to the 10900K, real against today (these four change) |
|---|---|
| i3 330M | x1.026 |
| Pi 4 | x1.015 |
| TR 1920X | x1.014 |
| i7-1065G7 | x0.962 |

- **Real content does what the pools and sizes did, without being tuned for any CPU**: the CPUs that memorized
  today's inputs lose that (the 1065G7's zlib decompression mispredicts 12.47 per 1000 instructions instead of 0.26
  and runs at half its speed; its XML 0.28 → 4.37), the others change little or gain. The score shifts are close to
  those of the 32-document pools with bigger zlib input (330M +2.3%, Pi +1.9%, 1920X +0.9%, 1065G7 -3.5%).
- **Memory dependency stays minimal.** x86: DRAM reads per byte processed are at most 0.053 (330M XML) and no cycle share
  stalls on an L3 miss (10900K, 1065G7: 0.0%); the inputs (0.4-1.3 MB) live in the L2/L3. The Pi reads more past its
  1 MB L2 (bus reads per byte: XML 0.17 → 4.7, JSON 1.6 → 7.1, zlib decompression 0.06 → 3.6), and its speed moves
  by +1.2%, -2.6% and -1.1%: the reads are sequential and prefetched, and the trees stay in cache (documents up to
  64 KB).
- Regex over the whole book is within 4% of the excerpt everywhere: the excerpt was already representative.
- The real sets differ from today's single inputs in content too (natural sizes, other documents, real text that
  compresses less), so not all of each change is learning; the branch misses show the learning part.

## Implementation and provisional base scores (2026-12-12, 22:24-22:33)

The owner chose to adopt the real content for XML, Json and Zlib decompression; Regex keeps its excerpt. As implemented
(see [web-benchmark-inputs.md](../../web-benchmark-inputs.md#document-sets-2026-12-12)): the 64 bills and 64 items
(c0-c63 of the test above) in `src/Benchmarks/Web/Assets/{XmlDocuments,JsonDocuments}` embedded as one array plus
offsets each (`EmbedFileSet.cmake`), parsed one per iteration in turn; the zlib stream above as
`src/Benchmarks/Compression/Assets/ZlibDecompressionInput.zz`.

Check on the 10900K with a Release build of the working tree (x86_64, llvm-cross), against the test build of the
measurement above (3 s runs, CPU 0): XML 265.6 MB/s (test 261.4), Json 139.7 (138.1), zlib decompression 100.7 MB/s
of compressed input, 344.6 MB/s of plaintext (340.8). All-thread runs (CopyInput, copies of the set) work. SVG
Rasterization and Tiled SVG give the same results as before (1,116,120 against 1,115,569; 19.42 M against 19.34 M).
That build had `ParseXmlTask` choose a set or single-document loop by the input's type; on the owner's review the set
loop moved to its own task (`ParseXmlDocumentSetTask`, `ParseXmlTask` back to its committed code, `ParseJsonTask`
set-only), see the check below.

**Provisional base scores** ([run-base.sh](run-base.sh), `t10900k/out-base/base-results.csv`): 10900K at default
settings (turbo on, powersave governor), one thread (CPU 0, 10 s) and 20 threads pinned (CopyInput, 30 s), 3 rounds in
rotated order with 10 s pauses, as the provisional multi-thread base scores. Medians:

| Benchmark | 1 thread | 20 threads | Rounds, 1 thread | Rounds, 20 threads |
|---|---|---|---|---|
| XML Parsing | 264,187,936 | 2,861,467,222 | 264.2, 262.6, 265.9 M | 2890, 2759, 2861 M |
| Json Parsing | 139,639,675 | 1,406,965,548 | 139.6, 140.1, 138.7 M | 1407, 1395, 1417 M |
| Zlib decompression | 101,085,476 | 1,265,778,921 | 101.2, 100.9, 101.1 M | 1266, 1268, 1257 M |

A first attempt (`base-results-buggy.csv`) repeated the XML 20-thread run: the script's benchmark-index variable
overwrote its rotation counter. Fixed and rerun; its results are not used.

**After the restructure** (one task per input kind, same day): the new build against the previous one on the 10900K,
one run each (3 s one thread, 2 s 20 threads): XML 262.9 / 261.4 MB/s one thread, 2912 / 2942 MB/s 20 threads; Json
141.0 / 139.9, 1449 / 1460; SVG Rasterization 1,115,507 / 1,117,997; Tiled SVG (20 threads) 19.06 M / 19.28 M. Same
within the run spread; the provisional base scores above stand.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
