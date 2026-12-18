#!/bin/bash
# Trial of Xz decompression and Chess search on the 10900K (reference setup: turbo off, performance governor,
# perf_event_paranoid 0 for the profile). Run from the installed tree's bin directory, detached, no logins until
# OUT/done exists:
#   1. 10 full runs of the CLI (provisional base scores of the two, their spread inside the full run)
#   2. 15 pinned runs (CPU 0, 5 s) of each of the two benchmarks
#   3. perf record of Chess search (CPU 0, 10 s), for the share of Stockfish's output formatting
# Usage: run-10900k.sh OUT
set -u
OUT=$(realpath -m "$1"); mkdir -p "$OUT"
{
	date '+start %F %T'
	echo "no_turbo $(cat /sys/devices/system/cpu/intel_pstate/no_turbo)"
	echo "governor $(sort -u /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor | tr '\n' ' ')"
	echo "perf_event_paranoid $(cat /proc/sys/kernel/perf_event_paranoid)"
	uptime
} > "$OUT/log"
sleep 60
./elpida-cli --iterations=10 --format=json --quiet --output="$OUT/full.json" >> "$OUT/log" 2>&1
date '+full done %T' >> "$OUT/log"
echo "name,run,result" > "$OUT/pinned.csv"
for e in "Xz decompression|compression-benchmarks|--index=3" "Chess search|games-benchmarks|--index=0"; do
	IFS='|' read -r name bin args <<< "$e"
	for run in $(seq 15); do
		r=$(LC_ALL=C ./Benchmarks/$bin $args --affinity=0 --microtask-duration=5 --format=json 2>>"$OUT/log" \
			| grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$name,$run,$r" >> "$OUT/pinned.csv"
	done
done
date '+pinned done %T' >> "$OUT/log"
perf record -F 2000 -g -o "$OUT/chess.perf" ./Benchmarks/games-benchmarks --index=0 --affinity=0 \
	--microtask-duration=10 --format=json > /dev/null 2>>"$OUT/log"
perf report -i "$OUT/chess.perf" --no-children --sort dso --stdio > "$OUT/chess-dso.txt" 2>/dev/null
perf report -i "$OUT/chess.perf" --no-children --sort symbol --stdio -g none > "$OUT/chess-symbols.txt" 2>/dev/null
perf report -i "$OUT/chess.perf" --children --sort symbol --stdio -g none > "$OUT/chess-children.txt" 2>/dev/null
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
