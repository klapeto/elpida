# Reference run: measuring the base scores

Every full-run benchmark has a single-thread and a multi-thread base score in
`apps/Application/BenchmarkBaseScores.hpp`. A result's score is the geometric mean of result / base score over the
benchmarks (`apps/Shared/ScoreCalculator.cpp`), and the total score is the square root of single-thread times
multi-thread. The base scores come from one machine, the reference machine, measured with the procedure below.

## What the reference does and does not decide

With a geometric mean, the ratio of two machines' scores is the geometric mean of their per-benchmark ratios: the base
scores cancel out. **The reference machine only sets the scale** (what a score of 1000 means). It cannot change how two
CPUs compare or how much each benchmark weighs. Uploaded results keep the raw per-benchmark results, so scores can be
recomputed if the reference ever changes.

What matters in a reference machine is therefore:

1. **Low noise.** Each base score carries the reference run's measurement error into every result.
2. **Availability.** Base scores must be measured again whenever a benchmark changes, on the same machine and setup.
3. **A typical, untuned system.** Stock firmware and the build CI ships.

## The reference machine

HP Z2 Tower G5 Workstation with an Intel Core i9-10900K (10 cores, 20 threads), chosen on 2026-11-19. Stock HP firmware:
Intel's default power limits, no multi-core enhancement or overclocking options, memory at its JEDEC speed (no XMP).
Its run-to-run spread in full runs is at most 0.3% single-thread and about 1.5% multi-thread (three full runs of CI build 1246, 2026-11-19).

At its default settings (turbo on) the reference machine scores about 1373 single-thread, 1194 multi-thread and 1279
total, not 1000 ([2026-12-25](machine-runs/2026-12-25-10900k-linux-turbo-on/README.md), the final set; 1374, 1229 and
1299 on [2026-12-08](machine-runs/2026-12-08-10900k-linux-turbo-on/README.md) with two multi-thread benchmarks;
1380, 1250 and 1310 with the earlier full run,
[2026-12-04](reference-runs/2026-12-04/README.md#the-reference-machine-at-its-default-settings)).
Single-thread is the clock ratio (5.1 / 3.7 GHz). Multi-thread with turbo depends on the power limit (PL1: 125 W with a 56 s time
window, measured with `scripts/reference/power-log.sh`), so on the order
of the benchmarks, how long the machine has been loaded and its cooling.
Pauses between runs change this little (1310 total without pauses, 1320 with 3-minute pauses): the last
multi-thread benchmarks of a run never get all-core turbo on this machine
([pauses between runs](reference-runs/2026-12-04/README.md#pauses-between-runs-2026-12-05)).

**Decision (2026-12-05): base scores are measured with turbo off.** The base scores cancel in every comparison between
machines, so turbo only changes the scale (what 1.0 means) and whether that scale stays the same when the base scores are
measured again. With turbo off every core runs at 3.7 GHz, single-thread and multi-thread: in a power log of a reference
run the multi-thread benchmarks drew 56-81 W (PL1 is 125 W) at up to 52 °C, so no power or thermal limit is reached and
a base score depends only on the benchmark's code
([power log](reference-runs/2026-12-04/README.md#power-log-2026-12-05)). With turbo on, a multi-thread base score would
depend on the benchmark's position in the run (adding or reordering benchmarks or changing the micro task duration
would move later ones by up to 8%), on the time idle before the run and on cooling (97 °C reached). The reference
machine scoring about 1310 at its default settings is the price.

**Scale (2026-12-05): scores are multiplied by 1000** (`ScoreCalculator::ScoreScale`): the reference machine with turbo
off scores 1000, an E5200 about 150. Scores are shown as whole numbers; the run-to-run spread (0.1-2%) is 1-20 points.
The constant changes no comparison. A `double` holds every integer exactly up to 2^53 (about 9 x 10^15), seven million
million times today's scores, and keeps 16 significant digits beyond that. The ratios in the reference-run records
(result / base score) are scores / 1000.

Record of the setup (keep it current; a change here means measuring the base scores again):

| Item | Value |
|---|---|
| Board / firmware | HP 8750, BIOS S50 Ver. 01.04.17 (2024-06-26) |
| CPU microcode | 0x100 |
| Memory | 64 GB DDR4 Dual channel @ 2933 MT/s|
| OS | Ubuntu 26.04.1 LTS, kernel 7.0.0-43-generic, `intel_pstate` driver |
| Turbo | off for reference runs |
| Held packages | `linux-image-generic`, `linux-headers-generic`, `linux-image-7.0.0-43-generic`, `intel-microcode` (`apt-mark showhold`) |
| Boot target | `multi-user.target` (no display manager) |
| Kernel command line | `drm_kms_helper.poll=0` added to `GRUB_CMDLINE_LINUX_DEFAULT` (2026-12-06): no display connector polling. With no monitor attached the i915 driver polled every few seconds for tens of ms on one CPU, lowering a single-thread result by up to 1.5% in about one run in five ([run-to-run-spread.md](run-to-run-spread.md#matrix-inverse-the-low-runs-2026-12-06)). The 2026-12-05 base scores were measured with polling on (medians, not affected beyond their spread) |
| Disabled (2026-12-05) | `unattended-upgrades`; timers `apt-daily`, `apt-daily-upgrade`, `fwupd-refresh`, `update-notifier-download`, `motd-news`, `sysstat-collect`, `sysstat-summary`, `sysstat-rotate`; services and sockets `snapd`, `cups`, `cups-browsed`, `avahi-daemon`, `bluetooth`, `ModemManager`, `fwupd`; user timers `ubuntu-insights-collect`, `ubuntu-insights-upload` (2026-12-06, `sudo systemctl --global disable`: the upload ran during the 2026-12-06 spread test). **`snapd` masked (2026-12-13):** `snapd.seeded.service` (still enabled) had started it at every boot since at least 2026-12-11, and it had refreshed itself 80 s before the second 2026-12-13 session (no effect on the results, [reference-runs/2026-12-13](reference-runs/2026-12-13/README.md)). Now masked: `snapd` (service and socket), `snapd.seeded`, `snapd.autoimport`, `snapd.core-fixup`, `snapd.recovery-chooser-trigger`, `snapd.snap-repair` (timer and service); globally for users `snapd.session-agent` (socket and service). Disabled (snap-installed units in `/etc/systemd`, which cannot be masked): `snap.hwctl.hwctl-daemon.hwctl-socket`; for users `snap.firmware-updater.firmware-notifier.timer`, `snap.prompting-client.daemon`, `snap.snapd-desktop-integration` (also the user's own `~/.config` enablement of `prompting-client`). Snap auto-refresh also held (`snap refresh --hold`). After a reboot no snap process runs. Snap mounts, `snapd.apparmor` and `snapd.system-shutdown` (one-shot helpers, no daemon) are left **`dpkg-db-backup.timer` and `logrotate.timer` disabled (2026-12-18)**: they would have fallen inside the 2026-12-18 session. This is a test machine: a timer due during a session is disabled, not waited for |
| Left running | `thermald` (stock; the power limits read Intel's defaults, 125 W / 250 W / 56 s) the user timer `launchpadlib-cache-clean` (skips: no cache), and the housekeeping timers (`anacron`, `man-db`, `fstrim`, `e2scrub_all`, `systemd-tmpfiles-clean`, `update-notifier-motd`) |

Keep the machine frozen: no BIOS or microcode updates and no automatic upgrades, unless the base scores are measured
again afterwards. Until 2026-12-05 the holds described here had not been applied and unattended upgrades were on (they
ran on 2026-11-13, -15, -17 and -20, without changing the kernel or the microcode: still 7.0.0-43 and 0x100). Now:

```
sudo apt-mark hold linux-image-generic linux-headers-generic linux-image-7.0.0-43-generic intel-microcode
sudo snap refresh --hold
sudo systemctl mask snapd.service snapd.socket snapd.seeded.service snapd.autoimport.service snapd.core-fixup.service \
    snapd.recovery-chooser-trigger.service snapd.snap-repair.timer snapd.snap-repair.service
sudo systemctl --global mask snapd.session-agent.socket snapd.session-agent.service
sudo systemctl disable snap.hwctl.hwctl-daemon.hwctl-socket.socket
sudo systemctl --global disable snap.firmware-updater.firmware-notifier.timer snap.prompting-client.daemon.service \
    snap.snapd-desktop-integration.snapd-desktop-integration.service
sudo systemctl disable --now unattended-upgrades apt-daily.timer apt-daily-upgrade.timer fwupd-refresh.timer \
    update-notifier-download.timer motd-news.timer dpkg-db-backup.timer logrotate.timer
```
 Microcode updates have changed CPU performance before (for example
the Downfall mitigation on this CPU generation).

The benchmarks are statically linked with our own C library, allocator and C++ library, so the OS only reaches the
measurement through the kernel (scheduler, frequency driver, mitigations). Another Ubuntu version on this machine
should give the same base scores within the spread; check that with one set of runs before switching.

## When to measure again

- A full-run benchmark changes: its code, its input, its configuration in `apps/Application/FullBenchmarkInstances/`,
  or the code it calls (musl-lite, mimalloc, libc++, third-party libraries).
- The compiler, its flags or the toolchain changes.
- Anything in the setup record above changes.

Measure all benchmarks in the same session even if only one changed, so all base scores share one setup.
While Elpida is in beta, changed base scores do not need a benchmarks version bump (`ELPIDA_BENCHMARKS_VERSION_*` in
`cmake-modules/GetElpidaVersion.cmake`).

## Procedure

1. **Build.** Use the CI package of the commit (`Package Cli (x86_64-linux-gnu)`), not a local build, so the base
   scores come from the binaries users run.
2. **Turn turbo off.** In the BIOS, or until the next reboot:
   `echo 1 | sudo tee /sys/devices/system/cpu/intel_pstate/no_turbo`. Check that
   `/sys/devices/system/cpu/intel_pstate/no_turbo` reads 1.
3. **Set the performance governor** (until the next reboot): `sudo cpupower frequency-set -g performance`.
4. **Make the machine idle.** Log out of the desktop and stop the display manager (`sudo systemctl stop gdm`): the
   GNOME greeter's `gnome-shell` disturbs runs. Run over ssh or on a text console. No other users or jobs; check `uptime`
   shows a load near 0 before starting. The reference machine boots to a text console
   (`sudo systemctl set-default multi-user.target`), so the display manager is not running after a reboot.
   Check `systemctl list-timers` (and `systemctl --user list-timers`): disable any timer due during the session (about 43 minutes per 10 runs on the 10900K with the 21-benchmark set) and start, rather than waiting for it; do not log in to the machine while it runs (an ssh login starts a user session on some CPU);
   `anacron` fires every hour but runs its daily jobs only once a day. `apt-mark showhold` must list the held packages
   of the setup record, and `/proc/cmdline` must contain `drm_kms_helper.poll=0`.
5. **Run** full runs, 10 per CLI invocation, until there are at least 20 (the 2026-12-18 base scores come from 40, one
   session of four invocations):

   ```
   ./elpida-cli --iterations=10 --format=json --quiet --output=reference-$(date +%Y%m%d).json
   ```

   Leave everything else at its default (no affinity, default concurrency): the base scores must come from the same
   settings users run with.
6. **Check the spread.**
   `python3 scripts/reference/base-scores.py reference-*.json` (all the files of the session) prints the median and the spread
   ((max - min) / median) of every benchmark. Expect at most about 1% single-thread and 2% multi-thread. If a benchmark is
   far above that, look for the cause (a background job, thermal limits) and run again rather than accept it.
7. **Write the base scores.**
   `python3 scripts/reference/base-scores.py --write reference-*.json` replaces the 26 base scores (21 single-thread,
   5 multi-thread) in `apps/Application/BenchmarkBaseScores.hpp` with the medians; the unused multi-thread entries of
   the single-thread-only benchmarks are left as they are. This is the only place to change: the Android app and
   the website get the base scores from the info dumpers (`apps/BackEndInfoDumper` writes `baseScore`), which read this
   header.
8. **Keep the evidence.** Commit the result files and the script's table under `docs/development/reference-runs/` with
   the date, together with the setup record above. Pack the result files in the record's `data.tar.xz`
   ([README.md](README.md#raw-data-of-the-records)).
9. **Restore the machine** (turbo on, default governor) or reboot.
