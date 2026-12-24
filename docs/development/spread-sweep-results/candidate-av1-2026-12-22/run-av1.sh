#!/bin/sh
# Test-only AV1 decoding candidates of 2026-12-22 (candidate4-benchmarks, out/claude/src-cand4): ROUNDS rounds; in each,
# index 0 (1080p) and 1 (720p) single-thread pinned to PROCESSOR for 5 s. Run from the build's bin directory, inputs
# in ./in, detached, no logins until OUT/done exists. Writes OUT/results.csv: round,index,mode,result; the candidates'
# check lines go to OUT/log.
# INDICES (default "0 1"): the candidates to run, 2 and 3 the encoders added the same day.
# Usage: run-av1.sh OUT PROCESSOR ROUNDS [INDICES]
OUT=$1; P=$2; N=$3; IDX=${4:-0 1}
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
echo "round,index,mode,result" > "$OUT/results.csv"
sleep 30
for round in $(seq "$N"); do
	for i in $IDX; do
		v=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C ./Benchmarks/candidate4-benchmarks --index=$i --affinity=$P \
			--microtask-duration=5 --format=json 2>>"$OUT/log" | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$round,$i,st,$v" >> "$OUT/results.csv"
	done
done
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
