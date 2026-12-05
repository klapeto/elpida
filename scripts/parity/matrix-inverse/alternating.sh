#!/bin/bash
# Matrix inverse old vs closed form, single- (CPU 2) and multi-thread, 16 rounds, order alternating; clock log.
# Expects math-orig and math-final (math-benchmarks builds) in ~/elpida-tests/minv; waits for the load to reach 0.
cd ~/elpida-tests/minv
while [ "$(cut -d" " -f1 /proc/loadavg | cut -d. -f1)" != 0 ]; do sleep 10; done
echo "$(date +%T) idle, starting" > temp.log
( while :; do echo "$(date +%T) $(cat /sys/class/thermal/thermal_zone0/temp) $(cat /sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq | tr "\n" " ")" >> temp.log; sleep 5; done ) &
LOGGER=$!
for m in st mt; do
	echo "round,variant,threads,result" > inv-$m.csv
	for r in $(seq 16); do
		if [ $((r%2)) = 1 ]; then o="orig final"; else o="final orig"; fi
		for v in $o; do
			if [ $m = st ]; then x=$(taskset -c 2 ./math-$v --index=3 --format=json 2>/dev/null)
			else x=$(./math-$v --index=3 --concurrency-mode=2 --format=json 2>/dev/null); fi
			echo "$r,$v,$m,$(echo "$x" | grep -o "\"result\":[0-9.e+]*" | cut -d: -f2)" >> inv-$m.csv
		done
	done
done
echo "$(date +%T) done" >> temp.log
kill $LOGGER
