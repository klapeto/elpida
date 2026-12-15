#!/bin/sh
# Json Parsing alone (web-benchmarks index 1, single-thread, 5 s, as the full run without the overhead arguments),
# RUNS runs with the default address randomization; saves each process's /proc/PID/maps and stat 1.5 s into the run (the
# measurement) to OUT/maps-N.txt and OUT/stat-N.txt and the results to OUT/results.csv: run,result. Run from ~/elpida/bin.
# Usage: json-layout.sh OUT RUNS [setarch options]
OUT=$1; N=$2; shift 2
mkdir -p "$OUT"; echo "run,result" > "$OUT/results.csv"
for i in $(seq "$N"); do
	LC_ALL=C setarch "$(uname -m)" "$@" ./Benchmarks/web-benchmarks --index=1 --microtask-duration=5 --concurrency-mode=0 \
		--format=json > "$OUT/out.json" &
	sleep 1.5
	pid=$(pgrep -n web-benchmarks); cat /proc/$pid/maps > "$OUT/maps-$i.txt"; cat /proc/$pid/stat > "$OUT/stat-$i.txt"
	wait
	echo "$i,$(grep -o '"result":[0-9.e+]*' "$OUT/out.json" | cut -d: -f2)" >> "$OUT/results.csv"
done
rm -f "$OUT/out.json"
