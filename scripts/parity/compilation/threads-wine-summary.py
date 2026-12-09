#!/usr/bin/env python3
"""Summary of threads-wine.sh (Linux build natively and Windows build under Wine, interleaved), next to a real
Windows / Linux run of threads.ps1 / threads.sh at the same settings: medians per layout, Wine / Linux, Windows /
Linux, and the share of the real Windows gap that Wine reproduces ((1 - Wine/Linux) / (1 - Windows/Linux)).
Usage: threads-wine-summary.py wine-results.csv windows-results.csv linux-results.csv
"""
import collections
import csv
import statistics
import sys


def medians(path, system_column):
    values = collections.defaultdict(list)
    for row in csv.DictReader(open(path)):
        if row["result"]:
            values[(row["system"] if system_column else None, row["layout"])].append(float(row["result"]))
    return values


def main():
    wine = medians(sys.argv[1], True)
    windows, linux = medians(sys.argv[2], False), medians(sys.argv[3], False)
    layouts = list(dict.fromkeys(layout for _, layout in wine))
    print(f"{'layout':6s} {'Linux':>8s} {'spread':>7s} {'Wine':>8s} {'spread':>7s} {'Wine/L':>7s}   "
          f"{'Linux':>8s} {'Windows':>8s} {'Win/L':>7s}  {'Wine share of the Windows gap':>29s}")
    for layout in layouts:
        a, b = wine[("linux", layout)], wine[("wine", layout)]
        ma, mb = statistics.median(a), statistics.median(b)
        rl, rw = statistics.median(linux[(None, layout)]), statistics.median(windows[(None, layout)])
        print(f"{layout:6s} {ma:8.3f} {100 * (max(a) - min(a)) / ma:6.2f}% {mb:8.3f} {100 * (max(b) - min(b)) / mb:6.2f}%"
              f" {mb / ma:7.3f}   {rl:8.3f} {rw:8.3f} {rw / rl:7.3f}  {(1 - mb / ma) / (1 - rw / rl):29.0%}")


if __name__ == "__main__":
    main()
