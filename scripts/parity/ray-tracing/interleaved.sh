#!/bin/bash
# Ray tracing, fixed frame, interleaved vs square tiles (image-fix, third config: 1 interleaved, 0 square), 10900K
# numbering (CPUs 0-9 one per core, 10-19 their siblings). Needs perf_event_paranoid <= 0 for the memory part.
# Writes OUT/results.csv: part,layout,frame,threads,duration,run,result (CPU lists not written: no commas in fields),
# OUT/perf-<layout>-<frame>-<threads>-<run>.txt and touches OUT/done.
#   part order:   interleaved single-thread at several micro task durations
#   part memory:  interleaved 1024, square 1024, interleaved 256 (1 MB frame, fits in L3), 1 and 20 threads, counted
#   part scaling: interleaved, 1, 2, 5, 10, 11 (two on core 0), 20 threads
#   part spread:  interleaved, 20 runs single-thread and all CPUs (no affinity, as the full run)
#   tile costs:   OUT/costs-interleaved-<n>.txt (tile-costs 1024 6 1), single-thread on CPU 2
# Usage: interleaved.sh OUT
OUT=$1
mkdir -p "$OUT"; echo "part,layout,frame,threads,duration,run,result" > "$OUT/results.csv"
EV=cycles,instructions,longest_lat_cache.miss,dtlb_store_misses.walk_active,resource_stalls.sb,cycle_activity.stalls_l3_miss
declare -A CPUS=([1]=2 [2]=2,3 [5]=0,1,2,3,4 [10]=0,1,2,3,4,5,6,7,8,9 [11]=0,1,2,3,4,5,6,7,8,9,10 [20]=all)
one() {	# part layout frame threads duration run [perf]
	local mode="" aff="" pin="" pre=""
	[ "$4" -gt 1 ] && mode=--concurrency-mode=ChunkInput
	[ "${CPUS[$4]}" != all ] && aff="--affinity=${CPUS[$4]}"
	[ "$4" = 1 ] && pin="taskset -c 2"
	[ -n "$7" ] && pre="perf stat -x, -e $EV -o $OUT/perf-$2-$3-$4-$6.txt --"
	local r=$(LC_ALL=C $pin $pre ./image-fix --index=4 --config=$3 --config=6 --config=$2 $mode $aff \
		--microtask-duration=$5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$3,$4,$5,$6,$r" >> "$OUT/results.csv"
}
for run in 1 2 3; do for d in 0.5 1 2 5 10 15; do one order 1 1024 1 $d $run; done; done
for run in 1 2 3 4 5; do for t in 1 20; do
	one memory 1 1024 $t 5 $run perf; one memory 0 1024 $t 5 $run perf; one memory 1 256 $t 5 $run perf
done; done
for run in 1 2 3 4 5; do for t in 1 2 5 10 11 20; do one scaling 1 1024 $t 5 $run; done; done
for run in $(seq 20); do for t in 1 20; do one spread 1 1024 $t 5 $run; done; done
for i in 1 2 3; do taskset -c 2 ./tile-costs 1024 6 1 > "$OUT/costs-interleaved-$i.txt"; done
touch "$OUT/done"
