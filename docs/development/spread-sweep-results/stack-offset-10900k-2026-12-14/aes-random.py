#!/usr/bin/env python3
# aes-random.sh's runs against the sweep's band: the sweep's padding p puts the stack start at S0 - p (S0: the start
# with no padding under setarch -R, measured: 140737488349680; padding 2000 measured at S0 - 2000), so a randomized
# run's stack start s corresponds to padding (S0 - s) mod 4096. Prints each run's equivalent padding, whether it is in
# the band (1712-2208), the sweep's result at that padding and the run's result over the sweep's median.
# Usage: aes-random.py DIR results.csv(of the sweep)
import csv, os, sys
S0 = 140737488349680
d, sweep = sys.argv[1], sys.argv[2]
sw = {int(r["pad"]): float(r["result"]) for r in csv.DictReader(open(sweep)) if r["benchmark"] == "aes"}
med = sorted(sw.values())[len(sw) // 2]
rows = []
for r in csv.DictReader(open(os.path.join(d, "results.csv"))):
    st = open(os.path.join(d, f"stat-{r['run']}.txt")).read()
    s = int(st[st.rindex(")") + 2:].split()[25])
    pad = (S0 - s) % 4096
    rows.append((float(r["result"]) / med, pad, 1712 <= pad <= 2208, sw.get(pad, float("nan")) / med, int(r["run"])))
for x, pad, band, pred, run in sorted(rows):
    print(f"run {run:2d}: {x:.4f}  padding {pad:4d}{'  BAND' if band else '      '}  sweep {pred:.4f}")
inb = [x for x, _, b, _, _ in rows if b]; out = [x for x, _, b, _, _ in rows if not b]
print(f"in band: {len(inb)} runs, {min(inb, default=0):.4f}-{max(inb, default=0):.4f}; outside: {len(out)} runs, "
      f"{min(out):.4f}-{max(out):.4f}")
