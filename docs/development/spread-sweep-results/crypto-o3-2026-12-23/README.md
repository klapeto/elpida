# The OpenSSL benchmarks at -O3: overlap with the set (2026-12-23)

**Why.** OpenSSL was built at `-O0` until the `cmake-modules/autotools.env.cmake` fix of 2026-12-22 (found and
measured in [isa-v3-2026-12-22](../isa-v3-2026-12-22/README.md), sections "The remaining changes, profiled" and
"OpenSSL at -O3"). Every overlap measurement so far used the `-O0` AES-256-GCM, ECDSA P-256 signing and SHA-256. This
checks where the three stand against the other single-thread benchmarks once optimized.

**Builds.** `isa-base` (ba6e877c, OpenSSL `-O0`) and `isa-base-o3` (the same with the fix; OpenSSL `-O3 -DNDEBUG`,
still `no-asm`; the other executables unchanged), both `ci-build.sh x86_64-linux-gnu`, from the isa-v3 record.

**Runs.** [run-crypto.sh](run-crypto.sh): the overlap method's tool (`elpida-affinity-test`, the full run's instances
and arguments, 5 s per benchmark), 5 pinned runs per benchmark and build, the builds alternated per benchmark (the
tool's OS-scheduled runs are not used):

| Core | Setup | Time | Data |
|---|---|---|---|
| 10900K (Comet Lake) | turbo off, `performance` governor, timers stopped (restored after), CPU 2 | 2026-12-23 00:19-00:25 | [10900k](data.tar.xz) |
| 13600K P-core (Raptor Cove) | default settings, CPU 0, desktop in use (load about 1.3-2) | 00:19-00:25 | [13600k/p](data.tar.xz) |
| 13600K E-core (Gracemont) | as above, CPU 12 (load about 2-4) | 00:25-00:31 | [13600k/e](data.tar.xz) |

**Method.** [analyze.py](analyze.py), output in [analyze.txt](analyze.txt): overlap-2026-12-16's deviation and
distance over the comparisons 10900K/P-core and E-core/P-core, on the baseline of candidate-av1-2026-12-22 (21
single-thread benchmarks). A crypto benchmark's `-O3` value on a core is its baseline value times this session's
`-O3`/`-O0` ratio on that core; the raw `-O3` medians are printed as a check and give the same result.

**Controls.** The `-O0` runs reproduce the baseline within 1.4% on every core and benchmark. Spread (max-min over
median) is at most 1.9%, except AES-GCM `-O0` on the E-core 8.8% and SHA-256 `-O3` on the P-core 5.0% (the 13600K
desktop was in use).

| Core | AES-256-GCM -O3/-O0 | ECDSA -O3/-O0 | SHA-256 -O3/-O0 |
|---|---|---|---|
| 10900K | 2.361 | 4.384 | 2.578 |
| P-core | 1.584 | 3.192 | 2.066 |
| E-core | **1.092** | 4.102 | 2.046 |

**Deviation (ratio over the set's geometric mean) and nearest benchmarks**

| Benchmark | -O0: K10/P, E/P | -O0 nearest | -O3: K10/P, E/P | -O3 nearest |
|---|---|---|---|---|
| AES-256-GCM | 0.816, 0.989 | Photo filters 3.5, SHA-256 4.2 | **1.163, 0.686** | Spectrogram 23.4, route finding 24.5 |
| ECDSA P-256 signing | 0.664, 0.771 | Tiled SVG 19.3, AES-GCM 22.8 | 0.873, 0.997 | Tiled RT 3.3, physics 3.5 |
| SHA-256 | 0.845, 1.037 | Photo filters 1.3, AES-GCM 4.2 | 1.008, 1.033 | **SQLite 1.9**, JPEG 2.2 (raw: 0.8, 1.1) |

The set's median nearest-neighbour distance stays 3.4.

**Findings.**
- **The three swap roles.** At `-O0` ECDSA was the set's outlier (19.3 from its nearest) and AES-GCM and SHA-256 sat
  with photo filters. At `-O3`, ECDSA is an ordinary benchmark (3.3, near ray tracing and physics), SHA-256 is the
  closest pair in the set with SQLite (1.9; 0.8 on the raw medians, below the median spacing of 3.4), and AES-GCM is the
  outlier: on the E-core it gains only ×1.09 from `-O3` where the P-core gains ×1.58 and the 10900K ×2.36, which puts it
  at 0.686 of the set's E/P ratio, 23 from anything else.
- **AES-GCM's E-core result: `shrd` is microcoded on Gracemont** (next section).
- **What this means for the set (the owner's decision).** With OpenSSL optimized, SHA-256 is nearly redundant with
  SQLite on these cores, and AES-GCM ranks cores unlike anything else, by table lookups that real TLS does not do (it
  uses AES-NI or ARMv8 AES). The `-O0` picture used for earlier set decisions no longer holds for these three.

## Why AES-GCM gains so little on the E-core

**Runs.** On the 13600K with `perf_event_paranoid` lowered by the owner for this test (desktop in use):
[profile-aes.sh](profile-aes.sh), AES-256-GCM at `-O0` and `-O3` on CPU 0 (P) and CPU 12 (E), 10 s each, flat cycle
profiles and `perf stat --topdown`; [counters-aes-e.sh](counters-aes-e.sh), Gracemont events on CPU 12, 5 s each
(`ld_blocks.store_forward` does not exist on the E-core PMU and is left out); annotations of `gcm_ghash_4bit` at `-O3`.
Everything in [profile-aes/](data.tar.xz).

**Time per byte by function** (share of cycles over throughput; relative):

| Core | `AES_encrypt` -O3 / -O0 | `gcm_ghash_4bit` -O3 / -O0 | Result -O3 / -O0 |
|---|---|---|---|
| P-core | 0.61 | 0.64 | 1.59 |
| E-core | 0.55 | **1.16** | 1.13 |

**Gracemont counters, -O0 against -O3** (same 19.4e9 cycles):

| Event | -O0 | -O3 |
|---|---|---|
| instructions | 68.7e9 | 34.0e9 |
| `uops_retired.ms` (microcode sequencer) | 1.2e6 | **10.9e9** |
| `topdown_fe_bound.all` (slots) | 0.6e9 | 48.1e9 |
| of it `topdown_fe_bound.cisc` (microcode) | 0.004e9 | **46.0e9** |
| `topdown_be_bound.all` | 27.5e9 | 4.1e9 |
| `ld_blocks.data_unknown` | 5.1e9 | 0.0001e9 |

**Cause.** At `-O3` Clang turns GHASH's 128-bit right shift by 4 (`(hi << 60) | (lo >> 4)`) into the funnel-shift
instruction `shrd $4, %rax, %rbx`, 3 of them in the function, 2 in the inner loop; at `-O0` it is separate `shl`,
`shr` and `or`. On the E-core the microcode sequencer delivers 10.9e9 uops and 46e9 of the 117e9 issue slots are lost
to it (`cisc`): `shrd` is microcoded on Gracemont. The annotation agrees: 54% of the function's E-core samples land on
the two instructions right after the `shrd`s (sample skid), against 37% on the P-core, where `shrd` is a single fast
uop. GHASH gets 16% slower on the E-core at `-O3` while `AES_encrypt` gets 45% faster, so the whole benchmark gains
×1.13 there (×1.09 in the overlap runs) against ×1.59 on the P-core. The `-O0` build was instead bound by the store
and reload of every variable (`ld_blocks.data_unknown` 5.1e9, back-end bound).

**What it says.** AES-GCM's outlier position at `-O3` comes from one instruction the compiler picks for
`-mtune=generic`, slow on one microarchitecture. It is a real property of that core running that code, but it sits in
a code path (table AES and 4-bit GHASH) that real TLS does not use. Whether to keep it, and how, is the owner's call.

## ChaCha20-Poly1305 in place of AES-256-GCM (2026-12-24)

**Decision.** The owner chose the realistic option: AES-256-GCM's portable C path is not what TLS runs on any current
x86 or ARM processor, and at `-O3` its result depends on one compiler-chosen instruction. ChaCha20-Poly1305 is what
TLS 1.3 uses on processors without AES instructions, has no lookup tables, and is in OpenSSL's portable C as well.

**Implementation (uncommitted).** `ChaCha20Poly1305RecordsTask` and `ChaCha20Poly1305Benchmark` in
`src/Benchmarks/Encryption`: the AES-GCM benchmark with `EVP_chacha20_poly1305()` (same 1.25 MB of real files after
inflation, 16 KB TLS 1.3 records, nonce from the sequence number, record header as associated data, 16-byte tag),
index 7 of the Encryption group. `apps/Application/FullBenchmarkInstances/ChaCha20Poly1305.*` and the full run's entry
(new UUIDs) replace AES-256-GCM's in `BenchmarkBaseScores.hpp`; AES-256-GCM stays in its group, unscored. Built from
the working tree (with the `autotools.env.cmake` fix) as `out/claude/chacha`, `ci-build.sh x86_64-linux-gnu`.

**Runs.** [run-chacha.sh](run-chacha.sh), the overlap tool, 5 pinned runs: 10900K CPU 2 (turbo off, `performance`,
timers stopped; the box had rebooted just before, `/tmp/isa` recreated; restored after), 2026-12-24 00:27-00:29;
13600K CPU 0 and CPU 12 after its load settled below 2 (00:30-00:33). Data in [chacha/](data.tar.xz), analysis by
[analyze-chacha.py](analyze-chacha.py) in [analyze-chacha.txt](analyze-chacha.txt) (the set at `-O3`, AES-GCM out).

| Core | ChaCha20-Poly1305 | Spread |
|---|---|---|
| 10900K | 409.9 MB/s | 0.03% |
| P-core | 663.3 MB/s | 0.51% |
| E-core | 411.3 MB/s | 0.68% |

Deviation K10/P 1.136, E/P 1.013; nearest JavaScript 3.1, PNG decoding 3.7, route finding 5.0. In the same set ECDSA
is 3.3 from tiled ray tracing and SHA-256 1.9 from SQLite; median nearest-neighbour distance 3.4.

**Finding.** ChaCha20-Poly1305 is an ordinary member of the set: stable, at the usual distance from its nearest
neighbour, ranking these cores by its own mix (32-bit add-rotate-xor and 64-bit multiplies) rather than by one
instruction.

**Provisional base scores** in `BenchmarkBaseScores.hpp` until the next reference session, so a run on the reference
machine stays near 1000: ChaCha20-Poly1305 409898233.028223 (the 10900K median above); SHA-256 240823108.230390 and
ECDSA 1406.911073 (the 2026-12-15 base scores times this session's 10900K `-O3`/`-O0` ratios, 2.578 and 4.384).
SHA-256's closeness to SQLite is left as it is (owner's call).

**Full-run check (2026-12-24).** The working tree with the provisional base scores, rebuilt (`out/claude/chacha`), one
`elpida-cli --iterations=1` run on the 10900K (turbo off, `performance`, timers stopped; restored after), exit 0, 26
results: single-thread 1001.2, multi-thread 993.9, total 997.6. ChaCha20-Poly1305 408.3 MB/s (base 409.9), ECDSA
1427.8 (base 1406.9), SHA-256 236.0 MB/s (base 240.8): within a few percent of the provisional values, as single runs
are. [chacha/full-chacha.json](data.tar.xz), [chacha/full-chacha.log](data.tar.xz).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
