#!/bin/sh
# Tiled SVG: CI package of f39f6ecc (build 1271) against the local build of the same tree that measured the base
# scores. Reference settings are set by the caller. Detached; no logins until done exists.
# Per round, order alternated: single-thread (3 s, unpinned) and multi-thread (20 threads pinned, ChunkInput, 30 s)
# with the full run's configuration (shape count 1, scale 0.25, 32 sub samples, 16x16 tiles, 64 threads per image).
# Output: results.csv (round,build,mode,result).
# Usage: run.sh CI_BIN LOCAL_BIN ROUNDS
OUT=$(cd "$(dirname "$0")" && pwd); CI=$1; LOCAL=$2; N=$3
C="--index=6 --config=1 --config=0.25 --config=32 --config=16 --config=64"
date > "$OUT/start"
sleep 30
echo "round,build,mode,result" > "$OUT/results.csv"
r=1
while [ $r -le "$N" ]; do
	if [ $((r % 2)) -eq 1 ]; then order="ci local"; else order="local ci"; fi
	for v in $order; do
		if [ "$v" = ci ]; then b=$CI; else b=$LOCAL; fi
		st=$("$b/Benchmarks/image-benchmarks" $C --microtask-duration=3 --format=json | sed 's/.*"result":\([0-9.e+-]*\).*/\1/')
		echo "$r,$v,single,$st" >> "$OUT/results.csv"
		mt=$("$b/Benchmarks/image-benchmarks" $C --affinity=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19 \
			--pin-threads --concurrency-mode=4 --microtask-duration=30 --format=json | sed 's/.*"result":\([0-9.e+-]*\).*/\1/')
		echo "$r,$v,multi,$mt" >> "$OUT/results.csv"
	done
	echo "round $r $(date +%T)" >> "$OUT/log"
	r=$((r + 1))
done
date > "$OUT/end"
touch "$OUT/done"
