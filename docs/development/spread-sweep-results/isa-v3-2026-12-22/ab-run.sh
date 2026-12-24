#!/bin/sh
# A/B of the current set (ba6e877c): base (x86-64 parity baseline) against v3 (-march=x86-64-v3), one full run each per
# round, ROUNDS rounds (default 6), alternating which goes first (base v3, v3 base, ...). Run on the 10900K with turbo
# off and the performance governor, detached, no logins until ./done exists.
# Layout: /tmp/isa/{base,v3}/bin (the CI-image install trees of out/claude/isa-{base,v3}).
cd /tmp/isa
N=${1:-6}
{ date '+start %F %T'; uptime; } > runs.log
sleep 30
for r in $(seq "$N"); do
	if [ $((r % 2)) -eq 1 ]; then order="base v3"; else order="v3 base"; fi
	for b in $order; do
		s=$(date +%T)
		./$b/bin/elpida-cli --iterations=1 --format=json --quiet --output=result-$b-$r.json > cli-$b-$r.log 2>&1
		e=$?
		echo "$r $b $s $(date +%T) exit $e" >> runs.log
	done
done
date '+end %F %T' >> runs.log
touch done
