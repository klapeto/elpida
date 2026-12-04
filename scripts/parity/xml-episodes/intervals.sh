#!/bin/bash
# Runs a benchmark N times pinned to one CPU under `perf stat -I 250` and keeps the counts of every 250 ms interval.
# Writes OUT/fe-<run>.txt (perf's CSV) and OUT/res-<run>.txt (the benchmark result). Analyze with episodes.py.
# See docs/development/run-to-run-spread.md ("XML parsing: misprediction episodes").
#
#   bash intervals.sh N OUT BINARY ARGS...     e.g. bash intervals.sh 20 out ./web-benchmarks --index=0 --microtask-duration=5
#
# CPU (default 2) is the CPU the benchmark is pinned to. EVENTS defaults to Intel Skylake-family names (i9-10900K); keep
# them at 4 or fewer besides cycles and instructions, or the CPU multiplexes them. PERCPU="2,12" counts those CPUs
# system-wide instead of the process (-C 2,12 -A), to see what runs on the sibling. Needs perf_event_paranoid <= 1
# (-1 for PERCPU). LC_ALL=C keeps perf from writing decimal commas.
N=$1; OUT=$2; BIN=$3; shift 3
CPU=${CPU:-2}
EVENTS=${EVENTS:-cycles,instructions,br_misp_retired.all_branches,br_misp_retired.conditional,baclears.any,int_misc.clear_resteer_cycles}
mkdir -p "$OUT"
for r in $(seq "$N"); do
	if [ -n "$PERCPU" ]; then
		LC_ALL=C perf stat -C "$PERCPU" -A -I 250 -x, -e "$EVENTS" -o "$OUT/fe-$r.txt" -- taskset -c "$CPU" "$BIN" "$@" --format=json
	else
		LC_ALL=C taskset -c "$CPU" perf stat -I 250 -x, -e "$EVENTS" -o "$OUT/fe-$r.txt" "$BIN" "$@" --format=json
	fi 2>/dev/null | grep -o '"result":[0-9.e+]*' | cut -d: -f2 > "$OUT/res-$r.txt"
done
