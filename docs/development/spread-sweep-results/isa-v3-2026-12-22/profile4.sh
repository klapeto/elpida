#!/bin/sh
# Profiles for the library-SIMD A/B: base and base-lib (single thread, CPU 2, 10 s each) of the benchmarks whose
# change with the libraries' own SIMD/asm paths is not explained by the library itself (JSON, XML, SQLite slower;
# route finding faster) and of SHA-256. Same output as profile.sh. Run in /tmp/isa on the 10900K set up as for
# ab-run.sh, perf_event_paranoid 0. Usage: profile4.sh OUT
OUT=$1
mkdir -p "$OUT"
echo "build,name,result" > "$OUT/results.csv"
sleep 10
while read name exe idx cfg; do
	for b in base base-lib; do
		cd /tmp/isa/$b/bin
		r=$(perf record -q -e cycles:u -o "$OUT/$b-$name.data" ./Benchmarks/$exe-benchmarks --index=$idx --affinity=2 \
			--microtask-duration=10 --format=json $cfg 2>/dev/null | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$b,$name,$r" >> "$OUT/results.csv"
		perf report -i "$OUT/$b-$name.data" --stdio --sort dso,symbol --percent-limit 0.5 2>/dev/null > "$OUT/$b-$name.txt"
	done
done <<LIST
json web 1
xml web 0
sqlite database 0
routefinding math 7
sha256 encryption 6
LIST
touch "$OUT/done"
