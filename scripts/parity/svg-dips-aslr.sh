#!/bin/bash
# SVG single-thread, N rounds; each round one run with address randomisation on and one with it off (setarch -R),
# order alternating, pinned to CPU 2, counted every 250 ms: 4K aliasing and front-end (DSB/MITE) events.
# Output: big/on/fe-<r>.txt res-<r>.txt and big/off/...; touches big.done at the end.
N=${1:-100}
B=${B:-~/elpida-tests/reference/ci-1251/bin/Benchmarks/image-benchmarks}   # the image-benchmarks to test
ARGS="--index=2 --config=1 --config=0.06 --config=32 --microtask-duration=5"
EV=cycles,instructions,ld_blocks_partial.address_alias,idq.dsb_uops,idq.mite_uops,dsb2mite_switches.penalty_cycles
mkdir -p big/on big/off
run() {
	local mode=$1 r=$2 pre=""
	[ "$mode" = off ] && pre="setarch -R"
	LC_ALL=C $pre taskset -c 2 perf stat -I 250 -x, -e "$EV" -o big/$mode/fe-$r.txt $B $ARGS --format=json 2>/dev/null \
		| grep -o "\"result\":[0-9.e+]*" | cut -d: -f2 > big/$mode/res-$r.txt
}
for r in $(seq "$N"); do
	if [ $((r % 2)) = 1 ]; then run on $r; run off $r; else run off $r; run on $r; fi
done
touch big.done
