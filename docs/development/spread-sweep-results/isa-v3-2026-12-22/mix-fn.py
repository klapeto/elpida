#!/usr/bin/env python3
import sys, subprocess, re, collections
# Instruction mix (mnemonic counts) of the functions whose name contains SYM in EXE, as objdump -d -C prints them.
# Usage: mix-fn.py EXE SYM
exe, sym = sys.argv[1], sys.argv[2]
out = subprocess.run(["objdump", "-d", "--no-show-raw-insn", "-C", exe], capture_output=True, text=True).stdout
f = False; c = collections.Counter(); n = 0
for l in out.splitlines():
    if re.match(r"^[0-9a-f]+ <", l):
        f = sym in l and (f or True) if sym in l else False
        continue
    if f:
        m = re.match(r"\s+[0-9a-f]+:\s+(\S+)", l)
        if m: c[m.group(1)] += 1; n += 1
print(n, " ".join(f"{k}:{v}" for k, v in c.most_common(40)))
