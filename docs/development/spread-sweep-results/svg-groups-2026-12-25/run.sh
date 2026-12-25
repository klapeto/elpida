#!/bin/sh
# Tiled SVG with one canvas per group of threads (prototype of 2026-12-25) against build 1267 (one image, 16x16 tiles).
# Reference settings are set by the caller. Detached; no logins until done exists.
# Per round, in a rotated order: build 1267, and the prototype at tile sizes 8, 16 and 64 with 64, 4 or 1 threads per
# image. Each: single-thread (3 s, unpinned) and multi-thread (20 threads pinned, ChunkInput, 30 s), the full run's
# image (shape count 1, scale 0.25, 32 sub samples). Output: results.csv (round,variant,mode,result).
# Usage: run.sh OLD_BIN NEW_BIN ROUNDS
OUT=$(cd "$(dirname "$0")" && pwd); OLD=$1; NEW=$2; N=$3
V="old 8:64 8:4 8:1 16:64 16:4 64:64 64:4"
date > "$OUT/start"
sleep 30
echo "round,variant,mode,result" > "$OUT/results.csv"
r=1
while [ $r -le "$N" ]; do
	k=$(( (r - 1) % 8 ))
	order=$(echo $V | tr ' ' '\n' | awk -v k=$k '{a[NR-1]=$0} END{for(i=0;i<NR;i++) print a[(i+k)%NR]}')
	for v in $order; do
		if [ "$v" = old ]; then
			b=$OLD; extra=""
		else
			b=$NEW; extra="--config=\"${v%%:*}\" --config=\"${v##*:}\""
		fi
		st=$(eval "$b/Benchmarks/image-benchmarks" --index=6 --config='\"1\"' --config='\"0.25\"' --config='\"32\"' $extra \
			--microtask-duration=3 --format=json | sed 's/.*"result":\([0-9.e+-]*\).*/\1/')
		echo "$r,$v,single,$st" >> "$OUT/results.csv"
		mt=$(eval "$b/Benchmarks/image-benchmarks" --index=6 --config='\"1\"' --config='\"0.25\"' --config='\"32\"' $extra \
			--affinity=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19 --pin-threads --concurrency-mode=4 \
			--microtask-duration=30 --format=json | sed 's/.*"result":\([0-9.e+-]*\).*/\1/')
		echo "$r,$v,multi,$mt" >> "$OUT/results.csv"
	done
	echo "round $r $(date +%T)" >> "$OUT/log"
	r=$((r + 1))
done
date > "$OUT/end"
touch "$OUT/done"
