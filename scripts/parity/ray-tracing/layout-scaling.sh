#!/bin/bash
# Tiled 3D Ray Tracing (CI package, image-benchmarks index 5, 1024 frame, 6x6 samples) on chosen CPU sets, to see
# how the shared tile counter and busy flags scale across cores, L3 groups (CCX) and dies. Run from the package's bin
# directory. Each LAYOUT is name=cpulist (e.g. ccx1=0,1,2); name=all runs on every CPU without affinity (as the full
# run); a single CPU runs single-thread pinned with taskset. Runs rotate the layout order per round.
# Writes OUT/results.csv: layout,threads,run,result (CPU lists in OUT/layouts.txt) and touches OUT/done.
# Usage: layout-scaling.sh OUT RUNS DURATION LAYOUT...
OUT=$1; N=$2; D=$3; shift 3
BIN=${RT:-"./Benchmarks/image-benchmarks --index=5 --config=1024 --config=6"}
mkdir -p "$OUT"; echo "layout,threads,run,result" > "$OUT/results.csv"; printf '%s\n' "$@" > "$OUT/layouts.txt"
one() {	# name=cpulist run
	local name=${1%%=*} cpus=${1#*=} cmd threads
	if [ "$cpus" = all ]; then
		threads=$(nproc); cmd="$BIN --concurrency-mode=ChunkInput"
	elif [[ "$cpus" != *,* ]]; then
		threads=1; cmd="taskset -c $cpus $BIN"
	else
		threads=$(tr ',' '\n' <<< "$cpus" | wc -l); cmd="$BIN --concurrency-mode=ChunkInput --affinity=$cpus"
	fi
	local r=$(LC_ALL=C $cmd --microtask-duration=$D --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$name,$threads,$2,$r" >> "$OUT/results.csv"
}
layouts=("$@")
for run in $(seq "$N"); do
	k=$(( (run - 1) % ${#layouts[@]} ))
	for i in $(seq 0 $(( ${#layouts[@]} - 1 ))); do one "${layouts[$(( (i + k) % ${#layouts[@]} ))]}" "$run"; done
done
touch "$OUT/done"
