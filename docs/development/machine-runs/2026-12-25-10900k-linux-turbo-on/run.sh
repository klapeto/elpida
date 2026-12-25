#!/bin/sh
# The 10900K at its default settings (turbo on, powersave): 10 full runs of the CI package of f220a798 (build 1267),
# as a user runs them, after 120 s idle. Detached with setsid nohup; no logins until session.end exists.
cd "$(dirname "$0")"
{ date; uptime; cat /sys/devices/system/cpu/intel_pstate/no_turbo; } > session.start
sleep 120
date >> session.start
./elpida-cli --iterations=10 --format=json --quiet --output=t10900k-turbo-on.json > run.log 2>&1
echo "exit $? $(date)" > session.end
