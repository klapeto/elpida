#!/usr/bin/env python3
# The set with OpenSSL at -O3 and ChaCha20-Poly1305 in place of AES-256-GCM: analyze.py's control-scaled -O3 values for
# ECDSA and SHA-256, AES-GCM removed, ChaCha20-Poly1305's median of this session's pinned runs added. Deviation and
# distance as in overlap-2026-12-16. Usage (from the repository root):
# analyze-chacha.py LABEL=BASELINE_CSV:CHESS_CSV:SESSION_DIR:CHACHA_CSV ... -- NUM/DEN ...
import csv, importlib.util, math, statistics, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("a", HERE / "analyze.py"); a = importlib.util.module_from_spec(spec)
spec.loader.exec_module(a)


def main():
    args = sys.argv[1:]; s = args.index("--")
    cores = {}
    print("== ChaCha20-Poly1305 (median of pinned runs; max-min over median %)")
    for item in args[:s]:
        label, paths = item.split("=", 1); cur, ch, sess, cc = paths.split(":")
        v = a.overlap.load(cur); v["Chess search"] = a.chess(ch)
        for f, name in a.CRYPTO.items():
            m0, _, _ = a.session(sess, "base", f); m3, _, _ = a.session(sess, "o3", f)
            v[name] = v[name] * m3 / m0
        del v["AES-256-GCM"]
        with open(cc, newline="") as fh:
            r = [float(x["result"]) for x in csv.DictReader(fh) if x["mode"] == "pinned"]
        v["ChaCha20-Poly1305"] = statistics.median(r)
        print(f"  {label:4} {statistics.median(r):.6g} B/s ({(max(r) - min(r)) / statistics.median(r) * 100:.2f}%, n={len(r)})")
        cores[label] = v
    pairs = [p.split("/") for p in args[s + 1:]]
    names = sorted(set.intersection(*(set(x) for x in cores.values())))
    d = {}
    for num, den in pairs:
        logs = {n: math.log(cores[num][n] / cores[den][n]) for n in names}
        mean = statistics.fmean(logs.values())
        d[f"{num}/{den}"] = {n: l - mean for n, l in logs.items()}
    dist = lambda x, y: math.sqrt(statistics.fmean((d[k][x] - d[k][y]) ** 2 for k in d)) * 100
    print(f"\nbenchmarks: {len(names)}")
    print("== Deviation " + "  ".join(d))
    for n in ("ChaCha20-Poly1305", "ECDSA P-256 signing", "SHA-256"):
        print(f"  {n:22} " + " ".join(f"{math.exp(d[k][n]):7.3f}" for k in d))
        near = sorted((dist(n, m), m) for m in names if m != n)
        print(f"    nearest: " + ", ".join(f"{m} {x:.1f}" for x, m in near[:4]))
    nn = sorted((min(dist(x, y) for y in names if y != x), x) for x in names)
    print(f"set nearest-neighbour distance: median {statistics.median(x for x, _ in nn):.1f}, min {nn[0][0]:.1f} "
          f"({nn[0][1]}), max {nn[-1][0]:.1f} ({nn[-1][1]})")


if __name__ == "__main__":
    main()
