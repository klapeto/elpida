#!/bin/sh
# Test-only candidates (candidate2-benchmarks, out/claude/src-cand2): ROUNDS rounds; in each, every single-thread
# candidate pinned to PROCESSOR for 5 s, then the multi-threaded H.264 encoding unpinned. Run from the build's bin
# directory, inputs in ./in, detached, no logins until OUT/done exists. Writes OUT/results.csv: round,index,result.
# Usage: run-candidates.sh OUT PROCESSOR ROUNDS [INDICES]
OUT=$1; P=$2; N=$3; IDX=${4:-"0 1 2 3 4 5 7 8 9"}
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
echo "round,index,result" > "$OUT/results.csv"
sleep 30
for round in $(seq "$N"); do
	for i in $IDX 6; do
		aff="--affinity=$P"; [ "$i" = 6 ] && aff=""
		r=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C ./Benchmarks/candidate2-benchmarks --index=$i $aff --microtask-duration=5 \
			--format=json 2>>"$OUT/log" | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$round,$i,$r" >> "$OUT/results.csv"
	done
done
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
