#!/bin/bash
# One full run of the CLI with a power log, to see turbo budgets and power limits. Every 0.5 s it records the package
# energy (RAPL), the mean and highest CPU clock and the package temperature; each line of the CLI's progress output
# gets a timestamp, so the log can be matched to the benchmarks. See docs/development/reference-run.md.
#
#   bash power-log.sh ELPIDA_CLI OUT_PREFIX [IDLE_SECONDS]       e.g. bash power-log.sh ./elpida-cli stock 180
#
# Waits IDLE_SECONDS first (default 180, enough for the i9-10900K's turbo budget to refill), then writes
# OUT_PREFIX.json (results), OUT_PREFIX-power.csv (time,energy_uj,mean_mhz,max_mhz,package_c) and
# OUT_PREFIX-progress.log. Summary: python3 power-summary.py OUT_PREFIX BenchmarkBaseScores.hpp
# The energy counter is root-only: sudo chmod o+r /sys/class/powercap/intel-rapl:0/energy_uj (until reboot).
# Intel only (intel-rapl, coretemp).
CLI=$(realpath "${1:?usage: power-log.sh ELPIDA_CLI OUT_PREFIX [IDLE_SECONDS]}")
P=${2:?usage: power-log.sh ELPIDA_CLI OUT_PREFIX [IDLE_SECONDS]}
IDLE=${3:-180}
E=/sys/class/powercap/intel-rapl:0/energy_uj
cat "$E" > /dev/null || exit 1
T=$(grep -l "Package id 0" /sys/class/hwmon/hwmon*/temp*_label | head -1 | sed s/label/input/)
for f in /sys/class/powercap/intel-rapl:0/constraint_*_{name,power_limit_uw,time_window_us}; do
	echo "$(basename "$f"): $(cat "$f" 2>/dev/null)"
done
sleep "$IDLE"
(
	while :; do
		f=$(cat /sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq \
			| awk '{ s += $1; if ($1 > m) m = $1 } END { printf "%.0f,%.0f", s / NR / 1000, m / 1000 }')
		echo "$(date +%s.%N),$(cat "$E"),$f,$(($(cat "$T") / 1000))"
		sleep 0.5
	done
) > "$P-power.csv" &
L=$!
(cd "$(dirname "$CLI")" && ./"$(basename "$CLI")" --format=json --output="$OLDPWD/$P.json") 2>&1 \
	| while IFS= read -r line; do echo "$(date +%s.%N) $line"; done > "$P-progress.log"
sleep 20
kill $L
