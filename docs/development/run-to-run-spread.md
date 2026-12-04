# Run-to-run spread of every benchmark (i9-10900K)

After Base64 decode ([base64-decode-spread.md](base64-decode-spread.md)), every benchmark was checked for the same
kind of problem: a score that moves between runs of the same binary because a CPU mechanism depends on the address
layout of the process (ASLR, mimalloc's random start), and especially such behaviour caused by our own code doing
something real implementations do not.

Measured on 2026-11-16 on the i9-10900K (Ubuntu 26.04, `performance` governor, `kernel.perf_event_paranoid=1`),
with the 2ee5c5e8 binaries of the parity package plus the final Base64 build. Raw data and summary:
[spread-sweep-results/](spread-sweep-results/core-i9-10900k-ubuntu-26.04/). Scripts:
[scripts/parity/spread-sweep/](../../scripts/parity/spread-sweep/). Not decided yet: see [Open](#open).

## Method

`sweep.sh`: 15 runs of each benchmark pinned to CPU 2, each under `perf stat` (`perf-stat.sh`, Skylake-family
events: cycles, instructions, mispredicts, L1 misses, store-forwarding blocks, 4K aliasing, machine clears, µop
cache (DSB/MITE) delivery and switches, store buffer stalls). `summary.py` gives, per benchmark, the spread
((max - min) / median), the IPC, the spread of the instructions per result, the mispredicts per 1000 instructions,
and the three counters whose rate per 1000 instructions follows the score most closely.

- **Disturbed runs are left out.** The login screen's `gnome-shell` (`gdm-greeter`, about 9% CPU at times) woke up
  during some runs: those lost about 1.6% of their cycles (perf stat only counts our process) and some cache
  contents, and scored 2-3% lower. Runs with a cycle count more than 0.5% below the median are dropped: 2-4 of 15 per
  benchmark. With them, every benchmark spread at least 2%, AES included (0.1% earlier).
  This filter assumes a steady clock (`performance` governor, as here); with a governor that changes the clock,
  undisturbed runs vary in cycles too and get dropped.
- **The instructions per result are constant** (0.03-0.22% spread) in every benchmark except compilation (13.9%):
  2 of its 15 runs did 14% more instructions outside the timed part, at the same score. In the timed part the work
  is the same in every run, so the spread is how fast the same instructions run (IPC).
- A first summary had a bug (scores and counters paired from different runs). `summary.py` is the fixed one, and
  it reproduces `summary.txt` from the CSVs.

## Results

| Benchmark | Spread | IPC | Mispredicts / 1k instr | Counter that follows the score (correlation; slow -> fast per 1k instr) |
|---|---|---|---|---|
| Base64 decode (2ee5c5e8) | 9.1% | 2.25 | 7.7 | mispredicts -1.00 (8.43 -> 6.95), DSB µops -1.00 |
| **Base64 decode (final)** | **0.6%** | 4.05 | 0.08 | none clearly |
| Regex | 4.9% | 2.51 | 2.3 | DSB µops -0.99, DSB-to-MITE switches -0.98, mispredicts -0.96 (2.52 -> 2.33) |
| XML parsing | 3.8% | 2.79 | 0.58 | DSB-to-MITE switches -0.97, DSB µops -0.93, mispredicts -0.91 (0.72 -> 0.54) |
| C++ compilation | 3.2% | 1.90 | 2.9 | DSB misses -0.86, DSB-to-MITE -0.72, mispredicts -0.63 (3.0 -> 2.8) |
| Matrix inverse 4x4 | 3.0% | 1.16 | 0.005 | store-forwarding blocks -1.00 (43.8 -> 43.1) |
| JSON parsing | 2.2% | 2.87 | 0.87 | memory-ordering machine clears -0.83 (0.087 -> 0.073), store buffer stalls -0.83 (11 -> 8.5) |
| RSA encryption | 2.0% | 2.00 | 0.04 | 4K aliasing -0.74 (1.75 -> 0.40) |
| Base64 encode (2ee5c5e8) | 1.7% | 3.58 | 0.03 | 4K aliasing -0.93 (2.25 -> 0.76) |
| **Base64 encode (final)** | **0.3%** | 4.08 | 0.05 | none clearly |
| Matrix mult 32x32 | 1.6% | 1.77 | 0.10 | L1 misses -0.52 |
| SVG rasterization | 1.2% | 3.59 | 0.25 | 4K aliasing -0.95 (7.5 -> 1.5) |
| FFT | 1.0% | 2.81 | 0.85 | mispredicts -0.89 (0.90 -> 0.82) |
| Zlib compression | 0.8% | 1.30 | 13.5 | - |
| Zlib decompression | 0.8% | 2.01 | 8.2 | - |
| RSA decryption | 0.7% | 2.02 | 0.10 | - |
| AES decryption | 0.5% | 3.80 | 0.002 | - |
| Ray tracing | 0.5% | 2.16 | 2.1 | - |
| AES encryption | 0.3% | 3.85 | 0.002 | - |
| NBody | 0.3% | 2.72 | 0.002 | - |

A correlation means little when the spread is under about 1%: the counters then follow noise.

## Mechanisms

Three ways the address layout changes the speed of the same instructions:

1. **Branch prediction.** The predictor is indexed by addresses, so how well it learns a data-dependent pattern
   depends on where the code and data are. The DSB (µop cache) counters move with it: every mispredict refills the
   front end down the wrong path. Base64 decode (fixed), regex, XML, compilation.
2. **4K aliasing.** A load whose address has the same low 12 bits as an earlier store's is first treated as
   depending on it. Whether two buffers alias depends on where they are allocated. RSA encryption, SVG, Base64 encode
   (fixed).
3. **Store-forwarding stalls.** A load that cannot take its data from the store buffer waits for the stores. How long
   depends on timing and alignment. Matrix inverse.

JSON's memory-ordering machine clears and store buffer stalls do not fit these clearly; not investigated further.

## Per benchmark

- **Base64 decode and encode:** fixed by the production-style rewrite. On this machine the final builds spread 0.6%
  and 0.3%, and no counter clearly follows the score.
- **Matrix inverse 4x4: our code, measuring something real code avoids.** `Matrix<T,4,4>::CalculateInverse`
  (`include/Elpida/Math/Matrix.hpp`) expands cofactors: it builds each 3x3 submatrix in a temporary on the stack with
  single-float stores (`movss`) and reads it back with 8- and 16-byte loads (`movlps`, `movaps`). A wide load that
  covers several narrow stores cannot be forwarded and waits for them: 43 times per 1000 instructions, about every 23
  instructions, at an IPC of 1.16. The stall length follows the stack alignment, which ASLR changes per run.
  Libraries (glm, Eigen) compute a 4x4 inverse with a closed formula (2x2 sub-determinants) in registers.
- **XML parsing: our parser, but realistic.** 73% of the mispredicts are in `ParseElement`, at the exits of the
  loops that scan until `<` (text) and until `/`, `>` or a space (names, attributes): the exit is the length of each
  token. Real parsers (pugixml, RapidXML) scan the same way.
- **Regex:** all mispredicts are in Boost's `perl_matcher`, the engine's own work.
- **C++ compilation:** LLVM, branchy and with a large code footprint (DSB misses). 7.4% of the time (7950X3D
  profile) was in musl-lite's `strlen`, then a byte loop, where real C libraries read a word or vector at a time
  (now upstream's word-at-a-time version, see Decisions).
- **JSON (nlohmann), RSA (OpenSSL):** library code doing its work, small spreads.
- Under 1%: zlib, RSA decryption, AES, ray tracing, NBody.

Two observations from the profile on the 7950X3D (all 18 benchmarks, `perf record`):

- `std::string::push_back` is never inlined (libc++ compiles `basic_string<char>` into its library): 68% of Base64
  encode, 8% of JSON. Fixed for Base64 by the rewrite.
- musl-lite's `strlen` and `memchr` were byte loops (since its first commit; upstream musl reads a word at a time).
  They were the same code everywhere, but slower than any real C library. Restored, see Decisions.

## Decisions (2026-11-16)

1. **Matrix inverse 4x4:** kept as it is.
2. **musl-lite string functions:** upstream musl's word-at-a-time (`__GNUC__`) code, removed when musl-lite was
   imported, is restored in `memchr`, `strlen`, `memccpy`, `memcpy`, `memmove`, `stpcpy`, `stpncpy` and
   `strchrnul` (pure C, the same code everywhere). `memset` keeps upstream's plain C loop: clang vectorizes it (SSE2
   stores), while upstream's `__GNUC__` version uses 8-byte scalar stores and cost Base64 encode 3.4%, Base64 decode
   2.2% and matrix multiplication 1.0% (10900K, 11 rounds; with the old `memset` all three were at 1.001).
   Differential test old vs new: 4.59M checks on x86_64, i386, aarch64 and armv7 (qemu), no difference.
   `disasm-parity.py`: only these functions change, Linux vs Windows verdicts unchanged.
   Full A/B, 10900K, 9 rounds, new/old with the `__GNUC__` `memset` (Linux / Windows under Wine): XML 1.028 / 1.015,
   zlib compression 1.024 / 1.016, regex 1.022 / 0.999, compilation 1.008 / 1.017, others within ±1% except the
   `memset` losses above. Windows/Linux ratios unchanged (all within 2%). The zlib numbers move ±2% with code placement
   alone (see [parity-checks.md](parity-checks.md)).
3. **XML, regex, compilation, JSON, RSA, SVG:** left as they are.
4. **JSON's memory-ordering clears:** not investigated further for now.

## XML parsing: misprediction episodes (2026-12-03)

The reference run of 2026-12-03 ([reference-runs/2026-12-03/](reference-runs/2026-12-03/README.md)) spread 16% for
XML single-thread: one or two of 10 runs lost 10-16%. Investigated on the i9-10900K; method, setups and scripts are at
the end of this section.

**What a dip is.** Counted every 250 ms, a dip is one or more episodes of 0.25 to 1 s in which conditional branch
mispredicts per 1000 instructions rise about 2.5x (1.5 -> 3.9) and IPC falls to about 0.85x, then return to normal, at a
random point of the run. Roughly one run in five has an episode; how many, and how deep, varies a lot between batches of
the same setup (13 to 52 episode intervals out of 400 in batches of 20 runs).

| Per 1000 instructions | Normal | Episode |
|---|---|---|
| Conditional mispredicts | 1.515 | 3.862 |
| Other mispredicts (indirect, returns) | 0.006 | 0.012 |
| `baclears.any` | 0.010 | 0.018 |
| `int_misc.clear_resteer_cycles` | 6.6 | 16.8 |
| IPC | 2.65 | 2.24 |
| Share of µops from the DSB | 0.71 | 0.73 |

All the extra mispredicts are conditional: the direction predictor loses accuracy; the BTB and the µop cache do not
change. Sampled (`br_misp_retired.all_branches:pp` with timestamps), the extra mispredicts are spread over the parser,
not in one place (mispredicts per 250 ms bin, normal -> episode): `ParseElement`'s token loop exits 175 -> 271,
`memcpy` 39 -> 109, destroying the previous document's elements (`vector<XmlElement>::__destroy_`) 14 -> 27, moving
elements when a children vector grows (`__swap_out_circular_buffer`) 7 -> 31, the attribute hash table 2 -> 10,
`memcmp` 1.6 -> 22. Most of these are branches that are almost always predicted in normal intervals. Only 3 of the 15
sampled runs had episodes (6 bins), so these numbers are rough.

**The work is the same.** A test build (not in the repository) counted, per parse, the `memcpy` and `memcmp` calls,
their sizes, how many buffers were not 16-byte aligned, a signature of the low six address bits, and the bytes
`memcmp` compared. In the slow 100 ms blocks (up to 2x slower per parse) every one of these was identical to the fast
blocks of the same run. The layout signature is fixed when the process starts (four values, from ASLR) and does not
predict which runs get episodes (60 runs: 2-4 runs with episodes for each value).

**Ruled out** (episodes still there with each, or nothing seen):

- pinning (pinned and unpinned runs alike), other tasks on the core (context switches normal in episodes);
- address randomization (`setarch -R`);
- mimalloc's random start of aligned allocations, fixed in a test build (with ASLR off);
- mimalloc purging, off in a test build (no page faults in the timed part either way);
- the input (a fixed embedded document);
- the code since 2026-11-20 (the 2026-11-20 build has them too);
- turbo (on and off), the frequency (cycles per interval steady);
- SMIs: MSR 0x34 of CPU 2 counted 0 in 20 runs with 7 dips;
- the sibling logical CPU: idle during an episode (per-CPU counters on CPU 12); with CPU 12 offline a batch still had
  episodes (5 of 20 runs). That batch had fewer than one with CPU 12 online, but batches of the same setup differ as
  much, so this does not show the sibling matters;
- the login screen: with `gdm` disabled, 13 of 60 runs had episodes against 12 of 60 with it running.

DRM connector polling on the headless machine logged `hogged CPU for >10000us` warnings during the first reference
run; with polling off the second run spread as much, so it was not the cause either.

**Other CPUs.** On the i3-330M (20 runs, `ondemand` governor) XML spread 2.9% without dips like these (worst 0.975);
it does spread 4.6-4.9% in shorter runs ([web-benchmark-inputs.md](web-benchmark-inputs.md)). The i7-1065G7 (Ice
Lake) was not measured.

**Conclusion.** The episodes are something in the 10900K's core degrading the direction predictor's trained state for
this code, not the data, the layout, the allocator or the machine's setup. What does it was not found: telling kernel
code on interrupts, the sibling and the predictor's own behaviour apart would need interrupt tracing on CPU 2 (tracefs
needs root). The dips only go down and the base scores are medians, so they are not affected.

The matrix inverse levels of the same reference run are the store-forwarding stalls described above: with ASLR off,
12 runs spread 0.03%.

### Method

XML single-thread (`web-benchmarks --index=0 --microtask-duration=5`), as in a full run. Results are the benchmark's
own (characters per second). Scripts: [scripts/parity/xml-episodes/](../../scripts/parity/xml-episodes/).

- **Episode:** a 250 ms interval whose mispredicts per 1000 instructions exceed 1.4x the median of all intervals of the
  batch; normal intervals are those below 1.1x. Intervals with fewer than 10^8 instructions (start and end of a run) are
  left out (`episodes.py`). For sampled mispredicts, a 250 ms bin with more than 1.4x the run's median number of
  samples (`sites.py`).
- **Slow block:** in the instrumented build, a 100 ms block whose TSC ticks per parse are more than 8% above its run's
  median; normal blocks are below 1.02x; the first block (warm-up) is left out (`blocks-compare.py`).
- **Builds:** "CI" is the CI package of 49db6cb0 (build 1248); "local" is a local release build of the same commit with
  the same toolchain and flags (`out/claude/build.sh`); the test builds are that build with one of the patches in
  `scripts/parity/xml-episodes/patches/` applied. The 2026-11-20 build is the package of the 2026-11-20 full runs.
- **Machine:** the i9-10900K of the reference run, `performance` governor, `perf_event_paranoid` -1, single-thread
  runs pinned to CPU 2 with `taskset` (or `--affinity=2 --pin-threads`) unless "unpinned". In some batches the counters
  were multiplexed (66-83% of the time counted; the NMI watchdog takes one counter); ratios between events are not
  affected. perf on this machine writes decimal commas unless run with `LC_ALL=C`.

| Experiment | Build | Runs | Turbo | Login screen | Other |
|---|---|---|---|---|---|
| Placement: unpinned / pinned / 2026-11-20 build | CI, 2026-11-20 | 15 each, interleaved | off | stopped | results only; also matrix inverse |
| ASLR on / off | CI | 12 each, interleaved | off | stopped | `setarch -R`; also matrix inverse |
| Whole-run counters | CI | 20 | off | stopped | `perf stat`: cycles, instructions, L1/L2/LLC/dTLB misses, branch misses, page faults, context switches, migrations |
| mimalloc hint fixed / normal | test / local | 20 each, interleaved | off | stopped | `setarch -R`, branch misses |
| Intervals, mispredict rate | local, hint patch | 20 | off | stopped | `setarch -R` |
| Sibling activity | hint patch | 12 | off | stopped | `setarch -R`, `PERCPU=2,12`, generic `branch-misses` (`episodes.py --mispredicts branch-misses`) |
| Purging off / normal | test / local | 20 each, interleaved | off | stopped | branch misses, page faults |
| SMIs | local | 20 | off | stopped | `smi.sh` (root) |
| Turbo on | local | 20 | on | stopped | |
| µop cache counters | local | 20 | on | running | `idq.dsb_uops`, `idq.mite_uops`, `dsb2mite_switches.penalty_cycles` |
| Mispredict sites | local | 15 | on | running | `mispredict-sites.sh` |
| Sibling CPU 12 offline | local | 20 | on | running | |
| Conditional / BTB split | local | 20 | on | running | the default events of `intervals.sh` |
| Instrumented | instrument patch | 20, then 60 | on | running | `instrumented.sh` |
| Login screen disabled | instrument patch | 60 | on | disabled | machine boots to `multi-user.target` |

"Login screen" is `gdm`: stopped with `systemctl stop gdm`, running after a reboot, disabled with
`systemctl set-default multi-user.target`. The i3-330M runs: local build, 20 runs, pinned to CPU 2, `ondemand` governor,
results only (perf locked there).

## Micro task duration: 5 s vs 15 s (2026-12-04)

Every full-run benchmark, single-thread, at `--microtask-duration=5` (a full run's value) and `15`. 10 rounds; each
round runs every benchmark once per duration, so both durations see the same machine state. Data:
[spread-sweep-results/duration-2026-12-04/](spread-sweep-results/duration-2026-12-04/). Scripts:
[scripts/parity/duration/](../../scripts/parity/duration/).

| Benchmark | 5 s spread | 5 s stdev | 5 s worst | 15 s spread | 15 s stdev | 15 s worst | Median 15 s / 5 s |
|---|---|---|---|---|---|---|---|
| AES decryption | 1.44% | 0.54% | 0.987 | 0.64% | 0.26% | 0.999 | 0.996 |
| AES encryption | 1.44% | 0.44% | 0.986 | 0.89% | 0.25% | 0.997 | 0.995 |
| Base64 decode | 1.54% | 0.58% | 0.987 | 0.90% | 0.25% | 0.993 | 0.997 |
| Base64 encode | 1.48% | 0.63% | 0.987 | 0.76% | 0.27% | 0.997 | 0.999 |
| C++ compilation | 1.88% | 0.63% | 0.985 | 0.84% | 0.28% | 0.997 | 0.997 |
| FFT | 1.53% | 0.57% | 0.988 | 0.89% | 0.30% | 0.996 | 0.997 |
| JSON parsing | 2.80% | 0.99% | 0.977 | 1.93% | 0.55% | 0.985 | 1.000 |
| Matrix inverse 4x4 | 30.83% | 9.77% | 0.703 | 3.21% | 1.08% | 0.984 | 0.995 |
| Matrix mult 32x32 | 3.72% | 1.24% | 0.970 | 1.48% | 0.41% | 0.990 | 1.002 |
| NBody | 1.41% | 0.44% | 0.986 | 0.67% | 0.25% | 0.998 | 0.995 |
| RSA decryption | 1.52% | 0.58% | 0.987 | 0.66% | 0.26% | 0.999 | 0.997 |
| RSA encryption | 1.47% | 0.54% | 0.988 | 0.67% | 0.25% | 0.998 | 0.998 |
| Ray tracing | 1.88% | 0.69% | 0.983 | 0.87% | 0.28% | 0.997 | 0.997 |
| Regex | 1.96% | 0.73% | 0.989 | 0.94% | 0.34% | 0.995 | 1.004 |
| SVG rasterization | 1.93% | 0.76% | 0.981 | 3.09% | 0.89% | 0.974 | 0.996 |
| **XML parsing** | 6.18% | 1.86% | 0.962 | **12.23%** | **4.33%** | **0.886** | 1.022 |
| Zlib compression | 1.57% | 0.61% | 0.987 | 1.05% | 0.33% | 0.993 | 0.999 |
| Zlib decompression | 1.74% | 0.54% | 0.989 | 1.19% | 0.33% | 0.994 | 1.000 |

Spread is (max - min) / median, stdev is relative to the mean, worst is the lowest run / median.

- **At 5 s every benchmark spreads about 1.4-2%**, more than in the 2026-11-16 sweep (0.3-0.8% for AES, NBody, ray
  tracing): 1-3 of 10 runs per benchmark land 1.1-1.7% low, in no particular round. At 15 s these mostly go away
  (0.6-1.2%). Turbo was on here and off in the sweep; whether the low 5 s runs are turbo was not checked.
- **At 15 s the medians are 0.3-0.5% lower** for most benchmarks: consistent with the turbo clock dropping a little
  over a longer run, not checked either.
- **Matrix inverse:** one 5 s run scored 0.70 of the median (72 M vs 100-104 M), a level not seen in the other 19
  runs. The other runs stay within the known 3-level spread (store-forwarding stalls, stack alignment).
- **XML is the only benchmark that gets worse with a longer run** (6.2% -> 12.2%): its misprediction episodes (see
  above) can last seconds, so a 15 s run has more chances to catch one. The SVG 15 s spread comes from one run at 0.974.
- **15 s does not help the score:** the medians move by under 0.5% except XML (+2.2%, 10 rounds; +0.7% over 20).

Method: CI package of 49db6cb0 (build 1248), i9-10900K, `performance` governor, turbo on, login screen disabled
(boots to `multi-user.target`), pinned to CPU 2 with `taskset`, results only (no perf). The XML rows are the first 10
rounds of a separate run of XML alone with the same setup and interleaving (20 rounds; over all 20: 6.1% / 12.3%
spread).

## Reproducing

```
bash scripts/parity/spread-sweep/sweep.sh BENCHMARKS_DIR OUT_DIR [N] ["Name|binary|args"...]
python3 scripts/parity/spread-sweep/summary.py OUT_DIR
bash scripts/parity/base64-spread/mispredicts.sh ./web-benchmarks --index=0 --config=2048   # where they are

# XML misprediction episodes (scripts/parity/xml-episodes)
bash scripts/parity/xml-episodes/intervals.sh 20 out ./web-benchmarks --index=0 --microtask-duration=5
python3 scripts/parity/xml-episodes/episodes.py out
bash scripts/parity/xml-episodes/mispredict-sites.sh 15 sites ./web-benchmarks --index=0 --microtask-duration=5
python3 scripts/parity/xml-episodes/sites.py sites
git apply scripts/parity/xml-episodes/patches/xml-instrument.patch   # then build web-benchmarks, as web-align
bash scripts/parity/xml-episodes/instrumented.sh 60 blocks ./web-align --index=0 --microtask-duration=5
python3 scripts/parity/xml-episodes/blocks-compare.py blocks
sudo bash scripts/parity/xml-episodes/smi.sh 20 smi ./web-benchmarks --index=0 --microtask-duration=5

# Micro task duration (scripts/parity/duration)
bash scripts/parity/duration/run.sh BENCHMARKS_DIR results.csv 10 "5 15"
python3 scripts/parity/duration/summary.py results.csv
```

On a CPU that is not Skylake-family, set `EVENTS` (e.g. `cycles,instructions,branch-misses`); `summary.py` uses
whatever events the CSVs have.
