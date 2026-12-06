#!/bin/bash
# SVG single-thread: 30 runs with memory-stall counters (ASLR on), then 30 runs with address randomisation off
# (setarch -R) and the same counters. Touches both.done at the end.
B=${B:-~/elpida-tests/reference/ci-1251/bin/Benchmarks/image-benchmarks}   # the image-benchmarks to test
ARGS="--index=2 --config=1 --config=0.06 --config=32 --microtask-duration=5"
EV=cycles,instructions,ld_blocks_partial.address_alias,ld_blocks.store_forward,mem_inst_retired.split_loads,mem_inst_retired.split_stores
EVENTS=$EV bash "$(dirname "$0")/xml-episodes/intervals.sh" 30 mem $B $ARGS
mkdir -p norand
for r in $(seq 30); do
	LC_ALL=C setarch -R taskset -c 2 perf stat -I 250 -x, -e "$EV" -o norand/fe-$r.txt $B $ARGS --format=json 2>/dev/null \
		| grep -o "\"result\":[0-9.e+]*" | cut -d: -f2 > norand/res-$r.txt
done
touch both.done
