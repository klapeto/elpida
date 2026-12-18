#!/bin/sh
# The full run's 20 single-thread benchmarks (elpida-affinity-test: the full run's instances and arguments, 5 s each),
# pinned to one processor, REPEATS runs per benchmark (the tool alternates them with OS-scheduled runs, not used here).
# Run from a CI package's bin directory, detached, no logins until OUT/done exists.
# Usage: run-overlap.sh OUT PROCESSOR REPEATS
OUT=$1; P=$2; N=$3
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
sleep 30
LC_ALL=C ./elpida-affinity-test --no-detect --processor="$P" --repeats="$N" --csv="$OUT/runs.csv" > "$OUT/summary.txt" 2>&1
echo "exit $?" >> "$OUT/log"
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
