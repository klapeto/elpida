# C++ compilation multi-thread by thread count, i9-10900K, Windows vs Linux (2026-12-08)

Why: with turbo on, C++ Compilation multi-thread is 8.6% slower on Windows than on Linux on the 10900K, single-thread
1.9% ([2026-12-08-10900k-windows](../../machine-runs/2026-12-08-10900k-windows/README.md)). This measures at which
thread count the gap appears, with turbo off on both, so the clock is a fixed 3.7 GHz.

## Windows

Setup: Windows 10 Pro 22H2, clean install, Ultimate Performance plan with "processor performance boost mode" set to 0
(disabled) for the test (the plan had no override before, so the Windows default 2, "Aggressive"; set back to 2 after,
checked by ray tracing single-thread at 4.48 M), Defender off by Group Policy, the user signed out, run over ssh
(Windows OpenSSH server). CI build 1256 (job 18726455849, SHA256 checked). Windows numbers the CPUs of core n as 2n
and 2n+1. Turbo off checked: ray tracing single-thread 3.22 M (Linux base 3.27 M).

[scripts/parity/compilation/threads.ps1](../../../../scripts/parity/compilation/threads.ps1)
`threads-win 5 10 t1=4 t2=4,6 t5=0,2,4,6,8 t10=0,2,4,6,8,10,12,14,16,18 t20=all` from the package's directory:
5 rounds of 10 s, layout order rotated. Files: [windows/results.csv](data.tar.xz),
[windows/layouts.txt](windows/layouts.txt).

| Threads | Median | Spread | Speedup | Per thread |
|---|---|---|---|---|
| 1 | 2.620 | 0.26% | 1.00 | 1.000 |
| 2 | 5.242 | 0.11% | 2.00 | 1.000 |
| 5 | 12.663 | 0.28% | 4.83 | 0.966 |
| 10 | 24.411 | 0.19% | 9.32 | 0.932 |
| 20 | 31.004 | 1.37% | 11.83 | 0.592 |


### Kernel time

[scripts/parity/compilation/kernel-time.ps1](../../../../scripts/parity/compilation/kernel-time.ps1): 1, 10 and 20
threads, 10 s, 3 rounds, the process's user and kernel CPU time, peak working set and page faults. The data,
[windows/kernel-time-raw.csv](data.tar.xz), was written before the script used the invariant
culture: the Greek locale put decimal commas in the numbers, and in 3 runs the process times were not read (empty).
Read from it:

| Threads | User CPU s | Kernel CPU s | Wall s | Peak working set | Page faults |
|---|---|---|---|---|---|
| 1 | 10.98 | 0.02 | 11.3–11.5 | 50 MB | 13.6–13.9 k |
| 10 | 106.2–107.3 | 0.16 | 11.1 | 201–207 MB | 61–64 k |
| 20 | 222.2–223.1 | 0.34–0.63 | 11.5–11.8 | 375–390 MB | 118–125 k |

Kernel time is under 0.3% of the CPU time at 20 threads: the Windows slowdown is in user-mode code, not in page
faults or other kernel work.

## Linux

Setup: Ubuntu 26.04.1 on the same machine right after, turbo off (`no_turbo` 1), `performance` governor, no desktop,
nobody logged in, 3 minutes after boot plus a 180 s wait; CI build 1256. Linux numbers the CPUs of core n as n and
n+10. [scripts/parity/compilation/threads.sh](../../../../scripts/parity/compilation/threads.sh)
`~/threads-linux 5 10 t1=2 t2=2,3 t5=0,1,2,3,4 t10=0,1,2,3,4,5,6,7,8,9 t20=all` from the package's `bin`,
22:08:52 to 22:13:21 local time. Files: [linux/results.csv](data.tar.xz), [linux/layouts.txt](linux/layouts.txt).

## Windows against Linux

| Threads | Linux | Spread | Per thread | Windows | Per thread | Windows / Linux |
|---|---|---|---|---|---|---|
| 1 | 2.670 | 0.21% | 1.000 | 2.620 | 1.000 | 0.982 |
| 2 | 5.356 | 0.22% | 1.003 | 5.242 | 1.000 | 0.979 |
| 5 | 13.017 | 0.47% | 0.975 | 12.663 | 0.966 | 0.973 |
| 10 | 25.313 | 0.28% | 0.948 | 24.411 | 0.932 | 0.964 |
| 20 | 32.774 | 1.02% | 0.614 | 31.004 | 0.592 | 0.946 |

- One thread: Windows is 1.8% slower, as single-thread with turbo on (1.9%).
- The gap grows with every step in threads, to 5.4% at 20 (per thread at 10 threads, one per core: 0.932 against
  0.948; at 20, two per core: 0.592 against 0.614). The counters below show why: not the shared L3 or memory.
- Not transparent huge pages: the benchmark process on Linux has `THP_enabled: 0` and 0 kB `AnonHugePages`
  (checked during a 20-thread run, 345 MB resident), as `MI_DEFAULT_ALLOW_THP=0` intends
  ([code-parity.md](../../code-parity.md#transparent-huge-pages)).
- Not kernel time on Windows (above).
- With turbo on, the gap was 8.6% in the full run, so about 3 points of it come from turbo (clocks or power budget
  under a 20-thread load on Windows).

## Hardware counters

Intel PCM needs a kernel driver on Windows (a self-built, test-signed `msr.sys`, or the vulnerable WinRing0), so the
user chose Windows' own counters instead: WPR (`wpr.exe`, built in) records instructions, cycles and the architectural
LLC reference and miss events at every context switch, `tracerpt` (built in) decodes the trace, and
[wpr-pmc.py](../../../../scripts/parity/compilation/wpr-pmc.py) sums the differences per process. On Linux
`perf stat` counts the same events (`cache-references`, `cache-misses` are the same architectural events on Intel).

- Windows: [wpr-pmc-runs.ps1](../../../../scripts/parity/compilation/wpr-pmc-runs.ps1) with
  [wpr-pmc.wprp](../../../../scripts/parity/compilation/wpr-pmc.wprp), `pmc-win wpr-pmc.wprp 3 10`, boost mode 0 for
  the test (restored to 2 after, checked: ray tracing single-thread 4.45 M), signed out. Files in
  [counters-windows/](counters-windows/): `results.csv`, `wpr-pmc.txt` (the parser's output per run),
  `traces.tar.xz` (the decoded traces). Tracing did not slow the runs (20 threads 30.7–30.9 against 31.0).
  With four counters Windows writes them in its own order (instructions, LLC misses, LLC references, cycles), found
  with two-counter test traces; the parser checks it.
- Linux: [perf-runs.sh](../../../../scripts/parity/compilation/perf-runs.sh) `~/pmc-linux 3 10`, turbo off,
  `performance`, `perf_event_paranoid` -1 for the test (4 before and after), 3 minutes after boot plus 180 s.
  Files in [counters-linux/](data.tar.xz).

Both count the whole process (setup included); on Windows the time after a processor's last context switch is lost,
so only ratios are compared. "Instructions per compile" is instructions / (result x 10 s). Medians of 3 runs:

| Threads | System | Result | IPC | Instructions per compile (×1e9) | LLC refs / 1000 instr. | LLC misses / 1000 instr. |
|---|---|---|---|---|---|---|
| 1 | Linux | 2.668 | 1.073 | 1.564 | 77.1 | 0.55 |
| 1 | Windows | 2.621 | 1.086 | 1.676 | 75.0 | 0.54 |
| 10 | Linux | 25.325 | 1.019 | 1.578 | 78.3 | 4.03 |
| 10 | Windows | 24.394 | 1.022 | 1.661 | 76.2 | 3.66 |
| 20 | Linux | 32.947 | 0.664 | 1.628 | 51.4 | 3.16 |
| 20 | Windows | 30.938 | 0.645 | 1.721 | 65.2 | 3.17 |

| Threads | Result W / L | IPC W / L | Instructions per compile W / L |
|---|---|---|---|
| 1 | 0.982 | 1.012 | 1.072 |
| 10 | 0.963 | 1.002 | 1.053 |
| 20 | 0.939 | 0.971 | 1.057 |

- **Windows executes 5–7% more instructions per compile, at every thread count.** At one thread its IPC is 1.2%
  higher, which hides part of that; the gap is 1.8%.
- **The IPC advantage goes as threads are added** (1.012, 1.002), and with two threads per core Windows' IPC is 2.9%
  lower, with more LLC references per instruction (65 against 51: more L2 misses). That is the part of the gap that
  grows with threads.
- LLC misses per instruction are the same or lower on Windows: memory is not the difference.

Where the extra instructions are: the per-function profile at one thread
([compilation-profile-t10900k-2026-12-08](../compilation-profile-t10900k-2026-12-08/README.md)) puts +99 M of the
+111 M per compile in LLVM and Clang code, spread over the compiler (+6.6% in the functions sampled on both), with
+15 M in the allocator and little in the kernel or libc. Open: which of the Win64 ABI, inlining or data-dependent
work in LLVM's hash tables it is, and why SMT costs Windows more L2.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
