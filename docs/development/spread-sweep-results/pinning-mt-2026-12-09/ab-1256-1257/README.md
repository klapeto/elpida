# CI build 1256 (unpinned) against 1257 (pinned), full runs on the 10900K, 2026-12-10

Why: the first full runs of build 1257 ([../ci-1257-full-run](../ci-1257-full-run/README.md)) scored C++ Compilation
multi-thread 1.2% below the base score. This checks whether pinning causes that under the reference settings.

**Setup:**
- 10900K on Linux, turbo off, `performance` governor, boot to text console, as in the reference procedure. Restored
  to turbo on and `powersave` afterwards.
- Booted 23 minutes before the start.
- Builds: CI `Package Cli (x86_64-linux-gnu)` of build 1256 (commit ee40d19e, the full run unpinned) and build 1257
  (commit 8f81e8f6, the full run pinned).
- [ab-run.sh](ab-run.sh): 4 rounds of one full run per build, alternating which goes first. 20:17:24-20:42:12 EET,
  all exit 0 ([runs.log](../data.tar.xz)). Results in `result-<build>-<round>.json`, table in [summary.txt](summary.txt).
- The wait loop on the PC started checking over ssh from 20:40:26, during the last run (1256, round 4). That run's
  multi-thread block, which comes first, had ended by then.

| Multi-thread | 1256 unpinned, median | 1257 pinned, median | Pinned / unpinned | Per round |
|---|---|---|---|---|
| C++ Compilation | 32.643 | 32.618 | 0.9992 | 1.0005, 1.0045, 0.9997, 0.9987 |
| Tiled 3D Ray Tracing | 38.381 M | 38.342 M | 0.9990 | 0.9987, 1.0052, 0.9962, 0.9991 |

- **Pinning changes nothing under the reference settings.** Both builds score as the base scores (compilation
  32.557, ray tracing 38.383 M), so the base scores stay valid with pinning.
- The 18 single-thread results: geometric mean 1257/1256 is 1.0034.
- **The earlier run's 1.2% low compilation result is not pinning.** That run started 4 minutes after boot; this one
  23 minutes after. What else differed was not looked into.
