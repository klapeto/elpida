#!/bin/bash
# The proposed full run, approximated: REST idle seconds, a single-thread block of 18 x 5 s (C++ compilation and ray
# tracing alternating, on any CPU, as the full run's single-thread benchmarks), then C++ compilation multi-thread
# (CopyInput) and ray tracing multi-thread (fixed frame, interleaved tiles, ChunkInput), DURATION s each, back to back.
# Writes OUT/results.csv: run,step,benchmark,mode,duration,start_seconds,result and touches OUT/done.
# Needs ./compilation-benchmarks and ./image-fix. Usage: full-sequence.sh OUT RUNS REST DURATION
OUT=$1; N=$2; REST=$3; D=$4
mkdir -p "$OUT"; echo "run,step,benchmark,mode,duration,start_seconds,result" > "$OUT/results.csv"
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
RT="./image-fix --index=4 --config=1024 --config=6 --config=1"
for run in $(seq "$N"); do
	sleep "$REST"
	t0=$(date +%s.%N)
	for step in $(seq 18); do
		ts=$(echo "$(date +%s.%N) - $t0" | bc)
		if [ $((step % 2)) = 1 ]; then
			echo "$run,$step,compilation,st,5,$ts,$(./compilation-benchmarks --index=0 --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		else
			echo "$run,$step,raytracing,st,5,$ts,$($RT --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		fi
	done
	ts=$(echo "$(date +%s.%N) - $t0" | bc)
	echo "$run,19,compilation,mt,$D,$ts,$(./compilation-benchmarks --index=0 --concurrency-mode=CopyInput --microtask-duration=$D --format=json | res)" >> "$OUT/results.csv"
	ts=$(echo "$(date +%s.%N) - $t0" | bc)
	echo "$run,20,raytracing,mt,$D,$ts,$($RT --concurrency-mode=ChunkInput --microtask-duration=$D --format=json | res)" >> "$OUT/results.csv"
done
touch "$OUT/done"
