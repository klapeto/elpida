#!/bin/bash
# Where should the multi-thread block go, and is 60 s of compilation a warm-up for ray tracing? Runs alternate two
# orders of the proposed full run, after REST idle seconds:
#  st-first (odd runs): single-thread block (18 x 5 s, C++ compilation and ray tracing alternating, as in
#    full-sequence.sh), compilation multi-thread 60 s (CopyInput), then 12 back-to-back ray tracing multi-thread runs
#    of 5 s (fixed frame, interleaved tiles, ChunkInput): the last ones give the level the machine sustains;
#  mt-first (even runs): compilation multi-thread 60 s, 6 ray tracing multi-thread runs of 5 s (the 30 s of the full
#    run), then the single-thread block.
# Writes OUT/results.csv: run,order,step,benchmark,mode,duration,start_seconds,result and touches OUT/done.
# Env: COMP (default ./compilation-benchmarks), RT (default "./image-fix --index=4 --config=1024 --config=6 --config=1").
# Usage: mt-first-sequence.sh OUT RUNS REST
OUT=$1; N=$2; REST=$3
COMP=${COMP:-./compilation-benchmarks}
RT=${RT:-"./image-fix --index=4 --config=1024 --config=6 --config=1"}
mkdir -p "$OUT"; echo "run,order,step,benchmark,mode,duration,start_seconds,result" > "$OUT/results.csv"
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
line() { echo "$run,$o,$step,$1,$2,$3,$(echo "$(date +%s.%N) - $t0" | bc),$4" >> "$OUT/results.csv"; }
st_block() {
	for i in $(seq 18); do
		step=$((step + 1)); local ts; ts=$(echo "$(date +%s.%N) - $t0" | bc)
		if [ $((i % 2)) = 1 ]; then
			echo "$run,$o,$step,compilation,st,5,$ts,$($COMP --index=0 --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		else
			echo "$run,$o,$step,raytracing,st,5,$ts,$($RT --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
		fi
	done
}
compile_mt() {
	step=$((step + 1)); local ts; ts=$(echo "$(date +%s.%N) - $t0" | bc)
	echo "$run,$o,$step,compilation,mt,60,$ts,$($COMP --index=0 --concurrency-mode=CopyInput --microtask-duration=60 --format=json | res)" >> "$OUT/results.csv"
}
rt_mt() {	# count of 5 s runs
	for i in $(seq "$1"); do
		step=$((step + 1)); local ts; ts=$(echo "$(date +%s.%N) - $t0" | bc)
		echo "$run,$o,$step,raytracing,mt,5,$ts,$($RT --concurrency-mode=ChunkInput --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
	done
}
for run in $(seq "$N"); do
	sleep "$REST"
	t0=$(date +%s.%N); step=0
	if [ $((run % 2)) = 1 ]; then
		o=st-first; st_block; compile_mt; rt_mt 12
	else
		o=mt-first; compile_mt; rt_mt 6; st_block
	fi
done
touch "$OUT/done"
