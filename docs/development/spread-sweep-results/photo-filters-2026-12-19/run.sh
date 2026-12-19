#!/bin/sh
# Photo filters (and XML as a control) single-thread spread against transparent huge pages: N rounds; in each, every
# benchmark once as shipped ("4k": mimalloc is built with MI_DEFAULT_ALLOW_THP=0 and turns THP off for the process)
# and once with transparent huge pages ("thp": system THP "always" and MIMALLOC_ALLOW_THP=1), the order alternating per
# round. Fixed kernel layout (setarch -R), same environment (env -i), pinned to CPU 2, 5 s micro tasks, perf stat for
# L1/L2 misses and TLB walks; /proc/vmstat thp_fault_alloc before and after each run (huge pages the run got).
# Run as root. Usage: run.sh BENCHMARKS_DIR OUT N
# Output: OUT/results.csv: round,benchmark,thp,result,instructions,cycles,l1d_repl,l2_miss,l2_stall,dtlb_walk,thp_faults
B=$(realpath "$1"); OUT=$(realpath -m "$2"); N=$3
EV=instructions:u,cycles:u,l1d.replacement:u,l2_rqsts.miss:u,cycle_activity.stalls_l2_miss:u,dtlb_load_misses.walk_completed:u
mkdir -p "$OUT"; echo "round,benchmark,thp,result,instructions,cycles,l1d_repl,l2_miss,l2_stall,dtlb_walk,thp_faults" > "$OUT/results.csv"
thp() { awk '$1=="thp_fault_alloc"{print $2}' /proc/vmstat; }
one() {	# round name mode executable args
	if [ "$3" = thp ]; then echo always > /sys/kernel/mm/transparent_hugepage/enabled; x=MIMALLOC_ALLOW_THP=1
	else echo madvise > /sys/kernel/mm/transparent_hugepage/enabled; x=MIMALLOC_ALLOW_THP=0; fi
	c="$OUT/c.txt"; t0=$(thp)
	r=$(env -i HOME=/root $x PATH=/usr/bin:/bin LC_ALL=C setarch "$(uname -m)" -R taskset -c 2 \
		perf stat -x, -o "$c" -e "$EV" \
		"$B/$4-benchmarks" $5 --affinity=2 --microtask-duration=5 --format=json 2>/dev/null \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	t1=$(thp)
	v=$(for e in instructions cycles l1d.replacement l2_rqsts.miss stalls_l2_miss walk_completed; do
		grep ",$e\|\.$e" "$c" | head -1 | cut -d, -f1; done | paste -sd,)
	echo "$1,$2,$3,$r,$v,$((t1 - t0))" >> "$OUT/results.csv"
}
for round in $(seq "$N"); do
	if [ $((round % 2)) = 1 ]; then A=4k B2=thp; else A=thp B2=4k; fi
	while IFS='|' read -r name exe args; do
		one "$round" "$name" $A "$exe" "$args"; one "$round" "$name" $B2 "$exe" "$args"
	done <<'LIST'
Photo filters|image|--index=9
XML Parsing|web|--index=0
LIST
done
echo madvise > /sys/kernel/mm/transparent_hugepage/enabled
touch "$OUT/done"
