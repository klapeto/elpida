#!/bin/bash
# Reference session (docs/development/reference-run.md): four CLI invocations of 10 full runs each (40 runs).
# Run on the reference machine from the extracted CI package directory, detached (setsid nohup), after turbo was
# turned off and the performance governor set; no logins until session-done exists.
set -u
cd "$(dirname "$0")"
{
	date '+start %F %T'
	echo "no_turbo $(cat /sys/devices/system/cpu/intel_pstate/no_turbo)"
	echo "governor $(sort -u /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor | tr '\n' ' ')"
	uptime
} > session.log
sleep 60
for part in a b c d; do
	./elpida-cli --iterations=10 --format=json --quiet --output=reference-20261215$part.json >> session.log 2>&1
	date "+$part done %T" >> session.log
done
date '+end %F %T' >> session.log
touch session-done
