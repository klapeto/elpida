#!/bin/bash
# Matrix inverse single-thread runs pinned to CPU 2 under perf record -C 2 --switch-events (every context switch on the
# CPU, and 100 samples/s with the name of the running task), to see what runs on the CPU while the benchmark is not.
# Output: OUT/sw-<run>.data and OUT/res-<run>.txt. Touches OUT/done at the end.
OUT=${1:?out}; N=${2:-20}; shift 2
mkdir -p "$OUT"
for r in $(seq "$N"); do
	perf record -q -C 2 -F 100 --switch-events -o "$OUT/sw-$r.data" -- taskset -c 2 "$@" --format=json 2>/dev/null \
		| grep -o "\"result\":[0-9.e+]*" | cut -d: -f2 > "$OUT/res-$r.txt"
done
touch "$OUT/done"
