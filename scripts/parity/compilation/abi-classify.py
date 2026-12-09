#!/usr/bin/env python3
"""Classify the precise samples of abi-record.sh by what each sampled instruction is, to measure what the Windows x64
calling convention costs against System V in the same benchmark code.

Every sample carries the exact address of a retired instruction (PEBS), so the disassembly of the binary at that
address says what was retired. Instruction samples go to:
  push/pop rsi, rdi   - callee-saved on Windows only (argument registers on System V)
  push/pop other      - rbx, rbp, r12-r15 (callee-saved on both)
  xmm6-15 save/restore - SSE moves between xmm6..xmm15 and the stack (callee-saved on Windows only)
  stack probe         - ___chkstk_ms and the calls to it (Windows, frames over 4 KiB)
  rsp adjust          - sub/add of the stack pointer (frame allocation; Windows reserves 32 bytes of home space for
                        every call, System V has a 128-byte red zone below rsp for leaf functions)
  16-byte SSE move    - other movaps/movups/movdqa/movdqu: 16-byte copies (structs, as for arguments in memory)
  lea stack -> arg    - the address of a stack slot into an argument register (rcx, rdx, r8, r9 on Windows; rdi, rsi,
                        rdx, rcx, r8, r9 on Linux): what passing a struct by reference to a copy looks like
  call, ret           - the calls and returns themselves
  other
Load and store samples go to "stack" (memory operand based on rsp or rbp, which includes push/pop and spills,
arguments passed in memory and saved registers) or "other". Each count becomes events per compile:
samples x PERIOD / (result x DURATION), averaged over the rounds. Only the benchmark executable's own code is counted
(Linux: the binary's dso; Windows under Wine: the image's address range from 0x140000000).

Usage: abi-classify.py DIR LINUX_BINARY WINDOWS_EXE [DURATION] [PERIOD]
  DIR holds results.csv and <system>-<round>.txt from abi-record.sh. TOOLS: llvm-objdump/llvm-nm directory.
"""
import collections
import csv
import os
import re
import subprocess
import sys
from pathlib import Path

TOOLS = os.environ.get("TOOLS", "/mnt/Dev/toolchains/llvm-mingw/bin/")
LINE = re.compile(r"^\s*(\d+)\s+(\S+?):?\s+([0-9a-f]+)\s+(.*?)\s+\((.*)\)\s*$")
SYMOFF = re.compile(r"^(.*)\+0x([0-9a-f]+)$")
SSE_MOVES = {"movaps", "movups", "movdqa", "movdqu", "vmovaps", "vmovups", "vmovdqa", "vmovdqu", "movapd", "movupd"}
XMM_HIGH = re.compile(r"%xmm(6|7|8|9|1[0-5])\b")
STACK_MEM = re.compile(r"\(%r[sb]p[,)]")


def symbols(binary):
    out = subprocess.run([TOOLS + "llvm-nm", "-n", "--no-demangle", binary], capture_output=True).stdout.decode(errors="replace")
    return [(int(p[0], 16), p[2]) for p in (l.split() for l in out.split("\n")) if len(p) == 3 and p[1] in "tT"]


def disassemble(binary, wanted):
    """address -> (mnemonic, operands) for the wanted addresses."""
    result = {}
    proc = subprocess.Popen([TOOLS + "llvm-objdump", "-d", "--no-show-raw-insn", binary], stdout=subprocess.PIPE,
                            text=True, errors="replace")
    for line in proc.stdout:
        m = re.match(r"\s*([0-9a-f]+):\s+(\S+)\s*(.*)", line)
        if m:
            address = int(m.group(1), 16)
            if address in wanted:
                result[address] = (m.group(2), m.group(3).split("#")[0].strip())
    proc.wait()
    return result


def read_samples(path, system, nm_by_name):
    """[(event, link-time address or None, count)] for the benchmark's own code."""
    raw = []
    for line in open(path, errors="replace"):
        m = LINE.match(line)
        if not m:
            continue
        count, event, ip, symbol, dso = int(m.group(1)), m.group(2).split(":")[0], int(m.group(3), 16), m.group(4), m.group(5)
        raw.append((event, ip, symbol, dso, count))
    samples = []
    if system == "linux":
        # The PIE's load base: ip - (symbol address + offset), the same for every sample in the binary
        bases = collections.Counter()
        for event, ip, symbol, dso, count in raw:
            s = SYMOFF.match(symbol)
            if dso.endswith("/compilation-benchmarks") and s and s.group(1) in nm_by_name:
                bases[ip - nm_by_name[s.group(1)] - int(s.group(2), 16)] += count
        base = bases.most_common(1)[0][0]
        for event, ip, symbol, dso, count in raw:
            samples.append((event, ip - base if dso.endswith("/compilation-benchmarks") else None, count))
    else:
        for event, ip, symbol, dso, count in raw:
            samples.append((event, ip if 0x140000000 <= ip < 0x150000000 else None, count))
    return samples


ARG_REGISTERS = {"linux": ("%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"), "wine": ("%rcx", "%rdx", "%r8", "%r9")}


def classify(event, insn, in_probe, system):
    if insn is None:
        return "not disassembled"
    mnemonic, operands = insn
    if event == "instructions":
        if in_probe:
            return "stack probe"
        if mnemonic in ("pushq", "popq"):
            return "push/pop rsi, rdi" if operands in ("%rsi", "%rdi") else "push/pop other"
        if mnemonic in SSE_MOVES and XMM_HIGH.search(operands) and STACK_MEM.search(operands):
            return "xmm6-15 save/restore"
        if mnemonic.startswith("call"):
            return "stack probe" if "chkstk" in operands else "call"
        if mnemonic.startswith("ret"):
            return "ret"
        if mnemonic in ("subq", "addq") and operands.endswith("%rsp"):
            return "rsp adjust"
        if mnemonic in SSE_MOVES:
            return "16-byte SSE move"
        if mnemonic == "leaq" and STACK_MEM.search(operands) and operands.rsplit(",", 1)[-1].strip() in ARG_REGISTERS[system]:
            return "lea stack -> arg"
        return "other"
    if mnemonic in ("pushq", "popq") or mnemonic.startswith(("call", "ret")) or STACK_MEM.search(operands):
        return "stack"
    return "other"


def main():
    directory, linux_binary, windows_exe = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
    duration = float(sys.argv[4]) if len(sys.argv) > 4 else 10.0
    period = float(sys.argv[5]) if len(sys.argv) > 5 else 100003
    results = {(r["system"], r["round"]): float(r["result"]) for r in csv.DictReader(open(directory / "results.csv"))}
    binaries = {"linux": linux_binary, "wine": windows_exe}
    table = {}  # system -> (event, category) -> [per-round M per compile]
    for system, binary in binaries.items():
        syms = symbols(binary)
        nm_by_name = {name: address for address, name in syms}
        probe = [(a, b) for (a, n), (b, _) in zip(syms, syms[1:]) if "chkstk" in n]
        rounds = sorted(k[1] for k in results if k[0] == system)
        per_round = {r: read_samples(directory / f"{system}-{r}.txt", system, nm_by_name) for r in rounds}
        wanted = {a for s in per_round.values() for _, a, _ in s if a is not None}
        insns = disassemble(binary, wanted)
        table[system] = collections.defaultdict(list)
        for r, samples in per_round.items():
            scale = period / (results[(system, r)] * duration) / 1e6
            counts = collections.Counter()
            for event, address, count in samples:
                if address is None:
                    counts[(event, "outside the executable")] += count
                    continue
                in_probe = any(a <= address < b for a, b in probe)
                counts[(event, classify(event, insns.get(address), in_probe, system))] += count
                counts[(event, "total")] += count
            for key, value in counts.items():
                table[system][key].append(value * scale)
    events = ["instructions", "br_inst_retired.near_call", "mem_inst_retired.all_loads", "mem_inst_retired.all_stores"]
    mean = lambda v: sum(v) / len(v) if v else 0.0
    print("M per compile, mean of the rounds (per-round totals in brackets); Windows = the Windows build under Wine\n")
    for event in events:
        keys = sorted({k for s in table.values() for k in s if k[0] == event}, key=lambda k: (k[1] != "total", k[1]))
        lt, wt = mean(table["linux"][(event, "total")]), mean(table["wine"][(event, "total")])
        print(f"{event}")
        for key in keys:
            lv, wv = mean(table["linux"][key]), mean(table["wine"][key])
            share = f"{(wv - lv) / (wt - lt):7.1%}" if key[1] != "total" and wt != lt else ""
            rounds = ""
            if key[1] == "total":
                rounds = "  [" + " ".join(f"{x:.1f}" for x in table["linux"][key]) + " / " + \
                         " ".join(f"{x:.1f}" for x in table["wine"][key]) + "]"
            print(f"  {key[1]:24s} Linux {lv:9.2f}  Windows {wv:9.2f}  W-L {wv - lv:+8.2f}  {share}{rounds}")
        print()


if __name__ == "__main__":
    main()
