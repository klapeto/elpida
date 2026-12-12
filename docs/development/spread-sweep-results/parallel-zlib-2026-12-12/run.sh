#!/bin/sh
# Parallel zlib compression (compression-benchmarks index 2: 1 MB of generated text in 64 KB blocks, level 6, raw
# deflate with the previous 32 KB as dictionary, as pigz; all threads share the input, ShareInput) against Zlib
# compression (index 0, the full run's 16384 bytes at level 9: every thread its own copy, CopyInput) on one thread
# (CPU 0, 10 s) and on all CPUs (pinned, 30 s). 3 rounds, the order of the four runs rotated each round, 10 s pause
# after each run. Default machine settings. On a Raspberry Pi the temperature, clock and throttle flags are logged
# every second. Layout: ~/tz/Benchmarks/compression-benchmarks.
cd ~/tz || exit 1
all=$(seq -s, 0 $(($(nproc) - 1)))
if command -v vcgencmd > /dev/null; then
	( while :; do
		echo "$(date +%T),$(vcgencmd measure_temp | tr -dc '0-9.'),$(vcgencmd measure_clock arm | cut -d= -f2),$(vcgencmd get_throttled | cut -d= -f2)"
		sleep 1
	done ) > monitor.csv &
	mon=$!
fi
echo "round,benchmark,threads,start,result" > results.csv
one() {	# name threads
	case $1 in
	parallel) args="--index=2 --config=1048576 --config=65536 --config=6"; mode=ShareInput ;;
	copy) args="--index=0 --config=16384"; mode=CopyInput ;;
	esac
	if [ "$2" = 1 ]; then
		extra="--affinity=0"; d=10
	else
		extra="--affinity=$all --concurrency-mode=$mode --pin-threads"; d=30
	fi
	s=$(date +%T)
	r=$(LC_ALL=C ./Benchmarks/compression-benchmarks $args $extra --microtask-duration=$d --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$s,$r" >> results.csv
	sleep 10
}
set -- "parallel 1" "parallel N" "copy 1" "copy N"
for round in 1 2 3; do
	k=$((round - 1)); i=0
	while [ $i -lt 4 ]; do
		j=$(( (i + k) % 4 + 1 )); eval "x=\${$j}"
		one $x; i=$((i + 1))
	done
done
[ -n "$mon" ] && kill $mon
touch done
