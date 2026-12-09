#!/bin/bash
# C++ compilation multi-thread (CopyInput, as the full run) at several thread counts, the Linux build natively and the
# Windows build under Wine, interleaved: separates what the Windows build's code costs (it runs natively under Wine,
# the timed code makes no Windows API calls) from what Windows itself costs (Linux schedules the threads under Wine).
# Each LAYOUT is name=cpulist (--affinity, one thread per CPU) or name=all (no affinity, as the full run). Rounds
# rotate the layout order, and each layout alternates which system runs first.
# Writes OUT/results.csv: system,layout,threads,run,result (CPU lists in OUT/layouts.txt) and touches OUT/done.
# Env: LIN (Linux package bin, default ~/elpida-ci/1256/bin), WIN (Windows package, default ~/elpida-ci/1256-win/x),
#      WINE (default ~/elpida-tests/proton/bin/wine64), WINEPREFIX (default ~/elpida-tests/wineprefix).
# Usage: threads-wine.sh OUT RUNS DURATION LAYOUT...
#   i9-10900K on Linux (CPU n and n+10 share a core; Wine numbers the CPUs as Linux does):
#   t1=2 t10=0,1,2,3,4,5,6,7,8,9 t20=all
OUT=$(realpath -m "$1"); N=$2; D=$3; shift 3
LIN=${LIN:-$HOME/elpida-ci/1256/bin}; WIN=${WIN:-$HOME/elpida-ci/1256-win/x}
WINE=${WINE:-$HOME/elpida-tests/proton/bin/wine64}
export WINEPREFIX=${WINEPREFIX:-$HOME/elpida-tests/wineprefix} WINEDEBUG=-all WINEDLLOVERRIDES="mscoree,mshtml="
mkdir -p "$OUT"; echo "system,layout,threads,run,result" > "$OUT/results.csv"; printf '%s\n' "$@" > "$OUT/layouts.txt"
"$WINE" wineboot -i > /dev/null 2>&1
one() {	# system name=cpulist run
	local name=${2%%=*} cpus=${2#*=} aff="" threads r
	if [ "$cpus" = all ]; then threads=$(nproc); else threads=$(tr ',' '\n' <<< "$cpus" | wc -l); aff="--affinity=$cpus"; fi
	local args="--index=0 --concurrency-mode=CopyInput $aff --microtask-duration=$D --format=json"
	if [ "$1" = linux ]; then r=$(cd "$LIN" && LC_ALL=C ./Benchmarks/compilation-benchmarks $args 2>/dev/null)
	else r=$(cd "$WIN" && "$WINE" ./Benchmarks/compilation-benchmarks.exe $args 2>/dev/null); fi
	echo "$1,$name,$threads,$3,$(grep -o '"result":[0-9.e+]*' <<< "$r" | cut -d: -f2)" >> "$OUT/results.csv"
}
layouts=("$@")
for run in $(seq "$N"); do
	k=$(( (run - 1) % ${#layouts[@]} ))
	for i in $(seq 0 $(( ${#layouts[@]} - 1 ))); do
		l=${layouts[$(( (i + k) % ${#layouts[@]} ))]}
		if (( (run + i) % 2 )); then one linux "$l" "$run"; one wine "$l" "$run"
		else one wine "$l" "$run"; one linux "$l" "$run"; fi
	done
done
touch "$OUT/done"
