#!/bin/sh
# The local 13600K at its default settings, desktop session open: 3 full runs of the CI package of f220a798
# (build 1267), after 60 s idle. Usage: run.sh PACKAGE_DIR
OUT=$(cd "$(dirname "$0")" && pwd); PKG=${1:?usage}
{ date; uptime; cat /sys/devices/system/cpu/intel_pstate/no_turbo /sys/devices/system/cpu/intel_pstate/status;
  sort /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor | uniq -c;
  cat /sys/devices/system/cpu/cpu0/cpufreq/energy_performance_preference; } > "$OUT/session.start"
sleep 60
date >> "$OUT/session.start"
cd "$PKG" && ./elpida-cli --iterations=3 --format=json --quiet --output="$OUT/13600k.json" > "$OUT/run.log" 2>&1
echo "exit $? $(date)" > "$OUT/session.end"
