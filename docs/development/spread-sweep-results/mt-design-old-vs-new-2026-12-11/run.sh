#!/bin/sh
# Old (all 18 benchmarks multi-thread) against new (compilation and tiled ray tracing multi-thread) full runs on one
# machine at its default settings: 2 rounds, alternating which goes first (old new, new old), 60 s pause after each
# run. On a Raspberry Pi the temperature, clock and throttle flags are logged every second.
# Layout: ~/mtdesign/{old,new}/bin/elpida-cli (the install trees of build.sh). Output in ~/mtdesign.
cd ~/mtdesign || exit 1
: > runs.log
if command -v vcgencmd > /dev/null; then
	( while :; do
		echo "$(date +%T),$(vcgencmd measure_temp | tr -dc '0-9.'),$(vcgencmd measure_clock arm | cut -d= -f2),$(vcgencmd get_throttled | cut -d= -f2)"
		sleep 1
	done ) > monitor.csv &
	mon=$!
fi
for r in 1 2; do
	case $r in 1) order="old new" ;; 2) order="new old" ;; esac
	for b in $order; do
		s=$(date +%T)
		./$b/bin/elpida-cli --iterations=1 --format=json --quiet --output=result-$b-$r.json > cli-$b-$r.log 2>&1
		e=$?
		echo "$r $b $s $(date +%T) exit $e" >> runs.log
		sleep 60
	done
done
[ -n "$mon" ] && kill $mon
touch done
