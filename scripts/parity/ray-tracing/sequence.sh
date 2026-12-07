#!/bin/bash
# The proposed multi-thread block: C++ compilation (copies, as today) then ray tracing (fixed frame, interleaved
# tiles, ChunkInput), back to back, all CPUs (no affinity, as the full run), at micro task duration 5 s and 30 s,
# alternating. REST idle seconds before each sequence. Writes OUT/results.csv: duration,run,benchmark,result and
# touches OUT/done. Needs ./compilation-benchmarks and ./image-fix in the current directory.
# Usage: sequence.sh OUT RUNS REST DURATIONS...
OUT=$1; N=$2; REST=$3; shift 3
mkdir -p "$OUT"; echo "duration,run,benchmark,result" > "$OUT/results.csv"
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
for run in $(seq "$N"); do
	if [ $((run % 2)) = 1 ]; then ds="$*"; else ds=$(echo "$@" | tr ' ' '\n' | tac | tr '\n' ' '); fi
	for d in $ds; do
		sleep "$REST"
		c=$(./compilation-benchmarks --index=0 --concurrency-mode=CopyInput --microtask-duration=$d --format=json | res)
		r=$(./image-fix --index=4 --config=1024 --config=6 --config=1 --concurrency-mode=ChunkInput --microtask-duration=$d --format=json | res)
		echo "$d,$run,compilation,$c" >> "$OUT/results.csv"
		echo "$d,$run,raytracing,$r" >> "$OUT/results.csv"
	done
done
touch "$OUT/done"
