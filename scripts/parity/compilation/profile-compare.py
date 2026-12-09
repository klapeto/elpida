#!/usr/bin/env python3
"""Compare a Linux `perf report --stdio -n --sort dso,sym` profile with a Windows wpr-profile.py profile of the same
benchmark, per function, in millions of events (instructions or cycles) per compile.

Samples are taken every PERIOD events; a run of DURATION seconds with a result of RESULT compiles per second did
RESULT * DURATION compiles, so a function's events per compile are samples * PERIOD / (RESULT * DURATION).
Startup is included in both, so the absolute numbers are a little high; the comparison is what matters.
Kernel modules are grouped as [kernel]. Symbols are matched by demangled name (CXXFILT, default llvm-cxxfilt), with
the _MuslLite_ prefix removed and "unsigned long long" / "long long" read as "unsigned long" / "long": size_t and
int64_t are long on Linux and long long on Windows.
Usage: profile-compare.py linux.txt LINUX_RESULT windows.txt WINDOWS_RESULT [DURATION] [PERIOD] [TOP]
"""
import os
import re
import subprocess
import sys
from collections import Counter


def demangle(counts):
    names = list(counts)
    out = subprocess.run([os.environ.get("CXXFILT", "llvm-cxxfilt")], input="\n".join(names), capture_output=True,
                         text=True, check=True).stdout.split("\n")
    result = Counter()
    for name, plain in zip(names, out):
        result[re.sub(r"\blong long\b", "long", plain.strip())] += counts[name]
    return result


def category(name):
    if name.startswith(("Elpida::Benchmark::ExecuteConcurrent", "Elpida::ThreadTask::ThreadProcedure")):
        return "start gate (ExecuteConcurrent, ThreadProcedure)"
    if name == "[kernel]":
        return "kernel"
    if name.startswith("["):
        return "other modules, unknown"
    if re.match(r"(_?mi_|_mi_|malloc|free|calloc|realloc|__h_malloc|__h_free)", name):
        return "allocator (mimalloc)"
    if re.match(r"(memcpy|memmove|memset|memcmp|strlen|strcmp|bcmp|___chkstk_ms)", name):
        return "libc mem*, ___chkstk_ms"
    if "llvm::" in name or "clang::" in name or "(anonymous namespace)" in name:
        return "LLVM, Clang"
    return "other"


def key(module, symbol):
    if module.startswith("[kernel") or module.lower().endswith(".sys") or module.lower() in ("ntoskrnl.exe", "hal.dll"):
        return "[kernel]"
    if not symbol or symbol.startswith("0x"):
        return f"[{module}]"
    return symbol.removeprefix("_MuslLite_")


def linux(path):
    counts = Counter()
    for line in open(path, errors="replace"):
        if not line.strip() or line.startswith("#"):
            continue
        parts = line.split(None, 4)
        samples, module, symbol = int(parts[1]), parts[2], parts[4].strip() if len(parts) > 4 else ""
        counts[key(module, symbol)] += samples
    return counts


def windows(path):
    counts = Counter()
    for line in open(path, errors="replace"):
        if not line.strip() or line.startswith("#"):
            continue
        parts = line.split(None, 2)
        counts[key(parts[1], parts[2].strip() if len(parts) > 2 else "")] += int(parts[0])
    return counts


def main():
    l_counts, l_result = demangle(linux(sys.argv[1])), float(sys.argv[2])
    w_counts, w_result = demangle(windows(sys.argv[3])), float(sys.argv[4])
    duration = float(sys.argv[5]) if len(sys.argv) > 5 else 10.0
    period = float(sys.argv[6]) if len(sys.argv) > 6 else 1e6
    top = int(sys.argv[7]) if len(sys.argv) > 7 else 40
    l_scale = period / (l_result * duration) / 1e6
    w_scale = period / (w_result * duration) / 1e6
    lt, wt = sum(l_counts.values()) * l_scale, sum(w_counts.values()) * w_scale
    print(f"total M/compile: Linux {lt:.1f}  Windows {wt:.1f}  W-L {wt - lt:+.1f} ({wt / lt - 1:+.1%})")
    groups, both, one = {}, [0.0, 0.0], [0.0, 0.0]
    for k in set(l_counts) | set(w_counts):
        lv, wv = l_counts[k] * l_scale, w_counts[k] * w_scale
        g = groups.setdefault(category(k), [0.0, 0.0])
        g[0] += lv
        g[1] += wv
        if category(k) == "LLVM, Clang":
            target = both if l_counts[k] and w_counts[k] else one
            target[0] += lv
            target[1] += wv
    print(f"\n{'Linux':>8} {'Windows':>8} {'W-L':>7}  by kind of code")
    for name, (lv, wv) in sorted(groups.items(), key=lambda g: -abs(g[1][1] - g[1][0])):
        print(f"{lv:8.1f} {wv:8.1f} {wv - lv:+7.1f}  {name}")
    gate = groups.get("start gate (ExecuteConcurrent, ThreadProcedure)", [0.0, 0.0])
    print(f"total without the start gate: {(wt - gate[1]) / (lt - gate[0]) - 1:+.1%}")
    print(f"LLVM, Clang functions sampled on both: {both[0]:.1f} {both[1]:.1f} ({both[1] / both[0] - 1:+.1%}); "
          f"on one side only (inlined differently): {one[0]:.1f} {one[1]:.1f}")
    rows = []
    for k in set(l_counts) | set(w_counts):
        lv, wv = l_counts[k] * l_scale, w_counts[k] * w_scale
        rows.append((wv - lv, lv, wv, k))
    print(f"\n{'Linux':>8} {'Windows':>8} {'W-L':>7} {'of gap':>7}  function (M per compile; the {top} largest differences)")
    for diff, lv, wv, k in sorted(rows, key=lambda r: -abs(r[0]))[:top]:
        print(f"{lv:8.2f} {wv:8.2f} {diff:+7.2f} {diff / (wt - lt):7.1%}  {k[:150]}")
    print(f"\n{'Linux':>8} {'Windows':>8}  largest functions")
    for diff, lv, wv, k in sorted(rows, key=lambda r: -max(r[1], r[2]))[:top]:
        print(f"{lv:8.2f} {wv:8.2f}  {k[:150]}")


if __name__ == "__main__":
    main()
