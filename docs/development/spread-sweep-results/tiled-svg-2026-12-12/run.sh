#!/bin/sh
# Tiled Svg Rasterization (image-benchmarks index 6: one 256x256 image, scale 0.25, 32 sub samples, all threads share
# its 16x16 tiles, ChunkInput) against Svg Rasterization (index 2, the full run's 0.06 / 32: every thread its own copy,
# CopyInput) on one thread (CPU 0) and on all CPUs (pinned). 3 rounds, the order of the four runs rotated each round,
# 10 s single-thread, 30 s multi-thread, 10 s pause after each run. Default machine settings. On a Raspberry Pi the
# temperature, clock and throttle flags are logged every second. Layout: ~/tsvg/Benchmarks/image-benchmarks.
cd ~/tsvg || exit 1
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
	tiled) args="--index=6 --config=1 --config=0.25 --config=32"; mode=ChunkInput ;;
	copy) args="--index=2 --config=1 --config=0.06 --config=32"; mode=CopyInput ;;
	esac
	if [ "$2" = 1 ]; then
		extra="--affinity=0"; d=10
	else
		extra="--affinity=$all --concurrency-mode=$mode --pin-threads"; d=30
	fi
	s=$(date +%T)
	r=$(LC_ALL=C ./Benchmarks/image-benchmarks $args $extra --microtask-duration=$d --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$s,$r" >> results.csv
	sleep 10
}
set -- "tiled 1" "tiled N" "copy 1" "copy N"
for round in 1 2 3; do
	k=$((round - 1)); i=0
	while [ $i -lt 4 ]; do
		j=$(( (i + k) % 4 + 1 )); eval "x=\${$j}"
		one $x; i=$((i + 1))
	done
done
[ -n "$mon" ] && kill $mon
touch done
