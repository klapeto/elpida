#!/bin/bash
# Precise (PEBS) samples of retired instructions, calls, loads and stores in single-thread C++ compilation (CopyInput,
# CPU 2), for the Linux build natively and the Windows build under Wine (its code runs natively, at its preferred
# base 0x140000000), to measure what the Windows x64 calling convention adds (abi-classify.py).
# User mode only. Rounds alternate which system runs first. Needs perf_event_paranoid <= 0 (precise events).
# Writes OUT/<system>-<round>.txt: one line per sample (event, thread, ip, symbol+offset, dso), aggregated with counts,
# and OUT/results.csv: system,round,result.
# Env: LIN (Linux package bin, default ~/elpida-ci/1256/bin), WIN (Windows package, default ~/elpida-ci/1256-win/x),
#      WINE (default ~/elpida-tests/proton/bin/wine64), WINEPREFIX (default ~/elpida-tests/wineprefix).
#      EVENTS (perf events, default the four above; instructions:uppp samples INST_RETIRED.PREC_DIST, without the
#      bias of instructions:upp)
# Usage: abi-record.sh OUT ROUNDS DURATION
OUT=$(realpath -m "$1"); N=$2; D=$3
LIN=${LIN:-$HOME/elpida-ci/1256/bin}; WIN=${WIN:-$HOME/elpida-ci/1256-win/x}
WINE=${WINE:-$HOME/elpida-tests/proton/bin/wine64}
export WINEPREFIX=${WINEPREFIX:-$HOME/elpida-tests/wineprefix} WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
EVENTS=${EVENTS:-instructions:upp,br_inst_retired.near_call:upp,mem_inst_retired.all_loads:upp,mem_inst_retired.all_stores:upp}
PERIODS="-c 100003"	# the same period for every event; the classifier multiplies back
mkdir -p "$OUT"; echo "system,round,result" > "$OUT/results.csv"
"$(dirname "$WINE")/wineserver" -p	# keep the server (and services) up between runs
"$WINE" wineboot -i > /dev/null 2>&1
ARGS="--index=0 --concurrency-mode=CopyInput --affinity=2 --microtask-duration=$D --format=json"
one() {	# system round
	local data="$OUT/$1-$2.data" r
	if [ "$1" = linux ]; then
		r=$(cd "$LIN" && perf record -q -e "$EVENTS" $PERIODS -o "$data" -- taskset -c 2 ./Benchmarks/compilation-benchmarks $ARGS 2>/dev/null)
	else
		r=$(cd "$WIN" && perf record -q -e "$EVENTS" $PERIODS -o "$data" -- taskset -c 2 "$WINE" ./Benchmarks/compilation-benchmarks.exe $ARGS 2>/dev/null)
	fi
	echo "$1,$2,$(grep -o '"result":[0-9.e+]*' <<< "$r" | cut -d: -f2)" >> "$OUT/results.csv"
	perf script -i "$data" -F comm,event,ip,sym,symoff,dso 2>/dev/null | grep '^ *compilation-ben' \
		| awk '{ $1 = ""; print }' | sort | uniq -c > "$OUT/$1-$2.txt"
	rm -f "$data"
}
for run in $(seq "$N"); do
	if (( run % 2 )); then one linux "$run"; one wine "$run"; else one wine "$run"; one linux "$run"; fi
done
touch "$OUT/done"
