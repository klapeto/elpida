#!/bin/bash
# C++ compilation at several micro task durations: single-thread on CPU 2 (counted every second, RSS sampled every
# second) and multi-thread on all CPUs (CopyInput, no affinity, as the full run). Rounds alternate the duration order.
# Writes OUT/results.csv: mode,duration,run,result, OUT/st-<d>-<run>.perf (perf stat -I 1000), OUT/st-<d>-<run>.rss
# (seconds since start, VmRSS kB) and touches OUT/done.
# Environment: CPU (single-thread CPU, default 2), PERF=0 (no counters, where perf is locked), REST (idle seconds before
# each run, default 0; on machines with turbo budgets, so every run starts rested).
# Usage: durations.sh OUT RUNS BINARY DURATIONS...
OUT=$1; N=$2; B=$3; shift 3
CPU=${CPU:-2}; REST=${REST:-0}
mkdir -p "$OUT"; echo "mode,duration,run,result" > "$OUT/results.csv"
EV=cycles,instructions,longest_lat_cache.miss,dtlb_load_misses.walk_active,page-faults
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
for run in $(seq "$N"); do
	if [ $((run % 2)) = 1 ]; then ds="$*"; else ds=$(echo "$@" | tr ' ' '\n' | tac | tr '\n' ' '); fi
	for d in $ds; do
		pre=""; [ "${PERF:-1}" != 0 ] && pre="perf stat -I 1000 -x, -e $EV -o $OUT/st-$d-$run.perf"
		sleep "$REST"
		LC_ALL=C taskset -c $CPU $pre $B --index=0 --microtask-duration=$d --format=json > "$OUT/st-$d-$run.json" &
		start=$(date +%s.%N)
		sleep 0.5
		pid=$(pgrep -n -f "^$B --index=0 --microtask-duration=$d")
		while kill -0 $! 2>/dev/null; do
			[ -n "$pid" ] && echo "$(echo "$(date +%s.%N) - $start" | bc) $(awk '/VmRSS/{print $2}' /proc/$pid/status 2>/dev/null)" >> "$OUT/st-$d-$run.rss"
			sleep 1
		done
		echo "st,$d,$run,$(res < "$OUT/st-$d-$run.json")" >> "$OUT/results.csv"
		sleep "$REST"
		echo "mt,$d,$run,$($B --index=0 --concurrency-mode=CopyInput --microtask-duration=$d --format=json | res)" >> "$OUT/results.csv"
	done
done
touch "$OUT/done"
