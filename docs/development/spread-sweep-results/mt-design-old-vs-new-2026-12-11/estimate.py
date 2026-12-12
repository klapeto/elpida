#!/usr/bin/env python3
# Estimate: multi-thread score relative to the 10900K if the new design had more shared-job benchmarks. Between
# machines the base scores cancel, so a machine's relative MT score over a set of benchmarks is the geometric mean of
# its per-benchmark MT result over the 10900K's. Compilation and tiled ray tracing come from the new build's runs; the
# candidates (zlib compression, matrix multiplication, SVG rasterization) from the old build's multi-thread results,
# where every thread ran its own copy: a stand-in for a shared-job version, not the same thing.
# Total = sqrt(ST × MT) relative, with the new build's single-thread scores. Medians of the 2 runs per build.
import json, glob, re, statistics, math, itertools
def names(hpp):
    src = open(hpp).read(); n = {}
    for m in re.finditer(r'"([0-9a-f-]{36})",[^"]*"([0-9a-f-]{36})",[^G]*Generate<(\w+)>', src):
        n[m.group(1)] = (m.group(3), "ST"); n[m.group(2)] = (m.group(3), "MT")
    return n
NEW = names("/mnt/Dev/sources/elpida/apps/Application/BenchmarkBaseScores.hpp")
OLD = names("/mnt/Dev/sources/elpida/out/claude/mtdesign/src-old/apps/Application/BenchmarkBaseScores.hpp")
def load(h, b, nm):
    v = {}; st = []
    for f in glob.glob(f"{h}/result-{b}-*.json"):
        r = json.load(open(f))["results"][0]; st.append(r["singleThreadScore"])
        for x in r["benchmarkResults"]: v.setdefault(nm[x["uuid"]], []).append(x["result"])
    return {k: statistics.median(x) for k, x in v.items()}, statistics.median(st)
M = ("t10900k", "t330m", "tpi")
new = {h: load(h, "new", NEW) for h in M}; old = {h: load(h, "old", OLD) for h in M}
def mt(h, b):
    if b in ("CppCompilation", "TiledRayTracing"): return new[h][0][(b, "MT")]
    return old[h][0][(b, "MT")]
sets = [("new design (actual)", ["CppCompilation", "TiledRayTracing"]),
        ("+ zlib compression", ["CppCompilation", "TiledRayTracing", "ZlibCompression"]),
        ("+ matrix multiplication", ["CppCompilation", "TiledRayTracing", "MatrixMultiplication"]),
        ("+ SVG rasterization", ["CppCompilation", "TiledRayTracing", "SVGRasterization"]),
        ("+ zlib + matmul", ["CppCompilation", "TiledRayTracing", "ZlibCompression", "MatrixMultiplication"]),
        ("+ zlib + matmul + SVG", ["CppCompilation", "TiledRayTracing", "ZlibCompression", "MatrixMultiplication", "SVGRasterization"])]
print(f"{'set':28} " + " ".join(f"{h + ' MT':>11} {h + ' tot':>11}" for h in M[1:]) + "   Pi/330M MT")
for name, s in sets:
    row = []; rel = {}
    for h in M[1:]:
        m = math.exp(sum(math.log(mt(h, b) / mt("t10900k", b)) for b in s) / len(s))
        stv = new[h][1] / new["t10900k"][1]
        rel[h] = m; row.append(f"{m:11.4f} {math.sqrt(stv * m):11.4f}")
    print(f"{name:28} " + " ".join(row) + f"   {rel['tpi'] / rel['t330m']:.3f}")
# the old design, actual, for reference
print("old design (actual, 18)      " + " ".join(
    f"{(lambda h: statistics.median([json.load(open(f))['results'][0]['multiThreadScore'] for f in glob.glob(f'{h}/result-old-*.json')]))(h) / statistics.median([json.load(open(f))['results'][0]['multiThreadScore'] for f in glob.glob('t10900k/result-old-*.json')]):11.4f} {'':11}" for h in M[1:]))
print("\nper benchmark, MT relative to the 10900K:")
for b in ["CppCompilation", "TiledRayTracing", "ZlibCompression", "MatrixMultiplication", "SVGRasterization"]:
    print(f"  {b:22} " + " ".join(f"{h}: {mt(h, b) / mt('t10900k', b):.4f} (MT/ST {mt(h, b) / (new if b in ('CppCompilation','TiledRayTracing') else old)[h][0][(b, 'ST')]:.2f})" for h in M[1:]))
