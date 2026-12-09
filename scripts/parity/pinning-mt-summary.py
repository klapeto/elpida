#!/usr/bin/env python3
"""Summary of pinning-mt.sh or pinning-bg.sh: per (background,) benchmark and variant the median, spread (max - min
over the median) and CV, then pinned / unpinned (medians) and the per-round ratios (each round has one block of each
variant). With pinning-bg.sh results (a background column) it also prints each variant's median under each background
against its median with none.
Usage: pinning-mt-summary.py results.csv
"""
import collections
import csv
import statistics
import sys


def main():
    values = collections.defaultdict(dict)
    for row in csv.DictReader(open(sys.argv[1])):
        values[(row.get("background", ""), row["benchmark"], row["variant"])][int(row["run"])] = float(row["result"])
    medians = {}
    for background, benchmark in dict.fromkeys((g, b) for g, b, _ in values):
        label = f"{background + ' ' if background else ''}{benchmark}"
        for variant in ("unpinned", "pinned"):
            runs = values[(background, benchmark, variant)]
            v = list(runs.values())
            m = statistics.median(v)
            medians[(background, benchmark, variant)] = m
            print(f"{label:12s} {variant:9s} median {m:12.6g}  spread {100 * (max(v) - min(v)) / m:5.2f}%"
                  f"  cv {100 * statistics.pstdev(v) / statistics.mean(v):5.2f}%  runs " +
                  " ".join(f"{x / m:.3f}" for _, x in sorted(runs.items())))
        pinned, unpinned = values[(background, benchmark, "pinned")], values[(background, benchmark, "unpinned")]
        ratios = [pinned[r] / unpinned[r] for r in sorted(pinned) if r in unpinned]
        print(f"{label:12s} pinned / unpinned "
              f"{medians[(background, benchmark, 'pinned')] / medians[(background, benchmark, 'unpinned')]:.4f}"
              "  per round " + " ".join(f"{x:.4f}" for x in ratios) + "\n")
    if any(g == "none" for g, _, _ in values):
        print("against no background (median / median with none)")
        for background, benchmark in dict.fromkeys((g, b) for g, b, _ in values):
            if background != "none":
                print(f"{background + ' ' + benchmark:22s} " + "  ".join(
                    f"{v} {medians[(background, benchmark, v)] / medians[('none', benchmark, v)]:.4f}"
                    for v in ("unpinned", "pinned")))


if __name__ == "__main__":
    main()
