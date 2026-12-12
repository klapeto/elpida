#!/bin/sh
# Release clang 19.1.7, 14.0.0 and 10.0.0 (aarch64 Linux binaries from github.com/llvm/llvm-project) compiling the
# C++ Compilation benchmark's source with the benchmark's driver options (clang++ -O3 -c -target x86_64-none-none,
# plus -std=gnu++17, clang 19's default, and -nostdinc), on the Pi 4: 1 process on CPU 0, then 4 processes on CPUs
# 0-3, each compiling in a loop for 25 s, under perf stat (all processes). 2 rounds, version order reversed in round 2.
# Needs perf allowed. Run in ~/oldclang (versions in ./<version>/clang-*, the source in ./test.cpp).
cd ~/oldclang || exit 1
# clang 14.0.0 and 10.0.0 need libtinfo.so.5: ./lib holds it, from Ubuntu 22.04's arm64 libtinfo5_6.3-2ubuntu0.4
# (unpacked, not installed)
export LD_LIBRARY_PATH=$PWD/lib
W=$(dirname "$(readlink -f "$0")")/worker.sh
EV=cycles,instructions,l1i_cache_refill,l2d_cache,l2d_cache_refill,bus_access
echo "version,diagnostics" > check.csv
for v in 19.1.7 14.0.0 10.0.0; do
	c=$(ls $v/clang-[0-9]* | head -1)
	echo "$v,$("$c" -std=gnu++17 -O3 -c -target x86_64-none-none -nostdinc -x c++ test.cpp -o /tmp/oldclang-check.o 2>&1 | grep -c -E 'error|warning')" >> check.csv
done
echo "round,version,processes,compiles,seconds,compiles_per_second" > results.csv
for r in 1 2; do
	case $r in 1) order="19.1.7 14.0.0 10.0.0" ;; 2) order="10.0.0 14.0.0 19.1.7" ;; esac
	for v in $order; do
		c=$(readlink -f $(ls $v/clang-[0-9]* | head -1))
		for n in 1 4; do
			perf stat -x, -o perf-$v-$n-$r.txt -e $EV sh -c "
				i=0; while [ \$i -lt $n ]; do taskset -c \$i sh $W $c 25 \$i > w-\$i.txt & i=\$((i + 1)); done; wait"
			tot=0
			for i in $(seq 0 $((n - 1))); do
				read cnt secs < w-$i.txt
				echo "$r,$v,$n,$cnt,$secs,$(echo "scale=4; $cnt / $secs" | bc)" >> results.csv
			done
			rm -f w-*.txt
			sleep 10
		done
	done
done
touch done
