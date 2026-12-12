#!/bin/sh
# C++ Compilation alone on 1-4 cores (pinned, CopyInput: one compile per thread, as the full run's multi-thread mode),
# 10 s microtasks, under perf stat (whole process, all threads). 2 rounds. Output: scaling.csv, perf-<round>-<n>.txt.
# Run from anywhere on the Pi; build 1259 in ~/elpida-ci/1259.
B=~/elpida-ci/1259
mkdir -p ~/pi-mt && cd ~/pi-mt || exit 1
echo "round,threads,result" > scaling.csv
for r in 1 2; do
	for n in 1 2 3 4; do
		aff=$(seq -s, 0 $((n - 1)))
		x=$(cd $B && sudo -n perf stat -x, -o ~/pi-mt/perf-$r-$n.txt \
			-e cycles,instructions,l1i_cache_refill,l2d_cache,l2d_cache_refill,bus_access \
			env LD_LIBRARY_PATH=$B/lib/aarch64-linux-gnu ./bin/Benchmarks/compilation-benchmarks --index=0 \
			--affinity=$aff --pin-threads --concurrency-mode=CopyInput --microtask-duration=10 --format=json |
			grep -o '"result":[0-9.e+]*' | cut -d: -f2)
		echo "$r,$n,$x" >> scaling.csv
		sleep 10
	done
done
