#!/bin/sh
# Input-size variants of the C++ Compilation benchmark (full, geometry, core; see build.sh) on 1..N threads, pinned,
# CopyInput, 10 s microtasks, under perf stat. 2 rounds; in each round every CPU set runs the variants in turn
# (rotating the order each round). Needs perf allowed (perf_event_paranoid <= 1 or root).
# Usage: run.sh <dir with full/ geometry/ core/> <perf events> <cpu set> [<cpu set> ...]   Output in the current dir.
B=$1; EV=$2; shift 2
echo "round,variant,cpus,result" > results.csv
for r in 1 2; do
	case $r in 1) order="full geometry core" ;; 2) order="core geometry full" ;; esac
	for aff in "$@"; do
		for v in $order; do
			x=$(perf stat -x, -o perf-$v-$r-$aff.txt -e "$EV" "$B/$v/compilation-benchmarks" --index=0 \
				--affinity=$aff --pin-threads --concurrency-mode=CopyInput --microtask-duration=10 --format=json |
				grep -o '"result":[0-9.e+]*' | cut -d: -f2)
			echo "$r,$v,\"$aff\",$x" >> results.csv
			sleep 5
		done
	done
done
touch done
