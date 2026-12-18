#!/bin/sh
# Trial of Xz decompression and Chess search: ROUNDS rounds of both, pinned to PROCESSOR, 5 s per run, for the overlap
# with the 20-benchmark set (method of overlap-2026-12-16). Run from the installed tree's bin directory, detached, no
# logins until OUT/done exists. Writes OUT/results.csv: round,name,result.
# Usage: run-cores.sh OUT PROCESSOR ROUNDS
OUT=$1; P=$2; N=$3
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
echo "round,name,result" > "$OUT/results.csv"
sleep 30
for round in $(seq "$N"); do
	for e in "Xz decompression|compression-benchmarks|--index=3" "Chess search|games-benchmarks|--index=0"; do
		name=${e%%|*}; rest=${e#*|}; bin=${rest%%|*}; args=${rest#*|}
		r=$(LC_ALL=C ./Benchmarks/$bin $args --affinity=$P --microtask-duration=5 --format=json 2>>"$OUT/log" \
			| grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$round,$name,$r" >> "$OUT/results.csv"
	done
done
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
