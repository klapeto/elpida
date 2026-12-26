# The 20-benchmark set: implementation and provisional base scores (2026-12-13)

The owner chose the 20-benchmark single-thread set to try next after the candidate measurements
([candidates-2026-12-12](../candidates-2026-12-12/README.md)): "go with 20, use stb and dr_flac, patch QuickJS for XP,
attribution is ok"; vendoring as submodules (SQLite's amalgamation committed), new benchmarks grouped by domain, the
replaced benchmarks kept in their groups but out of the full run.

## The set

| Benchmark (full run) | Group, `--index` | Input | Unit | Library |
|---|---|---|---|---|
| C++ Compilation | compilation 0 | (unchanged) | Files | Clang |
| Json Parsing, XML Parsing, Regex | web 1, 0, 4 | (unchanged) | chars | nlohmann, Elpida XML, boost-regex |
| Tiled 3D Ray Tracing, Tiled SVG Rasterization | image 5, 6 | (unchanged) | Rays, pixels | Elpida |
| Parallel zlib compression, Zlib decompression | compression 2, 1 | (unchanged) | B | zlib |
| **SHA-256** | encryption 6 | The tar of real files of Zlib decompression (1.25 MB), extracted before the timed part | B | OpenSSL (no-asm) |
| **AES-256-GCM** | encryption 4 | The same, in 16 KB TLS 1.3 records (nonce per record, header as associated data, tag) | B | OpenSSL |
| **ECDSA P-256 signing** | encryption 5 | A TLS 1.3 CertificateVerify message, SHA-256 | Signatures | OpenSSL |
| **PNG decoding** | image 7 | Photo (NASA AS11-40-5903, 1024x1030, 1.3 MB) to RGB | B (PNG) | libpng |
| **JPEG decoding** | image 8 | The same photo, JPEG quality 85 (269 KB), to RGB | B (JPEG) | stb_image 2.34 |
| **Photo filters** | image 9 | The decoded photo (RGBA): Gaussian blur, unsharp mask, half-size bilinear, in 16-row strips | B (RGBA) | Elpida |
| **Spectrogram** | math 5 | 10 s of Mozart (Musopen, public domain), mono 16-bit; 2048-point frames, hop 512, Hann | B (PCM) | Elpida's FFT |
| **Physics simulation** | math 6 | 15-row box pyramid (120 boxes) and 50 circles, 120 steps of 1/60 s, 4 sub-steps, one worker | Simulations | Box2D 3.2.0 (scalar) |
| **Route finding** | math 7 | Roads of central Cambridge (OpenStreetMap, ODbL; 25,285 nodes): 50 A* routes | Routes | Elpida |
| **FLAC decoding** | audio 0 (new group) | The same 10 s in stereo, FLAC level 5 (901 KB) | B (FLAC) | dr_flac 0.13.5 (no SIMD) |
| **SQLite** | database 0 (new group) | Bills of the 119th Congress (24,277 rows) and Pride and Prejudice (FTS5); per run 1,006 statements | Statements | SQLite 3.55.0 |
| **JavaScript** | scripting 0 (new group) | marked renders 5 Markdown documents, acorn parses marked's source | B (Markdown + JS) | QuickJS-ng 0.18.0 |

Out of the full run, still in their groups (indices unchanged): AES encryption/decryption (encryption 2, 3), RSA
encryption/decryption (encryption 0, 1), Base64 encode/decode (web 2, 3), FFT (math 0), 32x32 matrix multiplication
(math 2), 4x4 matrix inverse (math 3), N-body (math 4). Their full-run instances were removed
(`apps/Application/FullBenchmarkInstances`). Inputs and their sources: the `Assets/README.md` of each group.

## Differences from the candidates

- **dr_flac without SIMD** (`DR_FLAC_NO_SIMD`): the candidate build used its SSE2/SSE4.1/NEON code, chosen by `cpuid`
  on x86. 11% lower on the 10900K (155.9 to 138.8 MB/s). The leading-zero count stays per architecture (ARM's CLZ, a C
  table on x86): [third-party-libraries.md](../../third-party-libraries.md#libraries-of-the-application-benchmarks-2026-12-13).
- **Photo filters on RGBA** (the image plugin's `PngDecodingTask` output) instead of RGB: 53.1 MB/s of RGBA on the
  10900K against 31.0 MB/s of RGB (13.3 against 10.3 megapixels/s).
- **Box2D with 15 rows and 50 circles**, the size chosen in [run-box2d-size.sh](../candidates-2026-12-12/run-box2d-size.sh).
- **SQLite with `SQLITE_OMIT_RANDOMNESS`**, the same seed everywhere; no effect on the workload's speed (19,268
  statements/s, the candidate 18.93 runs/s = 19,045).
- **QuickJS without the `Atomics` object** and without its thread helpers, on every target (Windows XP).

## Checks

- Builds (Release, llvm-mingw): x86_64, i386, aarch64, armv7 and riscv64 Linux, x86_64 and i386 Windows, aarch64 and
  armv7 Android: all build, no warnings in the new code or the five libraries.
- Windows XP: the i386 imports of each new executable compared with `compression-benchmarks` (runs on XP): the others
  are file, heap, mapping and lock functions (SQLite; `GetFileSizeEx`/`SetFilePointerEx` exist since Windows 2000),
  `CreateSemaphoreW`/`CreateThread` (Box2D) and `GetTimeZoneInformation` (QuickJS), all on XP. Not run on XP.
- Every new benchmark ran on the 10900K (1 s smoke runs) with the candidate's result where the code is the same:
  SHA-256 128.7 MB/s (candidate 128.8), GCM 70.0 (72.1), ECDSA 442 (444), PNG 97.4 MB/s (97.6), JPEG 32.7 (33.6),
  spectrogram 22.1 (21.5), route finding 4,045 routes/s (81.4 runs x 50), SQLite 19,131 statements/s (18.93 x 1,006),
  JavaScript 487 KB/s (4.48 runs x 108,670 B).
- The full run: `elpida-backend-info-dumper` lists 24 instances (20 single-thread, 4 multi-thread), none missing. A
  CLI full run on the 10900K (default settings, after the base scores were written,
  [full-run-10900k.json](data.tar.xz)): 24 results in 4.2 minutes, the 12 new benchmarks within 1.0% of
  their provisional base scores; single-thread score 1040, multi-thread 1069, total 1055 (the other base scores are
  from a turbo-off reference session or provisional).

## Provisional base scores

[run-base.sh](run-base.sh): each new benchmark single-thread on CPU 0 for 10 s, 3 rounds, order rotated, 10 s pauses,
10900K at its default settings (turbo on), as the other provisional base scores. Results:
[base-results.csv](data.tar.xz). Written into `apps/Application/BenchmarkBaseScores.hpp` (medians, marked
PROVISIONAL; the multi-thread entries of these single-thread-only benchmarks are unused and left at 0).

| Benchmark | Median | Spread (max-min)/median |
|---|---|---|
| SHA-256 (B/s) | 129,166,865.2 | 0.09% |
| AES-256-GCM (B/s) | 72,272,872.3 | 0.17% |
| ECDSA P-256 signing (signatures/s) | 442.2 | 0.17% |
| PNG decoding (B/s) | 97,491,351.1 | 0.22% |
| JPEG decoding (B/s) | 32,716,464.7 | 0.32% |
| Photo filters (B/s) | 53,100,712.8 | 0.61% |
| Spectrogram (B/s) | 22,167,273.2 | 0.16% |
| Physics simulation (simulations/s) | 218.3 | 0.16% |
| Route finding (routes/s) | 4,051.5 | 0.78% |
| FLAC decoding (B/s) | 138,700,419.6 | 0.15% |
| SQLite (statements/s) | 19,267.5 | 0.06% |
| JavaScript (B/s) | 486,562.6 | 0.86% |

These, like the other provisional ones, are replaced by the reference session
([reference-run.md](../../reference-run.md)).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
