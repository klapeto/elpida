# C++ compilation multi-thread by thread count: Windows build under Wine against Linux (i9-10900K, 2026-12-09)

Why: at a fixed clock C++ Compilation multi-thread is 1.8% slower on Windows at one thread and 5.4% at 20
([compilation-threads-t10900k-2026-12-08](../compilation-threads-t10900k-2026-12-08/README.md)). Under Wine the
Windows build's code runs natively (the timed code makes no Windows API calls) but Linux schedules the threads and
manages the memory. So Wine shows what the Windows build's code costs, and the rest of the real Windows gap is
Windows itself.

## Setup

Ubuntu 26.04.1 on the 10900K, the same settings as the 2026-12-08 Linux run: turbo off (`no_turbo` 1, fixed
3.7 GHz), `performance` governor, no desktop, about 40 minutes after boot (after the Wine full run,
[2026-12-09-10900k-wine](../../machine-runs/2026-12-09-10900k-wine/README.md)) plus a 180 s wait; restored to turbo on
and `powersave` after. CI build 1256 for both: the Linux package and the Windows package (SHA-256 checked) under
Wine 10.0 Staging (GE-Proton's `wine64`), prefix `~/elpida-tests/wineprefix`.

[threads-wine.sh](../../../../scripts/parity/compilation/threads-wine.sh)
`~/threads-wine 5 10 t1=2 t2=2,3 t5=0,1,2,3,4 t10=0,1,2,3,4,5,6,7,8,9 t20=all`, 12:25:58 to 12:35:06 local
time: 5 rounds of 10 s, the layout order rotated, Linux and Wine alternating which runs first. Wine numbers the CPUs
as Linux does (core n = CPUs n and n+10). Files: [results.csv](data.tar.xz), [layouts.txt](layouts.txt),
[summary.txt](summary.txt) from [threads-wine-summary.py](../../../../scripts/parity/compilation/threads-wine-summary.py)
(with the 2026-12-08 Windows and Linux results).

## Results

| Threads | Linux | Wine | Wine / Linux | Linux (12-08) | Windows (12-08) | Windows / Linux | Wine's share of the Windows gap |
|---|---|---|---|---|---|---|---|
| 1 | 2.670 | 2.602 | 0.974 | 2.670 | 2.620 | 0.982 | 139% |
| 2 | 5.343 | 5.211 | 0.975 | 5.356 | 5.242 | 0.979 | 116% |
| 5 | 13.013 | 12.650 | 0.972 | 13.017 | 12.663 | 0.973 | 103% |
| 10 | 25.271 | 24.631 | 0.975 | 25.313 | 24.411 | 0.964 | 71% |
| 20 | 32.923 | 32.023 | 0.973 | 32.774 | 31.004 | 0.946 | 51% |

Spreads (max − min) are under 0.5% except Linux at 20 threads (1.4%). Today's Linux medians are within 0.5% of
2026-12-08's, so the two days compare.

- **Under Wine the gap is the same at every thread count: 2.5–2.8%.** That is the Windows build's code (the
  profile's 7% more instructions, [compilation-profile-t10900k-2026-12-08](../compilation-profile-t10900k-2026-12-08/README.md)),
  and it does not grow with threads or with two threads per core.
- **Up to 5 threads, Wine and real Windows agree** (Wine 0.4–0.8% lower at one and two threads).
- **From 10 threads real Windows falls further behind**: 1.1% more at 10 threads, 2.7% more at 20. That part is
  Windows itself (its scheduler, memory management or timer, which Wine replaces with Linux's), and it is where the
  2026-12-08 counters saw Windows' IPC drop and its LLC references rise with two threads per core.

## Conclusion

The C++ Compilation multi-thread gap has two parts: the Windows build's code, a constant 2.5–2.8% that Wine
reproduces, and Windows' own handling of many threads, 0 at up to 5 threads, 1.1% at 10, 2.7% at 20, that only real
Windows shows.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
