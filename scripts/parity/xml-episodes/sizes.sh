#!/bin/bash
# XML input size test: web-<size> builds (same code, different embedded document), interleaved rounds with rotating
# order, each run pinned to CPU 2 under perf stat -C 2 -A -I 250 (as intervals.sh with PERCPU=2).
# Output: OUT/<size>/fe-<round>.txt, res-<round>.txt (analyse each with episodes.py). Touches OUT/done at the end.
OUT=${1:?out}; N=${2:-20}; shift 2; SIZES=("$@")
EVENTS=cycles,instructions,instructions:k,br_misp_retired.conditional:u,br_misp_retired.conditional:k,hw_interrupts.received
for s in "${SIZES[@]}"; do mkdir -p "$OUT/$s"; done
for r in $(seq "$N"); do
	k=${#SIZES[@]}
	for i in $(seq 0 $((k - 1))); do
		s=${SIZES[$(((i + r) % k))]}
		LC_ALL=C perf stat -C 2 -A -I 250 -x, -e "$EVENTS" -o "$OUT/$s/fe-$r.txt" -- taskset -c 2 ./web-$s --index=0 --microtask-duration=5 --format=json 2>/dev/null \
			| grep -o "\"result\":[0-9.e+]*" | cut -d: -f2 > "$OUT/$s/res-$r.txt"
	done
done
touch "$OUT/done"
