#!/usr/bin/env python3
# Overlap of the three OpenSSL benchmarks with OpenSSL at -O3, by the method of overlap-2026-12-16 (deviation = a
# benchmark's ratio between two cores relative to the geometric mean of the set's ratios; distance = root mean square of
# the deviation differences over the comparisons, in percent), on the baseline data of candidate-av1-2026-12-22 (the
# 21 single-thread benchmarks: overlap-2026-12-16's 20 plus Chess search from candidates-2026-12-16).
# The -O3 value of a crypto benchmark on a core = its baseline (-O0) value x (this session's -O3 median / this session's
# -O0 median on the same core), so session-to-session drift cancels; the raw -O3 medians give the same picture
# (printed as a check). Usage (from the repository root):
# analyze.py LABEL=BASELINE_CSV:CHESS_CSV:SESSION_DIR ... -- NUM/DEN ...
import csv, importlib.util, math, statistics, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("overlap", HERE.parent / "overlap-2026-12-16" / "analyze.py")
overlap = importlib.util.module_from_spec(spec); spec.loader.exec_module(overlap)
CRYPTO = {"AES-256-GCM": "AES-256-GCM", "ECDSA": "ECDSA P-256 signing", "SHA-256": "SHA-256"}


def session(d, build, f):
    with open(Path(d) / f"{build}-{f}.csv", newline="") as fh:
        v = [float(r["result"]) for r in csv.DictReader(fh) if r["mode"] == "pinned"]
    return statistics.median(v), (max(v) - min(v)) / statistics.median(v) * 100, len(v)


def chess(path):
    with open(path, newline="") as fh:
        return statistics.median(float(r["result"]) for r in csv.DictReader(fh) if r["result"] and int(r["index"]) == 2)


def main():
    a = sys.argv[1:]; s = a.index("--")
    base, o3, o3raw = {}, {}, {}
    print("== This session (median of pinned runs; max-min over median %)")
    for item in a[:s]:
        label, paths = item.split("=", 1); cur, ch, sess = paths.split(":")
        v = overlap.load(cur); v["Chess search"] = chess(ch)
        base[label] = dict(v); o3[label] = dict(v); o3raw[label] = dict(v)
        for f, name in CRYPTO.items():
            m0, sp0, n0 = session(sess, "base", f); m3, sp3, n3 = session(sess, "o3", f)
            o3[label][name] = v[name] * m3 / m0; o3raw[label][name] = m3
            print(f"  {label:4} {name:22} -O0 {m0:12.6g} ({sp0:.2f}%, n={n0}; baseline {v[name]:.6g}, {m0 / v[name]:.4f})"
                  f"  -O3 {m3:12.6g} ({sp3:.2f}%, n={n3})  -O3/-O0 {m3 / m0:.3f}")
    pairs = [p.split("/") for p in a[s + 1:]]
    names = sorted(set.intersection(*(set(x) for x in base.values())))
    print(f"\nbenchmarks: {len(names)}")

    def devs(cores):
        d = {}
        for num, den in pairs:
            logs = {n: math.log(cores[num][n] / cores[den][n]) for n in names}
            mean = statistics.fmean(logs.values())
            d[f"{num}/{den}"] = {n: l - mean for n, l in logs.items()}
        return d

    def dist(d, x, y):
        return math.sqrt(statistics.fmean((d[k][x] - d[k][y]) ** 2 for k in d)) * 100

    for title, cores in (("OpenSSL at -O0 (as before)", base), ("OpenSSL at -O3 (control-scaled)", o3),
                         ("OpenSSL at -O3 (raw session medians)", o3raw)):
        d = devs(cores)
        print(f"\n== {title}")
        print("  deviation " + "  ".join(f"{k}" for k in d))
        for n in CRYPTO.values():
            print(f"  {n:22} " + " ".join(f"{math.exp(d[k][n]):7.3f}" for k in d))
        for n in CRYPTO.values():
            near = sorted((dist(d, n, m), m) for m in names if m != n)
            print(f"  nearest to {n:22} " + ", ".join(f"{m} {x:.1f}" for x, m in near[:4]))
        nn = sorted((min(dist(d, x, y) for y in names if y != x), x) for x in names)
        print(f"  set nearest-neighbour distance: median {statistics.median(x for x, _ in nn):.1f}, "
              f"min {nn[0][0]:.1f} ({nn[0][1]})")


if __name__ == "__main__":
    main()
