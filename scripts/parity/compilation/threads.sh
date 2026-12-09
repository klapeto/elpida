#!/bin/bash
# C++ compilation multi-thread (CopyInput, as the full run) at several thread counts, to compare how it scales on
# Linux and on Windows (threads.ps1 runs the same on Windows). Each LAYOUT is name=cpulist: the process is limited
# to those CPUs with --affinity (threads not pinned individually; one thread per CPU); name=all runs without affinity,
# as the full run. Rounds rotate the layout order. Run from the package's bin directory.
# Writes OUT/results.csv: layout,threads,run,result (CPU lists in OUT/layouts.txt) and touches OUT/done.
# Env: COMP (default ./Benchmarks/compilation-benchmarks).
# Usage: threads.sh OUT RUNS DURATION LAYOUT...
#   i9-10900K on Linux (CPU n and n+10 share a core): t1=2 t2=2,3 t5=0,1,2,3,4 t10=0,1,2,3,4,5,6,7,8,9 t20=all
OUT=$1; N=$2; D=$3; shift 3
COMP=${COMP:-./Benchmarks/compilation-benchmarks}
mkdir -p "$OUT"; echo "layout,threads,run,result" > "$OUT/results.csv"; printf '%s\n' "$@" > "$OUT/layouts.txt"
one() {	# name=cpulist run
	local name=${1%%=*} cpus=${1#*=} aff="" threads
	if [ "$cpus" = all ]; then threads=$(nproc); else threads=$(tr ',' '\n' <<< "$cpus" | wc -l); aff="--affinity=$cpus"; fi
	local r=$(LC_ALL=C $COMP --index=0 --concurrency-mode=CopyInput $aff --microtask-duration=$D --format=json \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$name,$threads,$2,$r" >> "$OUT/results.csv"
}
layouts=("$@")
for run in $(seq "$N"); do
	k=$(( (run - 1) % ${#layouts[@]} ))
	for i in $(seq 0 $(( ${#layouts[@]} - 1 ))); do one "${layouts[$(( (i + k) % ${#layouts[@]} ))]}" "$run"; done
done
touch "$OUT/done"
