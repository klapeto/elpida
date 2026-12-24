#!/usr/bin/env python3
# Median share of stack-operand instructions per symbol group (functions of >= 50 instructions).
import sys, subprocess, re, statistics, collections
G = [("hwloc", r"^hwloc|^read_intel|^look_|^hwloc_"), ("llvm", r"^_ZN4llvm|^_ZNK4llvm|^_ZL.*llvm"), ("clang", r"^_ZN5clang|^_ZNK5clang"),
     ("libc++", r"^_ZNSt3__1|^_ZNKSt3__1"), ("elpida", r"^_ZN6Elpida|^_ZNK6Elpida"), ("openssl", r"^(EVP_|ossl_|BN_|bn_|SSL_|ssl_|ec_|EC_|sha|AES_|gcm_|CRYPTO_)"),
     ("sqlite", r"^sqlite3"), ("quickjs", r"^(JS_|js_|lre_)"), ("zlib", r"^(inflate|deflate|longest_match|adler32|crc32)"), ("mimalloc", r"^_?mi_"),
     ("other", r".")]
for exe in sys.argv[1:]:
    out = subprocess.run(["objdump", "-d", "--no-show-raw-insn", exe], capture_output=True, text=True).stdout
    r = collections.defaultdict(list); name = None; n = s = 0
    def flush():
        if name and n >= 50:
            g = next(g for g, p in G if re.search(p, name)); r[g].append(s / n)
    for l in out.splitlines():
        m = re.match(r"^[0-9a-f]+ <(.*)>:", l)
        if m: flush(); name = m.group(1); n = s = 0; continue
        if re.match(r"\s+[0-9a-f]+:\s", l):
            n += 1; s += ("(%rsp)" in l or "(%rbp)" in l)
    flush()
    print(exe.split("/")[-1] + ": " + "  ".join(f"{g} {statistics.median(v):.2f}/{len(v)}" for g, _ in G for v in [r.get(g)] if v))
