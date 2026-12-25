#!/bin/bash
# C++ Compilation single-thread on the Pentium 4 Prescott against the window (--microtask-duration), both builds,
# unpinned, N rounds, the durations in a rotated order per round.
#
#   bash run-window.sh OUT.csv N OLD_BIN NEW_BIN "DURATIONS"   e.g. bash run-window.sh w.csv 2 ~/elpida/bin ~/elpida/bin-chacha "2 3 4 5 6"
OUT=${1:?usage}; N=${2:?usage}; OLD=${3:?usage}; NEW=${4:?usage}; read -r -a D <<< "${5:?usage}"
echo "round,build,duration,result" > "$OUT"
sleep 10
for r in $(seq "$N"); do
	k=$(( (r - 1) % ${#D[@]} )); order=("${D[@]:k}" "${D[@]:0:k}")
	for d in "${order[@]}"; do
		for b in old new; do
			case $b in
			old) dir=$OLD ;;
			new) dir=$NEW ;;
			esac
			v=$("$dir/Benchmarks/compilation-benchmarks" --index=0 --microtask-duration="$d" --format=json 2>/dev/null \
				| grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
			echo "$r,$b,$d,$v" >> "$OUT"
		done
	done
done
touch "$OUT.done"
