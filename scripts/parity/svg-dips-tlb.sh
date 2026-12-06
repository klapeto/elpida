#!/bin/bash
# SVG single-thread, N runs with address randomisation on, pinned to CPU 2, counted every 250 ms: page-walk cycles
# (load, store, instruction TLB misses) and 4K aliasing. Output: tlb/on/fe-<r>.txt res-<r>.txt; touches tlb.done.
N=${1:-100}
B=${B:-~/elpida-tests/reference/ci-1251/bin/Benchmarks/image-benchmarks}   # the image-benchmarks to test
ARGS="--index=2 --config=1 --config=0.06 --config=32 --microtask-duration=5"
EV=cycles,instructions,dtlb_load_misses.walk_active,dtlb_store_misses.walk_active,itlb_misses.walk_active,ld_blocks_partial.address_alias
mkdir -p tlb/on
for r in $(seq "$N"); do
	LC_ALL=C taskset -c 2 perf stat -I 250 -x, -e "$EV" -o tlb/on/fe-$r.txt $B $ARGS --format=json 2>/dev/null \
		| grep -o "\"result\":[0-9.e+]*" | cut -d: -f2 > tlb/on/res-$r.txt
done
touch tlb.done
