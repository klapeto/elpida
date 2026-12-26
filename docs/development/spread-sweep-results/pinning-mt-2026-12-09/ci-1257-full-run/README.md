# CI build 1257 (pinning in the full run) on the 10900K, 2026-12-10

Why: check that the CI build of commit 8f81e8f6 (pipeline 3181772038, `Package Cli (x86_64-linux-gnu)`, build 1257)
pins the full run's multi-thread benchmarks, and compare its scores with the base scores of
[reference-runs/2026-12-07](../../../reference-runs/2026-12-07/README.md) (build 1255, unpinned).

**Setup:**
- 10900K on Linux, set as in the reference procedure: turbo off, `performance` governor, boot to text console, no
  logins during the run. Restored to turbo on and `powersave` afterwards.
- The machine had been booted 4 minutes before (the reference session: hours after boot).
- [run.sh](run.sh): `elpida-cli --iterations=3`, 19:58:23-20:07:34 EET, exit 0. Result in [result.json](../data.tar.xz),
  table in [scores.txt](scores.txt).
- No timer ran during the run (`systemd-tmpfiles-clean` was due at 20:09, after the end).
- run.sh also sampled the benchmark threads' affinity, but its `pgrep -f 'Benchmarks/...'` matched nothing: the
  CLI starts the benchmarks by bare name (`compilation-benchmarks ...`). Its empty log was dropped.

**Pinning check:** [probe.sh](probe.sh) starts the CLI and reads every task's `Cpus_allowed_list` of its child
process each second for 40 s, then stops it (turbo on, `powersave`, 20:13). From 8 s in, `compilation-benchmarks`
runs with `--pin-threads`. All its tasks but the main thread (0-19) are bound to one CPU, two per CPU on all 20 CPUs,
as in the earlier pinned runs.

**Multi-thread scores:**

| Benchmark | Runs 1-3 | Median | Base score (20 runs, min-max) | Median / base |
|---|---|---|---|---|
| C++ Compilation | 31.933, 32.250, 32.170 | 32.170 | 32.557 (32.32-32.72) | 0.988 |
| Tiled 3D Ray Tracing | 38.316 M, 38.317 M, 38.308 M | 38.316 M | 38.383 M | 0.998 |

- **C++ Compilation multi-thread is 1.2% below the base score, and all 3 runs are below the lowest of the reference's
  20 runs.** Ray tracing is within its spread, and single-thread compilation is 2.609 against 2.605.
- **The cause is not established.**
  - The pinning measurements (+0.1% on this machine) used turbo on and `powersave`; pinning with turbo off and
    `performance`, as here, has not been measured.
  - Other differences from the reference: 4 minutes after boot, another day, build 1257 against 1255.
  - Settling it needs build 1256 (unpinned) and 1257 alternating in one session.

**Follow-up:** 1256 and 1257 alternating in one session ([../ab-1256-1257](../ab-1256-1257/README.md)) score the
same, at the base scores (pinned/unpinned 0.9992 compilation, 0.9990 ray tracing). So the low result here is not
pinning.
