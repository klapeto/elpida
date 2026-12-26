# Ryzen 7 PRO 8840HS laptop, Windows, with and without Defender exclusions (2026-12-07)

The first AMD machine and the first Windows machine to run the full benchmark since the multi-thread redesign
([multi-thread-redesign.md](../../multi-thread-redesign.md)). Run by the user on their
laptop, twice: set A with Defender as normal (the sections up to the scaling), set B with Defender exclusions.

## Setup

| | |
|---|---|
| CPU | AMD Ryzen 7 PRO 8840HS (Zen 4, 8 cores / 16 threads, 16 MB L3) |
| Memory | 64 GB |
| OS | Windows 10 Pro 26H2 (reported version 6.3.26300) |
| Build | CI build 1256 (Clang 21.1.0) |
| Power | on AC, Windows power profile "Performance" |
| Background | many processes suspended by the user (e.g. OneDrive, file indexing, some Defender processes such as DLP); the most CPU-intensive Defender processes stayed active |
| Microsoft Defender | active, no exclusions (the "A" set of the Defender comparison) |
| Command | `elpida-cli --iterations=10 --format=json --quiet --output=amd-defender.json` |
| Cooling | not recorded |

Files: [amd-defender.json](data.tar.xz) (the results), [spread.txt](spread.txt) (the output of
[scripts/reference/full-run-spread.py](../../../../scripts/reference/full-run-spread.py)).

## Scores (median of 10)

| | Score | Spread (max−min) | CV |
|---|---|---|---|
| Single-thread | 1895 | 3.28% | 0.93% |
| Multi-thread | 1142 | 1.23% | 0.42% |
| Total | 1470 | 2.21% | 0.62% |

The reference is the 10900K with turbo off (1000).

## Spread

The multi-thread results are steady: compilation has a CV of 0.69% (the iteration 5 low point is 0.982),
tiled ray tracing 0.34%.

Iteration 5 has a disturbance through the single-thread block. The results are relative to each benchmark's median,
in the run order (alphabetical):

| Compilation MT | RT MT | AES dec | AES enc | B64 dec | B64 enc | Compilation ST | FFT | Json | Mat inv | Mat mul | NBody | RSA dec | RSA enc | Regex .. Zlib |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0.982 | 1.002 | 1.002 | 0.991 | 1.004 | 0.953 | **0.810** | 0.958 | 0.950 | 0.952 | 0.946 | 0.965 | 0.990 | 0.994 | 0.99–1.00 |

From Base64 Encode to NBody (about 35 s), each result is 3.5–19% low; the run then recovers. That is another load
taking CPU time, not the benchmark. Many background processes were suspended (OneDrive, indexing, some Defender
processes), but the most CPU-intensive Defender processes stayed active, so it is something that kept running: those
Defender processes, Windows maintenance or another service. This run cannot tell which. Without iteration 5, C++ Compilation ST spreads 2.5% instead of 19.9%.

Two smaller patterns:

- Iterations 1–4 are about 0.5–1% below iterations 6–10 in most single-thread benchmarks. Possibly the background
  load settling after the start, or a change of temperature; not determined.
- Json Parsing iteration 7 (0.958) and Regex iterations 2 and 4 (0.972, 0.982) are single low points.

## Multi-thread scaling

Multi-thread over single-thread, both medians:

| | 8840HS (8C/16T) | 10900K turbo off (10C/20T, base scores) |
|---|---|---|
| C++ Compilation | 7.07 | 12.50 |
| Tiled 3D Ray Tracing | 8.01 | 11.74 |

The 8840HS runs single-thread at its single-core boost and multi-thread under the laptop's power limit, so it scales
less than the 10900K at a fixed clock. On the 8840HS, compilation scales worse than ray tracing; on the 10900K it is
the other way around.

## Set B: Defender exclusions

The same laptop and conditions, about an hour later, with manual Defender exclusions for all Elpida executables.
Files: [amd-excluded.json](data.tar.xz), [spread-excluded.txt](spread-excluded.txt), and
[MSDEFENDER.txt](MSDEFENDER.txt) (the CPU time of `MsMpEng` before and after the set, as the user captured it).

| | Set A median | Set B median | B / A | A spread (CV) | B spread (CV) |
|---|---|---|---|---|---|
| Single-thread | 1895 | 1889 | 0.997 | 3.28% (0.93%) | 1.02% (0.28%) |
| Multi-thread | 1142 | 1133 | 0.993 | 1.23% (0.42%) | 0.78% (0.23%) |
| Total | 1470 | 1463 | 0.995 | 2.21% (0.62%) | 0.58% (0.18%) |

- `MsMpEng` used 50 s of CPU time during set B (113 s before, 163 s after), even with the exclusions; if the set took
  about 31 minutes (10 full runs of about 3 minutes), that is about 2.7% of one thread. Set A has no such reading, so the two sets cannot be compared on it.
- Set B has no long disturbance. Its one large dip is Zlib decompression in iteration 10 (0.844), a single 5 s
  result; a few others are 1–2% low (Matrix inverse iteration 5 0.980, Regex iteration 2 0.978).
- The medians of set B are 0.3–1% lower in most benchmarks, and C++ Compilation ST 2.4% lower. The exclusions would
  not make the benchmarks slower, so this is a change in the laptop's conditions between the sets (temperature, time
  running), not Defender.

Conclusion from one set each: the exclusions did not stop Defender working (50 s of CPU time in set B), and short
background dips happen with or without them. A long disturbance like set A's iteration 5 can cut one iteration's
score by about 2%; the median of 10 moves by well under 1%. Whether set A's disturbance was Defender cannot be told.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
