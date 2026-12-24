#!/bin/sh
# Profiles of the benchmarks that v3 changes most (single thread, CPU 2, 10 s each), for base and v3: the measured
# throughput and a flat cycle profile (perf record -e cycles:u, by symbol). Run in /tmp/isa on the 10900K set up as
# for ab-run.sh, perf_event_paranoid 0. Writes OUT/results.csv (build,name,result) and OUT/<build>-<name>.{data,txt}.
# Usage: profile.sh OUT
OUT=$1
mkdir -p "$OUT"
echo "build,name,result" > "$OUT/results.csv"
sleep 10
while read name exe idx cfg; do
	for b in base v3; do
		cd /tmp/isa/$b/bin
		r=$(perf record -q -e cycles:u -o "$OUT/$b-$name.data" ./Benchmarks/$exe-benchmarks --index=$idx --affinity=2 \
			--microtask-duration=10 --format=json $cfg 2>/dev/null | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$b,$name,$r" >> "$OUT/results.csv"
		perf report -i "$OUT/$b-$name.data" --stdio --sort dso,symbol --percent-limit 0.5 2>/dev/null > "$OUT/$b-$name.txt"
	done
done <<LIST
spectrogram math 5
flac audio 0
physics math 6
jpeg image 8
photofilters image 9
tiledrt image 5 --config=1024 --config=6
xml web 0
sqlite database 0
LIST
touch "$OUT/done"
