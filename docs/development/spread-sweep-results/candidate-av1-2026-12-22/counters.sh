#!/bin/sh
# Memory check of the AV1 candidates on the 10900K: ROUNDS rounds of the two AV1 runs (0 1080p, 1 720p) pinned to PROCESSOR,
# 5 s, under perf stat (user mode): cycles, instructions, cycles stalled on L1D/L2/L3 misses, L3 demand misses.
# Run from the build's bin directory after run-av1.sh. Writes OUT/counters.csv: round,index,result,<counts>.
# INDICES (default "0 1"): the candidates to run.
# Usage: counters.sh OUT PROCESSOR ROUNDS [INDICES]
OUT=$1; P=$2; N=$3; IDX=${4:-0 1}
EV=cycles:u,instructions:u,cycle_activity.stalls_l1d_miss:u,cycle_activity.stalls_l2_miss:u,cycle_activity.stalls_l3_miss:u,longest_lat_cache.miss:u
mkdir -p "$OUT"
echo "round,index,result,cycles,instructions,stalls_l1d_miss,stalls_l2_miss,stalls_l3_miss,l3_miss" > "$OUT/counters.csv"
for round in $(seq "$N"); do
	for i in $IDX; do
		v=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C perf stat -x, -o "$OUT/c.txt" -e "$EV" ./Benchmarks/candidate4-benchmarks \
			--index=$i --affinity=$P --microtask-duration=5 --format=json 2>/dev/null | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		c=$(cut -d, -f1 "$OUT/c.txt" | grep -E '^[0-9]+$' | paste -sd,)
		echo "$round,$i,$v,$c" >> "$OUT/counters.csv"
	done
done
touch "$OUT/counters-done"
