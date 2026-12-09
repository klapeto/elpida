#!/usr/bin/env python3
"""Summary of a variants.ps1 A/B: per variant and layout the median result (min, max), instructions per compile
(instructions / (result x DURATION)) and IPC from wpr-pmc.py, then each variant against the first, with the
per-round result ratios (rounds alternate the variant order, so a round's ratio compares neighbouring runs).

Input: OUT/results.csv from variants.ps1 and wpr-pmc.txt, the wpr-pmc.py output of each OUT/<variant>-<layout>-<run>.xml
with the trace name in front:  for f in *.xml; do python3 wpr-pmc.py $f | sed "s/^/${f%.xml} /"; done > wpr-pmc.txt
Writes summary.csv next to results.csv.
Usage: variants-summary.py results.csv wpr-pmc.txt [DURATION]
"""
import csv
import re
import statistics
import sys
from pathlib import Path


def main():
    results_path, pmc_path = Path(sys.argv[1]), sys.argv[2]
    duration = float(sys.argv[3]) if len(sys.argv) > 3 else 10.0
    results = {(r["variant"], r["layout"], r["run"]): float(r["result"]) for r in csv.DictReader(open(results_path))}
    counters = {}
    for line in open(pmc_path):
        variant, layout, run = line.split()[0].rsplit("-", 2)
        instructions = int(re.search(r"instructions (\d+)", line).group(1))
        cycles = int(re.search(r"cycles (\d+)", line).group(1))
        counters[(variant, layout, run)] = (instructions, cycles)
    variants = list(dict.fromkeys(k[0] for k in results))
    layouts = list(dict.fromkeys(k[1] for k in results))
    with open(results_path.with_name("summary.csv"), "w") as out:
        out.write("variant,layout,run,result,instructions_per_compile_M,ipc\n")
        for layout in layouts:
            medians = {}
            for variant in variants:
                runs = sorted(k[2] for k in results if k[:2] == (variant, layout))
                r, i, p = [], [], []
                for run in runs:
                    result = results[(variant, layout, run)]
                    instructions, cycles = counters[(variant, layout, run)]
                    r.append(result)
                    i.append(instructions / (result * duration) / 1e6)
                    p.append(instructions / cycles)
                    out.write(f"{variant},{layout},{run},{result},{i[-1]:.1f},{p[-1]:.4f}\n")
                medians[variant] = (statistics.median(r), statistics.median(i), statistics.median(p))
                print(f"{layout} {variant}: result median {medians[variant][0]:.4f} (min {min(r):.4f} max {max(r):.4f})"
                      f"  instructions per compile {medians[variant][1]:.1f} M  IPC {medians[variant][2]:.4f}")
            base = variants[0]
            for variant in variants[1:]:
                b, v = medians[base], medians[variant]
                print(f"{layout} {variant} / {base}: result {v[0] / b[0]:.4f}  instructions {v[1] / b[1]:.4f}  IPC {v[2] / b[2]:.4f}")
                runs = sorted(k[2] for k in results if k[:2] == (variant, layout))
                ratios = [results[(variant, layout, run)] / results[(base, layout, run)] for run in runs]
                print("  per-round result ratios " + " ".join(f"{x:.4f}" for x in ratios))


if __name__ == "__main__":
    main()
