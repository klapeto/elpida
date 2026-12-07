#!/bin/bash
# Ray tracing: fixed-frame shared tiles (image-fix) vs one frame copy per thread (image-base), 10900K numbering
# (CPUs 0-9 one per core, 10-19 their siblings). Writes OUT/results.csv: part,variant,threads,cpus,duration,run,result
# and touches OUT/done.
#   part order:   image-fix single-thread at several micro task durations (is a part of a round a fair sample?)
#   part scaling: 1, 2, 5, 10, 11 (two on core 0), 20 threads, both variants alternating
#   part spread:  20 runs single-thread and all-CPU (no affinity, as the full run), both variants alternating
# Usage: compare.sh OUT [FIX_SAMPLES]
OUT=$1; S=${2:-6}
FIX="./image-fix --index=4 --config=1024 --config=$S"
BASE="./image-base --index=4 --config=32"
mkdir -p "$OUT"; echo "part,variant,threads,cpus,duration,run,result" > "$OUT/results.csv"
one() {	# part variant threads cpus duration run
	local cmd mode=""
	[ "$2" = fix ] && cmd=$FIX || cmd=$BASE
	if [ "$3" -gt 1 ]; then [ "$2" = fix ] && mode=--concurrency-mode=ChunkInput || mode=--concurrency-mode=ShareInput; fi
	local aff=""; [ "$4" != all ] && aff="--affinity=$4"
	local pin=""; [ "$3" = 1 ] && pin="taskset -c $4"
	local r=$($pin $cmd $mode $aff --microtask-duration=$5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$3,$4,$5,$6,$r" >> "$OUT/results.csv"
}
for run in 1 2 3; do for d in 0.5 1 2 5 10 15; do one order fix 1 2 $d $run; done; done
declare -A CPUS=([1]=2 [2]=2,3 [5]=0,1,2,3,4 [10]=0,1,2,3,4,5,6,7,8,9 [11]=0,1,2,3,4,5,6,7,8,9,10 [20]=all)
for run in 1 2 3 4 5; do for t in 1 2 5 10 11 20; do
	if [ $((run % 2)) = 1 ]; then one scaling fix $t ${CPUS[$t]} 5 $run; one scaling base $t ${CPUS[$t]} 5 $run
	else one scaling base $t ${CPUS[$t]} 5 $run; one scaling fix $t ${CPUS[$t]} 5 $run; fi
done; done
for run in $(seq 20); do for t in 1 20; do
	if [ $((run % 2)) = 1 ]; then one spread fix $t ${CPUS[$t]} 5 $run; one spread base $t ${CPUS[$t]} 5 $run
	else one spread base $t ${CPUS[$t]} 5 $run; one spread fix $t ${CPUS[$t]} 5 $run; fi
done; done
touch "$OUT/done"
