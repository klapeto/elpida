#!/bin/sh
# Usage: armcheck.sh <unpacked CLI package dir>
R=${ELPIDA_TOOLCHAIN:-/mnt/Dev/toolchains/llvm-mingw}/bin
cd "$1" || exit 1
for f in bin/elpida-cli bin/Benchmarks/*-benchmarks; do
	a=$($R/llvm-readelf -A $f | grep -E -A1 'TagName: (CPU_arch|THUMB_ISA_use|FP_arch|Advanced_SIMD_arch)$' | grep Description | sed 's/.*: //' | tr '\n' '/')
	echo "$f: $a"
done
f=bin/Benchmarks/compilation-benchmarks
$R/llvm-objdump -d --no-show-raw-insn $f > ${TMPDIR:-/tmp}/armcheck-dis.txt
D=${TMPDIR:-/tmp}/armcheck-dis.txt
echo "thumb functions: $($R/llvm-readelf -s $f | awk '$4=="FUNC" && $5!="UND"{a=strtonum("0x"$2); if (a%2) print $8}' | sort -u | grep -vc LongThunk)"
awk '/^[0-9a-f]+ </{fn=$2} {split($0,p,"\t"); i=p[2]; sub(/\.w$/,"",i)}
	i ~ /^(dmb|movw|movt|ubfx|sbfx|bfi|bfc|rbit|sdiv|udiv)(eq|ne|hs|lo|mi|pl|hi|ls|ge|lt|gt|le)?$/ { if (fn ~ /LongThunk/) t[i]++; else c[i]++ }
	i ~ /^mcr/ && /p15/ {c["mcr"]++}
	/\t(vld|vst)[1-4]\./ {c["vld/vst N (NEON)"]++}
	/\tv[a-z.0-9]+\t.*\bq[0-9]+\b/ {c["q-reg (NEON)"]++}
	/\tv[a-z.0-9]+\t.*\bd(1[6-9]|2[0-9]|3[01])\b/ {c["d16-d31"]++}
	END {for (k in c) printf "%s %d\n", k, c[k]; for (k in t) printf "%s(thunks) %d\n", k, t[k]}' $D | sort
echo "memcpy call sites: $(grep -E "<_?(__aeabi_)?memcpy[0-9]*(@plt)?>" $D | grep -cvE '^[0-9a-f]+ <')"
rm -f $D
