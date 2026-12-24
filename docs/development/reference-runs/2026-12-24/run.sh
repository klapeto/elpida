#!/bin/sh
# Reference session: four CLI invocations of 10 full runs each (40 runs), as reference-run.md. Started detached;
# no logins until session.end exists.
cd "$(dirname "$0")"
date > session.start
for p in a b c d; do
	./elpida-cli --iterations=10 --format=json --quiet --output=reference-20261224$p.json > $p.log 2>&1
	echo "$p exit $? $(date +%T)" >> session.log
done
date > session.end
