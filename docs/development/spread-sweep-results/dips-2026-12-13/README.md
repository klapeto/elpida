# Low runs in the 2026-12-13 reference session

The first reference session of the 20-benchmark set ([reference-runs/2026-12-13](../../reference-runs/2026-12-13/README.md),
CI build 1260) spread above the expected 1% single-thread and 2% multi-thread in five results: Spectrogram 11.65%,
parallel zlib single-thread 8.26% and multi-thread 6.04%, XML 5.64% (known: [run-to-run-spread.md](../../run-to-run-spread.md#xml-parsing-misprediction-episodes-2026-12-03)),
AES-256-GCM 4.79%. Each was a few low runs; no full run had several benchmarks low at once.

All tests below: the 10900K (reference machine), CI build 1260's benchmark executables, the full run's settings
(5 s micro tasks, configurations of `apps/Application/FullBenchmarkInstances`), turbo off, `performance` governor,
pinned to CPU 2, no logins while running. Script: `scripts/parity/dips/aslr.sh` (each round runs every benchmark once
with address randomisation on and once off, `setarch -R`, order alternating; `perf stat -I 250`), summaries with
`scripts/parity/dips/aslr-summary.py` (`summary-*.txt`; columns: events per 1000 instructions, and `min-interval`, the
smallest 250 ms interval's instructions over the median interval's: well below 1 means the process was preempted).

| Test | Data | Rounds |
|---|---|---|
| Spectrogram, AES-GCM, parallel zlib; aliasing, store forwarding, mispredicts | `dips40.tar.xz`, `summary-dips40.txt` | 40 |
| Parallel zlib; L1, L2, L3 misses and stalls | `zlib-cache.tar.xz` (`pz-cache/`), `summary-pz-cache.txt` | 20 |
| The same with THP set to `always` (and AES-GCM) | `zlib-cache.tar.xz` (`pz-thp/`), `summary-pz-thp.txt` | 20 |
| AES-GCM: current against in-place encryption (local builds, clang 21.1.8) | `gcm-inplace.tar.xz`, `summary-gcm-inplace.txt`, `gcm-inplace.patch` | 40 |

## Findings

- **AES-256-GCM: the address layout (4K aliasing).** Randomisation off: 0.03% (40 runs, and 0.02-0.04% in the two
  later tests). On: 6.41%, 1.85% and 2.77% in three batches, about one run in five to ten below 0.99, down to 0.936.
  The low runs have 4K aliasing at 3-15 per 1000 instructions instead of 0.33-0.45; the lowest (0.936) has normal
  aliasing but 27 times the blocked store forwarding (0.30 instead of 0.011 per 1000). Not preemption (`min-interval`
  0.999). Encrypting in place, as OpenSSL's TLS record layer does, does not help (spread 4.35% against 2.77% in the
  same rounds; 52.33 against 52.47 MB/s): the aliasing is not between the input and output buffers but inside
  OpenSSL's data (its static AES tables and its heap context, which the randomisation places independently;
  unverified which). Located later: the main stack's offset within its page decides it, a band of 31 of the 256
  positions ([stack-offset-10900k-2026-12-14](../stack-offset-10900k-2026-12-14/README.md)). Not changed; like SVG ([run-to-run-spread.md](../../run-to-run-spread.md#svg-rasterization-the-low-runs-2026-12-06)),
  only downwards, so base scores (medians) are not affected; a single result can be up to about 6% low.
- **Parallel zlib (single-thread): L2 conflicts, decided by the physical pages.** Spread 12.0%, 19.4% and 17.5% with
  randomisation on, 7.7%, 8.5% and 11.7% with it off: not the virtual layout. Mispredicts and L1 replacements are the
  same in every run; L2 misses go from 3-4 to 35 per 1000 instructions in the low runs, with L3 misses near 0 and
  stalls on L2 misses from 12-17 to 233 per 1000. deflate at level 6 (64 KB blocks) works on about 260 KB (window
  64 KB, hash chains 64 KB, hash heads 64 KB, the pending buffer 64 KB, plus the block), just over the 10900K's
  256 KB 4-way L2, which is indexed by physical address; which physical pages the process gets decides the
  conflicts. Huge pages would fix the physical layout inside each 2 MB page, but the benchmark processes disable them
  (`MI_DEFAULT_ALLOW_THP=0`, [code-parity.md](../../code-parity.md#transparent-huge-pages)), so the THP `always` batch
  (no huge pages used: `AnonHugePages` 0 kB in the process) changed nothing, as expected. Real zlib on this CPU
  behaves the same; not changed (inputs are not tuned to one CPU). CPUs with 512 KB or larger L2
  should not show it (not measured).
- **Spectrogram: one disturbance in the session.** On its own 0.37% (randomisation on) and 1.06% (off) over 80 runs,
  nothing like the session's 0.887; one run lost 4% of an interval to preemption (`min-interval` 0.959). The
  session's low run was most likely another process or kernel work on its CPU; the journal shows only the hourly
  `cron` near it.

The rerun of the session: [reference-runs/2026-12-13](../../reference-runs/2026-12-13/README.md).
