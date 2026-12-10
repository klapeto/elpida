#!/bin/sh
# CI build check of the full run's pinning: 3 full runs with the CI CLI package, sampling every 2 s how many tasks of
# each running benchmark process are bound to a single CPU.
cd /tmp/ci-pin/x/bin
( while [ ! -e ../../done ]; do
	for p in $(pgrep -f 'Benchmarks/.*-benchmarks'); do
		n=0; b=0
		for t in /proc/$p/task/*; do
			a=$(awk '/Cpus_allowed_list/{print $2}' $t/status 2>/dev/null) || continue
			[ -n "$a" ] || continue
			n=$((n+1)); case "$a" in *-*|*,*) ;; *) b=$((b+1));; esac
		done
		echo "$(date +%T) $(tr '\0' ' ' < /proc/$p/cmdline | sed 's/.*Benchmarks\///; s/ --now-overhead[^ ]*//; s/ --loop-overhead[^ ]*//' | cut -c1-90) tasks=$n bound=$b"
	done
	sleep 2
done ) > ../../affinity.log 2>&1 &
date +%T > ../../start
./elpida-cli --iterations=3 --format=json --quiet --output=../../result.json > ../../cli.log 2>&1
echo "exit $?" >> ../../cli.log
date +%T > ../../end
touch ../../done
