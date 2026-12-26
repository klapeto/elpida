# Where PNG decoding spends its time (2026-12-22)

**Why.** The owner asked whether PNG decoding is a zlib inflate benchmark overall. The overlap record
([overlap-2026-12-16](../overlap-2026-12-16/README.md)) puts it 20.3% from Zlib decompression in how it ranks cores
(its nearest neighbour is route finding, 13.5%), but no profile said how much of it is inflate.

## Input

`src/Benchmarks/Image/Assets/Photo.png` (read with Python's zlib, not on the box): 1024x1030 RGB, 8 bits; 1,335,524 B of
IDAT, 3,165,190 B inflated (2.37x). Row filters: Paeth 801 rows (78%), Sub 229 (22%), no None, Up or Average.

## Setup

10900K, the x86_64 Linux build of ba6e877c (`scripts/docker/ci-build.sh`, as in
[reference-runs/2026-12-21](../../reference-runs/2026-12-21/README.md)), with symbols. Booted at 14:21; default
settings (turbo on, `powersave`): shares of time and counter ratios, not rates, are the result here. CPU 2.
[profile.sh](profile.sh), run as root at 14:23:

1. `perf record -e cycles:u -c 200003`, PNG decoding (`image-benchmarks --index=7`), 10 s;
   `perf report --no-children --sort symbol`: [10900k/png-symbols.txt](10900k/png-symbols.txt) (raw:
   `png.data.xz`), by DSO [10900k/png-dso.txt](10900k/png-dso.txt) (99.99% in the executable).
2. `perf stat` (user-mode cycles, instructions, branches, branch misses), PNG decoding and Zlib decompression
   (`compression-benchmarks --index=1`), 5 s, 3 runs each: `10900k/stat-*.csv`, results in `stat-*.json`.

## Results

Self time of PNG decoding:

| Part | Functions | Share |
|---|---|---|
| **zlib inflate** | `inflate_fast` 48.9%, `inflate` 8.2%, `adler32_z` 6.8%, `inflate_table` 0.7% | **64.5%** |
| **Unfiltering** | `png_read_filter_row_paeth_multibyte_pixel` 28.4%, `png_read_filter_row_sub` 2.1% | **30.5%** |
| Chunk CRC | `crc32_z` (zlib's CRC, called by libpng) | 2.0% |
| Copies | `memcpy` (libpng's row buffers) | 2.5% |
| Rest | below 0.3% each | about 0.5% |

Counters (medians of 3; the runs within 0.2%):

| | IPC | Branches / 1000 instructions | Misses / 1000 instructions | Miss rate |
|---|---|---|---|---|
| PNG decoding | 2.44 | 83.1 | 4.75 | 5.7% |
| Zlib decompression | 1.65 | 136.4 | 13.01 | 9.5% |

## Per function (14:39)

[profile-functions.sh](profile-functions.sh): `perf record` of four user-mode events with fixed periods (cycles and
instructions every 200,003, branches every 20,011, branch misses every 2,003), 10 s per benchmark, CPU 2, same build
and settings; [per-function.py](per-function.py) turns the samples into counts per function
([10900k/per-function.txt](10900k/per-function.txt); reports with the samples per function `10900k/*-fn.txt`; the raw sample files, 12.8 MB compressed, are not kept in the repository). The whole-run
figures match `perf stat` (PNG IPC 2.39 against 2.44, 4.78 misses per 1000 instructions against 4.75). The sampling
slows the runs (PNG 87.2 MB/s, Zlib decompression 89.9 MB/s), which does not matter for ratios.

| Function | PNG: cycles | IPC | Misses / 1000 instr. | Zlib decompression: cycles | IPC | Misses / 1000 instr. |
|---|---|---|---|---|---|---|
| `inflate_fast` | 48.9% | 1.60 | 12.5 | 57.1% | 1.41 | 18.6 |
| `inflate` (slow path) | 8.1% | 2.05 | 7.5 | 30.9% | 1.78 | 10.6 |
| `adler32_z` | 6.6% | 2.20 | 0.1 | 9.9% | 2.25 | 0.0 |
| `inflate_table` | 0.7% | 1.48 | 15.5 | 1.0% | 1.16 | 22.7 |
| Paeth unfiltering | 28.4% | **3.92** | **0.01** | - | | |
| Sub unfiltering | 2.2% | 1.26 | 0.02 | - | | |
| `memcpy` | 2.5% | 2.63 | 1.3 | 1.0% | 2.42 | 0.6 |
| `crc32_z` | 2.0% | 3.62 | 0.05 | - | | |
| **Whole benchmark** | | **2.39** | **4.78** | | **1.62** | **13.0** |

## Findings

- **PNG decoding is about two-thirds zlib** (64.5% inflate and its checksum, 66.5% with the CRC), and a little under a
  third Paeth unfiltering. So it is largely an inflate benchmark, but not only one.
- **Its inflate runs the same loop in a similar way.** `inflate_fast` takes most of both benchmarks at about the same
  IPC (1.60 against 1.41), with about a third fewer mispredictions on the photo (12.5 against 18.6 per 1000
  instructions). Zlib decompression spends more in the slow path `inflate` (31% against 8%). Before the per-function
  profile I had said the photo's literal-heavy inflate would be the branchier one; it is the less branchy one, and
  only moderately.
- **The difference between the two benchmarks comes mostly from Paeth:** 28% of PNG's cycles at an IPC of 3.92 with
  almost no mispredictions, a per-byte predictor (three absolute differences, a chain through the previous pixel). It
  raises the whole benchmark's IPC from inflate's 1.6 to 2.4 and cuts its mispredictions per instruction to a third.
- So PNG decoding is about two-thirds a slightly easier version of Zlib decompression's workload plus one-third
  high-IPC integer arithmetic. That mix is why it ranks cores 20% away from Zlib decompression in the overlap record,
  yet it still shares most of its code with it.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
