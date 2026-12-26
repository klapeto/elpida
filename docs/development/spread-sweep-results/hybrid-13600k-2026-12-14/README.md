# Hybrid CPU: i5-13600K (2026-12-15)

A first test of how the full run behaves on a hybrid CPU. There are two questions:

- **Multi-thread:** does pinning the multi-thread block (one thread on every logical CPU, P and E) cost anything
  against letting the OS place the threads?
- **Single-thread:** the full run gives single-thread benchmarks no affinity
  ([FullBenchmarkInstance.cpp](../../../../apps/Application/Controllers/FullBenchmarkInstance.cpp)), so the OS
  chooses the core. Does Linux put them on a P-core?

**Machine:** the local i5-13600K. It has 6 P-cores with HT (CPUs 0-11, up to 5.1 GHz) and 8 E-cores (CPUs 12-19, up
to 3.9 GHz); every P-core reports the same `highest_perf` (255), so no core is preferred. 64 GB RAM, KDE neon, kernel
7.0.0-42-generic. Default user settings were left as they are: turbo on, the `powersave` governor and
`balance_performance` ([setup.txt](setup.txt), recorded 2026-12-14 18:37). The desktop session was open but idle (no
VMs; nobody used the machine during the runs). After the chain the machine powered off (04:15, a waiting
`systemctl poweroff`).

**Build:** `out/ci-x86_64-linux-gnu-install` (`scripts/docker/ci-build.sh x86_64-linux-gnu` of the working tree; version
0.0.1.1000 as a local build, benchmarks 1.0.0.1000, clang 21.1.0).

**Run:** [chain.sh](chain.sh) started [hybrid-mt.sh](hybrid-mt.sh) at 02:14:25, then waited for it and ran
[hybrid-st.sh](hybrid-st.sh) (03:09:05) and [hybrid-full.sh](hybrid-full.sh) (03:43:28 to 04:14:50). Timestamps are
in `chain-start.txt`, `st-start.txt`, `full-start.txt` and `chain-end.txt`; all logs are empty. Summaries come from
[analyze.py](analyze.py), whose output is [analyze.txt](analyze.txt).

## Multi-thread block: pinned against unpinned

[mt/results.csv](data.tar.xz): the full run's four multi-thread benchmarks with their full-run arguments, 6 rounds
of each variant. The variants alternate and each round starts with the other one. There are 120 s idle before each
block.

| Benchmark | Pinned, median (spread) | Unpinned, median (spread) | Unpinned / pinned |
|---|---|---|---|
| C++ Compilation | 56.78 files/s (2.39%) | 56.37 (1.77%) | 0.993 |
| Tiled 3D Ray Tracing | 74.87 M rays/s (0.20%) | 74.59 M (0.52%) | 0.996 |
| Tiled SVG Rasterization | 28.52 M pixels/s (0.44%) | 28.51 M (1.42%) | 1.000 |
| Parallel zlib compression | 366.1 MB/s (0.07%) | 365.9 MB/s (0.25%) | 1.000 |

**Pinning costs nothing on the hybrid CPU.** It is equal or slightly faster (compilation 0.7% and ray tracing 0.4%,
both within compilation's spread), and its spread is equal or lower. The jobs are shared queues, so a slow E-core
thread takes fewer chunks; whether a thread is pinned to an E-core does not matter. The 2026-12-09 pinning decision
(always pin the multi-thread block) holds on hybrid CPUs too.

## Single-thread: where the OS puts the thread

[st/](data.tar.xz): `elpida-affinity-test --no-detect --repeats=5` runs the 20 single-thread benchmarks with the full run's
arguments. Each run alternates OS-scheduled with pinned. It was done twice: pinned to a P-core
(`--processor=0`, [st-p.txt](data.tar.xz), [st-p.csv](data.tar.xz)) and pinned to an E-core (`--processor=12`,
[st-e.txt](data.tar.xz), [st-e.csv](data.tar.xz)). A sampler logged every benchmark thread's CPU every 0.5 s
([placement.csv](data.tar.xz)).

| Single-thread score | Pinned | OS-scheduled |
|---|---|---|
| To CPU 0 (P-core) | 1941 | 1939 (−0.1%) |
| To CPU 12 (E-core) | 1162 | 1931 |

- **Linux always runs the unpinned single-thread benchmarks on a P-core.** The 200 OS-scheduled processes produced 1898
  busy samples. 16 of them were on an E-core, and each of those was one sample in a different process: the first or
  second sample after start, with every later sample on a P-core. A new process starts wherever it is forked, and the
  scheduler moves it within about 0.5 s; for a 5 s micro task that is negligible.
- **An E-core is 0.60× a P-core** (score 1162 against 1941). The ratio ranges from 0.47 (ECDSA) and 0.50 (Tiled SVG) to
  0.69-0.72 (FLAC, zlib decompression). A full run whose single-thread work ended up on an E-core would be off by
  40%. That does not happen here, but it would with a scheduler that does not know the core types (an old kernel, or
  Windows before the hybrid-aware versions; not tested).
- **SHA-256 on CPU 0 is 2% faster than on the other P-cores** (212.9 MB/s pinned against 207.2-209.2 OS-scheduled on
  CPUs 2-10; each process stays on one core). The other benchmarks show no such difference. The cause was not
  checked: every P-core has the same maximum frequency and `highest_perf`. The full runs' SHA-256 (209.3-211.9, spread
  1.24%) falls in between, as expected when the OS chooses the core.

## Full runs

[full/](data.tar.xz): 5 runs of `elpida-cli` with default settings and 120 s idle before each, about 6.3 minutes per run.

| Run | Single-thread | Multi-thread | Total |
|---|---|---|---|
| 1 | 1939.0 | 1773.7 | 1854.5 |
| 2 | 1938.2 | 1772.7 | 1853.6 |
| 3 | 1938.7 | 1776.2 | 1855.7 |
| 4 | 1940.3 | 1769.9 | 1853.2 |
| 5 | 1938.4 | 1772.1 | 1853.4 |

Single-thread spread 0.11%, multi-thread 0.35%, total 0.13%. Results above 1%: multi-thread C++ Compilation 1.70%
(its usual spread), Regex 2.24% (one run at 266.3 against 269.7-272.4), Physics 1.59%, SHA-256 1.24% (the core, above)
and Json 1.21%. All are within or near the usual spread on the 10900K. The full-run single-thread score equals the
P-core pinned score (1939 against 1941), so the full run measures the P-cores, the way a user would expect.

## Findings

- **Hybrid CPUs need no change.** Pinning the multi-thread block is as fast as OS placement. The unpinned
  single-thread benchmarks run on P-cores (Linux 7.0, Intel Thread Director/ITMT). The full runs repeat to 0.13%.
- **Not tested:** Windows 11 and Windows 10 on the same CPU (whether their scheduler also keeps single-thread work on
  P-cores); a background load that occupies the P-cores (the OS would then use E-cores, as it would for any
  program).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
