#!/bin/bash
# 20 XML runs with per-interval counters on CPU 2 (intervals.sh, PERCPU=2) and a per-second clock/temperature log.
cd ~/elpida-tests/xml1065
while [ "$(cut -d" " -f1 /proc/loadavg | cut -d. -f1)" != 0 ]; do sleep 10; done
( while :; do echo "$(date +%T) $(cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_cur_freq) $(cat /sys/class/thermal/thermal_zone*/temp 2>/dev/null | sort -n | tail -1)" >> clock.log; sleep 1; done ) &
L=$!
PERCPU=2 EVENTS=cycles,instructions,instructions:k,br_misp_retired.cond:u,br_misp_retired.cond:k bash intervals.sh 20 kuser ./web-benchmarks --index=0 --microtask-duration=5
kill $L; touch done
