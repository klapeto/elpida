# i9-10900K, the Windows build under Wine on Linux (2026-12-09)

Why: to see whether Wine on Linux can stand in for real Windows. The same build (CI 1256) ran on real Windows
([2026-12-08-10900k-windows](../2026-12-08-10900k-windows/README.md)) and natively on Linux with turbo on
([2026-12-08-10900k-linux-turbo-on](../2026-12-08-10900k-linux-turbo-on/README.md)) on this machine; this is the
Windows package's full run under Wine with the same settings.

## Setup

| | |
|---|---|
| CPU | Intel Core i9-10900K, turbo on (`no_turbo` 0), `intel_pstate` active, `powersave` (the defaults after boot, as the Linux turbo-on run) |
| OS | Ubuntu 26.04.1, no desktop; booted 11:46, run started 11:51:51 (3 minutes after the setup plus a 180 s wait), ended 12:22:26 |
| Wine | Wine 10.0 Staging (GE-Proton's `files/bin/wine64`), prefix `~/elpida-tests/wineprefix`, `WINEDEBUG=-all` |
| Build | CI build 1256, Windows package (job 18726455849, SHA-256 checked) |
| Command | `wine64 ./elpida-cli.exe --iterations=10 --format=json --quiet --output=t10900k-wine.json` |

Elpida reports the OS as "Windows 10 Pro 22H2" (what the Wine prefix says). Files:
[t10900k-wine.json](data.tar.xz), [setup.txt](setup.txt), [cli.log](data.tar.xz), [run.sh](run.sh) (the script
that ran it), [spread.txt](spread.txt) ([full-run-spread.py](../../../../scripts/reference/full-run-spread.py)),
[compare.txt](compare.txt) ([compare-runs.py](../../../../scripts/reference/compare-runs.py) with the Linux and
Windows runs).

## Scores (median of 10)

| | Linux | Windows | Wine | Windows / Linux | Wine / Linux | Wine / Windows |
|---|---|---|---|---|---|---|
| Single-thread | 1374.5 | 1369.8 | 1368.8 | 0.997 | 0.996 | **0.999** |
| Multi-thread | 1228.9 | 1169.5 | 1195.9 | 0.952 | 0.973 | 1.022 |
| Total | 1299.2 | 1265.7 | 1278.2 | 0.974 | 0.984 | 1.010 |

Spreads: ray tracing multi-thread iteration 1 at 1.047 (the full turbo budget, as in the other two runs); XML
iteration 5 at 0.828 (one outlier, the median is unaffected; Linux had two at 0.949); RSA is noisier under Wine than
on either system (encryption 5.8%, one iteration at 1.038; decryption 2.4%, against 0.2–1.8%); matrix multiplication
and compilation multi-thread 2.6%; the rest under 1.1%.

## Per benchmark

| Benchmark | Windows / Linux | Wine / Linux | Wine / Windows |
|---|---|---|---|
| C++ Compilation MT | 0.914 | 0.964 | **1.055** |
| Json Parsing | 0.964 | 0.956 | 0.992 |
| Svg Rasterization | 0.968 | 0.967 | 0.999 |
| Regex (Boost) | 0.976 | 0.986 | 1.010 |
| C++ Compilation ST | 0.981 | 0.977 | 0.996 |
| Tiled 3D Ray Tracing MT | 0.990 | 0.980 | 0.990 |
| RSA Decryption | 0.996 | 0.983 | 0.987 |
| NBody Simulation | 0.997 | 0.992 | 0.995 |
| Base64 Decode | 0.997 | 0.998 | 1.001 |
| Tiled 3D Ray Tracing ST | 0.998 | 0.992 | 0.994 |
| RSA Encryption | 0.998 | 0.984 | 0.986 |
| AES Encryption | 0.999 | 0.999 | 1.000 |
| Base64 Encode | 0.999 | 0.998 | 0.999 |
| Matrix multiplication (32x32) | 0.999 | 1.002 | 1.003 |
| AES Decryption | 1.000 | 1.001 | 1.001 |
| Matrix inverse (4x4) | 1.000 | 0.999 | 0.999 |
| Zlib compression | 1.004 | 1.002 | 0.998 |
| Zlib decompression | 1.019 | 1.014 | 0.995 |
| XML Parsing | 1.022 | 1.032 | 1.010 |
| FFT calculation in place | 1.040 | 1.038 | 0.998 |

- **Single-thread: Wine reproduces real Windows.** Score 0.999 of Windows; every benchmark within ±1.4% of it,
  most within 0.5%. Every Windows/Linux difference above 1% (JSON, SVG, Regex, compilation, FFT, XML, Zlib
  decompression) shows under Wine in the same direction and nearly the same size. The largest disagreements are RSA
  (Wine 1.3–1.4% lower, where Wine is also noisier) and Regex and XML (Wine 1% higher).
- **Multi-thread: Wine shows less than half of the compilation gap** (−3.6% against −8.6%). At a fixed clock the code
  part is a constant 2.5–2.8% and the part Windows adds grows with threads
  ([compilation-threads-wine-t10900k-2026-12-09](../../spread-sweep-results/compilation-threads-wine-t10900k-2026-12-09/README.md)).
  Ray tracing multi-thread is 1% lower under Wine than on Windows.

## Conclusion

For single-thread parity, Wine on Linux measures what real Windows does, within about 1%, with no reboot and
interleaved with the Linux build. For multi-thread it measures only the code's part: Windows' own cost at 10 and 20
threads needs real Windows.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
