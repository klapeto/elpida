# Reference run 2026-12-13 (in progress)

First reference session of the 20-benchmark set (20 single-thread and 4 multi-thread results). Procedure:
[../../reference-run.md](../../reference-run.md). Setup as in the setup record there (HP Z2 G5, i9-10900K, BIOS S50
01.04.17, microcode 0x100, kernel 7.0.0-43-generic, packages held, `drm_kms_helper.poll=0`, `multi-user.target`),
turbo off, `performance` governor. Build: CI package `Package Cli (x86_64-linux-gnu)` of commit b973fcc9 (pipeline
3190748513, build 1260). Script: [run-session.sh](run-session.sh).

## First session (01:09-02:34)

`reference-20261213.json` (01:10-01:52) and `reference-20261213b.json` (01:52-02:34), 10 runs each, about 4.2 minutes
per run; [session.log](session.log). The journal shows the hourly `cron` (01:17, 02:17) and status logins over ssh
at 02:31-02:34 (during the last run, a mistake: no logins until the end).

Five results spread above the expected 1% single-thread and 2% multi-thread: Spectrogram 11.65% (one run at 0.887),
parallel zlib single-thread 8.26% and multi-thread 6.04%, XML 5.64% (known), AES-256-GCM 4.79%; all others at most
2.13% (physics simulation). Investigated: [../../spread-sweep-results/dips-2026-12-13](../../spread-sweep-results/dips-2026-12-13/README.md).
The base scores were not written from this session.

## Rerun (from 13:07)

The same build and setup (the machine had been rebooted at 11:58; turbo and governor set again), no logins until the
end. Results to follow.
