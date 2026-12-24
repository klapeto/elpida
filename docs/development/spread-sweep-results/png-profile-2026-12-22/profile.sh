#!/bin/sh
# Where PNG decoding spends its time, against Zlib decompression (10900K, 2026-12-22).
# Run as root from the bin directory of an x86_64 Linux package (the ba6e877c build, ~/ref20261221/bin).
#   sudo sh profile.sh OUT
# 1. perf record: user-mode cycles of PNG decoding (image-benchmarks --index=7), 10 s on CPU 2; self time per symbol.
# 2. perf stat: the same counters for PNG decoding and Zlib decompression (compression-benchmarks --index=1),
#    3 runs each, 5 s, CPU 2.
set -eu
OUT=$1
mkdir -p "$OUT"
export LC_ALL=C
perf record -q -e cycles:u -c 200003 -o "$OUT/png.data" -- \
	./Benchmarks/image-benchmarks --index=7 --affinity=2 --microtask-duration=10 --format=json > "$OUT/png-record.json"
perf report -i "$OUT/png.data" --no-children --sort symbol --percent-limit 0.3 --stdio > "$OUT/png-symbols.txt" 2>/dev/null
perf report -i "$OUT/png.data" --no-children --sort dso --stdio > "$OUT/png-dso.txt" 2>/dev/null
EV=cycles:u,instructions:u,branches:u,branch-misses:u
for r in 1 2 3; do
	for b in "png image-benchmarks 7" "zlib compression-benchmarks 1"; do
		set -- $b
		perf stat -x, -e $EV -o "$OUT/stat-$1-$r.csv" -- \
			./Benchmarks/$2 --index=$3 --affinity=2 --microtask-duration=5 --format=json > "$OUT/stat-$1-$r.json"
	done
done
