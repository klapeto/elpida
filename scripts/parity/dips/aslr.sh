#!/bin/bash
# Low runs of single-thread benchmarks: is it the address layout or the time? N rounds; in each round every benchmark
# runs once with address randomisation on and once off (setarch -R), the order alternating per round, pinned to CPU
# $CPU, counted every 250 ms with perf stat. See run-to-run-spread.md (2026-12-13 low runs).
# Usage: aslr.sh OUT_DIR N BENCHMARKS_DIR "name|group|index|args" ...
# Output: OUT_DIR/<name>/{on,off}/{c,res}-<round>.txt; OUT_DIR/done at the end.
OUT=$1 N=$2 B=$3; shift 3
CPU=${CPU:-2}
EV=${EVENTS:-cycles,instructions,ld_blocks_partial.address_alias,ld_blocks.store_forward,br_misp_retired.all_branches}
run() {
	local name=$1 group=$2 index=$3 args=$4 mode=$5 r=$6 pre=""
	[ "$mode" = off ] && pre="setarch -R"
	mkdir -p "$OUT/$name/$mode"
	# shellcheck disable=SC2086
	LC_ALL=C $pre taskset -c "$CPU" perf stat -I 250 -x, -e "$EV" -o "$OUT/$name/$mode/c-$r.txt" \
		"$B/$group-benchmarks" --index="$index" $args --microtask-duration=5 --format=json 2>/dev/null \
		| grep -o '"result":[0-9.e+-]*' | cut -d: -f2 > "$OUT/$name/$mode/res-$r.txt"
}
for r in $(seq "$N"); do
	for e in "$@"; do
		IFS='|' read -r name group index args <<< "$e"
		if [ $((r % 2)) = 1 ]; then
			run "$name" "$group" "$index" "$args" on "$r"; run "$name" "$group" "$index" "$args" off "$r"
		else
			run "$name" "$group" "$index" "$args" off "$r"; run "$name" "$group" "$index" "$args" on "$r"
		fi
	done
done
touch "$OUT/done"
