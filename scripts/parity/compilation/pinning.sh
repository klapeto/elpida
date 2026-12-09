#!/bin/bash
# C++ compilation multi-thread (CopyInput, as the full run), unpinned (no affinity and no pinning, as the full run)
# vs pinned (--pin-threads: one thread per CPU, all CPUs), alternating, with the mean CPU frequency (/proc/cpuinfo)
# and the CPU temperature (temp1_input of the first hwmon; on Zen 1 Threadripper k10temp's Tctl reads 27 °C above the
# die) logged every second. Run from the package's bin directory.
# Writes OUT/results.csv: variant,run,start,result, OUT/monitor.csv: time,mean_mhz,temp_c and touches OUT/done.
# Env: COMP (default ./Benchmarks/compilation-benchmarks), D (micro task seconds, default 60), REST (idle seconds
# before each run, default 0), PERF=1 (count each run with perf stat into OUT/perf-<variant>-<run>.txt: task-clock,
# cycles, instructions, cache-misses, page-faults, context-switches, cpu-migrations; cycles / task-clock is the real
# mean clock; needs perf_event_paranoid <= 0).
# Usage: pinning.sh OUT RUNS
OUT=$1; N=$2
COMP=${COMP:-./Benchmarks/compilation-benchmarks}; D=${D:-60}; REST=${REST:-0}
HW=$(ls /sys/class/hwmon/hwmon*/temp1_input 2>/dev/null | head -1)
mkdir -p "$OUT"; echo "variant,run,start,result" > "$OUT/results.csv"; echo "time,mean_mhz,temp_c" > "$OUT/monitor.csv"
( while [ ! -e "$OUT/done" ]; do
	echo "$(date +%s),$(awk '/^cpu MHz/ { s += $4; n++ } END { printf "%.0f", s / n }' /proc/cpuinfo),$( [ -n "$HW" ] && awk '{ printf "%.1f", $1 / 1000 }' "$HW")" >> "$OUT/monitor.csv"
	sleep 1
done ) &
one() {	# variant run
	local aff="" pre=""
	[ "$1" = pinned ] && aff=--pin-threads
	[ "$PERF" = 1 ] && pre="perf stat -x, -o $OUT/perf-$1-$2.txt -e task-clock,cycles,instructions,cache-misses,page-faults,context-switches,cpu-migrations --"
	sleep "$REST"
	local ts=$(date +%s)
	local r=$(LC_ALL=C $pre $COMP --index=0 --concurrency-mode=CopyInput $aff --microtask-duration=$D --format=json \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$ts,$r" >> "$OUT/results.csv"
}
for run in $(seq "$N"); do
	if [ $((run % 2)) = 1 ]; then one unpinned $run; one pinned $run; else one pinned $run; one unpinned $run; fi
done
touch "$OUT/done"; wait
