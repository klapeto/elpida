#!/bin/sh
# A/B: base (x86-64 parity baseline) against v3 (-march=x86-64-v3), one full run each per turn, 4 rounds, alternating
# which goes first (base v3, v3 base, ...). Run on the 10900K with turbo off and the performance governor.
# Layout: /tmp/isa/{base,v3}/bin (the install trees of build.sh).
cd /tmp/isa
: > runs.log
for r in 1 2 3 4; do
	if [ $((r % 2)) -eq 1 ]; then order="base v3"; else order="v3 base"; fi
	for b in $order; do
		s=$(date +%T)
		./$b/bin/elpida-cli --iterations=1 --format=json --quiet --output=result-$b-$r.json > cli-$b-$r.log 2>&1
		e=$?
		echo "$r $b $s $(date +%T) exit $e" >> runs.log
	done
done
touch done
