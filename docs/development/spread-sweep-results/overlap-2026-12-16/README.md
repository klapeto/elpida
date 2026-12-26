# Overlap between the single-thread benchmarks (2026-12-16)

Question: which benchmarks of the 20-benchmark set measure nearly the same thing? Every benchmark counts the same in the
geometric mean ([scoring.md](../../scoring.md#2-single-thread-and-multi-thread-scores)). If two benchmarks rank processors
the same way, that kind of work counts twice. This is the first step of looking for more diverse benchmarks: find the
duplicates before adding anything.

**Method.** Pin each of the 20 single-thread benchmarks to one core of several core designs. Compare cores two at a
time, using the same build target (the same code). For each benchmark, take its ratio between the two cores relative to
the geometric mean of the 20 ratios. This deviation says how much better or worse than average the benchmark suits the
first core. Clock speed and the core's average strength cancel out. Two benchmarks overlap when their deviations agree in
every comparison. Their distance is the root mean square of the differences of the deviations, in percent. 0 means a
duplicate on these cores. [analyze.py](analyze.py) computes it.

## Setup

Build 1263 (commit 7ba79110), the CI packages `Package Cli (x86_64-linux-gnu)` and `Package Cli (i386-linux-gnu)`.
`elpida-affinity-test`: the full run's instances and arguments, 5 s per benchmark, 5 pinned runs. The tool also
alternates 5 OS-scheduled runs, which are not used here. Values are medians of the pinned runs. No logins during the
runs.

| Core | Machine | Build | Data |
|---|---|---|---|
| Comet Lake (Skylake core) | i9-10900K, turbo off, `performance` governor, CPU 2; 2026-12-16 00:29-00:46 | x86_64 | [10900k-x64](data.tar.xz) |
| Raptor Cove (P-core) | i5-13600K, default settings, CPU 0 | x86_64 | [13600k/p-x64-merged.csv](data.tar.xz) |
| Gracemont (E-core) | i5-13600K, CPU 12 | x86_64 | [13600k/e-x64-merged.csv](data.tar.xz) |
| Raptor Cove (P-core) | i5-13600K, CPU 0; 2026-12-16 02:14-02:32 | i386 | [13600k/p-i386](data.tar.xz) |
| NetBurst (Prescott) | Pentium 4 3.0 GHz, Debian 12 i386, CPU 0; 2026-12-16 00:33-00:52 | i386 | [prescott-i386](data.tar.xz) |
| Pentium M (Celeron M) | Celeron M 1.4 GHz, Windows XP; one full run of build 1262 | i386 (`i386-w64-mingw32`) | [../celeron-m-2026-12-14/full-run-1262.json](../celeron-m-2026-12-14/data.tar.xz) |

- **13600K x86_64:** 19 benchmarks from [hybrid-13600k-2026-12-14](../hybrid-13600k-2026-12-14/README.md) (`st/st-p.csv`,
  `st/st-e.csv`). Their code is the same as build 1263's; only FLAC decoding changed since. FLAC was run again with build
  1263 on CPU 0 and CPU 12, 2026-12-16 02:32-02:34 ([13600k/flac-x64](data.tar.xz)). The merged files are the old
  CSVs with their FLAC rows replaced by the new ones.
- **The 10900K cannot run i386 programs** (no i386 loader, and installing one would change the reference setup). The
  13600K's P-core is therefore the i386 reference for the Prescott and the Celeron M.
- **Celeron M:** build 1262 has the old FLAC code (C table), so FLAC is left out of that comparison. It is a full run
  (unpinned, one core) on Windows, against Linux on the reference. StdLib-dependent differences are possible, but the
  set's benchmarks use musl-lite and mimalloc on every target ([code-parity.md](../../code-parity.md)).
- The 13600K test: [run-13600k.sh](run-13600k.sh) (started detached, desktop idle, powers off at the end; `LD_PRELOAD`
  unset: the desktop preloads a Qt shim). 10900K and Prescott: [run-overlap.sh](run-overlap.sh).

**Run-to-run spread** (max-min over median of the 5 pinned runs): median 0.3-0.4% on every core. Highest: AES-256-GCM
8.4% on the E-core, XML 2.8% and parallel zlib 2.7% on the 10900K, physics 3.2% on the Prescott. **Json Parsing on the
Prescott is bimodal** (14.37 M three times, 23.0-23.4 M twice, the address layout lottery of
[prescott-2026-12-14](../prescott-2026-12-14/README.md)). Its median is in the low mode, so its Prescott deviation (0.590)
is mostly layout, not the core.

## Results

`analyze.py --exclude "CM/Pi386:FLAC decoding" ... -- K10/P E/P PR/Pi386 CM/Pi386`: [analyze.txt](analyze.txt).

Deviation (ratio / geometric mean of the comparison):

| Benchmark | 10900K / P-core | E-core / P-core | Prescott / P-core i386 | Celeron M / P-core i386 |
|---|---|---|---|---|
| AES-256-GCM | 0.822 | 1.000 | 1.173 | 0.960 |
| C++ Compilation | 1.029 | 0.969 | 0.775 | 1.072 |
| ECDSA P-256 signing | 0.670 | 0.779 | 0.932 | 1.212 |
| FLAC decoding | 1.092 | 1.161 | 0.891 | - |
| JPEG decoding | 1.061 | 1.006 | 1.149 | 0.845 |
| JavaScript | 1.154 | 1.011 | 1.022 | 1.205 |
| Json Parsing | 1.017 | 1.092 | 0.590 (layout) | 1.045 |
| PNG decoding | 1.184 | 1.091 | 1.619 | 1.350 |
| Parallel zlib compression | 1.363 | 0.979 | 1.782 | 2.351 |
| Photo filters | 0.855 | 1.030 | 0.738 | 0.666 |
| Physics simulation | 0.913 | 0.953 | 0.663 | 0.394 |
| Regex (Boost) | 0.873 | 0.970 | 1.041 | 1.036 |
| Route finding | 1.164 | 0.971 | 1.274 | 1.398 |
| SHA-256 | 0.851 | 1.048 | 1.179 | 0.898 |
| SQLite | 1.042 | 1.018 | 0.971 | 0.963 |
| Spectrogram | 1.021 | 0.909 | 0.758 | 0.648 |
| Tiled 3D Ray Tracing | 0.956 | 0.975 | 0.646 | 0.568 |
| Tiled Svg Rasterization | 0.870 | 0.838 | 0.805 | 0.822 |
| XML Parsing | 1.060 | 1.085 | 1.136 | 1.273 |
| Zlib decompression | 1.268 | 1.210 | 1.989 | 1.874 |

Closest pairs (distance, %):

| Pair | Distance |
|---|---|
| AES-256-GCM / SHA-256 | 4.5 |
| AES-256-GCM / Regex (Boost) | 7.8 |
| JavaScript / XML Parsing | 8.1 |
| FLAC decoding / SQLite | 9.4 |
| Regex (Boost) / SHA-256 | 10.3 |
| Route finding / XML Parsing | 10.4 |
| Regex (Boost) / SQLite | 10.5 |
| JPEG decoding / SQLite | 10.7 |
| Photo filters / Spectrogram | 11.0 |
| Spectrogram / Tiled 3D Ray Tracing | 11.4 |

Every benchmark's nearest neighbour is in [analyze.txt](analyze.txt). The farthest-from-everything benchmarks are
parallel zlib compression (nearest 16.8%, zlib decompression), ECDSA (19.7%) and Zlib decompression (16.8%).

## Findings

- **The set is diverse on these cores.** Only one pair is within 5% (AES-256-GCM and SHA-256). Most nearest neighbours
  are 8-15% apart, and the deviations within one comparison span a factor of 2-6 (Celeron M: physics 0.394 against
  parallel zlib 2.351).
- **AES-256-GCM and SHA-256 are near duplicates on these Intel cores** (4.5%), both OpenSSL `no-asm` C. They are not
  duplicates everywhere: in the 2026-12-12 candidate measurements ([candidates-2026-12-12](../candidates-2026-12-12/README.md),
  candidate versions, relative to the 10900K) they differ by 10% on the Threadripper 1920X (SHA 0.717, GCM 0.652) and 7%
  on the i7-1065G7 (0.965, 1.033). AMD and ARM cores are not in this test.
- **The zlib family is not a cluster.** Parallel zlib compression, zlib decompression and PNG decoding are 17-30% apart.
  Compression and decompression stress cores differently, and PNG decoding adds unfiltering and libpng's row handling.
- **The floating-point group overlaps loosely:** photo filters, spectrogram and tiled ray tracing are 11-12% apart. They
  are all low on the old cores (Prescott, Celeron M), which have narrow or slow SSE units. Physics and SVG stay further
  apart (18% and more).
- **Text and scripting overlap loosely:** JavaScript, XML, route finding and SQLite are 8-13% apart. These are all
  branchy integer work.
- **The build difference matters on old cores.** i386 against x86_64 on the same P-core
  ([build-i386-x64.txt](build-i386-x64.txt)): geometric mean 0.853. SVG rasterization 0.466 and ECDSA 0.492 are the
  most affected (64-bit integer arithmetic), SHA-256 1.062. So the Prescott and the Celeron M have to be compared with
  the i386 build, as here.

**Limits.** Four comparisons, all Intel; three of the cores are old or small (E-core, Prescott, Pentium M). There are no
AMD or ARM cores. A distance near the run-to-run noise (about 1%, more where a layout effect applies) cannot be told
apart from a duplicate. With more core designs, pairs that look close here can separate, as AES/SHA does on AMD.

## Side finding: FLAC on the Prescott with BSR

The same Prescott ran build 1000 on 2026-12-14 (three full runs, [prescott-2026-12-14](../prescott-2026-12-14/README.md)),
with dr_flac's C-table leading-zero count. Build 1263 counts with `BSR`
([flac-clz-10900k-2026-12-15](../flac-clz-10900k-2026-12-15/README.md)). Build 1263 against build 1000 on the Prescott
(`analyze.py NEW=prescott-i386/runs.csv OLD=../prescott-2026-12-14/full-1.json -- NEW/OLD`):

| | Build 1000 (C table), 3 full runs | Build 1263 (BSR), 5 pinned runs |
|---|---|---|
| FLAC decoding | 20.50-20.53 MB/s | 18.82-18.85 MB/s |

FLAC is 0.919× (8.1% slower). The other 19 benchmarks are 0.995-1.011, so the change is the leading-zero count. The
Pentium 4's `BSR` is slow. Real dr_flac would also use the C table on a Pentium 4, because it has no LZCNT. On the
10900K the same change is 1.134×.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
