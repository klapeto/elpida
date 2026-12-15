#!/bin/sh
# AES-256-GCM (encryption 4) with the default address randomization, RUNS runs, pinned to CPU 2, 5 s (the full run's
# micro task); saves each process's /proc/PID/stat 1 s into the run (field 28: the start of the main stack) to
# OUT/stat-N.txt and the results to OUT/results.csv: run,result. Run from a package's directory (Benchmarks/).
# Usage: aes-random.sh OUT RUNS
OUT=$(realpath -m "$1"); N=$2
mkdir -p "$OUT"; echo "run,result" > "$OUT/results.csv"
for i in $(seq "$N"); do
	LC_ALL=C ./Benchmarks/encryption-benchmarks --index=4 --affinity=2 --microtask-duration=5 --format=json \
		> "$OUT/out.json" &
	sleep 1
	cat /proc/$(pgrep -n encryption-benc)/stat > "$OUT/stat-$i.txt"
	wait
	echo "$i,$(grep -o '"result":[0-9.e+]*' "$OUT/out.json" | cut -d: -f2)" >> "$OUT/results.csv"
done
rm -f "$OUT/out.json"; touch "$OUT/done"
