# mimalloc's fixed TLS slot on Windows (i9-10900K, 2026-12-09)

The per-function profile ([compilation-profile-t10900k-2026-12-08](../compilation-profile-t10900k-2026-12-08/README.md))
showed mimalloc's allocation fast path longer on Windows: `mi_new` finds the thread's heap with one `%fs:` load on
Linux (`MI_TLS_MODEL_LOCAL`) but through a `TlsAlloc` slot on Windows (`MI_TLS_MODEL_WIN32`, the default): load the
slot index from a global, scale it, load from `%gs:`, test for the expansion slot and branch. mimalloc v3's
`MI_TLS_MODEL_FIXED` (v2's `MI_WIN_USE_FIXED_TLS`) uses a fixed field of the TEB instead
(`ArbitraryUserPointer`, `%gs:0x28`, and `EnvironmentPointer` for the cached heap). This test measures what it gains.

## Builds

Both from the working tree at `d206e6a3`, built like CI in its Docker image
(`build-environment-x86_64-w64-mingw32:winxp-support`, the same `cmake` options as `ci/build.yml`, Release, Qt off),
target `compilation-benchmarks`, from a scratch copy of the tree. The copy's `src/Mimalloc/CMakeLists.txt` had a
test-only switch added at the end:

```cmake
if (TEST_MI_TLS_MODEL)
    target_compile_definitions(mimalloc PRIVATE MI_TLS_MODEL_${TEST_MI_TLS_MODEL}=1)
endif ()
```

- `base`: no switch (`MI_TLS_MODEL_WIN32`). Its `mi_new` is identical to CI build 1256's, at the same address.
  SHA-256 `a94d4c21…95af2`.
- `fixed`: `-DTEST_MI_TLS_MODEL=FIXED`. SHA-256 `46c92861…a4065`.

`mi_new`'s fast path, 19 instructions (base) against 17 (fixed); Linux has 14:

```
base:  movq _mi_theap_default_slot(%rip),%rax; leal (,%rax,8),%ecx; movq %gs:(%ecx),%rcx;
       cmpq $0x2f0,%rax; je <expansion slot>; ...; testq %rcx,%rcx; je <generic>; ...
fixed: movl $0x28,%eax; movq %gs:(%eax),%rcx; ...; testq %rcx,%rcx; je <generic>; ...
```

Neither build prints mimalloc's "fixed TLS slot is already in use" warning (stderr checked on both: one empty line,
the same). Only the CRT's `malloc` family is hooked (`src/Mimalloc/static.c`), so ntdll's loader, which writes
`ArbitraryUserPointer` while it maps a DLL, never calls into mimalloc.

## Runs

[variants.ps1](../../../../scripts/parity/compilation/variants.ps1) `mitls-ab wpr-pmc.wprp 6 10
base=…\base\compilation-benchmarks.exe fixed=…\fixed\compilation-benchmarks.exe`: C++ Compilation CopyInput, 10 s,
one thread (`--affinity=4`, core 2) and 20 threads (no affinity), 6 rounds, the variant order alternating, each run
recorded with WPR's counters ([wpr-pmc.wprp](../../../../scripts/parity/compilation/wpr-pmc.wprp)). Turbo on (the
default boost mode 2: nothing changed on the machine), nobody signed in, 120 s after the upload.
[variants-summary.py](../../../../scripts/parity/compilation/variants-summary.py) gives
[summary.txt](summary.txt) and [summary.csv](data.tar.xz); raw: [results.csv](data.tar.xz),
[wpr-pmc.txt](wpr-pmc.txt), [traces.tar.xz](traces.tar.xz).

| Threads | Variant | Result median (min–max) | Instructions per compile | IPC |
|---|---|---|---|---|
| 1 | base | 3.5546 (3.5533–3.5578) | 1632.0 M | 1.0674 |
| 1 | fixed | 3.5638 (3.5604–3.5699) | 1626.7 M | 1.0690 |
| 20 | base | 39.261 (39.095–39.939) | 1675.3 M | 0.6301 |
| 20 | fixed | 39.244 (39.012–39.826) | 1676.4 M | 0.6281 |

- **One thread: +0.26%** (fixed / base 1.0026), every round faster (1.0011–1.0046), the ranges do not overlap.
  Instructions per compile −0.33% (−5.3 M), IPC +0.16%.
- **20 threads: no measurable change** (0.9996; per round 0.994–1.012, the run-to-run spread at 20 threads is larger
  than the effect).

## Conclusion

The fixed slot removes about 5 M of the ~111 M instructions per compile Windows runs over Linux (about 5% of that
gap) and gives +0.26% at one thread, nothing visible at 20 threads. The allocator's TLS access is a real but small
part of the Windows gap; the rest is in the compiler's own code (the profile's conclusion).

**Decision (2026-12-09): not worth it; Windows keeps mimalloc's default `MI_TLS_MODEL_WIN32`.** The gain is +0.26% at one
thread only, and against it: the two TEB fields are undocumented as free for applications (mimalloc calls them
"seemingly unused"), it does not work with two mimalloc instances in a process, and `ArbitraryUserPointer` is written
by the loader while it maps a DLL.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
