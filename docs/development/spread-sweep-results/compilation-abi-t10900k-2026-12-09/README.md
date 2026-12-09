# C++ Compilation: what the Windows calling convention costs (i9-10900K, 2026-12-09)

Why: the Windows build of C++ Compilation runs 5–7% more instructions per compile than the Linux build, spread over
LLVM and Clang ([compilation-profile-t10900k-2026-12-08](../compilation-profile-t10900k-2026-12-08/README.md)), and
under Wine that code costs a constant 2.5–2.8% at every thread count
([compilation-threads-wine-t10900k-2026-12-09](../compilation-threads-wine-t10900k-2026-12-09/README.md)). The
question: is it the x64 calling convention (Microsoft x64 on Windows, System V on Linux)?

## Method

Both builds on the same machine and OS: the Linux build natively and the Windows build under Wine, where its code
runs natively at its preferred base (0x140000000), so a sampled address is an address in the `.exe`. `perf record`
with precise (PEBS) samples, which give the exact address of the retired instruction (no skid), of four events,
user mode, every 100,003 events: retired instructions, near calls, loads, stores. The disassembly of the binary at
each sampled address says what was retired.

- Setup: Ubuntu 26.04.1, turbo on, `powersave` (the defaults; instruction counts do not depend on the clock),
  `perf_event_paranoid` -1 for the test (4 before and after), CI build 1256 (both packages SHA-256 checked, the same
  files locally), Wine 10.0 Staging with a persistent `wineserver` (stopped after). Single thread (`--affinity=2`
  under `taskset -c 2`), CopyInput, 10 s, 3 rounds, alternating which build runs first, 12:51–12:52 local time.
- [abi-record.sh](../../../../scripts/parity/compilation/abi-record.sh) `~/abi 3 10` recorded; the aggregated
  samples are in [samples.tar.xz](samples.tar.xz) (`samples/`, extract it to rerun the classifier; `<system>-<round>.txt`: count, event, address, symbol+offset, dso;
  `results.csv`).
- [abi-classify.py](../../../../scripts/parity/compilation/abi-classify.py) classified them:
  [classify.txt](classify.txt). Only samples in the benchmark executable's own code count (Linux: the binary; Windows:
  the image's range), and Linux addresses are rebased to link-time addresses with the binary's symbols. Events per
  compile are samples x 100,003 / (result x 10 s); the three rounds agree within 0.3%.

The categories that exist only because of the calling convention:

| Category | Why it differs |
|---|---|
| push/pop `rsi`, `rdi` | callee-saved on Windows, argument registers on System V |
| `xmm6`–`xmm15` save/restore | callee-saved on Windows, not on System V |
| Stack probe (`___chkstk_ms`) | Windows needs one for frames over 4 KiB |
| `rsp` adjust (`sub`/`add rsp`) | Windows reserves 32 bytes of home space for every call; System V has a 128-byte red zone, so leaf functions need no frame |
| `lea` stack → argument register | passing a struct by reference to a stack copy |
| 16-byte SSE moves | 16-byte struct copies (Windows passes structs over 8 bytes through memory) |

## Results (millions per compile)

| | Linux | Windows | W − L | Share of the gap |
|---|---|---|---|---|
| **Instructions** | **1543.7** | **1630.2** | **+86.5 (+5.6%)** | 100% |
| push/pop `rsi`, `rdi` | 0.0 | 79.3 | +79.3 | 91.7% |
| push/pop other registers | 166.6 | 127.7 | −39.0 | −45.1% |
| `rsp` adjust | 26.4 | 40.0 | +13.6 | 15.8% |
| `xmm6`–`xmm15` save/restore | 0.0 | 3.9 | +3.9 | 4.5% |
| Stack probe | 0.0 | 1.2 | +1.2 | 1.4% |
| `lea` stack → argument | 6.7 | 7.6 | +0.9 | 1.0% |
| 16-byte SSE moves | 28.2 | 40.4 | +12.2 | 14.1% |
| Calls, returns | 89.8 | 85.9 | −3.9 | −4.5% |
| Outside the executable (Wine's DLLs) | 0.3 | 3.4 | +3.0 | 3.5% |
| Other | 1225.9 | 1244.1 | +18.1 | 21.0% |
| **Near calls** (event) | 33.0 | 33.5 | +0.5 (+1.5%) | |
| **Loads** | 390.7 | 421.5 | +30.8 (+7.9%) | |
| **Stores** | 242.1 | 265.5 | +23.4 (+9.7%) | |

- **The calling convention is the main cause.** The register saves, frame setup, stack probes and stack-address
  arguments that only the Windows ABI needs add +60 M instructions per compile, **69% of the gap**. Windows pushes
  and pops `rsi` and `rdi` in most non-leaf functions (+79 M) and, with two more callee-saved registers, pushes fewer
  of the others (−39 M), so the net is +40 M. Every call needs the 32-byte home space, so more functions set up a
  frame (+14 M).
- **The 16-byte moves add another 14%, probably also the ABI.** Most of the increase is 16-byte loads from heap
  objects (+11.4 M) and stores to stack slots (+2.8 M): the shape of copying a 16-byte struct (`StringRef`,
  `ArrayRef`, `SDValue`, ...) into a temporary to pass it by reference. Not proven per instance.
- **Both builds make the same calls** (33.0 against 33.5 M near calls per compile): they inline the same way, and
  the extra instructions are inside the same calls, not more of them.
- **The rest (21%, +18 M)** is spread over the compiler; it includes mimalloc's TLS slot lookup on Windows (about
  5 M, [mimalloc-fixed-tls-t10900k-2026-12-09](../mimalloc-fixed-tls-t10900k-2026-12-09/README.md)). By function, the
  50 largest increases add up to +41 M of the +86.5 M and it takes about 1000 functions to cover the gap: no hot spot
  doing different work. (`FoldingSetBase::FindNodeOrInsertPos` is +21% here; the +75% of the earlier, non-precise
  sampling on Windows was mostly noise and skid.)
- Loads and stores: +20 M pops and pushes of the extra saves account for most of the extra stack traffic; Windows
  spills less otherwise (its non-push stack loads are lower), which is the other side of having more callee-saved
  registers.

## Check with unbiased instruction sampling

Precise sampling of `instructions:upp` on Intel can favour some instructions; `INST_RETIRED.PREC_DIST`
(`instructions:uppp`) does not. Rerun of the instruction samples alone with it (`EVENTS=instructions:uppp
abi-record.sh ~/abi-pd 2 10`, 2 rounds, `perf_event_paranoid` -1 again and 4 after): [samples-prec-dist.tar.xz](samples-prec-dist.tar.xz),
[classify-prec-dist.txt](classify-prec-dist.txt). Every category within about 1 M per compile of the first run:
instructions +81.3 M (+5.3%), push/pop `rsi`, `rdi` +77.9, other registers −39.8, `rsp` adjust +13.9, `xmm6`–`xmm15`
+3.9, stack probe +1.2, `lea` +1.0, 16-byte moves +12.3, other +14.5. The ABI-only categories are 72% of the gap
here (69% above).

One inconsistency remains in both runs: the samples classified as `call` instructions give 53 M calls per compile,
the `br_inst_retired.near_call` event 33 M. It is the same on both builds (calls 52.7 against 52.3 M, the event 33.0
against 33.5 M), so the comparison holds, but one of the two absolute numbers is wrong.

## Conclusion

Verified: the Windows build's extra instructions in C++ Compilation come from the Windows x64 calling convention. At
least 69% are instructions only that convention needs (saving `rsi`, `rdi` and `xmm6`–`xmm15`, home space frames,
stack probes), about 14% more are most likely its struct passing, about 6% is mimalloc's TLS, and the rest is spread
thin. The two builds inline the same way and make the same calls. Nothing in the benchmark can remove this: the
source is the same on both, and the convention is the platform's.
