#!/usr/bin/env python3
# Compares two builds of an executable function by function: objdump -d per symbol, addresses and immediate
# addresses normalised. Prints functions whose instructions differ, and functions present in only one.
# Usage: funcdiff.py OLD NEW [NAME_REGEX]
import re, subprocess, sys

def functions(path):
    out = subprocess.run(["objdump", "-d", "--no-show-raw-insn", path], capture_output=True, text=True).stdout
    funcs, name = {}, None
    for line in out.splitlines():
        m = re.match(r"^[0-9a-f]+ <(.+)>:$", line)
        if m:
            name = m.group(1); funcs[name] = []; continue
        if name and "\t" in line:
            ins = line.split("\t", 1)[1]
            ins = re.sub(r"\b[0-9a-f]{5,}\b", "ADDR", ins)     # absolute addresses
            ins = re.sub(r"0x[0-9a-f]+\(%rip\)", "RIP", ins)  # rip-relative displacements
            ins = re.sub(r"<[^>]*>", "", ins)                  # symbol+offset annotations
            funcs[name].append(ins.strip())
    return funcs

old, new = functions(sys.argv[1]), functions(sys.argv[2])
pattern = re.compile(sys.argv[3]) if len(sys.argv) > 3 else None
names = sorted(set(old) | set(new))
same = diff = 0
for n in names:
    if pattern and not pattern.search(n):
        continue
    if n not in old or n not in new:
        print(("only new: " if n in new else "only old: ") + n[:160]); continue
    if old[n] == new[n]:
        same += 1
    else:
        diff += 1; print(f"differs: {n[:160]} ({len(old[n])} -> {len(new[n])} instructions)")
print(f"identical {same}, differing {diff}")
