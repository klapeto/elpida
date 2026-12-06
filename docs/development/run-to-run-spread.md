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
  **Changed 2026-12-05** to the closed formula, see [Matrix inverse: store forwarding](#matrix-inverse-store-forwarding-2026-12-05).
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

1. **Matrix inverse 4x4:** kept as it is. *Reversed 2026-12-05: closed-form inverse, see
   [Matrix inverse: store forwarding](#matrix-inverse-store-forwarding-2026-12-05).*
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

**Summary (closed 2026-12-06).** On the i9-10900K, XML single-thread runs sometimes lose up to 10-16%: for 0.25-1 s
at a time the branch predictor mispredicts the parser's conditional branches about 2.5 times as often, then recovers.
About one run in five has such an episode. The cause is inside the core's direction predictor: the work, the data, the
memory layout, the allocator, the kernel and interrupts, the sibling logical CPU, turbo, SMIs and the machine setup are
all ruled out, and no software event starts an episode. It is specific to this CPU and this benchmark: JSON parsing on
the same machine has none, the i3-330M (Westmere) and the i7-1065G7 (Ice Lake, eight times fewer mispredicts on this
parser) have none, and every XML input size from 4.5 to 54 KB has them. The dips only go down, and the base scores are
medians of 20 runs, so the base scores are not affected; single XML results on Skylake-family CPUs such as the 10900K
vary more than other benchmarks. Nothing in the benchmark was changed. Details follow.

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
- kernel work and interrupts on the CPU (2026-12-05): counted on CPU 2 system-wide, split by mode, in 20 runs (6 with
  episodes, 33 episode intervals, spread 9.3%). Per 10^9 cycles, interrupts received (`hw_interrupts.received`, about
  550, 2200 per second), kernel instructions (about 2 million, 0.07% of all) and kernel mispredicts are the same in
  normal intervals, in the interval before an episode starts, in its first interval and in all episode intervals; the
  largest kernel bursts (21 million instructions) occur in normal intervals too. The extra mispredicts are all in user
  mode (1.66 -> 3.28 per 1000 instructions, `:u`). Nothing the kernel does on the CPU starts or sustains an episode
  ([spread-sweep-results/xml-kernel-2026-12-05/](spread-sweep-results/xml-kernel-2026-12-05/),
  `episode-starts.py`).

**JSON parsing has none** (2026-12-05, same counters and setup, 20 runs, `json/` in the same directory): 0 episode
intervals out of 400; the worst interval has 1.18x the median mispredict rate (XML: 3.8x, and 42 intervals above
1.1x against 4). JSON mispredicts 0.33 conditional branches per 1000 instructions, XML 1.67, five times more. The
episodes are specific to XML's branches: many data-dependent ones that the predictor normally gets right only with a
large trained state. Result spread of the JSON batch: 2.3% (worst run 0.982).

**Input size** (2026-12-05): the same parser on five reported House bills from govinfo (`BILLS-119hr<n>rh`), each
built into `web-benchmarks` in place of the input (local builds, same code; the 8 KB build is the unchanged tree), 20
interleaved rounds in rotating order, the counters above ([spread-sweep-results/xml-size-2026-12-05/](spread-sweep-results/xml-size-2026-12-05/),
`scripts/parity/xml-episodes/sizes.sh`):

| Input | Result | Spread | Worst run | Mispredicts / 1000 (median) | Worst interval | Episode intervals (> 1.4x) | IPC |
|---|---|---|---|---|---|---|---|
| H.R. 2212, 4.5 KB | 262.8 M | 3.1% | 0.984 | 0.66 | 3.83x | 6 (3 runs) | 2.87 |
| H.R. 2225, 8 KB (the input) | 218.2 M | 8.3% | 0.927 | 1.54 | 4.09x | 36 (8 runs) | 2.64 |
| H.R. 2269, 19 KB | 199.7 M | 5.5% | 0.954 | 3.85 | 1.63x | 10 (3 runs) | 2.23 |
| H.R. 2299, 29 KB | 201.4 M | 7.0% | 0.938 | 4.33 | 1.46x | 15 (4 runs) | 2.17 |
| H.R. 2482, 54 KB | 182.9 M | 5.5% | 0.959 | 4.18 | 1.63x | 22 (9 runs) | 2.15 |

Every size has episodes. The predictor learns the repeated document: the normal mispredict rate grows with the size
until about 19 KB and then stays at about 4 per 1000. In an episode the rate rises to about 6 per 1000 at 8 KB and
above (2.5 at 4.5 KB), so the larger inputs lose less, relative to their normal rate, but still lose 4-6% in their worst
runs. Only the 4.5 KB input spreads clearly less (3.1%), the one the predictor learns best (0.66, towards the old
generated input's 0.27, which the real inputs replaced to make the parser less predictable). The 19 KB and larger
inputs also exceed the cache budget of [web-benchmark-inputs.md](web-benchmark-inputs.md) (the parsed tree is 6-8x the
input). No size removes the episodes. Batches of the same setup vary a lot (the 8 KB input had 33 and
36 episode intervals in two batches, 13-52 before), so differences between the larger sizes are within that noise.
H.R. 2482 contains `<pagebreak/>`, which the parser rejects (`ParseName` in `src/Elpida/Xml/XmlParser.cpp` reads the
name up to a space or `>`, so the name becomes `pagebreak/`); for this test it was rewritten as
`<pagebreak></pagebreak>`.

DRM connector polling on the headless machine logged `hogged CPU for >10000us` warnings during the first reference
run; with polling off the second run spread as much, so it was not the cause either.

**Other CPUs.** On the i3-330M (20 runs, `ondemand` governor) XML spread 2.9% without dips like these (worst 0.975);
it does spread 4.6-4.9% in shorter runs ([web-benchmark-inputs.md](web-benchmark-inputs.md)).

The i7-1065G7 (Ice Lake, Surface Book 3 on AC, Ubuntu 24.04, turbo on, `powersave` governor; 2026-12-05) has **no
episodes**: 20 runs with the counters above on CPU 2 (`br_misp_retired.cond`; Ice Lake has no `hw_interrupts.received`),
the same local build as the 8 KB size test. 0 episode intervals of 400; the worst interval has 1.37x the median
mispredict rate. Its predictor mispredicts 0.19 conditional branches per 1000 instructions on this parser, eight times
fewer than the 10900K's 1.5, at IPC 3.55 (10900K 2.64). Result spread 5.7% from one run (0.949): three intervals at IPC
2.0-2.6 with the mispredict rate barely changed (0.21-0.23) and one at 3.2 GHz, so not an episode; the other 19 runs
are within 1.3% (at 3.4-3.9 GHz, up to 71 °C; `clock.log`). An earlier results-only start of 4 runs (stopped when perf
was unlocked) is kept as `results-aborted.csv`
([spread-sweep-results/xml-1065g7-2026-12-05/](spread-sweep-results/xml-1065g7-2026-12-05/),
`scripts/parity/xml-episodes/counters-1065g7.sh`).

**Conclusion.** The episodes are something in the 10900K's core degrading the direction predictor's trained state for
this code, not the data, the layout, the allocator or the machine's setup. What does it was not found; kernel work and
interrupts on the CPU and the sibling are ruled out, which leaves the predictor's own behaviour. The dips only go down and the base scores are medians, so they are not affected.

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
| Kernel / user split (2026-12-05) | CI 1251 | 20 | off | disabled | `PERCPU=2`, events `cycles,instructions,instructions:k,br_misp_retired.conditional:u,br_misp_retired.conditional:k,hw_interrupts.received`; 83% counted |
| JSON, same counters (2026-12-05) | CI 1251 | 20 | off | disabled | as the row above, `--index=1` (JSON parsing) |
| Input size (2026-12-05) | local, 5 inputs | 20 each, interleaved | off | disabled | `sizes.sh`, the counters above |
| i7-1065G7 (2026-12-05) | local (8 KB build) | 20 | on (laptop) | n/a | `PERCPU=2`, `br_misp_retired.cond:u/:k`, no interrupt event |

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

## Matrix inverse: store forwarding (2026-12-05)

The benchmark mostly measured store-forwarding stalls (see [Per benchmark](#per-benchmark)), and their length depends
on the stack alignment, so the single-thread result landed on several levels per run (4.2-4.5% spread; once 0.70 of
the median in the 15 s test above). Two other ways to compute the same inverse were tested; the second was added to
`Elpida::Math::Matrix` (`include/Elpida/Math/Matrix.hpp`) and the benchmark uses it:

- **`CalculateInverseDirect()`** (test only; in commit 6265cb40, removed afterwards): the same cofactor expansion, the same operations in the same order, but each
  determinant reads the matrix's own values: the rows and columns a minor keeps are template arguments (bit masks), so
  no submatrix is copied. Results are **bit-identical** to `CalculateInverse()` (1,000,000 matrices: the benchmark's and
  999,999 random ones).
- **`CalculateInverseClosedForm()`** (4x4 only): 12 2x2 sub-determinants combined into the determinant and the
  adjugate: equations (29)-(31) of D. Eberly,
  [The Laplace Expansion Theorem: Computing the Determinants and Inverses of Matrices](https://www.geometrictools.com/Documentation/LaplaceExpansionTheorem.pdf)
  (Geometric Tools, section 4), the usual way to invert a 4x4 matrix in graphics code. Different rounding: on the benchmark's matrix 13 of 16 elements are
  identical to `CalculateInverse()` and 3 differ by up to 2 ulp; on random matrices 29% identical, 67% within 16 ulp,
  0.07% more than 1024 ulp (ill-conditioned matrices). It is as accurate: largest residual |M x inverse - I| 0.0359
  against 0.035.
- `CalculateInverse()` is unchanged.

**Hoisting.** Without the stack copies the whole inverse is visible to the compiler, the input never changes, and it
computed the inverse once, outside the timed loop: the first measurement gave 59 billion numbers/s
(`variants-st-hoisted.csv`). The old code was only safe because of its copies. The task now calls
`DoNotOptimize(_input)` (`Elpida/Core/Optimization.hpp`) every iteration, so the input is treated as changed and the
inverse is computed each time; the old code with it scores 72 M against 74.7 M for the CI 1250 package without it, within the old code's
4% spread of layout levels (a different build).

**Generated code** (x86_64 Linux, the task's `DoRunImpl`): the old code mixes single-float and 8-byte stores with
wider loads on the stack (22 `movss`, 12 `movsd`, 4 `movups`, 27 `movaps`); the direct and closed forms only spill and
reload whole registers (`movaps`), which can always be forwarded. Instructions in the timed loop: old 396, direct 344,
closed form 262.

| i9-10900K, turbo off, 5 s, ASLR on | Median (numbers/s) | vs old | Spread | Stdev | Runs |
|---|---|---|---|---|---|
| Single-thread: old (`CalculateInverse`) | 72.0 M | 1.00 | 4.45% | 1.66% | 0.976, 0.991, 0.995, 1.005-1.009, 1.020 |
| Single-thread: direct | 578 M | 8.02 | 1.55% | 0.55% | 14 of 20 at 1.000, others 0.985-0.997 |
| Single-thread: closed form | 641 M | 8.90 | 1.49% | 0.65% | 15 of 20 at 1.000, five at 0.985 |
| Single-thread: CI 1250 (release) | 74.7 M | 1.00 | 4.18% | 1.47% | 0.969-0.970, 0.983-0.986, 0.996, 1.000, 1.011 |
| Single-thread: final (closed form) | 641 M | 8.58 | 1.52% | 0.53% | 17 of 20 at 1.000, three at 0.985-0.986 |
| Multi-thread: CI 1250 | 1.28 G | 1.00 | 0.30% | 0.08% | |
| Multi-thread: final | 6.40 G | 5.00 | 0.18% | 0.06% | |

- **The old benchmark spent about 7/8 of its time in stalls**: the same arithmetic without the copies (direct) runs 8x
  faster. The closed form executes 25% fewer instructions than the direct form but is only 11% faster (the division
  and the dependency chains remain).
- **Single-thread spread 4.2% -> 1.5%**, most runs on one value. A rarer level about 1.5% lower remains in both new
  forms: display polling in the kernel, see [Matrix inverse: the low runs](#matrix-inverse-the-low-runs-2026-12-06).
- **Multi-thread gains less (5x) than single-thread (8.6x):** the old code scaled 17x on 10 cores / 20 threads,
  because while one thread waited on a store its sibling used the core; the new code is limited by the execution units
  and scales 10x, about one per core. Multi-thread now measures the cores rather than how well hyper-threading hides
  stalls.
- **Raspberry Pi 4 (Cortex-A72, aarch64), same builds for aarch64, single-thread:** the closed form is **3.58x**
  faster (16 rounds, order alternating, heatsink fitted, 54-68 °C, no throttling; `pi4-st-heatsink.csv`). Spread 0.03%
  (all 16 runs identical) against 5.58% for the old code, whose runs sit on three levels (0.958, 1.000, 1.014). A first
  measurement without the heatsink gave 3.3x (10 rounds, throttling at 85 °C, `get_throttled` 0xe0008, spreads
  43-55%; `pi4-aarch64.csv`). The gain is much smaller than on the 10900K, so the old benchmark penalised this x86
  core's store forwarding far more than the Pi's: it was not measuring the same thing on both.
- **Raspberry Pi 4, multi-thread:** the closed form is **3.57x** faster (per-round median; 16 rounds, order
  alternating; `pi4-mt-heatsink2.csv`), with a second heatsink fitted: 1.8 GHz throughout, at most 61.8 °C, no throttle
  flag (`pi4-mt-heatsink2-throttle.log`). Spreads 4.18% old, 10.22% closed form (one run at 0.902, the rest within
  0.96-1.004; the Pi also runs Pi-hole and a GitLab runner). Multi-thread over single-thread is 3.89x for both: with no
  hyper-threading the old code's stalls were not hidden, unlike on the 10900K and the i3-330M.
  With one heatsink, five attempts reset the board after 4-60 s of all-core load at 74-80 °C and 1.8 GHz, without any
  throttle or under-voltage flag in a per-second log (`scripts/parity/matrix-inverse/pi-mt-throttle.sh`;
  `pi4-mt-reset*`); the kernel logged nothing. `stress-ng --cpu 4` reset it once and once ran its 2 minutes, reaching
  the soft temperature limit after 24 s and 85.2 °C (`pi4-stress-ng.log`). Single-thread runs never reset. With the second
  heatsink the run completed: a board problem under heat and full load, not the benchmark.
- **Intel i3-330M (Westmere, 2 cores / 4 threads, 2.13 GHz, no turbo), same x86_64 builds as the 10900K:** the closed
  form is **6.01x** faster single-thread and **3.88x** multi-thread (16 rounds each, order alternating; `ondemand`
  governor, the busy core at 2.13 GHz throughout; `i3-330m-*`, script `scripts/parity/matrix-inverse/alternating.sh`).
  Spreads: single-thread 5.43% old (two levels, 0.96 and 1.00) against 1.31% closed form; multi-thread 0.41% old,
  1.36% closed form. Multi-thread over single-thread was 3.1x on two cores with the old code (hyper-threading hid the
  stalls) and is 2.0x with the closed form, as on the 10900K. Single-thread gains by CPU: 10900K 8.6x, i3-330M 6.0x,
  Pi 4 3.6x: the old benchmark ranked cores by how they handle store-forwarding stalls.
- **Linux / Windows parity** (`disasm-parity.py`, x86_64): timed loop 257 instructions on Linux, 260 on Windows, the
  same stack accesses (16-byte spills), no calls; the Windows ABI's `xmm6`-`xmm15` saves are outside the loop. 0
  violations on Linux, Windows and aarch64. (`disasm-parity.py` did not find any task before this: its default roots
  still expected `DoRunImpl()` without the `CancellationToken`; fixed.)

The matrix inverse results change about 8.6x (single-thread) and 5x (multi-thread): the base scores have to be measured
again ([reference-run.md](reference-run.md)).

Method: local release builds (`out/claude/build.sh`, the CI toolchain and flags) of the same tree, differing only in
the inverse the task calls; the CI 1250 package for the release comparison. Single-thread pinned to CPU 2 with
`taskset`; multi-thread as a full run (no affinity, `--concurrency-mode=2`). Rounds interleaved. Machine: the reference
setup (turbo off, `performance` governor, display manager disabled). A first multi-thread batch with
`--affinity=0..19` and no concurrency mode ran single-threaded and was discarded. Data:
[spread-sweep-results/matrix-inverse-2026-12-05/](spread-sweep-results/matrix-inverse-2026-12-05/). Scripts:
[scripts/parity/matrix-inverse/](../../scripts/parity/matrix-inverse/).

## Timed loops: hoisting check (2026-12-05)

The matrix inverse work above found that the compiler had moved the inverse out of the timed loop (its input never
changes and the code was inlined). Every other full-run task was checked for the same thing with
[scripts/parity/timed-loops.py](../../scripts/parity/timed-loops.py), which lists the loops of each `Task::DoRunImpl`
and what they call: a call inside the loop runs every iteration.

- **All targets, all benchmarks: nothing is hoisted.** The math tasks on all eight CI targets of build 1251, and every
  full-run task of a local x86_64 Linux release build. Compilation, compression, encryption, regex, JSON, XML, SVG,
  Base64 and ray tracing call into other files or libraries (no link-time optimisation), so the compiler cannot move
  that work. FFT and NBody call `CalculateFFTInPlace` / `Advance` and change their own data every iteration.
- **Matrix multiplication 32x32** has the shape of the old inverse: two fixed inputs and a header template. On seven
  targets `operator*` is called out of line; on riscv64 it is inlined, but the whole loop nest stays inside the timed
  loop (compilers hoist straight-line invariant code, not loop nests). Safe today only because of those heuristics.

**Change:** `DoNotOptimize(_a); DoNotOptimize(_b);` before the product in `MatrixMultiplication32Task`, as matrix
inverse has. Effect on the generated code:

| Target | Change |
|---|---|
| x86_64-linux-gnu (the reference machine's build) | none: the binary is byte-identical, so the base scores stand |
| x86_64-w64-mingw32 | timed loop identical (the binary differs elsewhere) |
| aarch64-linux-gnu | 2 more address computations per iteration, `operator*` still called |
| riscv64-linux-gnu | register allocation and loop setup; the inlined loop nest has the same loads and arithmetic |

Measured on the Raspberry Pi 4 (aarch64, single-thread, CPU 2, interleaved rounds, with / without per round):

| Batch | Order | Result |
|---|---|---|
| 10 rounds, Pi throttling (85 °C, `throttled=0xe0008`) | without first in every round | 0.97, biased: the second variant always ran hotter |
| 16 rounds, Pi throttling | alternating | median 0.9987 (spread of the rounds 0.68-1.06) |
| 16 rounds, heatsink added (77-82 °C, no throttling) | alternating | **median 1.0002**, rounds 0.990-1.018; spreads 1.97% without, 1.17% with |
| 16 rounds, heatsink, repeated (55-74 °C, no throttling) | alternating | **median 0.9996**, rounds 0.994-1.029; spreads 3.05% without, 0.69% with |

No effect. Data: [spread-sweep-results/hoisting-2026-12-05/](spread-sweep-results/hoisting-2026-12-05/)
(`timed-loops.txt` is the script's output for all targets).

## Matrix inverse: the low runs (2026-12-06)

With the closed form, about one single-thread run in five landed 1.4-1.5% low (0.985). The cause is not in the
benchmark: **the i915 driver's display connector polling** ran on the benchmark's CPU and took about 70 ms of its 5 s.

- **The CPU was not slower.** 30 runs (CI 1251, CPU 2, 5 s, turbo off) counted every 250 ms: IPC (2.789) and
  instructions per second are the same in every interval of every run, and split loads and stores (one each per
  inverse), 4K aliasing and blocked store forwarding are the same in the six low runs as in the others. Each low run
  instead has one interval (or two in a row) in which the process executed about 0.75 billion fewer instructions: it
  was not running for about 70 ms (`counters-poll-on/`).
- **Something else ran.** 20 runs under `perf record -C 2 --switch-events`: in the four low runs kernel workers
  (`kworker/2:*`, the system `events` and `mm_percpu_wq` workqueues) held CPU 2 for 70-72 ms, preempting the benchmark
  280-380 times; in the others for 0.5-0.6 ms. The kernel log of that boot reported `output_poll_execute` and
  `i915_hpd_poll_init_work [i915] hogged CPU for >10000us` 1027 times: with no monitor attached the driver polls
  the connectors every few seconds, and the work (tens of ms) runs on a per-CPU worker, so on the benchmark's CPU in
  about one run in five. (Kernel symbols are hidden on the machine, `kptr_restrict` 1; the samples fall in module code.)
- **With polling off** (`echo 0 > /sys/module/drm_kms_helper/parameters/poll`, otherwise the same setup after a
  reboot): 30 runs spread **0.02%** (worst 0.9999), kernel workers held CPU 2 for at most 0.6 ms in any run, and the
  kernel logged no hog warning. With polling on, the 20 runs spread 1.44% (four at 0.986).

This affects every benchmark on the machine, single-thread most (one CPU loses 70 ms), but by 1.5% at most, so it was
hidden by the larger spreads until now (the 2026-12-03 reference run, which turned polling off, looked at XML's spread,
see [XML](#xml-parsing-misprediction-episodes-2026-12-03)). It only lowers runs, and base scores are medians of 20
runs, so the 2026-12-05 base scores, measured with polling on, are not affected beyond their spread.
Data: [spread-sweep-results/matrix-inverse-low-2026-12-06/](spread-sweep-results/matrix-inverse-low-2026-12-06/)
(the switch records as `perf script` text, compressed). Scripts: `scripts/parity/matrix-inverse/switches.sh` and
`switches.py`; the counters with `scripts/parity/xml-episodes/intervals.sh` and
`EVENTS=cycles,instructions,ld_blocks_partial.address_alias,ld_blocks.store_forward,mem_inst_retired.split_loads,mem_inst_retired.split_stores`.

## SVG rasterization: the low runs (2026-12-06)

The full spread test of 2026-12-06 ([reference-runs/2026-12-06-spread/](reference-runs/2026-12-06-spread/)) had two
low SVG single-thread runs (0.985, 0.946) with 18 of 20 within 0.01%. They are not preemption like matrix inverse's:
**where the process's memory lands decides it, through 4K aliasing**, and a run that lands badly is slow for its whole
5 s. All batches: CI 1251, `image-benchmarks --index=2 --config=1 --config=0.06 --config=32 --microtask-duration=5`,
pinned to CPU 2, turbo off, performance governor, display polling off; one ssh session waiting for the end, no other
logins.

| Batch | Runs | Spread | Below 0.99 | What it showed |
|---|---|---|---|---|
| Context switches on CPU 2 | 30 | 2.67% | 2 (0.974, 0.987) | nothing else ran: kernel workers 0.4-0.6 ms in every run, low or not; the only other thread (perf could not name it, 0.8-4 ms) runs in normal runs too |
| Counters every 250 ms | 30 | 2.07% | 1 (0.980) | the low run's IPC is 3.513 instead of 3.587 in **every** interval; mispredicts, L1, L2 and LLC misses the same as in normal runs |
| Memory events, address randomisation on | 30 | 0.37% | 0 | 4K aliasing differs per run (0.03-2.4 per 1000 instructions); the two slowest runs (0.997, 0.999) have the most; store-forwarding blocks, split loads and stores the same in every run |
| The same with randomisation off (`setarch -R`) | 30 | 0.05% | 0 | |
| Interleaved, randomisation on | 100 | 3.43% | 2 (0.968, 0.983) | DSB share (99.4-99.6%) and DSB-to-MITE penalty the same in low and normal runs |
| Interleaved, randomisation off | 100 | **0.03%** | 0 | |
| Page walks, randomisation on | 100 | 3.98% | 6 (0.963-0.983) | load, store and instruction page walks under 0.01% of cycles in every run (correlation with the result at most 0.09): TLB not involved |

- **Randomisation off removes the spread** (3.43% -> 0.03% in the same 100 interleaved rounds), so the low runs are a
  property of the layout, not of time or of the machine.
- **4K aliasing explains nearly all of it.** In the two batches of 100 randomised runs with aliasing counted, 17 runs
  have more than 3 aliasing events per 1000 instructions and 7 of them are below 0.99 (0.963-0.983); of the other 183
  runs one is (0.983, with no aliasing, unexplained). The amount of aliasing does not set the loss: at about 4 per
  1000, runs land at 0.963, 0.967, 0.968, 0.983 but also 0.996; at 25 per 1000, 0.978. Which loads alias with which
  stores matters, not how many. This agrees with the 2026-11-16 sweep (aliasing -0.95, [Results](#results)).
- About one randomised run in 25 is below 0.99, by up to 3.7%. Only downwards, so the base scores (medians of 20) are
  not affected; a single user result can be.

Not changed: the rasterizer's buffers are the place to fix it (an allocation layout that keeps the buffers the hot loop
loads from and stores to apart in their low 12 address bits), not done. Data:
[spread-sweep-results/svg-dips-2026-12-06/](spread-sweep-results/svg-dips-2026-12-06/) (`switches.txt.xz` with
`summary.txt`, `counters/`, `memory-events/`, `memory-events-aslr-off/`, `aslr-on-off-100/`, `tlb-100/`). Scripts:
`scripts/parity/svg-dips.sh` (the two memory-event batches), `svg-dips-aslr.sh` (interleaved), `svg-dips-tlb.sh`,
`svg-dips-summary.py`; the switches and counters with the matrix inverse and XML scripts.

## Reproducing

```
bash scripts/parity/spread-sweep/sweep.sh BENCHMARKS_DIR OUT_DIR [N] ["Name|binary|args"...]
python3 scripts/parity/spread-sweep/summary.py OUT_DIR
bash scripts/parity/base64-spread/mispredicts.sh ./web-benchmarks --index=0 --config=2048   # where they are

# XML misprediction episodes (scripts/parity/xml-episodes)
bash scripts/parity/xml-episodes/intervals.sh 20 out ./web-benchmarks --index=0 --microtask-duration=5
python3 scripts/parity/xml-episodes/episodes.py out
PERCPU=2 EVENTS=cycles,instructions,instructions:k,br_misp_retired.conditional:u,br_misp_retired.conditional:k,hw_interrupts.received \
    bash scripts/parity/xml-episodes/intervals.sh 20 kuser ./web-benchmarks --index=0 --microtask-duration=5
python3 scripts/parity/xml-episodes/episode-starts.py kuser
# the same for JSON parsing: --index=1 instead of --index=0
bash scripts/parity/xml-episodes/sizes.sh out 20 4k 8k 19k 29k 54k   # web-<size> builds in the current directory
bash scripts/parity/xml-episodes/mispredict-sites.sh 15 sites ./web-benchmarks --index=0 --microtask-duration=5
python3 scripts/parity/xml-episodes/sites.py sites
git apply scripts/parity/xml-episodes/patches/xml-instrument.patch   # then build web-benchmarks, as web-align
bash scripts/parity/xml-episodes/instrumented.sh 60 blocks ./web-align --index=0 --microtask-duration=5
python3 scripts/parity/xml-episodes/blocks-compare.py blocks
sudo bash scripts/parity/xml-episodes/smi.sh 20 smi ./web-benchmarks --index=0 --microtask-duration=5

# Matrix inverse (scripts/parity/matrix-inverse); math-* are math-benchmarks builds
bash scripts/parity/matrix-inverse/compare.sh st.csv 20 st old=./math-old final=./math-final
bash scripts/parity/matrix-inverse/compare.sh mt.csv 20 mt old=./math-old final=./math-final
python3 scripts/parity/matrix-inverse/summary.py st.csv mt.csv      # --per-round on a throttling machine
mkdir -p minv/Elpida/Math && git show 6265cb40:include/Elpida/Math/Matrix.hpp > minv/Elpida/Math/Matrix.hpp   # the header with CalculateInverseDirect
clang++ -std=c++17 -O2 -ffp-contract=off -march=x86-64 -Iminv -Iinclude scripts/parity/matrix-inverse/check-inverses.cpp

# Timed loops: does each task's work run inside its timed loop? (llvm-nm/llvm-objdump from PATH, any target)
python3 scripts/parity/timed-loops.py ./math-benchmarks ./web-benchmarks [--task REGEX]

# Matrix inverse low runs: what runs on the benchmark's CPU (perf_event_paranoid -1)
bash scripts/parity/matrix-inverse/switches.sh sw 20 ./math-benchmarks --index=3 --microtask-duration=5
for r in $(seq 20); do echo "RUN $r $(cat sw/res-$r.txt)"; perf script -i sw/sw-$r.data --show-switch-events \
    -F comm,pid,tid,cpu,time,event | grep "SWITCH_CPU_WIDE OUT"; done > switches.txt
python3 scripts/parity/matrix-inverse/switches.py switches.txt

# SVG low runs (image-benchmarks --index=2 --config=1 --config=0.06 --config=32), on the reference machine
B=./image-benchmarks bash scripts/parity/svg-dips-aslr.sh 100   # writes big/on, big/off
python3 scripts/parity/svg-dips-summary.py big
B=./image-benchmarks bash scripts/parity/svg-dips-tlb.sh 100    # tlb/on

# Micro task duration (scripts/parity/duration)
bash scripts/parity/duration/run.sh BENCHMARKS_DIR results.csv 10 "5 15"
python3 scripts/parity/duration/summary.py results.csv
```

On a CPU that is not Skylake-family, set `EVENTS` (e.g. `cycles,instructions,branch-misses`); `summary.py` uses
whatever events the CSVs have.
