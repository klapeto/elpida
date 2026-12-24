#!/bin/sh
# A/B/C/D: base, v3, base-lib, v3-lib (make-lib-variants.sh), one full run each per round, ROUNDS rounds (default 5),
# the order rotated each round (round r starts at build r-1 of the list). Run on the 10900K with turbo off and the
# performance governor, detached, no logins until ./done4 exists. Layout: /tmp/isa/<build>/bin.
cd /tmp/isa
N=${1:-5}
{ date '+start %F %T'; uptime; } > runs4.log
sleep 30
set -- base v3 base-lib v3-lib
for r in $(seq "$N"); do
	k=$(( (r - 1) % 4 ))
	order=""
	for i in 0 1 2 3; do
		j=$(( (k + i) % 4 + 1 ))
		eval "b=\${$j}"
		order="$order $b"
	done
	for b in $order; do
		s=$(date +%T)
		./$b/bin/elpida-cli --iterations=1 --format=json --quiet --output=r4-$b-$r.json > cli4-$b-$r.log 2>&1
		echo "$r $b $s $(date +%T) exit $?" >> runs4.log
	done
done
date '+end %F %T' >> runs4.log
touch done4
