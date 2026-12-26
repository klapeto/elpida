# Candidate benchmarks for a more realistic set, 2026-12-12

Why: with equal weights, 10 of the 18 full-run benchmarks are small kernels on generated or tiny data (AES and RSA
encrypt/decrypt, Base64 encode/decode, FFT, 4x4 matrix inverse, 32x32 matrix multiplication, 5-body N-body). The
owner asked to try making the set more realistic by removing, modifying or adding benchmarks. This record measures
candidates against the benchmarks they would replace. Nothing here is in the repository's code.

## Setup

**Test-only build.** `out/claude/src-cand`, a copy of the working tree at dc8f24e1 with one added plugin,
`src/Benchmarks/Candidates` (`candidate-benchmarks`): one MicroTask per workload, inputs read at Prepare from
`$ELPIDA_CAND_DIR`. Sources: [candidates/](candidates/) (`Candidates.cpp`, `Batch2.cpp`, `Plugin.cpp`,
`CMakeLists.txt`; SQLite 3.55.0 amalgamation and QuickJS-ng 0.18.0 are not copied here, see below). Release build,
llvm-cross (x86_64, aarch64), musl-lite and mimalloc as the real benchmarks, OpenSSL 3.6.0 `no-asm` as the encryption
benchmarks.

**Workloads** (index in `candidate-benchmarks`):

| # | Candidate | One iteration | Unit |
|---|---|---|---|
| 0 | SHA-256 | Hash `files.tar` (1.25 MB: the tar of the zlib decompression input: Pride and Prejudice, 16 bills, 16 Wikidata items) | B/s |
| 1 | AES-256-CBC | Encrypt `files.tar` in one call (as the current AES benchmarks, real input) | B/s |
| 2 | AES-256-GCM records | Encrypt `files.tar` as TLS 1.3 does: 16 KB records, own nonce, 5 B associated data, tag | B/s |
| 3 | ChaCha20-Poly1305 records | Same with ChaCha20-Poly1305 | B/s |
| 4 | RSA-2048 sign | SHA-256 + PKCS#1 signature of 1 KB | ops/s |
| 5 | ECDSA P-256 sign | SHA-256 + ECDSA signature of 1 KB | ops/s |
| 6 | Ed25519 sign | Ed25519 signature of 1 KB | ops/s |
| 7 | X25519 derive | One key agreement | ops/s |
| 8 | PNG decode | Decode `photo.png` to RGB: NASA photo AS11-40-5903 (Aldrin, Apollo 11; public domain, Wikimedia Commons), 1024x1030, written by Pillow at zlib level 6 (1.34 MB) | B/s of PNG |
| 9 | SQLite app database | In memory: `bills` (24,277 rows from the govinfo listing of the 119th Congress, key + index on type/number) and an FTS5 table of Pride and Prejudice (2,509 paragraphs). A fixed mix: 500 key lookups, 50 range queries, 5 GROUP BY aggregates, 50 full-text searches with snippets, one transaction of 200 updates, 200 inserts, 200 deletes | mixes/s |
| 10 | QuickJS | marked 18.4.1 (MIT) renders five Elpida docs (4-13 KB, 49 KB) to HTML one by one, then acorn 8.19.2 (MIT) parses marked's source (60 KB) | iterations/s |
| 11 | Spectrogram | 10 s of a real recording (Mozart, Figaro overture, Musopen, public domain; mono 44.1 kHz 16 bit): 2048-point frames, hop 512, Hann window, Elpida's FFT (the FFT benchmark's code), magnitudes in dB | B/s of PCM |
| 12 | FLAC decode | The same 10 s in stereo, FLAC level 5 (901 KB), decoded to 16-bit PCM with dr_flac | B/s of FLAC |
| 13 | JPEG decode | The photo as JPEG quality 85 (269 KB), decoded with stb_image (no SIMD) | B/s of JPEG |
| 14 | Photo filters | On the decoded photo, in strips of 16 rows: Gaussian blur (13 taps, separable, float), unsharp mask, then a 2x bilinear downscale | B/s of RGB |
| 15 | Box2D physics | Box2D 3.2.0 (MIT, scalar, one worker): a pyramid of 30 rows of boxes and 100 falling circles, 120 steps of 1/60 s with 4 sub-steps, world built and destroyed per iteration | iterations/s |
| 16 | Route finding | Drivable roads of central Cambridge, UK (OpenStreetMap, ODbL; 25,285 nodes, 26,452 segments, both directions): 50 A* queries between fixed pseudo-random nodes | iterations/s |

Keys for signing are generated at setup (the operations' time does not depend on the key). The inputs are rebuilt by
[inputs/make-inputs.py](inputs/make-inputs.py) (`bills.tsv`, `book.txt`, `docs.md`, checked byte for byte), except `files.tar` (rebuilt from `src/Benchmarks/Compression/Assets/ZlibDecompressionInput.zz` by
inflating it) the photo and the JavaScript libraries (how to get them: `inputs/sources.txt`).

**Runs.** CPU 0, perf stat with the machine events of the input-pool record, 3 rounds; batch 1 (0-8 and the current
benchmarks at their full-run configuration) 3 s per run ([run-batch1.sh](run-batch1.sh)), batch 2 (9-10) 5 s
([run-batch2.sh](run-batch2.sh)). Machines: i9-10900K, i7-1065G7, TR 1920X, i3-330M, Raspberry Pi 4 (not the
7950X3D). `perf_event_paranoid` restored afterwards; the Pi stayed at or below 58.4 °C, throttle flags 0x0.
Raw perf output: `perf-raw.tar.xz` (unpack here before running the summary). Summaries: [summarize.py](summarize.py), [summary-batch1.txt](summary-batch1.txt),
[summary-batch2.txt](summary-batch2.txt), [summary-sqlite-size.txt](summary-sqlite-size.txt),
[summary-batch3.txt](summary-batch3.txt) ([run-batch3.sh](run-batch3.sh): 11-16 and the current FFT, 32x32 matrix
multiplication and N-body, 3 s), [summary-batch3-size.txt](summary-batch3-size.txt),
[summary-box2d-size.txt](summary-box2d-size.txt).

## Results

Result relative to the 10900K (medians of 3; spreads 0.0-3.1%, most under 1%):

| Benchmark | 1065G7 | 1920X | 330M | Pi 4 | Branch misses / 1000 instr. (10900K-Pi) |
|---|---|---|---|---|---|
| *current* AES encryption | 0.898 | 0.764 | 0.267 | 0.239 | 0.00-0.04 |
| *current* AES decryption | 0.919 | 0.768 | 0.267 | 0.237 | 0.00-0.05 |
| *current* RSA encryption | 1.109 | 0.659 | 0.271 | 0.190 | 0.04-0.19 |
| *current* RSA decryption | 1.015 | 0.675 | 0.278 | 0.193 | 0.05-0.17 |
| *current* Base64 encode | 0.888 | 0.843 | 0.310 | 0.291 | 0.05-0.15 |
| *current* Base64 decode | 0.952 | 0.850 | 0.312 | 0.287 | 0.08-0.22 |
| *current* FFT | 0.908 | 0.797 | 0.290 | 0.256 | 0.10-1.86 |
| *current* Matrix multiplication 32x32 | 0.848 | 0.998 | 0.298 | 0.229 | 0.08-0.15 |
| *current* Matrix inverse 4x4 | 1.108 | 0.951 | 0.284 | 0.236 | 0.00-0.03 |
| *current* N-body | 0.937 | 0.719 | 0.213 | 0.200 | 0.00-0.05 |
| SHA-256 | 0.965 | 0.717 | 0.255 | 0.207 | 0.00-0.16 |
| AES-256-CBC, real 1.25 MB | 0.897 | 0.765 | 0.267 | 0.238 | 0.00-0.04 |
| AES-256-GCM records | 1.033 | 0.652 | 0.259 | 0.205 | 0.01-0.06 |
| ChaCha20-Poly1305 records | 1.235 | 0.603 | 0.264 | 0.162 | 0.02-0.25 |
| RSA-2048 sign | 1.018 | 0.670 | 0.274 | 0.184 | 0.04-0.22 |
| ECDSA P-256 sign | 1.059 | 0.650 | 0.288 | 0.150 | 0.19-1.66 |
| Ed25519 sign | 0.856 | 0.711 | 0.234 | 0.181 | 0.02-0.58 |
| X25519 derive | 1.041 | 0.738 | 0.261 | 0.111 | 0.01-0.11 |
| PNG decode | 0.787 | 0.829 | 0.312 | 0.291 | 4.4-6.2 |
| SQLite app database | 0.897 | 0.657 | 0.256 | 0.206 | 0.7-2.0 |
| QuickJS marked + acorn | 0.860 | 0.629 | 0.269 | 0.200 | 2.1-6.2 |

- **The current pairs are near duplicates.** AES encryption and decryption agree within 2.3% on every machine, Base64
  encode and decode within 7%, RSA encryption and decryption within 9% (the 1065G7 differs most). Each pair counts
  twice for about one measurement.
- **The candidates measure different things.** AES-GCM and ChaCha20-Poly1305 (the TLS 1.3 ciphers) rank the 1065G7
  above the 10900K (1.03, 1.24) where CBC has it at 0.90; X25519 puts the Pi at 0.11 (wide multiplications). PNG
  decode, SQLite and QuickJS are branchy (0.7-6 mispredicts per 1000 instructions against about 0 for the ciphers).
- **Memory.** On x86 every candidate reads almost nothing from DRAM (at most 7 B per 1000 instructions, no cycles
  stalled on L3 misses on the 10900K and the 1065G7, 0.2% at most). The 1.25 MB inputs stream from DRAM on the Pi at
  no cost: CBC on the 1.25 MB real input runs at 38.7 MB/s, the current AES benchmark on 128 KB at 38.9.
- **SQLite's database (about 5 MB) does not fit a small cache, and it costs little**: against a quarter of the data
  (every 4th row and paragraph, [run-sqlite-size.sh](run-sqlite-size.sh)), the full database is 0.283 as fast on the
  10900K, 0.278 on the Pi and 0.274 on the 330M: about 2-3% lost to memory on the small-cache machines, like a spilled
  parse tree in the input-pool record (the Pi's bus counter reads high for both sizes, so the speed comparison is the
  measure).
- **QuickJS**: marked slows down faster than linearly with document size (20 KB: 44 ms, 78 KB in one document:
  460 ms on the 10900K), so the documents are rendered one by one, as an application would.
- **Portability.** SQLite builds for every target. QuickJS-ng needs Windows 7 or later (`InitOnceExecuteOnce`,
  condition variables), so it would need a patch or a Windows 7 minimum for this benchmark on the XP build.

Sources fetched for the test (not in the repository) and their checksums: [inputs/sources.txt](inputs/sources.txt).

## Batch 3: math replacements and media (2026-12-12, 23:41-23:47)

The owner kept software crypto (OpenSSL `no-asm`), chose ECDSA P-256 for signing and asked for batch 3: realistic
replacements for FFT, 32x32 matrix multiplication and N-body, and media decoding and route finding.

| Benchmark | 1065G7 | 1920X | 330M | Pi 4 | IPC (10900K) | Branch misses / 1000 instr. (10900K-Pi) |
|---|---|---|---|---|---|---|
| *current* FFT (2048 B) | 0.902 | 0.798 | 0.290 | 0.256 | 2.88 | 0.10-1.88 |
| *current* Matrix multiplication 32x32 | 0.856 | 1.005 | 0.301 | 0.231 | 1.74 | 0.07-0.15 |
| *current* N-body | 0.939 | 0.719 | 0.213 | 0.200 | 2.44 | 0.00-0.05 |
| Spectrogram (Elpida's FFT on real audio) | 0.881 | 0.820 | 0.289 | 0.245 | 2.85 | 0.32-0.77 |
| FLAC decode | 0.872 | 0.877 | 0.307 | 0.265 | 2.65 | 1.0-2.0 |
| JPEG decode | 0.796 | 0.720 | 0.294 | 0.252 | 2.74 | 2.2-2.9 |
| Photo filters | 0.933 | 0.685 | 0.274 | 0.259 | 3.29 | 0.05-0.18 |
| Box2D physics (30 rows) | 0.930 | 0.823 | 0.294 | 0.234 | 3.04 | 0.19-0.61 |
| Box2D physics (15 rows, chosen size) | 0.881 | 0.806 | 0.292 | 0.246 | | |
| Route finding | 0.824 | 0.812 | 0.365 | 0.292 | 1.17 | 9.5-13.5 |

Spreads 0.1-3.4%. On x86 no candidate stalls on memory (10900K and 1065G7: 0.0% of cycles on L3 misses, at most
1.8 B per 1000 instructions from DRAM elsewhere). The Pi's bus counter reads high for several (up to 415 B per 1000
instructions for Box2D), so their memory dependence was measured directly with a smaller version of each
([run-batch3-size.sh](run-batch3-size.sh), [run-box2d-size.sh](run-box2d-size.sh)): full size / small size, relative
to the same ratio on the 10900K (below 1: the machine loses more at full size):

| Candidate, full against small | 1065G7 | 1920X | 330M | Pi 4 |
|---|---|---|---|---|
| Route finding, 25,285 against 8,368 nodes | 1.009 | 1.023 | 1.033 | 0.994 |
| JPEG decode, 1024x1030 against 512x515 | 1.002 | 0.999 | 1.003 | 0.998 |
| Box2D, 30 rows + 100 circles against 15 + 50 | 1.068 | 1.026 | 1.005 | 0.874 |
| Box2D, 15 rows + 50 circles against 8 + 26 | 1.043 | 1.027 | 0.999 | 0.983 |

- **Route finding and JPEG decode do not depend on memory** at these sizes. Route finding is the most
  latency-bound candidate (IPC 0.9-1.3, 10-13 mispredicts per 1000 instructions: a priority queue and graph walks)
  and the one that ranks the 330M highest (0.365).
- **Box2D's full scene (565 bodies) does not fit small caches**: the Pi loses 12.6% to it, the 1065G7 (1.25 MB L2)
  gains 7%. With 15 rows and 50 circles the Pi loses 1.7% against an 8-row scene, as SQLite's 2-3%: that is the
  size to use.
- **Photo filters** first kept two full float images (46 MB): rewritten to work in strips of 16 rows, as image
  libraries do (19 MB); the strips recompute 12 halo rows per strip, so the result is per input byte as before but
  about 17% lower than the whole-image version (37.2 to 31.0 MB/s on the 10900K).
- **The spectrogram ranks machines like the current FFT** (it runs the same FFT code), on real audio and at a real
  size: the current FFT benchmark transforms 128 complex values of generated data.
- Libraries: dr_flac and stb_image are single-file public-domain decoders (portable C, no SIMD here); the reference
  decoders (libFLAC, libjpeg-turbo) would be the alternative for adoption. Box2D builds as C17 with its scalar path.
  Data licenses: the recording and the photo are public domain; the road network is ODbL (attribution and share-alike
  of the database; embedding it needs the attribution in the app and a note in the asset README).

Inputs are not kept here (regenerable; commands and checksums in [inputs/sources.txt](inputs/sources.txt) and
[inputs/sha256.txt](inputs/sha256.txt), road graph builder [inputs/make-roads.py](inputs/make-roads.py)).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
