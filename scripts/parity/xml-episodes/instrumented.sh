#!/bin/bash
# Runs a web-benchmarks build with patches/xml-instrument.patch N times (XML parsing, pinned to one CPU) and keeps, per
# run, the per-iteration log summarized in 100 ms blocks by blocks.py (OUT/s-<run>.csv) and the result
# (OUT/res-<run>.txt). Compare runs with blocks-compare.py. No perf needed.
#
#   bash instrumented.sh N OUT BINARY [ARGS...]     e.g. bash instrumented.sh 60 out ./web-align --index=0 --microtask-duration=5
#
# TSC_HZ: the TSC frequency used for the 100 ms blocks (default 3.7e9, the i9-10900K's base clock).
HERE=$(cd "$(dirname "$0")" && pwd)
N=$1; OUT=$(realpath -m "$2"); BIN=$3; shift 3
CPU=${CPU:-2}
mkdir -p "$OUT"
for r in $(seq "$N"); do
	ELPIDA_ALIGN_DUMP=$OUT/dump.csv taskset -c "$CPU" "$BIN" "$@" --format=json 2>/dev/null \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2 > "$OUT/res-$r.txt"
	python3 "$HERE/blocks.py" "$OUT/dump.csv" > "$OUT/s-$r.csv"
	rm -f "$OUT/dump.csv"
done
