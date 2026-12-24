#!/bin/sh
# Per-function IPC and branch mispredictions of PNG decoding and Zlib decompression (10900K, 2026-12-22).
# Run as root from the bin directory of the x86_64 Linux package (~/ref20261221/bin):  sudo sh profile-functions.sh OUT
# Samples four user-mode events with fixed periods, 10 s per benchmark on CPU 2; per symbol, events = samples x period.
set -eu
OUT=$1
mkdir -p "$OUT"
export LC_ALL=C
EV=cpu/cpu-cycles,period=200003/u,cpu/instructions,period=200003/u,cpu/branch-instructions,period=20011/u,cpu/branch-misses,period=2003/u
for b in "png image-benchmarks 7" "zlib compression-benchmarks 1"; do
	set -- $b
	perf record -q -e "$EV" -o "$OUT/$1-fn.data" -- \
		./Benchmarks/$2 --index=$3 --affinity=2 --microtask-duration=10 --format=json > "$OUT/$1-fn.json"
	perf report -i "$OUT/$1-fn.data" -n --no-children --sort symbol --stdio > "$OUT/$1-fn.txt" 2>/dev/null
done
