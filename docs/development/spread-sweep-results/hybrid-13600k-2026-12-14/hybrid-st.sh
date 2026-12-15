#!/bin/bash
# Hybrid CPU (i5-13600K: P-cores CPUs 0-11 with HT, E-cores CPUs 12-19): the full run's 20 single-thread benchmarks
# (elpida-affinity-test: the full run's instances and arguments, no affinity, 5 s), OS-scheduled against pinned to a
# P-core (CPU 0) and against pinned to an E-core (CPU 12), the modes alternating. A sampler records every 0.5 s on
# which CPU each benchmark process's threads are (ps psr) and whether it was started with --affinity, to see where the
# OS places the unpinned thread.
# Run from the package's bin directory. Writes OUT/st-p.csv, OUT/st-e.csv (affinity-test --csv), OUT/st-p.txt,
# OUT/st-e.txt (its summary) and OUT/placement.csv: time,mode,pid,tid,psr,pcpu; touches OUT/done.
# Usage: hybrid-st.sh OUT REPEATS
OUT=$(realpath -m "$1"); N=$2
mkdir -p "$OUT"; echo "time,mode,pid,tid,psr,pcpu" > "$OUT/placement.csv"
(
	while [ ! -e "$OUT/done" ]; do
		t=$(date +%s.%N | cut -c1-14)
		for pid in $(pgrep -f -- '-benchmarks --index='); do
			mode=scheduled; tr '\0' ' ' < /proc/$pid/cmdline 2>/dev/null | grep -q -- '--affinity=' && mode=pinned
			ps -L -o tid=,psr=,pcpu= -p "$pid" 2>/dev/null | while read -r tid psr pcpu; do
				echo "$t,$mode,$pid,$tid,$psr,$pcpu"
			done
		done >> "$OUT/placement.csv"
		sleep 0.5
	done
) &
./elpida-affinity-test --no-detect --processor=0 --repeats="$N" --csv="$OUT/st-p.csv" > "$OUT/st-p.txt" 2>&1
sleep 30
./elpida-affinity-test --no-detect --processor=12 --repeats="$N" --csv="$OUT/st-e.csv" > "$OUT/st-e.txt" 2>&1
touch "$OUT/done"; wait
