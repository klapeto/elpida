#!/bin/bash
# Ray tracing multi-thread on all CPUs (no affinity, as the full run): 5 s vs 30 s micro tasks, fixed-frame shared
# tiles (image-fix, ChunkInput) vs one frame per thread (image-base, ShareInput), alternating.
# Writes OUT/results.csv: variant,duration,rest,run,result and touches OUT/done.
# Usage: long-mt.sh OUT RUNS REST_SECONDS DURATIONS...   (REST: idle seconds before each run, so turbo budgets refill)
OUT=$1; N=$2; REST=$3; shift 3
mkdir -p "$OUT"; echo "variant,duration,rest,run,result" > "$OUT/results.csv"
one() {	# variant duration run
	local cmd
	[ "$1" = fix ] && cmd="./image-fix --index=4 --config=1024 --config=6 --concurrency-mode=ChunkInput" \
		|| cmd="./image-base --index=4 --config=32 --concurrency-mode=ShareInput"
	sleep "$REST"
	local r=$($cmd --microtask-duration=$2 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$REST,$3,$r" >> "$OUT/results.csv"
}
for run in $(seq "$N"); do for d in "$@"; do
	if [ $((run % 2)) = 1 ]; then one fix $d $run; one base $d $run; else one base $d $run; one fix $d $run; fi
done; done
touch "$OUT/done"
