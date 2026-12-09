#!/usr/bin/env python3
"""For the functions sampled on both sides of a profile-compare.py comparison, print the events per compile on Linux
and Windows next to the function's static size (instructions in its disassembly) and its push/pop count in each
binary: different machine code shows as a static difference, different work as a dynamic difference only.

Function ranges come from `llvm-nm -n` (each function ends where the next text symbol starts), the disassembly from
`llvm-objdump -d`, both from TOOLS (default /mnt/Dev/toolchains/llvm-mingw/bin/).
Usage: static-size.py linux.txt LINUX_RESULT windows.txt WINDOWS_RESULT LINUX_BINARY WINDOWS_EXE [MIN_SAMPLES]
"""
import collections
import importlib.util
import os
import re
import subprocess
import sys
from pathlib import Path

TOOLS = os.environ.get("TOOLS", "/mnt/Dev/toolchains/llvm-mingw/bin/")


def compare_module():
    spec = importlib.util.spec_from_file_location("profile_compare", Path(__file__).with_name("profile-compare.py"))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def ranges(binary):
    out = subprocess.run([TOOLS + "llvm-nm", "-n", binary], capture_output=True).stdout.decode(errors="replace")
    symbols = [(int(p[0], 16), p[2]) for p in (line.split() for line in out.split("\n")) if len(p) == 3 and p[1] in "tT"]
    result = {}
    for (start, name), (end, _) in zip(symbols, symbols[1:]):
        result.setdefault(name, (start, end))
    return result


def disassemble(binary, span):
    out = subprocess.run([TOOLS + "llvm-objdump", "-d", "--no-show-raw-insn", f"--start-address={span[0]:#x}",
                          f"--stop-address={span[1]:#x}", binary], capture_output=True, text=True).stdout
    lines = [line for line in out.split("\n") if re.match(r"\s*[0-9a-f]+:\s", line)]
    ops = collections.Counter(line.split("\t")[1].split()[0] for line in lines if "\t" in line and line.split("\t")[1].split())
    return len(lines), ops["pushq"] + ops["popq"]


def demangled(module, counts):
    names = list(counts)
    out = subprocess.run([TOOLS + "llvm-cxxfilt"], input="\n".join(names), capture_output=True, text=True).stdout.split("\n")
    by_name = collections.defaultdict(list)
    for mangled, plain in zip(names, out):
        by_name[re.sub(r"\blong long\b", "long", plain.strip())].append((mangled, counts[mangled]))
    return by_name


def main():
    pc = compare_module()
    l_path, l_result, w_path, w_result, l_bin, w_bin = sys.argv[1], float(sys.argv[2]), sys.argv[3], float(sys.argv[4]), sys.argv[5], sys.argv[6]
    minimum = int(sys.argv[7]) if len(sys.argv) > 7 else 100
    linux = demangled(pc, pc.linux(l_path))
    windows = demangled(pc, pc.windows(w_path))
    l_ranges, w_ranges = ranges(l_bin), ranges(w_bin)
    rows = []
    for name in set(linux) & set(windows):
        l_samples, w_samples = sum(c for _, c in linux[name]), sum(c for _, c in windows[name])
        l_symbol, w_symbol = linux[name][0][0], windows[name][0][0]
        if min(l_samples, w_samples) < minimum or l_symbol not in l_ranges or w_symbol not in w_ranges:
            continue
        rows.append((l_samples / (l_result * 10), w_samples / (w_result * 10), *disassemble(l_bin, l_ranges[l_symbol]),
                     *disassemble(w_bin, w_ranges[w_symbol]), name))
    print(f"{'Linux':>6} {'Win':>6} {'W/L':>7}  {'static L':>8} {'W':>5} {'W/L':>7}  {'push/pop L':>10} {'W':>3}  function (M per compile)")
    for lv, wv, li, lp, wi, wp, name in sorted(rows, key=lambda r: -r[0]):
        static = f"{wi / li - 1:+7.1%}" if li else "      -"
        print(f"{lv:6.1f} {wv:6.1f} {wv / lv - 1:+7.1%}  {li:8d} {wi:5d} {static}  {lp:10d} {wp:3d}  {name[:110]}")
    lt, wt = sum(r[0] for r in rows), sum(r[1] for r in rows)
    print(f"{lt:6.1f} {wt:6.1f} {wt / lt - 1:+7.1%}  total of {len(rows)} functions with {minimum} or more samples on both")


if __name__ == "__main__":
    main()
