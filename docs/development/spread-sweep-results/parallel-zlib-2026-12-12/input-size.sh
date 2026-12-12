#!/bin/sh
# Parallel zlib compression on the Pi with 1 MB and 256 KB of input (64 KB blocks, level 6), one thread (CPU 0, 10 s)
# and 4 (pinned, 30 s), 2 rounds, the sizes alternating; 10 s pause after each run. Layout as run.sh.
cd ~/tz || exit 1
echo "round,size,threads,result" > input-size.csv
for round in 1 2; do
	case $round in 1) sizes="1048576 262144" ;; 2) sizes="262144 1048576" ;; esac
	for s in $sizes; do
		for t in 1 4; do
			if [ $t = 1 ]; then extra="--affinity=0"; d=10; else extra="--affinity=0,1,2,3 --concurrency-mode=ShareInput --pin-threads"; d=30; fi
			r=$(LC_ALL=C ./Benchmarks/compression-benchmarks --index=2 --config=$s --config=65536 --config=6 $extra --microtask-duration=$d --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
			echo "$round,$s,$t,$r" >> input-size.csv
			sleep 10
		done
	done
done
touch done
