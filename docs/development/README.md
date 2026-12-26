# Elpida development notes

Internal documentation for developers. The user documentation is the website in `docs/` (the `.html` files).

## Principles

1. **Benchmarks run the same code everywhere.** Results must be comparable across platforms and CPUs, so every build
   runs the same machine code in the benchmarked (timed) tasks wherever the ISA allows, not just the same source.
   This applies to every platform, Android included. Only the benchmarks are held to this; tools such as
   `elpida-info-dumper` and the app libraries may differ per platform when that helps.
2. **Run on as many machines as possible.** Old operating systems and devices matter (Windows XP, Android 5.0+,
   CPUs without SSE3). Raising a minimum (OS version, minSdk, CPU baseline) is a last resort. When it conflicts with
   principle 1, look for a design that keeps both (for example the static Android benchmarks).

## Documents

| Document | Contents |
|---|---|
| [code-parity.md](code-parity.md) | The parity policy, compiler flags, CPU baselines and a summary of every component |
| [parity-checks.md](parity-checks.md) | `scripts/parity/disasm-parity.py`: checking and comparing the code the timed tasks run |
| [base64-decode-spread.md](base64-decode-spread.md) | Base64 decode's 11% run-to-run spread: address layout and branch prediction, measurements on six machines; the lookup table and the production-style rewrite of encode and decode |
| [run-to-run-spread.md](run-to-run-spread.md) | Spread of every benchmark on the i9-10900K under `perf stat`: the three layout mechanisms, matrix inverse's store-forwarding stalls and the closed-form fix, the timed-loop hoisting check, the matrix inverse low runs (display polling), 5 s vs 15 s runs, XML misprediction episodes, open decisions |
| [web-benchmark-inputs.md](web-benchmark-inputs.md) | The real-world inputs of the Json, XML and Regex benchmarks: sources, cache footprint, measurements on an i9-10900K, an i3-330M and a Raspberry Pi 4 |
| [compilation-benchmark.md](compilation-benchmark.md) | The C++ Compilation benchmark: the cc1 options fix, `-fno-builtin` in the LLVM libraries, the new source and its time budget |
| [third-party-libraries.md](third-party-libraries.md) | Audit of each library the benchmarks use, for runtime CPU dispatch and per-target code |
| [toolchain.md](toolchain.md) | The llvm-mingw toolchain, the LLVM libraries of the Compilation benchmark, rebuilding |
| [android.md](android.md) | How Android runs the benchmarks: static executables, TLS, ABIs, supported devices |
| [android-toolchain.md](android-toolchain.md) | Step by step: building the Android targets, their libraries and the app's native code |
| [mimalloc.md](mimalloc.md) | Replacing the system allocator with mimalloc on Windows (XP), Linux and Android |
| [reference-run.md](reference-run.md) | Measuring the base scores: the reference machine (i9-10900K), its frozen setup, the procedure and `scripts/reference/base-scores.py` |
| [scoring.md](scoring.md) | How a full run becomes scores, step by step: micro task timing, results, the geometric mean of ratios, the total, base scores and scale, what changes scores |
| [multi-thread-redesign.md](multi-thread-redesign.md) | Why the full run's multi-thread part is compilation (60 s, first) then Tiled 3D Ray Tracing (30 s): the fixed frame, tile layout and order, memory, image identity, durations, boost and order tests (2026-12-06/07) |
| [machine-runs/](machine-runs/) | Full runs on machines other than the reference: setup, spread and scaling (Ryzen 7 PRO 8840HS on Windows, Threadripper 1920X on Ubuntu, i9-10900K on Windows, on Linux with turbo on and under Wine, 2026-12-07/09) |
| [multi-thread-scoring.md](multi-thread-scoring.md) | How multi-thread results combine the threads: the harmonic mean, measurements of the unsynchronised thread windows |
| [single-thread-affinity.md](single-thread-affinity.md) | Final decision: single-thread benchmarks run without affinity everywhere; measurements; `elpida-affinity-test` |
| [virtualization-detection.md](virtualization-detection.md) | Detecting virtual machines: results from VMs are uploaded with a flag and left out of the statistics |
| [cpu-availability.md](cpu-availability.md) | Not uploading results from a restricted CPU (affinity, cpusets, quotas) on every platform |
| [known-issues.md](known-issues.md) | Open problems and remaining divergences |

## Raw data of the records

The measurement records (`spread-sweep-results/`, `reference-runs/`, `machine-runs/`, `affinity-results/` and
`base64-spread-results/`) keep their raw files (run results, logs, `perf` output, test inputs) in one `data.tar.xz` per
record, so they don't fill merge request diffs. READMEs, scripts, test programs, patches and short result tables stay as
plain files.

**Extract** a record's data in its own folder. The files land at the paths its README and scripts use:

```bash
cd docs/development/spread-sweep-results/<record>
tar -xJf data.tar.xz
```

Extract it before running a record's scripts: they read the raw files. A few scripts also read another record's files
(`../<other record>/...`), so extract that one too.

**Look without extracting:**

```bash
tar -tJf data.tar.xz                      # list the files
tar -xJOf data.tar.xz results.csv | less  # show one file
```

**Clean up** afterwards, so the extracted files don't get committed. Run this in the record's folder; it deletes exactly
the files that are in the archive, with any changes made to them:

```bash
tar -tJf data.tar.xz | grep -v '/$' | tr '\n' '\0' | xargs -0 rm -f --
```

**Add a new record:** write its README, then pack the raw files with paths relative to the record's folder, check the
archive, and commit it instead of the files:

```bash
tar -cJf data.tar.xz results.csv log full-*.json
tar -dJf data.tar.xz                      # no output: the archive matches the files
```
