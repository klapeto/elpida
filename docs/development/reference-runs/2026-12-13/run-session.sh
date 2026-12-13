#!/bin/bash
# Reference session (docs/development/reference-run.md): two CLI invocations of 10 full runs each.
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
./elpida-cli --iterations=10 --format=json --quiet --output=reference-20261213.json >> session.log 2>&1
date '+first done %T' >> session.log
./elpida-cli --iterations=10 --format=json --quiet --output=reference-20261213b.json >> session.log 2>&1
date '+end %F %T' >> session.log
touch session-done
