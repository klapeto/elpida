#!/usr/bin/env python3
"""Per task, the loops of its timed function (Task::DoRunImpl) and the functions they call, to see whether the work
is still done inside the timed loop. A loop that calls nothing and is short, or a task whose work is pure maths on
inputs that never change, may have been moved out of the loop by the compiler (matrix inverse did this, see
docs/development/run-to-run-spread.md, "Matrix inverse: store forwarding").

    python3 timed-loops.py BINARY [BINARY...] [--task REGEX]

Uses llvm-nm, llvm-objdump and llvm-cxxfilt from PATH (any target: ELF, PE; x86, ARM, RISC-V). The binaries need
their symbol tables (release builds of Elpida keep them). Only loops inside DoRunImpl itself are listed: work in a
called function is done once per call, so a call inside the loop means the work runs every iteration.
"""
import re
import subprocess
import sys

CALL = re.compile(r'\s(call[lq]?|bl|blr|jal|jalr)\s')
# A branch: mnemonic starting with j/b/cb/tb (x86, ARM, RISC-V), target address before its <symbol+offset> label.
JUMP = re.compile(r'\s(?:j|b|cb|tb)[\w.]*\s[^<]*?(?:0x)?([0-9a-f]+) <')


def run(*args, stdin=None):
    return subprocess.run(args, capture_output=True, text=True, input=stdin).stdout


def demangle(names):
    return run('llvm-cxxfilt', stdin='\n'.join(names)).splitlines() if names else []


def main():
    args = [a for a in sys.argv[1:]]
    task_filter = None
    if '--task' in args:
        i = args.index('--task')
        task_filter = re.compile(args[i + 1])
        del args[i:i + 2]
    for binary in args:
        symbols = [l.split() for l in run('llvm-nm', binary).splitlines()]
        roots = [s[2] for s in symbols if len(s) == 3 and s[1] in 'Tt' and 'DoRunImpl' in s[2] and 'Task' in s[2]]
        for sym, name in zip(roots, demangle(roots)):
            task = re.sub(r'::DoRunImpl.*', '', name).split('::')[-1]
            if task == 'MicroTask' or (task_filter and not task_filter.search(task)):
                continue
            dis = run('llvm-objdump', '-d', '--no-show-raw-insn', f'--disassemble-symbols={sym}', binary)
            lines = [l for l in dis.splitlines() if re.match(r'\s*[0-9a-f]+:\s', l)]
            addresses = [int(l.split(':')[0], 16) for l in lines]
            loops = []
            for i, l in enumerate(lines):
                m = None if CALL.search(l) else JUMP.search(l)
                if m:
                    target = int(m.group(1), 16)
                    if target <= addresses[i] and target in addresses:
                        loops.append((addresses.index(target), i))
            outer = [lp for lp in loops if not any(o != lp and o[0] <= lp[0] and lp[1] <= o[1] for o in loops)]
            parts = []
            for start, end in outer:
                body = lines[start:end + 1]
                targets = [re.sub(r'\+0x[0-9a-f]+', '', t) for x in body if CALL.search(x) for t in re.findall(r'<([^>]+)>', x)]
                called = sorted({re.sub(r'\(.*', '', n).split('::')[-1] for n in demangle(targets)})
                parts.append(f"loop of {end - start + 1} instructions, calls: {', '.join(called) or 'none'}")
            print(f"{binary.split('/')[-1]:26} {task:34} {len(lines):4} instr | " + ('; '.join(parts) or 'no loop'))


if __name__ == '__main__':
    main()
