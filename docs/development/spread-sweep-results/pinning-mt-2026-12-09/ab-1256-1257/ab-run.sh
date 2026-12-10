#!/bin/sh
# A/B: CI build 1256 (full run unpinned) against 1257 (full run pinned), one full run each per turn, 4 rounds,
# alternating which goes first (1256 1257, 1257 1256, ...). Run with turbo off and the performance governor.
cd /tmp/ab
: > runs.log
for r in 1 2 3 4; do
	if [ $((r % 2)) -eq 1 ]; then order="1256 1257"; else order="1257 1256"; fi
	for b in $order; do
		s=$(date +%T)
		./$b/bin/elpida-cli --iterations=1 --format=json --quiet --output=result-$b-$r.json > cli-$b-$r.log 2>&1
		echo "$r $b $s $(date +%T) exit $?" >> runs.log
	done
done
touch done
