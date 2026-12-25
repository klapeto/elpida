#!/bin/sh
# Tiled SVG with 16x16 tiles (OLD: CI package of build 1267) against 8x8 tiles (NEW: the working tree of 2026-12-25),
# then the new build's base scores. Reference settings (turbo off, performance governor, timers stopped) are set by the
# caller. Detached; no logins until session.end exists.
#   1. ROUNDS rounds, the builds' order alternated per round: tiled SVG single-thread (3 s, unpinned) and multi-thread
#      (20 threads pinned, ChunkInput, 30 s), the full run's configuration (shape count 1, scale 0.25, 32 sub samples).
#   2. FULL full runs of the new build (elpida-cli, 10 per invocation).
# Usage: run.sh OLD_BIN NEW_BIN ROUNDS FULL
OUT=$(cd "$(dirname "$0")" && pwd); OLD=$1; NEW=$2; N=$3; FULL=$4
date > "$OUT/session.start"
sleep 30
echo "round,build,mode,result" > "$OUT/ab.csv"
for r in $(seq "$N"); do
	if [ $((r % 2)) = 1 ]; then order="old new"; else order="new old"; fi
	for b in $order; do
		case $b in
		old) d=$OLD ;;
		new) d=$NEW ;;
		esac
		st=$("$d/Benchmarks/image-benchmarks" --index=6 --config='"1"' --config='"0.25"' --config='"32"' \
			--microtask-duration=3 --format=json | grep -o '[0-9.e+]*')
		echo "$r,$b,single,$st" >> "$OUT/ab.csv"
		mt=$("$d/Benchmarks/image-benchmarks" --index=6 --config='"1"' --config='"0.25"' --config='"32"' \
			--affinity=0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19 --pin-threads --concurrency-mode=4 \
			--microtask-duration=30 --format=json | grep -o '[0-9.e+]*')
		echo "$r,$b,multi,$mt" >> "$OUT/ab.csv"
	done
	echo "ab round $r $(date +%T)" >> "$OUT/session.log"
done
cd "$NEW/.." || exit 1
i=0
while [ $i -lt $((FULL / 10)) ]; do
	p=$(printf "\\$(printf %o $((97 + i)))")
	./bin/elpida-cli --iterations=10 --format=json --quiet --output="$OUT/full-20261225$p.json" > "$OUT/$p.log" 2>&1
	echo "$p exit $? $(date +%T)" >> "$OUT/session.log"
	i=$((i + 1))
done
date > "$OUT/session.end"
