#!/usr/bin/env python3
# Balance of the single-thread set by workload category: how many benchmarks each category has, and how much each one
# moves the score in the core comparisons. Data: the set as in crypto-o3-2026-12-23/analyze-chacha.py (OpenSSL -O3,
# ChaCha20-Poly1305 for AES-256-GCM). A category's contribution to a comparison = the sum of its members' log
# deviations / N (N = 21): how far the category alone pulls the score ratio away from the set's geometric mean.
# Also: groups of benchmarks that rank these cores almost alike (distance under the set's median nearest-neighbour
# distance, single linkage), i.e. where the set counts one behaviour several times.
# Usage (from the repository root): balance.py <same arguments as analyze-chacha.py>
import importlib.util, math, statistics, sys, csv
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("c", HERE.parent / "crypto-o3-2026-12-23" / "analyze.py")
a = importlib.util.module_from_spec(spec); spec.loader.exec_module(a)

CATEGORIES = {
    "Software development and web": ["C++ Compilation", "JavaScript", "Regex (Boost)", "XML Parsing", "Json Parsing", "SQLite"],
    "Compression": ["Zlib decompression", "Parallel zlib compression"],
    "Cryptography": ["ChaCha20-Poly1305", "ECDSA P-256 signing", "SHA-256"],
    "Images and graphics": ["PNG decoding", "JPEG decoding", "Photo filters", "Tiled 3D Ray Tracing", "Tiled Svg Rasterization"],
    "Audio": ["Spectrogram", "FLAC decoding"],
    "Simulation and games": ["Physics simulation", "Route finding", "Chess search"],
}


def load(args):
    s = args.index("--"); cores = {}
    for item in args[:s]:
        label, paths = item.split("=", 1); cur, ch, sess, cc = paths.split(":")
        v = a.overlap.load(cur); v["Chess search"] = a.chess(ch)
        for f, name in a.CRYPTO.items():
            m0, _, _ = a.session(sess, "base", f); m3, _, _ = a.session(sess, "o3", f)
            v[name] = v[name] * m3 / m0
        del v["AES-256-GCM"]
        with open(cc, newline="") as fh:
            v["ChaCha20-Poly1305"] = statistics.median(float(x["result"]) for x in csv.DictReader(fh) if x["mode"] == "pinned")
        cores[label] = v
    return cores, [p.split("/") for p in args[s + 1:]]


def main():
    cores, pairs = load(sys.argv[1:])
    names = sorted(set.intersection(*(set(x) for x in cores.values())))
    listed = sum(CATEGORIES.values(), [])
    assert sorted(listed) == names, (set(names) ^ set(listed))
    N = len(names)
    dev = {}
    for num, den in pairs:
        logs = {n: math.log(cores[num][n] / cores[den][n]) for n in names}
        mean = statistics.fmean(logs.values())
        dev[f"{num}/{den}"] = {n: l - mean for n, l in logs.items()}
    keys = list(dev)
    print(f"benchmarks: {N}\n")
    print(f"{'category':30} {'n':>2} {'share':>6}  " + "  ".join(f"{k + ' pull %':>12}" for k in keys) + "   members' deviations")
    for c, ms in CATEGORIES.items():
        pull = [(math.exp(sum(dev[k][m] for m in ms) / N) - 1) * 100 for k in keys]
        devs = "; ".join(f"{m} " + "/".join(f"{math.exp(dev[k][m]):.3f}" for k in keys) for m in ms)
        print(f"{c:30} {len(ms):2d} {len(ms) / N * 100:5.1f}%  " + "  ".join(f"{p:+12.2f}" for p in pull) + f"   {devs}")
    dist = lambda x, y: math.sqrt(statistics.fmean((dev[k][x] - dev[k][y]) ** 2 for k in keys)) * 100
    nn = statistics.median(min(dist(x, y) for y in names if y != x) for x in names)
    groups = {n: {n} for n in names}
    for x in names:
        for y in names:
            if x < y and dist(x, y) < nn and groups[x] is not groups[y]:
                g = groups[x] | groups[y]
                for m in g: groups[m] = g
    uniq = {id(g): g for g in groups.values()}.values()
    print(f"\nGroups closer than the median nearest-neighbour distance ({nn:.1f}), single linkage:")
    for g in sorted(uniq, key=len, reverse=True):
        if len(g) > 1:
            cats = sorted({c for c, ms in CATEGORIES.items() for m in g if m in ms})
            print(f"  {len(g)}: {', '.join(sorted(g))}  [{'; '.join(cats)}]")
    print(f"  singletons: {sum(1 for g in uniq if len(g) == 1)}")


if __name__ == "__main__":
    main()
