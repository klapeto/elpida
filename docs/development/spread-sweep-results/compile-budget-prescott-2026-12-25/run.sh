#!/bin/bash
# C++ Compilation single-thread on the Pentium 4 Prescott: the full run's benchmark (compilation-benchmarks --index=0,
# 3 s window), N rounds. Each round runs both builds in three modes: unpinned (as a full run's single-thread
# benchmarks since 2026-12-14), unpinned without the kernel's address-space randomization (setarch -R) and pinned to
# CPU 0 (taskset, as the full run did before), the order of the builds alternated per round. Records the thermal throttle counters before and after. Detached; no logins until OUT/done exists.
#
#   bash run.sh OUT N OLD_BIN NEW_BIN     e.g. bash run.sh ~/cb 15 ~/elpida/bin ~/elpida/bin-chacha
OUT=$(realpath -m "${1:?usage}"); N=${2:?usage}; OLD=${3:?usage}; NEW=${4:?usage}
mkdir -p "$OUT"
thr() { for c in /sys/devices/system/cpu/cpu*/thermal_throttle; do echo "$c $(cat "$c"/core_throttle_count) $(cat "$c"/core_throttle_total_time_ms)"; done; }
{ date '+start %F %T'; uptime; thr; } > "$OUT/log"
echo "round,build,mode,result" > "$OUT/results.csv"
sleep 30
for r in $(seq "$N"); do
	if [ $((r % 2)) = 1 ]; then order="old new"; else order="new old"; fi
	for b in $order; do
		case $b in
		old) d=$OLD ;;
		new) d=$NEW ;;
		esac
		for a in unpinned norandom pinned; do
			case $a in
			unpinned) pre=() ;;
			norandom) pre=(setarch -R) ;;
			pinned) pre=(taskset -c 0) ;;
			esac
			v=$("${pre[@]}" "$d/Benchmarks/compilation-benchmarks" --index=0 --microtask-duration=3 --format=json \
				2>/dev/null | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
			echo "$r,$b,$a,$v" >> "$OUT/results.csv"
		done
	done
	echo "round $r $(date +%T)" >> "$OUT/log"
done
{ date '+end %F %T'; thr; } >> "$OUT/log"
touch "$OUT/done"
