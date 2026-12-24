#!/bin/sh
# Profiles of the changes the full runs measured but profile.sh/profile4.sh did not explain (single thread, CPU 2,
# 10 s each): v3 against base for parallel zlib, zlib decompression, tiled SVG and JavaScript; base-lib against base
# for parallel zlib, AES-256-GCM and ECDSA. Same output as profile.sh. Run in /tmp/isa on the 10900K set up as for ab-run.sh, perf_event_paranoid 0.
# Usage: profile5.sh OUT
OUT=$1
mkdir -p "$OUT"
echo "build,name,result" > "$OUT/results.csv"
sleep 10
while read builds name exe idx cfg; do
	for b in $(echo $builds | tr , ' '); do
		cd /tmp/isa/$b/bin
		r=$(perf record -q -e cycles:u -o "$OUT/$b-$name.data" ./Benchmarks/$exe-benchmarks --index=$idx --affinity=2 \
			--microtask-duration=10 --format=json $cfg 2>/dev/null | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$b,$name,$r" >> "$OUT/results.csv"
		perf report -i "$OUT/$b-$name.data" --stdio --sort dso,symbol --percent-limit 0.5 2>/dev/null > "$OUT/$b-$name.txt"
	done
done <<LIST
base,v3,base-lib parzlib compression 2 --config=1048576 --config=65536 --config=6
base,v3 zlibdec compression 1
base,v3 tiledsvg image 6 --config=1 --config=0.25 --config=32
base,v3 javascript scripting 0
base,base-lib aesgcm encryption 4
base,base-lib ecdsa encryption 5
LIST
touch "$OUT/done"
