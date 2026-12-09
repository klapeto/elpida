# The full run's multi-thread block, unpinned against pinned (i9-10900K and Threadripper 1920X, 2026-12-09)

Why: the full run lets the OS place the multi-thread benchmark's threads (no affinity, no pinning). On the 1920X
(four CCX, each with its own 8 MB L3) C++ Compilation multi-thread spread 7.7% unpinned and 1.7% with
`--pin-threads` at a fixed clock ([compilation-pinning-t1920x-2026-12-07](../compilation-pinning-t1920x-2026-12-07/README.md)).
This measures the full run's whole multi-thread block both ways, at each machine's default settings (as users run
it), to decide whether the full run should pin.

## Method

[pinning-mt.sh](../../../../scripts/parity/pinning-mt.sh) `~/pinning-mt 6` from CI build 1256's `bin`: each block is
the full run's multi-thread block, C++ Compilation (CopyInput, 60 s) then Tiled 3D Ray Tracing (ChunkInput, 1024
frame, 6x6 samples, 30 s), after 120 s idle (so turbo and boost budgets refill as at the start of a full run),
either unpinned (as the full run) or with `--pin-threads` (thread i on CPU i, every CPU). 6 rounds, one block of each,
alternating which runs first. [pinning-mt-summary.py](../../../../scripts/parity/pinning-mt-summary.py) gives
`summary.txt`.

| | i9-10900K ([t10900k/](t10900k/)) | Threadripper 1920X ([t1920x/](t1920x/)) |
|---|---|---|
| OS | Ubuntu 26.04.1 | Ubuntu 26.04.1 |
| Settings | turbo on, `intel_pstate` `powersave` (defaults) | boost on, `acpi-cpufreq` `schedutil` (defaults) |
| CPUs | 10 cores / 20 threads, one L3 | 12 cores / 24 threads, 4 CCX with their own L3 |
| Time | 13:09–13:51 EET, 1 h 23 min after boot | 11:21–12:03 UTC, 3 minutes after boot (plus the first 120 s rest) |

## Results

| Machine | Benchmark | Unpinned median (spread, CV) | Pinned median (spread, CV) | Pinned / unpinned | Per round |
|---|---|---|---|---|---|
| 10900K | Compilation | 41.353 (1.62%, 0.58%) | 41.391 (0.56%, 0.18%) | 1.0009 | 0.998–1.014 |
| 10900K | Ray tracing | 46.910 M (3.83%, 1.19%) | 46.944 M (1.59%, 0.60%) | 1.0007 | 0.986–1.012 |
| 1920X | Compilation | 34.889 (10.87%, 3.42%) | 36.376 (3.71%, 1.17%) | **1.0426** | 0.979–1.105 |
| 1920X | Ray tracing | 48.003 M (0.06%, 0.03%) | 48.013 M (0.04%, 0.01%) | 1.0002 | 1.000–1.001 |

- **10900K (one L3): pinning does not change the score** (+0.1% on both) and narrows the spread: compilation 1.6%
  to 0.6%, ray tracing 3.8% to 1.6% (the unpinned ray tracing spread is one high first block, 1.024, and one low,
  0.986).
- **1920X (four L3s): pinning raises compilation 4.3% and cuts its spread from 10.9% to 3.7%.** Unpinned, the
  scheduler moves compilation threads between CCX, and a thread that moves finds its working set in another L3
  (the fixed-clock test saw the unpinned results follow the cache misses, 33 to 45 per 1000 instructions, and more
  migrations). The pinned spread left (3.7%) is boost, as with boost on before (4.6%).
- **Ray tracing does not care on either machine** (its working set is the shared scene and the tile counter;
  1920X spread under 0.1% both ways).

## What pinning would change

For the decision (not made here):

- For: on multi-L3 CPUs (Zen 1–3 with several CCX, Threadripper, EPYC, dual socket) compilation multi-thread
  becomes repeatable (10.9% to 3.7% here) and measures the CPU rather than where the scheduler happened to put the
  threads; on single-L3 CPUs it costs nothing and also narrows the spread.
- Against (expected): a pinned thread cannot move away from a busy CPU, so background load (Defender, indexing, the
  desktop) would hit the result more than unpinned. **Measured below on Linux: it does not**; pinned loses the same
  or less. And the score would stop including the OS scheduler, which is part of how the machine runs real
  multi-threaded work (part of Windows' 20-thread penalty may be scheduling,
  [compilation-threads-wine-t10900k-2026-12-09](../compilation-threads-wine-t10900k-2026-12-09/README.md)).
  **Measured on Windows below: it does**: pinning takes Windows' compilation gap to Linux from 5.7% to 3.0%; and
  there background load hits pinned compilation 1–2.5 points more.
- The scores would change on multi-L3 machines (compilation +4% on the 1920X); the reference machine (one L3) and its
  base scores would not.

Not measured yet: real background load (the Ryzen 8840HS laptop with Defender scanning, a signed-in desktop),
multi-L3 CPUs on Windows, and hybrid CPUs (P and E cores). Windows and synthetic load: the sections below.

## With background load (2026-12-09, same day)

Why: to test the expectation above that pinned threads suffer more from background load than unpinned ones.

[pinning-bg.sh](../../../../scripts/parity/pinning-bg.sh) `~/pinning-bg 3 none hog=1,1,0.1 bursty=2,0.5,0.2` from
the same package on both machines, same settings as above: the same block (compilation 60 s, ray tracing 30 s, after
120 s idle), unpinned and pinned, while [bgload.py](../../../../scripts/parity/bgload.py) runs a background load
with no affinity (the OS places it), started 1 s before the block and stopped after it:

- `none`: no load, the same-session baseline;
- `hog`: one process busy 100% (a stuck process; 1/20 of the 10900K's CPUs, 1/24 of the 1920X's);
- `bursty`: two processes, each busy half of every 200 ms (a scanner or an indexer; on average one CPU).

3 rounds; each round runs every mode, the mode order rotating and pinned/unpinned alternating which goes first. The
load's duty cycle was checked with `ps` first (100%, and 2 × 50%), and killing its process group leaves nothing
behind. 10900K 14:18–15:21 EET ([bg-t10900k/](bg-t10900k/)), 1920X 12:18–13:22 UTC ([bg-t1920x/](bg-t1920x/));
both idle afterwards. Summaries from [pinning-mt-summary.py](../../../../scripts/parity/pinning-mt-summary.py).

Each mode's median against `none` of the same variant (the loss the load causes):

| Machine | Benchmark | hog unpinned | hog pinned | bursty unpinned | bursty pinned |
|---|---|---|---|---|---|
| 10900K | Compilation | 0.919 | **0.938** | 0.961 | 0.962 |
| 10900K | Ray tracing | 0.941 | **0.963** | 0.961 | 0.965 |
| 1920X | Compilation | 0.879 | 0.881 | 0.918 | 0.908 |
| 1920X | Ray tracing | 0.960 | **0.979** | 0.975 | 0.979 |

Pinned / unpinned (medians) and spreads (3 runs each):

| Machine | Benchmark | none | hog | bursty | Spread unpinned → pinned (none / hog / bursty) |
|---|---|---|---|---|---|
| 10900K | Compilation | 1.004 | 1.024 | 1.004 | 0.8→0.4% / 0.3→0.6% / 1.6→0.1% |
| 10900K | Ray tracing | 0.999 | 1.023 | 1.003 | 2.5→0.9% / 1.0→0.6% / 1.3→0.1% |
| 1920X | Compilation | 1.034 | 1.037 | 1.023 | 2.2→2.8% / 0.7→1.8% / 1.7→1.1% |
| 1920X | Ray tracing | 1.000 | 1.020 | 1.004 | 0.1→0.0% / 0.1→0.0% / 0.1→0.0% |

- **The expectation was wrong on Linux: pinned never does worse under background load.** With the hog, pinned loses
  less (10900K 6.2% against 8.1% on compilation and 3.7% against 6.0% on ray tracing; 1920X ray tracing 2.1% against
  4.0%), so pinned is 2–2.4% ahead where it was even without load. With the bursty load both lose the same, within
  1% (1920X compilation pinned 1% more, inside its 2–3% spread).
- Likely reason (not measured): with every benchmark thread pinned, the background process is the only task the
  scheduler can move, so it moves the load around the benchmark; unpinned, the scheduler moves benchmark threads too,
  and they lose their caches.
- The loss is larger than the load's share of the CPUs: one busy process (5% or 4% of the CPUs) costs 6–8% on the
  10900K and 12% on 1920X compilation; the bursty load (one CPU on average) 4% and 8–9%. Not analysed; a thread sharing
  its core (or SMT sibling, or CCX's L3) with the load slows, and CopyInput's result counts every thread's work.
- The 1920X's compilation pinned / unpinned with no load (1.034) repeats the first test's 1.043; this session's
  unpinned spread was smaller (2.2%, 3 runs) than the first test's 10.9% (6 runs).
- Only Linux was measured; Windows' scheduler handles pinned threads and background load its own way.

## With background load on Windows (2026-12-09, same day)

Why: Linux showed pinned threads do not suffer more from background load; Windows' scheduler is different, and the
second "against" (pinning takes the OS scheduler out of the score) can only be seen on Windows.

The 10900K on its Windows 10 install, set up as for the earlier Windows tests: the user signed out, run over Windows
OpenSSH (the session kept open), Defender's real-time protection off (`Get-MpComputerStatus`), PERFBOOSTMODE 2, the
same CI build 1256 (Windows package). [pinning-bg.ps1](../../../../scripts/parity/pinning-bg.ps1) (the same block and
order as pinning-bg.sh; the load is PowerShell processes with the same busy/sleep loop as bgload.py, as no Python is
installed) `pinning-bg.ps1 C:\Users\klapeto\pinning-bg 3 "none hog=1,1,0.1 bursty=2,0.5,0.2"` from the package
directory. Before the run the load was checked over 5 s: bursty 46% and 46%, hog 100%; stopping the processes left
none. Data in [bg-t10900k-windows/](bg-t10900k-windows/) (CRLF stripped).

**Caveat:** the run started 2 minutes after boot (LastBootUpTime 13:25:57, start 13:28:04 on the box's clock, which
reads the hardware clock as local time and so is 2 h behind); round 1 is low in the first blocks (no load: 0.967
unpinned and 0.936 pinned, hog pinned 0.963), most likely post-boot activity. The medians of 3 leave each round-1
value out where it is the low one.

Each mode's median against `none` of the same variant:

| Benchmark | hog unpinned | hog pinned | bursty unpinned | bursty pinned |
|---|---|---|---|---|
| Compilation | 0.952 | 0.940 | 0.960 | **0.935** |
| Ray tracing | 0.940 | 0.950 | 0.954 | 0.951 |

Pinned / unpinned (medians): compilation 1.032 (no load), 1.020 (hog), 1.005 (bursty); ray tracing 1.007, 1.017,
1.003.

Against Linux on the same machine (the Linux background-load run above, no load):

| Compilation, no load | Linux | Windows | Windows / Linux |
|---|---|---|---|
| Unpinned (as the full run) | 41.26 | 38.92 | 0.943 |
| Pinned | 41.44 | 40.18 | 0.970 |

- **Pinning takes out most of Windows' own multi-thread cost.** Unpinned, Windows is 5.7% behind Linux on
  compilation; pinned, 3.0%, close to the calling convention's 2.5–2.8% (measured at a fixed clock,
  [compilation-threads-wine-t10900k-2026-12-09](../compilation-threads-wine-t10900k-2026-12-09/README.md)). On Linux
  pinning gains 0.4%, on Windows 3.2%: that is the scheduler part the full run measures today and pinned would not.
- **On Windows, background load does hit pinned compilation more**: bursty 6.5% against 4.0% unpinned, hog 6.0%
  against 4.8% (ray tracing: about equal, hog slightly the other way). So the expectation that failed on Linux holds
  for compilation on Windows, by 1–2.5 points.
- Pinned still scores at least as high as unpinned in every mode (1.003–1.032), because its lead without load is
  larger than the extra loss.
- 3 rounds, one of them right after boot: the 1–2.5 point differences are about the size of the pinned spreads
  (1.5–6.4%), so they are indicative, not settled.

## Threadripper 1920X in NUMA mode (2026-12-09, same day)

Why: the 1920X tests above ran with the BIOS's default memory interleaving (one NUMA node, memory interleaved across
both dies). In NUMA mode each die is its own node with its own two memory channels, so a thread that runs on the
other die than its memory pays a cross-die penalty, which could make thread placement matter more.

The user set memory interleaving to Channel in the BIOS. After boot: node 0 CPUs 0-5,12-17 (31.1 GB), node 1 CPUs
6-11,18-23 (29.4 GB), distance 10 local and 16 remote; each node holds two of the four L3 groups (CPUs 0-2,12-14 and
3-5,15-17; 6-8,18-20 and 9-11,21-23). Boost on, `schedutil`, automatic NUMA balancing on (`kernel.numa_balancing` 1,
the default), as for the morning's test. The same `pinning-mt.sh ~/pinning-mt-numa 6`, started after 180 s idle
(the machine had just booted): 15:31–16:14 UTC. Data in [t1920x-numa/](t1920x-numa/).

| Benchmark | Variant | One node (morning) | NUMA, two nodes | NUMA / one node |
|---|---|---|---|---|
| Compilation | Unpinned | 34.889 (spread 10.9%) | 35.174 (spread 3.0%) | 1.008 |
| Compilation | Pinned | 36.376 (spread 3.7%) | 36.527 (spread 4.4%) | 1.004 |
| Compilation | Pinned / unpinned | 1.043 | 1.039 | |
| Ray tracing | Unpinned | 48.003 M | 48.001 M | 1.000 |
| Ray tracing | Pinned | 48.013 M | 48.001 M | 1.000 |

- **NUMA mode changes nothing measurable**: scores within 0.8%, pinning gains the same (3.9% against 4.3%), ray
  tracing identical. The workloads are meant to stay in the CPU caches, so where the memory
  is does not show; what pinning fixes on this CPU is the L3 split, which is the same in both modes.
- The unpinned compilation spread was 3.0% here against 10.9% in the morning, but the afternoon's same-mode
  background-load baseline (one node) had 2.2% over 3 runs, so the morning's 10.9% is not a one-node effect; the
  unpinned spread varies between sessions.

## Raspberry Pi 4 (2026-12-09, same day): not completed

Why: an ARM CPU with one shared cache (4 Cortex-A72, one 1 MB L2, no L3), the layout of most phones, as a stand-in
for Android's CPUs (not for Android's cpusets and core pausing, which plain Linux does not have).

CI build 1256's aarch64 Linux package (job 18726455845, SHA256 checked) in `~/elpida-ci/1256` on the Pi 4 Model B
Rev 1.4 (Ubuntu, `ondemand`, 1.8 GHz, Pi-hole and a gitlab-runner in Docker). A 3 s check ran compilation
multi-thread unpinned and with `--pin-threads` (1.37 and 1.45). Then `pinning-mt.sh ~/pinning-mt 6` from 18:41 EET,
with the temperature, clock and `vcgencmd get_throttled` logged every 5 s ([tpi/monitor.csv](tpi/monitor.csv)).

The Pi reset itself about 1 minute into the first block (compilation unpinned, started 18:43): last sample 18:44:05,
75.0 °C, 1.8 GHz, throttled 0x0; nothing in the journal (it stops at 18:41:29, not flushed), no kernel message,
the hardware watchdog disabled. The user identified the cause: **the Pi's voltage regulator (VRM) overheats** under
the sustained 4-core load. No results; Pi-hole was down for the few minutes of the reboot. Not retried.
