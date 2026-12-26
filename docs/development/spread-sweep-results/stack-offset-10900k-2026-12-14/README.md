# Main-stack offset on the 10900K (2026-12-14)

On the Prescott, Json Parsing's slow runs were decided by the main stack's position, which the kernel randomizes in
16-byte steps within a page ([../prescott-2026-12-14](../prescott-2026-12-14/README.md)). This checks whether the
stack offset is behind layout-dependent low runs on the reference machine too: Json, XML and AES-256-GCM, the
single-thread results with low runs in the 2026-12-13 sessions that are not known to come from physical pages
([../dips-2026-12-13](../dips-2026-12-13/README.md)).

**Setup:** the 10900K (after a reboot at 22:38), turbo off and the `performance` governor set at 22:39, CI build
1260's benchmark executables (`~/ref20261213`), pinned to CPU 2, no address randomization (`setarch -R`), the stack
moved by an environment variable `PAD` of known length. No logins during the runs; the journal has anacron (22:43),
`systemd-tmpfiles-clean` (22:53) and a skipped user timer.

## Sweep

[stack-sweep.sh](stack-sweep.sh): padding 0 to 4080 in steps of 16 (every position the kernel's randomization can
give within a page), each benchmark once per padding, 2 s micro tasks; 22:40-23:06.
[results.csv](data.tar.xz), [summary.py](summary.py), [summary.txt](summary.txt) (positions below 0.99 of the median).

| Benchmark | Spread over the 256 positions | Below 0.99 | Structure |
|---|---|---|---|
| Json Parsing | 2.19% | 4 (lowest 0.985) | none |
| XML Parsing | 7.94% | 62 (lowest 0.939) | none: scattered, every position mod 64 |
| AES-256-GCM | 11.63% | 31 (lowest 0.884) | **one band, padding 1712-2208** |

AES-256-GCM is at 1.000 everywhere except one contiguous band of 31 positions (padding 1712-2208 of the 4096): about
0.98 in 1712-1920, 0.94-0.97 in 1936-2192, 0.884 at 2000.

## Repeats

[stack-repeat.sh](stack-repeat.sh): chosen paddings at the full run's 5 s, 3 rounds; [repeat.csv](data.tar.xz). Results
over the sweep's medians:

| AES-256-GCM, padding | Rounds 1-3 |
|---|---|
| 1800 (band) | 0.9814 0.9816 0.9813 |
| 2000 (band) | 0.8843 0.8843 0.8844 |
| 2080 (band) | 0.9413 0.9415 0.9414 |
| 2160 (band) | 0.9440 0.9438 0.9438 |
| 1000 | 1.0002 1.0000 1.0000 |
| 3000 | 1.0002 1.0001 1.0001 |

| XML, padding | Rounds 1-3 |
|---|---|
| 368, 1488, 2560, 2672 (the sweep's lowest) | 1.005-1.019 |
| 0, 1000, 2000, 3000 (the sweep's median) | 0.974-1.016 |

## Randomized runs against the band

The sweep shows that moving the stack alone produces the low results; this checks that the low results of normal,
randomized runs are exactly those. [aes-random.sh](aes-random.sh): 60 runs of AES-256-GCM with the default
randomization (5 s, CPU 2), each process's `/proc/PID/stat` saved 1 s in (field 28, the start of the main stack);
[aes-random/](data.tar.xz). The sweep's padding p puts the stack start at S0 − p (S0 = 140737488349680 under
`setarch -R`, measured, and padding 2000 measured at exactly S0 − 2000), so each run's stack start gives its
equivalent padding, (S0 − start) mod 4096. [aes-random.py](aes-random.py), output [aes-random.txt](aes-random.txt):

- **Every run matches the sweep's result at its equivalent padding, to 3-4 digits:** run 50 at 0.9414 (sweep 0.9413),
  run 24 at 0.9499 (0.9501), run 29 at 0.9702 (0.9701), run 5 at 0.9767 (0.9767), run 47 at 0.9962 (0.9962).
- **9 runs in the band (0.9414-0.9962), 51 outside (0.9979-1.0004):** every low run is in the band, none outside.

So the stack offset alone decides AES-256-GCM's result on this machine, in normal runs; nothing else in the layout
adds to it.

## What aliases

`perf record -e ld_blocks_partial.address_alias -c 2000` and `perf stat` under `setarch -R`, padding 2000
(the worst position) against 1000 (normal), 2 s (`perf_event_paranoid` set to -1 for this, as in earlier records; reset
at boot):

| Padding | Result | 4K aliasing / 1000 instructions | Samples in `gcm_ghash_4bit` | in `AES_encrypt` |
|---|---|---|---|---|
| 2000 | 0.950 | 7.0 | 31503 | 26466 |
| 1000 | 1.000 | 0.34 | 822 | 2726 |

The hottest aliasing instructions are loads of register spills from the stack's red zone: `gcm_ghash_4bit+188`
`mov -0x30(%rsp),%rax` and `AES_encrypt+149` `mov -0x8(%rsp),%rax` (OpenSSL is built `no-asm`, so these are its C
implementations, which spill on x86_64). gdb at those instructions (padding 2000, no randomization): GHASH's spill
area `rsp-0x48`..`rsp-0x8` is at page offsets 0x4d0-0x510; the GCM context (heap, from `AES_encrypt`'s and
`gcm_ghash_4bit`'s arguments) has `Yi` at page offset 0x4f8, `EKi` 0x508, `Xi` 0x538, `Htable` 0x558. `Yi` (the
counter) and `EKi` (the encrypted counter) are stored for every 16-byte block, so GHASH's and AES's spill loads at the
same page offsets 4K-alias with those stores. The context's page offset is the same in every run (the mimalloc arena
is at a fixed address and the allocations are deterministic), so only the stack decides whether the spill slots land
on it: the 500-byte band is the range of stack positions for which the spill areas of the call chain overlap that
part of the context. Not verified at the level of single loads; the counts and the addresses agree.

## Findings

- **AES-256-GCM, cause:** spill loads of OpenSSL's C GHASH and AES 4K-alias with the
  per-block stores into the GCM context when the stack's page offset puts them on the context's (above).

- **AES-256-GCM's low runs are decided by the main stack's offset within the page**, to 4 digits: a position in the
  band is low every time, by the same amount; outside it, 1.000. This is the 4K aliasing the dips investigation saw in
  the counters (3-15 per 1000 instructions in the low runs instead of 0.33-0.45) without locating it: hot stack data
  4K-aliases with fixed data (identified above: the GCM context's per-block stores) when the stack's
  offset in the page falls into this band. With randomization a run lands in the band with probability 31/256, about
  12%: the "one run in five to ten" of the sessions. The worst position costs 11.6%, more than any session showed.
- **XML's low runs are not the stack offset:** the sweep's lowest positions are normal when repeated; its spread is
  the known misprediction episodes ([run-to-run-spread.md](../../run-to-run-spread.md#xml-parsing-misprediction-episodes-2026-12-03)).
- **Json has no stack-offset effect on the 10900K** (x86_64 build: `size_t` 8 bytes, a different lexer layout, and
  the CPU's split-line penalty is small).

So the stack offset decides one result on the reference machine (AES-256-GCM) and one on the Prescott (Json, i386),
each with a different mechanism (4K aliasing, a cache-line split). Options discussed: fixing the stack position
(moves the lottery from each run to each build) and averaging over positions in the harness (K time slices of the
measured loop at shifted stack positions spanning a whole page and every 16-byte slot of a cache line, in
`MicroTask::Run`). Decided by the user: neither, too much and unrealistic; accepted as it is
([known-issues.md](../../known-issues.md#accepted-run-to-run-effects)).

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
