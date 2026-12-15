# gdb script (gdb -batch -x json-gdb.py --args ./Benchmarks/web-benchmarks ...): stops at the first call of the
# nlohmann lexer's scan_number and prints the start of the stack and the addresses of the lexer (this, i386 cdecl:
# [esp+4]) and of its 8-byte members value_integer (+56), value_unsigned (+64) and value_float (+72) (offsets from
# clang -fdump-record-layouts for i386), each with its offset in the 64-byte cache line.
import gdb, re
gdb.execute("set pagination off")
gdb.execute("starti", to_string=True)
gdb.execute("break main", to_string=True)
gdb.execute("continue", to_string=True)
out = gdb.execute("info functions scan_number", to_string=True)
addr = re.search(r"^(0x[0-9a-f]+)\s+nlohmann::detail::lexer<.*>::scan_number\(\)$", out, re.M).group(1)
gdb.execute(f"break *{addr}", to_string=True)
gdb.execute("continue", to_string=True)
stat = gdb.execute("info proc stat", to_string=True)
start = int(re.search(r"Start of stack: (0x[0-9a-f]+)", stat).group(1), 16)
this = int(gdb.parse_and_eval("*(unsigned int*)($esp + 4)"))
print(f"stack start {start:#x} (mod 64: {start % 64}), lexer {this:#x}")
for name, off in (("value_integer", 56), ("value_unsigned", 64), ("value_float", 72)):
    a = this + off
    print(f"  {name:15s} {a:#x} line offset {a % 64:2d}{'  SPLITS A CACHE LINE' if a % 64 > 56 else ''}")
gdb.execute("kill", to_string=True)
