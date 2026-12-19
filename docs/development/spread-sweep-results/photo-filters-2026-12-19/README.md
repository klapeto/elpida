# Photo filters spread: physical page placement in L2 (2026-12-19)

Photo filters spread 7-8% single-thread in [cache-offset-2026-12-19](../cache-offset-2026-12-19/README.md) with the
kernel's layout, the main stack and mimalloc's cache offset all fixed, so the cause had to be outside the virtual
layout. XML Parsing spread as much there; it is the control here, its spread being the 10900K's branch-predictor
episodes ([run-to-run-spread.md](../../run-to-run-spread.md#xml-parsing-misprediction-episodes-2026-12-03), closed
2026-12-06).

## Hypothesis

The vertical pass of `PhotoFiltersTask::BlurAndSharpen` reads 13 rows of the float strip at a time (`Radius` 6), each a
row of 1024 RGBA floats = 16 KB apart. The 10900K's L2 (256 KB, 4-way, 1024 sets) indexes sets with address bits 6-15.
Rows 16 KB apart share bits 6-13, so their L2 set is chosen by bits 14-15, and those are bits of the **physical**
page. With 4 KB pages each row's page is placed by the kernel anew in every run, so how many of the 13 rows (and the
other streams) land in the same sets is a lottery per run; with 2 MB pages bits 12-20 are the virtual ones and fixed.
Elpida builds mimalloc with `MI_DEFAULT_ALLOW_THP=0`, which turns transparent huge pages off for the whole process
([code-parity.md](../../code-parity.md#transparent-huge-pages)), so a shipped run always gets 4 KB pages.

## Setup

- 10900K, turbo off, `performance` governor, `perf_event_paranoid` 0; `cron.service`, `anacron.timer`, `man-db.timer`,
  `systemd-tmpfiles-clean.timer` stopped (all restored afterwards).
- One test build (not in the repository): the tree at 8cc28569 with the staged changes, x86_64-linux-gnu CI image
  (`scripts/docker/ci-build.sh x86_64-linux-gnu -DELPIDA_MIMALLOC_ALLOW_ENVIRONMENT=ON`), so mimalloc reads
  `MIMALLOC_ALLOW_THP`. The shipped build ignores it (`MI_NO_GETENV`), which is why a first try with the
  cache-offset builds got no huge pages. Both modes run the same binary, so code placement is identical.
- [run.sh](run.sh) `env/Benchmarks thpout 30`, as root: 30 rounds; in each, Photo filters and XML once per mode, the
  order alternating per round:
  - **4k**: system THP `madvise` (the box's setting), `MIMALLOC_ALLOW_THP=0`: as shipped;
  - **thp**: system THP `always`, `MIMALLOC_ALLOW_THP=1`.

  Each run: `env -i`, `setarch -R`, `taskset -c 2`, `--affinity=2`, `--microtask-duration=5`, `perf stat` for
  instructions, cycles, `l1d.replacement`, `l2_rqsts.miss`, `cycle_activity.stalls_l2_miss`,
  `dtlb_load_misses.walk_completed` (user mode), and `thp_fault_alloc` from `/proc/vmstat` around the run.
- Data: [data.tar.xz](data.tar.xz) (`thpout/results.csv`, `thp.log`); [summary.py](summary.py) →
  [summary.txt](summary.txt). 18:29-18:44.

## Results

Rates per 1000 instructions (medians); correlation is each run's rate against its result.

| Benchmark | Pages | Spread | <0.99 | Lowest | L2 misses | Corr. L2 misses | Huge pages |
|---|---|---|---|---|---|---|---|
| Photo filters | 4k | 5.87% | 4 | 0.942 | 2.16 | **−0.97** | 0 |
| Photo filters | thp | **0.83%** | 0 | 0.998 | 2.18 | +0.31 | 9 |
| XML Parsing | 4k | 3.84% | 11 | 0.973 | 3.98 | −0.00 | 0 |
| XML Parsing | thp | 4.21% | 7 | 0.966 | 5.39 | +0.50 | 2 |

Photo filters' slowest 4k runs (result / L2 misses per 1000 instructions / share of cycles stalled on an L2 miss):
0.942 / 13.09 / 2.02%, 0.946 / 13.52 / 1.98%, 0.961 / 6.52 / 1.02%, 0.982 / 4.23 / 0.56%, 0.991 / 3.02 / 0.30%;
normal runs 2.1-2.2 / 0.10%. With huge pages every run is at 2.1-2.2 and 0.09-0.13%.

## Findings

- **Photo filters' spread is the physical placement of its pages in L2.** With 4 KB pages, a few runs get 2-6 times
  the L2 misses and lose up to 6%; the L2 misses and the result move together (−0.97). With 2 MB pages the spread
  falls from 5.9% to 0.8% and the L2 misses no longer vary. TLB walks are negligible in both modes (0.0014 per 1000
  instructions with 4 KB pages), so the gain is the fixed placement, not fewer TLB misses. It only lowers runs: the
  4k and thp medians are within 0.5%.
- It is not visible with `setarch -R` or any virtual layout control, and is not mimalloc's doing: the kernel chooses
  the physical pages. Any CPU whose L2 sets use bits above 12 has it, at different odds for each L2 geometry.
- **XML is unchanged** with huge pages (3.8% / 4.2%), and its L2 misses do not track the result: its spread is the
  predictor episodes, as recorded.
- Options were: accept it (base scores are medians, and the low runs are a minority: 4 of 30 below 0.99 here); allow
  THP (undoes the parity decision of code-parity.md, and results would then depend on each machine's THP setting); or
  change the filter's access pattern so fewer rows are live at once (changes the benchmark).
- **Decision (2026-12-19): accepted.** Photo filters and the THP setting stay as they are; a layout lottery like the
  others accepted on 2026-12-14.
