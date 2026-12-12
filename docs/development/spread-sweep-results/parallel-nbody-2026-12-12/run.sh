#!/bin/sh
# Parallel NBody Simulation (math-benchmarks index 5: 2048 bodies, chunks of 16, all threads advance one system step
# by step, ChunkInput) on one thread (CPU 0, 10 s) and on all CPUs (pinned, 30 s); 3 rounds, alternating which goes
# first, 10 s pause after each run. Default machine settings. On a Raspberry Pi the temperature, clock and throttle
# flags are logged every second. Layout: ~/tnb/Benchmarks/math-benchmarks.
cd ~/tnb || exit 1
all=$(seq -s, 0 $(($(nproc) - 1)))
if command -v vcgencmd > /dev/null; then
	( while :; do
		echo "$(date +%T),$(vcgencmd measure_temp | tr -dc '0-9.'),$(vcgencmd measure_clock arm | cut -d= -f2),$(vcgencmd get_throttled | cut -d= -f2)"
		sleep 1
	done ) > monitor.csv &
	mon=$!
fi
echo "round,threads,start,result" > results.csv
one() {	# threads
	if [ "$1" = 1 ]; then
		extra="--affinity=0"; d=10
	else
		extra="--affinity=$all --concurrency-mode=ChunkInput --pin-threads"; d=30
	fi
	s=$(date +%T)
	r=$(LC_ALL=C ./Benchmarks/math-benchmarks --index=5 --config=2048 --config=16 $extra --microtask-duration=$d --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$s,$r" >> results.csv
	sleep 10
}
for round in 1 2 3; do
	case $round in 2) one N; one 1 ;; *) one 1; one N ;; esac
done
[ -n "$mon" ] && kill $mon
touch done
