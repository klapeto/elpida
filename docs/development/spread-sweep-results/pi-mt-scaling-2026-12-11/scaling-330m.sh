#!/bin/sh
# The same as scaling.sh on the i3-330M (2 cores x 2 threads, CPUs 0-1 and 2-3 are siblings): C++ Compilation alone on
# CPU 0, CPUs 0,2 (two cores), 0,2,1 and 0-3 (all threads), pinned, CopyInput, 10 s microtasks, under perf stat.
# 2 rounds. Waits until 20 minutes of uptime. Build 1259 x86_64 Linux CLI in ~/elpida-ci/1259.
B=~/elpida-ci/1259
mkdir -p ~/pi-mt && cd ~/pi-mt || exit 1
while [ $(cut -d. -f1 /proc/uptime) -lt 1200 ]; do sleep 10; done
echo "round,cpus,result" > scaling.csv
for r in 1 2; do
	for aff in 0 0,2 0,2,1 0,1,2,3; do
		x=$(cd $B && perf stat -x, -o ~/pi-mt/perf-$r-$aff.txt \
			-e cycles,instructions,l2_rqsts.references,l2_rqsts.miss,longest_lat_cache.miss,offcore_requests.demand.read_code \
			env LD_LIBRARY_PATH=$B/lib/x86_64-linux-gnu ./bin/Benchmarks/compilation-benchmarks --index=0 \
			--affinity=$aff --pin-threads --concurrency-mode=CopyInput --microtask-duration=10 --format=json |
			grep -o '"result":[0-9.e+]*' | cut -d: -f2)
		echo "$r,\"$aff\",$x" >> scaling.csv
		sleep 10
	done
done
touch done
