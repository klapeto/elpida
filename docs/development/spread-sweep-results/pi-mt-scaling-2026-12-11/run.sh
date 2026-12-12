#!/bin/sh
# Raspberry Pi 4: 2 full runs of CI build 1259 (aarch64 Linux CLI) with temperature, ARM clock and the throttle flags
# logged every second. Run from ~/elpida-ci/1259; output in ~/pi-mt.
mkdir -p ~/pi-mt && cd ~/pi-mt || exit 1
: > runs.log
( while :; do
	echo "$(date +%T),$(vcgencmd measure_temp | tr -dc '0-9.'),$(vcgencmd measure_clock arm | cut -d= -f2),$(vcgencmd get_throttled | cut -d= -f2),$(cut -d' ' -f1 /proc/loadavg)"
	sleep 1
done ) > monitor.csv &
mon=$!
sleep 30
for r in 1 2; do
	s=$(date +%T)
	~/elpida-ci/1259/elpida --iterations=1 --format=json --quiet --output=result-$r.json > cli-$r.log 2>&1
	e=$?
	echo "$r $s $(date +%T) exit $e" >> runs.log
	sleep 60
done
kill $mon
touch done
