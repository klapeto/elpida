# Score balance by category (2026-12-24)

**Question.** Every benchmark counts the same (docs/development/scoring.md, "Equal weights"), so a kind of work with
more benchmarks counts more. Is any category over-weighted, in count or in effect?

**Data.** No new runs: the single-thread set as in [crypto-o3-2026-12-23](../crypto-o3-2026-12-23/README.md)
(overlap-2026-12-16's data, Chess search from candidates-2026-12-16, OpenSSL at `-O3`, ChaCha20-Poly1305 in place of
AES-256-GCM), comparisons 10900K/P-core and E-core/P-core. [balance.py](balance.py), output in
[balance.txt](balance.txt). The categories are by kind of work, chosen here (not in the code).

**Method.** A category's *pull* on a comparison is how far its members alone move the score ratio from the set's
geometric mean: exp(sum of the members' log deviations / 21) - 1. Groups: benchmarks closer to each other than the
set's median nearest-neighbour distance (3.4), joined by single linkage, i.e. places where the set measures one
behaviour several times.

| Category | Benchmarks | Share | Pull 10900K/P | Pull E/P |
|---|---|---|---|---|
| Software development and web | compilation, JavaScript, regex, XML, JSON, SQLite | 6 (28.6%) | -0.73% | -0.03% |
| Images and graphics | PNG, JPEG, photo filters, tiled RT, tiled SVG | 5 (23.8%) | -1.74% | -0.94% |
| Cryptography | ChaCha20-Poly1305, ECDSA, SHA-256 | 3 (14.3%) | +0.01% | +0.02% |
| Simulation and games | physics, route finding, chess | 3 (14.3%) | +0.33% | +0.35% |
| Compression | zlib decompression, parallel zlib | 2 (9.5%) | +2.14% | +0.58% |
| Audio | spectrogram, FLAC | 2 (9.5%) | +0.03% | +0.03% |

Groups under 3.4: JPEG, JSON, SHA-256, SQLite, XML (5); ChaCha20-Poly1305, JavaScript, route finding (3); ECDSA, tiled
ray tracing (2); 11 benchmarks alone.

**Findings.**
- **No category dominates.** The largest pull is 2.1% (compression on 10900K/P, almost all from parallel zlib's
  single-thread result, the benchmark with the known run-to-run spread) and 1.7% (images on 10900K/P). Inside each
  category the members pull in different directions (photo filters 0.81 and PNG 1.13 on 10900K/P), so a larger
  category does not mean one-sided weight.
- **The redundancy that exists crosses categories.** The one 5-benchmark group (JPEG, JSON, SHA-256, SQLite, XML) mixes
  three categories; the others mix two. Category weights would not remove it, and would give the members of small
  categories (compression, audio) more weight each without a measured reason.
- **Equal weights hold up** on this data. Nothing here argues for category weights.

**Limits.** Two comparisons, Intel only (Skylake-class, Raptor Cove, Gracemont), with older data for most benchmarks
(2026-12-16). The multi-thread block (compilation, tiled RT, tiled SVG, parallel zlib, spectrogram; 2 of 5 graphics)
is not covered: there is no per-core multi-thread data across machines here.
