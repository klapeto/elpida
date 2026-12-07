#!/bin/bash
# How long does an all-thread load take to reach the level the machine sustains? REST idle seconds, the single-thread
# block of the proposed full run (18 x 5 s, C++ compilation and ray tracing alternating, as in full-sequence.sh), then
# STEPS back-to-back multi-thread ray tracing runs of 5 s (fixed frame, interleaved tiles, ChunkInput). The results of
# the 5 s runs over time show when the boost ends.
# Writes OUT/results.csv: run,step,benchmark,mode,duration,start_seconds,result and touches OUT/done.
# Env: COMP (default ./compilation-benchmarks), RT (default "./image-fix --index=4 --config=1024 --config=6 --config=1").
# Usage: warmup-sequence.sh OUT RUNS REST STEPS
OUT=$1; N=$2; REST=$3; STEPS=$4
COMP=${COMP:-./compilation-benchmarks}
RT=${RT:-"./image-fix --index=4 --config=1024 --config=6 --config=1"}
mkdir -p "$OUT"; echo "run,step,benchmark,mode,duration,start_seconds,result" > "$OUT/results.csv"
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
for run in $(seq "$N"); do
	sleep "$REST"
	t0=$(date +%s.%N)
	for step in $(seq 18); do
		ts=$(echo "$(date +%s.%N) - $t0" | bc)
		if [ $((step % 2)) = 1 ]; then
			echo "$run,$step,compilation,st,5,$ts,$($COMP --index=0 --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		else
			echo "$run,$step,raytracing,st,5,$ts,$($RT --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		fi
	done
	for step in $(seq 19 $((18 + STEPS))); do
		ts=$(echo "$(date +%s.%N) - $t0" | bc)
		echo "$run,$step,raytracing,mt,5,$ts,$($RT --concurrency-mode=ChunkInput --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
	done
done
touch "$OUT/done"
