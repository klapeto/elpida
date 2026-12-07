#!/bin/bash
# Multi-thread C++ compilation (CopyInput, all CPUs) at several micro task durations with a test build that logs every
# thread's window and iteration end times (ELPIDA_ITER_LOG, out/claude/src-comp). Rounds alternate the duration order.
# Writes OUT/results.csv: duration,run,result and OUT/iter-<d>-<run>.txt (lines "ITER start end iterationEnd..." in
# steady-clock ns, one per thread), touches OUT/done. REST: idle seconds before each run.
# Usage: window-log.sh OUT RUNS BINARY DURATIONS...
OUT=$1; N=$2; B=$3; shift 3; REST=${REST:-0}
mkdir -p "$OUT"; echo "duration,run,result" > "$OUT/results.csv"
for run in $(seq "$N"); do
	if [ $((run % 2)) = 1 ]; then ds="$*"; else ds=$(echo "$@" | tr ' ' '\n' | tac | tr '\n' ' '); fi
	for d in $ds; do
		sleep "$REST"
		r=$(ELPIDA_ITER_LOG=1 $B --index=0 --concurrency-mode=CopyInput --microtask-duration=$d --format=json \
			2> "$OUT/iter-$d-$run.txt" | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
		echo "$d,$run,$r" >> "$OUT/results.csv"
	done
done
touch "$OUT/done"
