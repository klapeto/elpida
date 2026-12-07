#!/bin/bash
# Does a multi-thread benchmark's result depend on whether it runs first or second? The proposed full run,
# approximated as in full-sequence.sh (REST idle seconds, a single-thread block of 18 x 5 s, then the two multi-thread
# benchmarks, DURATION s each, back to back), with the order of the two multi-thread benchmarks alternating: odd runs
# C++ compilation then ray tracing (the full run's order), even runs ray tracing then compilation.
# Writes OUT/results.csv: run,order,step,benchmark,mode,duration,start_seconds,result and touches OUT/done.
# Needs ./compilation-benchmarks and ./image-fix. Usage: order-sequence.sh OUT RUNS REST DURATION
OUT=$1; N=$2; REST=$3; D=$4
mkdir -p "$OUT"; echo "run,order,step,benchmark,mode,duration,start_seconds,result" > "$OUT/results.csv"
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
RT="./image-fix --index=4 --config=1024 --config=6 --config=1"
mt() {	# step benchmark
	local ts; ts=$(echo "$(date +%s.%N) - $t0" | bc)
	if [ "$2" = compilation ]; then
		echo "$run,$o,$1,compilation,mt,$D,$ts,$(./compilation-benchmarks --index=0 --concurrency-mode=CopyInput --microtask-duration=$D --format=json | res)" >> "$OUT/results.csv"
	else
		echo "$run,$o,$1,raytracing,mt,$D,$ts,$($RT --concurrency-mode=ChunkInput --microtask-duration=$D --format=json | res)" >> "$OUT/results.csv"
	fi
}
for run in $(seq "$N"); do
	if [ $((run % 2)) = 1 ]; then o=compilation-first; else o=raytracing-first; fi
	sleep "$REST"
	t0=$(date +%s.%N)
	for step in $(seq 18); do
		ts=$(echo "$(date +%s.%N) - $t0" | bc)
		if [ $((step % 2)) = 1 ]; then
			echo "$run,$o,$step,compilation,st,5,$ts,$(./compilation-benchmarks --index=0 --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		else
			echo "$run,$o,$step,raytracing,st,5,$ts,$($RT --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		fi
	done
	if [ $o = compilation-first ]; then mt 19 compilation; mt 20 raytracing; else mt 19 raytracing; mt 20 compilation; fi
done
touch "$OUT/done"
