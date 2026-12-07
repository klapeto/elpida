#!/bin/bash
# Does a pause between the two multi-thread benchmarks change ray tracing's result? The proposed full run,
# approximated as in full-sequence.sh (REST idle seconds, a single-thread block of 18 x 5 s, C++ compilation
# multi-thread then ray tracing multi-thread, DURATION s each), with GAP idle seconds between the two multi-thread
# benchmarks: 0 in odd runs and GAP in even runs, so slow drift (temperature of the room, the battery) affects both
# alike. Writes OUT/results.csv: run,gap,step,benchmark,mode,duration,start_seconds,result and touches OUT/done.
# Needs ./compilation-benchmarks and ./image-fix. Usage: gap-sequence.sh OUT RUNS REST DURATION GAP
OUT=$1; N=$2; REST=$3; D=$4; GAP=$5
mkdir -p "$OUT"; echo "run,gap,step,benchmark,mode,duration,start_seconds,result" > "$OUT/results.csv"
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
RT="./image-fix --index=4 --config=1024 --config=6 --config=1"
for run in $(seq "$N"); do
	if [ $((run % 2)) = 1 ]; then g=0; else g=$GAP; fi
	sleep "$REST"
	t0=$(date +%s.%N)
	for step in $(seq 18); do
		ts=$(echo "$(date +%s.%N) - $t0" | bc)
		if [ $((step % 2)) = 1 ]; then
			echo "$run,$g,$step,compilation,st,5,$ts,$(./compilation-benchmarks --index=0 --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		else
			echo "$run,$g,$step,raytracing,st,5,$ts,$($RT --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		fi
	done
	ts=$(echo "$(date +%s.%N) - $t0" | bc)
	echo "$run,$g,19,compilation,mt,$D,$ts,$(./compilation-benchmarks --index=0 --concurrency-mode=CopyInput --microtask-duration=$D --format=json | res)" >> "$OUT/results.csv"
	sleep "$g"
	ts=$(echo "$(date +%s.%N) - $t0" | bc)
	echo "$run,$g,20,raytracing,mt,$D,$ts,$($RT --concurrency-mode=ChunkInput --microtask-duration=$D --format=json | res)" >> "$OUT/results.csv"
done
touch "$OUT/done"
