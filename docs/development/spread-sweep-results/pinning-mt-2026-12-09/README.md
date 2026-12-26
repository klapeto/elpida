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
with the temperature, clock and `vcgencmd get_throttled` logged every 5 s ([tpi/monitor.csv](data.tar.xz)).

The Pi reset itself about 1 minute into the first block (compilation unpinned, started 18:43): last sample 18:44:05,
75.0 °C, 1.8 GHz, throttled 0x0; nothing in the journal (it stops at 18:41:29, not flushed), no kernel message,
the hardware watchdog disabled. The user identified the cause: **the Pi's voltage regulator (VRM) overheats** under
the sustained 4-core load. No results; Pi-hole was down for the few minutes of the reboot. Not retried.

## Android phone: pinning fails (Samsung Galaxy S23, 2026-12-09, same day)

Why: whether `--pin-threads` works on Android at all, where apps are limited to their cpuset and the kernel pauses
idle big cores ([cpu-availability.md](../../cpu-availability.md), [single-thread-affinity.md](../../single-thread-affinity.md)).

The user's Galaxy S23 (SM-S911B, Snapdragon 8 Gen 2 `kalama`/SM8550, Android 16, API 36), connected over wireless
adb. CPUs 0-2 little (capacity 266, 2.02 GHz), 3-6 mid (811, 2.80 GHz), 7 prime (1024, 3.36 GHz); one L3 shared by
all 8 (`index3/shared_cpu_list` 0-7). cpusets: `top-app` 0-7 (the app on screen), `foreground` 0-6 (e.g. with the
notification shade open), `background`/`system-background`/`restricted` 0-2. `adb shell` runs in the root cpuset
(0-7, the same CPUs as `top-app`; not the same scheduler boosts). Thermal status 0, battery 70%, USB powered.

The benchmark executables are build 1256's Android ones, from the APK of CI job 18726455854 (SHA256 checked):
`lib/arm64-v8a/libcompilation-benchmarks.so` and `libimage-benchmarks.so` (static aarch64 executables packed as
libraries) copied to `/data/local/tmp/elpida/Benchmarks/` and run from the shell with the same arguments as
pinning-mt.sh.

| Run | Result |
|---|---|
| Compilation unpinned, 3 s | 9.98 |
| Compilation pinned, 3 s, 3 runs straight after it | failed (`Failed to set thread bind to (6): Invalid argument`, exit 1), 9.67, failed (CPU 5) |
| Ray tracing pinned, 3 s, straight after | 18.83 M |
| Compilation pinned, 1 s, 12 runs each after 2 s idle | **all 12 failed** (CPU 5, 6 or 7) |

Before each of the 12 runs `nproc` was 6 and the shell's affinity mask `3f` (CPUs 6 and 7 left out) or `5f` (5
and 7): the kernel had paused two big cores, and `sched_setaffinity` to a paused core returns `EINVAL`, which
`TopologyInfo::PinThreadToProcessor` turns into an exception that ends the benchmark. The pinned runs that worked
came right after another run had woken every core. Unpinned runs always work: their load wakes the paused cores.

- **Pinning, as it is, cannot be used on Android**: from idle it fails every time, and a failed pin ends the
  benchmark with an error instead of a result. Pinning everywhere would need a fallback (leave a thread unpinned
  when its pin fails, or wake the cores first), and the result would then depend on which pins took.
- The phone's CPUs share one L3, so a rule that pins only CPUs with more than one L3 leaves it unpinned anyway.
- The score effect of pinning on the phone (when it works) was not measured.

### Pinning with the cores woken first (same phone, same evening)

Why: whether pinning works on the phone when the paused cores are woken just before the benchmark starts, and what
it then changes.

[pinning-wake.sh](../../../../scripts/parity/pinning-wake.sh) `run 6` from `/data/local/tmp/elpida` (the same block
as pinning-mt.sh: compilation 60 s then ray tracing 30 s after 120 s idle, unpinned against `--pin-threads`, 6
rounds alternating which goes first). Before every benchmark run 8 busy loops (no affinity) wake the cores (every
CPU back within 0.04-1.6 s), the benchmark starts, and the loops stop 1 s later, the same for both variants; the
script records how many of the benchmark's tasks are bound to one CPU at that moment, samples every task's current
CPU and allowed CPUs every 5 s while it runs, and logs battery temperature and the clocks of CPUs 0, 3 and 7 (every
16-19 s in practice: `dumpsys battery` is slow). A dry run first (one round of 3-6 s runs) checked the wake-up, the
release and the placement sampling, and moved the release from "when the threads exist" (unpinned 150 ms, pinned
500-700 ms: unequal overlap with the load) to a fixed 1 s.

The phone stayed locked with its screen off (dozing, the always-on display holding a wake lock, on mains power).
Stay-awake-while-charging and a maximal screen timeout were tried to keep the screen on, did not work on the lock
screen, and were put back (stay-awake 0, timeout 60000) before the first benchmark ran. So this is not the app's
state (on screen, `top-app` boosts). 20:21:47-21:16:53 EET. Data in [phone-s23/](phone-s23/): `results.csv`,
`placement.csv`, `monitor.csv`, `summary.txt`.

**Every pin succeeded**: all 12 pinned runs had 16 tasks bound (two per CPU) when the loops stopped, and at the 102
sampling moments of pinned runs no bound task ran outside its CPU (1602 samples; one more read an exiting thread,
with an empty CPU list).

| Benchmark | Unpinned median (spread) | Pinned median (spread) | Pinned / unpinned | Without the three outliers |
|---|---|---|---|---|
| Compilation | 7.601 (44.1%) | 8.092 (3.0%) | 1.065 | 7.887 against 8.092: 1.026 |
| Ray tracing | 15.53 M (51.5%) | 15.64 M (7.2%) | 1.007 | 15.56 M against 15.64 M: 1.005 |

- **Three unpinned runs collapsed, no pinned one did**: compilation in rounds 2 (4.71, 0.62 of the median) and 4
  (5.99, 0.79), ray tracing in round 2 (8.03 M, 0.52). Each took far longer in wall time than its duration (the
  next run started 201, 128 and 233 s later instead of about 63 and 153), while the monitor kept sampling (no gap
  over 40 s), so the phone did not suspend. Unpinned compilation round 1 (7.34) also took 107 s. The cause is not
  established; the placement samples do not show it clearly (a sleeping helper thread keeps its last CPU, so the
  per-CPU counts do not separate the workers).
- Clocks: in every compilation run the prime core starts at 3.36 GHz and drops to 2.2-2.9 GHz within the minute
  (battery 26-35 °C), pinned and unpinned alike.
- So on this phone, with the cores woken first, pinning works, holds, and makes the multi-thread results steady;
  without the collapsed runs it gains 2.6% (compilation) and 0.5% (ray tracing). The waking itself is outside the
  benchmark here (a shell load before the start); the benchmark would have to do it itself, and the outliers should be
  checked again in the app's state (screen on, `top-app`).

### Pinning with the wake-up inside the benchmark, phone awake (same phone, same evening)

Why: the shell wake-up above sits outside the benchmark, and the phone was dozing. This run puts the wake-up in the
benchmark itself, with the phone awake and unlocked, as when the app runs.

**Test build, not the user's code.** [pinning-wake.patch](pinning-wake.patch) changes `Benchmark::ExecuteConcurrent`
(src/Elpida/Core/Benchmark.cpp). The patch was applied for a local build and then reverted.
- When `--pin-threads` is set, it starts one busy, unpinned thread per target processor. On Linux/Android it then
  waits (at most 2 s, 1 ms steps) until `sched_getaffinity` contains every target processor again.
- It stops the busy threads once every worker has pinned itself and checked in at the start gate, before the gate
  opens. So the load never overlaps the measured work.
- Unpinned runs get no wake-up.
- Before the run: from idle, the patched build pinned 7 of 7 times; the CI build failed 12 of 12.

The build is a local Android build of the two benchmark executables (cmake, `ELPIDA_ANDROID_PART=benchmarks`,
llvm-mingw `aarch64-linux-android29`). It is not the CI APK.

**This build is not comparable with the CI build.** On the awake phone, unpinned compilation scored 8.68, 8.52 and
8.45 with the CI build (build 1256 APK), and 11.74, 11.57 and 10.85 with the local build: about 35% higher. The cause
(found 2026-12-10): the CI Android image's LLVM libraries still have `-fno-builtin`
([android-ci-llvm-t10900k-2026-12-10](../android-ci-llvm-t10900k-2026-12-10/README.md)). Pinned against unpinned below is within
one build, so the difference doesn't affect the ratio.

**Method.** [pinning-wake.sh](../../../../scripts/parity/pinning-wake.sh) `run 6` with `NOWAKE=1` (no shell busy
loops), from `/data/local/tmp/elpida-wake`. It is the same block as before: compilation 60 s, then ray tracing 30 s,
after 120 s idle. It alternates unpinned and `--pin-threads` over 6 rounds, swapping which goes first. `wake_ms` is
0 or 10 here, the timer step of a no-op.

**Keeping the phone awake.**
- A device-admin policy on this phone (`mMaximumScreenOffTimeoutFromDeviceAdmin=900000`) blocks stay-awake while
  charging. The lock screen also turns the screen off after 5 s.
- So the phone was unlocked by hand, and a loop on the phone pressed Shift every 20 s for the whole run (`cmd input
  keyevent KEYCODE_SHIFT_LEFT`, while a `keepalive.on` file exists; the file is removed at the end). No setting was
  changed.
- Before this, quick unpinned checks with the phone allowed to doze swung from 4 to 13. So the outliers in the run
  above are most likely the dozing state, not the unpinned threads.
- A minute-by-minute check from the PC ([phone-awake.log](data.tar.xz)) shows the phone awake and
  unlocked at every check until 22:00, after 5 results. Then wireless adb dropped (the LAN's DHCP failed for a
  while), so there is no screen record for the remaining 19 runs. None of those runs collapsed.

21:50:02-22:32:40 EET, on mains power. Battery 25.6 °C at the start, rising to 35-37 °C. Data in
[phone-s23-wake/](phone-s23-wake/): `results.csv`, `placement.csv`, `monitor.csv`, `summary.txt`, `run.log`,
`phone-awake.log`.

**Every pin succeeded.** All 12 pinned runs had 16 tasks bound (two per CPU) when the gate opened, and there were no
errors. In the placement samples of pinned runs, all 1581 samples of single-CPU tasks ran on their CPU. Unpinned
threads used every CPU (most samples on CPU 6, fewest on the little cores).

| Benchmark | Unpinned median (spread) | Pinned median (spread) | Pinned / unpinned | Rounds pinned ahead |
|---|---|---|---|---|
| Compilation | 10.547 (4.4%) | 10.728 (8.2%) | 1.017 | 4 of 6 (0.980-1.048) |
| Ray tracing | 13.38 M (26.8%) | 13.78 M (24.0%) | 1.030 | 5 of 6 (0.978-1.089) |

- **No run collapsed in either variant.** The collapses of the dozing run did not happen with the phone awake.
- **Ray tracing falls by about a fifth over the run in both variants**, as the phone warms: round 1 is 16.3 M, round
  6 is 12.7-13.0 M. That drift is the big spread; the alternating order spreads it evenly over the two variants.
  Compilation drifts much less (about 4% unpinned, 5% pinned).
- **So, with the wake-up inside the benchmark, pinning works on the phone, every time, and costs nothing.** The gain
  is small (+1.7% compilation, +3.0% ray tracing) and within the thermal drift round to round, so it is not
  established. The steadier pinned results of the dozing run don't show here: awake, both variants are steady apart
  from the heat.
- To ship pinning on Android, the benchmark has to wake the cores itself (as in the patch) or fall back to unpinned
  when pinning fails. Otherwise `--pin-threads` ends the benchmark on any phone that pauses cores.

## The implementation: checks (2026-12-09/10)

Decided: the full run's multi-thread benchmarks always pin (thread i on processor i), on every platform. Before
pinning, wake paused processors; if one still won't take a thread, run that benchmark unpinned instead of failing it.

**Implementation:**
- `ProcessorWaker` (include/Elpida/Core/ProcessorWaker.hpp, src/Elpida/Core/ProcessorWaker.cpp) starts one busy
  thread per target processor, and each keeps trying to pin itself to its processor. A pin that succeeds proves the
  processor is awake and allowed; the thread then stays busy there, so the processor stays up.
- `Benchmark::ExecuteConcurrent`, when pinning is requested, starts the waker before preparing the threads and waits
  until every waker is pinned. If one can't pin within 3 s, it runs unpinned. The wakers stop after every worker has
  checked in at the start gate, before the gate opens, so they never overlap the measured work.
- `FullBenchmarkInstance::RunMultiThread` passes `pinThreads = true`. Desktop, CLI and Android all run the full run
  through it. Single-thread runs and custom runs are unchanged.

The first version's wakers spun with `CpuPause`. On Windows that cost about 1.8 s of wall time per pinned run (the
busy wakers took processor time from the thread preparing the workers); scores were not affected. The wakers now
yield (`std::this_thread::yield`) instead: still full load on a processor nobody else wants, but they give way.

Data and scripts in [implementation-checks/](implementation-checks/):

| Check | Machine, build | Result |
|---|---|---|
| Pinned from idle (two cores paused) | Galaxy S23, first version | All 16 tasks bound, normal run ([phone-from-idle-spin.txt](implementation-checks/phone-from-idle-spin.txt)) |
| Pinned from idle, 3 rounds | Galaxy S23, final version | nproc 6 before each run, all 16 tasks bound, 5.18-5.22 s against 5.13 s unpinned ([phone-from-idle-final.txt](implementation-checks/phone-from-idle-final.txt)) |
| Fallback: process started with `start /affinity F` (CPUs 0-3) | 10900K Windows, first version, Debug | Pinned took 3.1 s longer (the time limit), then ran unpinned: same score as unpinned ([windows-fallback.txt](implementation-checks/windows-fallback.txt)) |
| Wall time, ray tracing 3 s, against the CI build (1256) | 10900K Windows, Release | Spinning wakers: pinned 5.4-5.8 s against 3.6-4.1 s unpinned; CI build pinned 3.8-4.3 s ([windows-wall-time-spin.txt](implementation-checks/windows-wall-time-spin.txt)). Yielding: pinned 4.1-4.9 s against 4.0-4.3 s ([windows-wall-time-yield.txt](implementation-checks/windows-wall-time-yield.txt)) |
| 30 pinned runs in a row, ray tracing 1 s | 10900K Windows, final version, Release | All normal, 1.9-3.2 s each, 50.5-54.2 MRays/s ([windows-stress-30-pinned.txt](implementation-checks/windows-stress-30-pinned.txt)) |
| Wall time, fallback, 30 pinned runs | 10900K Linux, final version, Release, 5 min after boot | Pinned and unpinned within 0.02 s of each other and of the CI build; 30 pinned runs 1.03 s each, 49.3-49.8 MRays/s ([linux-checks.txt](implementation-checks/linux-checks.txt)) |

- **The fallback can't be reached on Linux from outside.** With the process in a cgroup cpuset of CPUs 0-3, the
  kernel does refuse a pin to CPU 7 (EINVAL). But hwloc leaves the disallowed CPUs out of the topology, so the
  benchmark only targets CPUs 0-3 and pins fine (the CI build does the same). On Windows the process affinity mask
  does not shrink the topology, so the fallback was checked there.
- **Not checked:**
  - the fallback on Android: the adb shell may not move a process into a restricted cpuset, and `taskset` doesn't
    restrict a thread from pinning outside it;
  - a pin that fails after the waker's succeeded (a processor taken away within milliseconds). The benchmark would
    still end with an error;
  - hybrid CPUs.
- Nothing in the result says a run fell back to unpinned.

## The CI build (1257) in the full run (2026-12-10)

- **The CI build pins:** in the full run, every compilation worker thread is bound to one CPU
  ([ci-1257-full-run](ci-1257-full-run/README.md)).
- **Its first 3 full runs scored compilation multi-thread 1.2% below the base score**, 4 minutes after boot.
- **Alternating with build 1256 (unpinned) under the reference settings, pinning changes nothing:**
  pinned/unpinned 0.9992 (compilation) and 0.9990 (ray tracing), both at the base scores
  ([ab-1256-1257](ab-1256-1257/README.md)). The base scores stay valid.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
