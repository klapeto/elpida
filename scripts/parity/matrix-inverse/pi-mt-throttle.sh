#!/bin/bash
# Multi-thread matrix inverse, old vs closed form, alternating; throttle/voltage/temperature logged every second
# (synced to disk so it survives a reset).
cd ~/elpida-tests/minv
( while :; do echo "$(date +%T) $(vcgencmd get_throttled) $(vcgencmd measure_temp) $(vcgencmd measure_volts core) $(vcgencmd measure_clock arm)" >> throttle.log; sync throttle.log; sleep 1; done ) &
LOGGER=$!
echo "round,variant,threads,result" > inv-mt.csv
for r in $(seq 16); do
	if [ $((r%2)) = 1 ]; then o="orig final"; else o="final orig"; fi
	for v in $o; do
		echo "$(date +%T) start $r $v" >> throttle.log
		x=$(./math-$v-aarch64 --index=3 --concurrency-mode=2 --format=json 2>/dev/null)
		echo "$r,$v,mt,$(echo "$x" | grep -o "\"result\":[0-9.e+]*" | cut -d: -f2)" >> inv-mt.csv; sync inv-mt.csv
	done
done
echo "$(date +%T) done" >> throttle.log
kill $LOGGER
