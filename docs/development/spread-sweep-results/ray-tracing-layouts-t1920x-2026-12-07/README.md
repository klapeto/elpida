# Tiled 3D Ray Tracing across core layouts, Threadripper 1920X (2026-12-07)

Why: the 1920X is the first test machine with separate L3 groups (4 CCX of 3 cores, 2 per die). Tiled ray tracing's
threads share one atomic tile counter and per-tile busy flags; this checks what sharing them across CCXs and dies
costs.

Setup: the 1920X with boost off (3.49 GHz), `performance` governor, CI build 1256, nobody logged in. CPUs 0–11 are one
per core, 12–23 their siblings; CCX: 0–2, 3–5 (die 0), 6–8, 9–11 (die 1). Script:
[scripts/parity/ray-tracing/layout-scaling.sh](../../../../scripts/parity/ray-tracing/layout-scaling.sh)
`~/layouts 5 10 st=2 ccx3=0,1,2 spread3=0,3,6 die6=0,1,2,3,4,5 dies6=0,1,2,6,7,8 cores12=0,...,11 smt6=0,1,2,12,13,14 all=all`
from the package's `bin`: 5 rounds of 10 s, layout order rotated per round. A layout limits the process to its CPUs
(`--affinity`, threads not pinned individually); `all` runs without affinity, as the full run; `st` is
single-thread on CPU 2. Files: `results.csv`, `layouts.txt`.

| Layout | CPUs | Threads | Median (rays/s) | Spread | Speedup | Per thread |
|---|---|---|---|---|---|---|
| st | 2 | 1 | 2984796 | 1.45% | 1.00 | 1.000 |
| ccx3 | one CCX | 3 | 8958761 | 0.05% | 3.00 | 1.000 |
| spread3 | one core in 3 CCXs, both dies | 3 | 8746812 | 2.75% | 2.93 | 0.977 |
| die6 | one die (2 CCX) | 6 | 17914286 | 0.03% | 6.00 | 1.000 |
| dies6 | one CCX in each die | 6 | 17901216 | 2.38% | 6.00 | 1.000 |
| smt6 | 3 cores and their siblings | 6 | 11358646 | 0.05% | 3.81 | 0.634 |
| cores12 | one per core | 12 | 35574552 | 1.20% | 11.92 | 0.993 |
| all | all, no affinity | 24 | 45383298 | 1.32% | 15.20 | 0.634 |

- Scaling is linear within a CCX and within a die (per thread 1.000), and 0.993 over all 12 cores.
- Sharing the counter across CCXs costs at most about 2.5%, and not in every run: spread3 is either 8.95 M (as ccx3)
  or 8.71–8.75 M; dies6 has one run 2.4% low, the others equal die6. Across dies costs no more than across CCXs in
  one die (die6 equals dies6).
- SMT adds 27% per core (smt6 3.81 on 3 cores; all 15.20 on 12 cores, 1.267 per core).
- The single low points (st run 2, 1.4%; all run 5, 1.2%) are single runs.

The tile counter and busy flags are not a scaling problem on this layout.

## Raw data

The raw files of this record are in [data.tar.xz](data.tar.xz). To use them, extract it in this folder with
`tar -xJf data.tar.xz` ([details](../../README.md#raw-data-of-the-records)).
