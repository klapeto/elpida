#!/bin/sh
# Base scores of the final tiled SVG (canvas groups of 64 threads, 16x16 tiles): FULL full runs of the new build
# (elpida-cli, 10 per invocation), reference settings set by the caller. Detached; no logins until full.end exists.
# Usage: run-full.sh NEW_BIN FULL
OUT=$(cd "$(dirname "$0")" && pwd); NEW=$1; FULL=$2
date > "$OUT/full.start"
sleep 30
cd "$NEW" || exit 1
i=0
while [ $i -lt $((FULL / 10)) ]; do
	p=$(printf "\\$(printf %o $((97 + i)))")
	./elpida-cli --iterations=10 --format=json --quiet --output="$OUT/full-20261225$p.json" > "$OUT/full-$p.log" 2>&1
	echo "$p exit $? $(date +%T)" >> "$OUT/full.log"
	i=$((i + 1))
done
date > "$OUT/full.end"
