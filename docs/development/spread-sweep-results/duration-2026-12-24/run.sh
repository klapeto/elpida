#!/bin/bash
# Single-thread micro task duration test for the current set (2026-12-24): N rounds, each running every full-run
# single-thread benchmark (the full run's arguments) pinned to one CPU once per duration, the order of the durations
# rotated each round so no duration always runs first. scripts/parity/duration/run.sh with the current 21 benchmarks.
#
#   bash run.sh BENCHMARKS_DIR OUT.csv [N] [DURATIONS]      e.g. bash run.sh ./Benchmarks results.csv 12 "2 3 5"
#
# Output: round,benchmark,duration,result (summary: scripts/parity/duration/summary.py). CPU (default 2); CPU=none
# runs unpinned (OS-scheduled, as a full run's single-thread benchmarks).
B=$(cd "${1:?usage}" && pwd); OUT=${2:?usage}; N=${3:-12}; read -r -a D <<< "${4:-2 3 5}"; CPU=${CPU:-2}
L=(
"C++ Compilation|compilation|--index=0"
"ChaCha20-Poly1305|encryption|--index=7"
"Chess search|games|--index=0"
"ECDSA P-256 signing|encryption|--index=5"
"FLAC decoding|audio|--index=0"
"JavaScript|scripting|--index=0"
"JPEG decoding|image|--index=8"
"Json Parsing|web|--index=1"
"Parallel zlib compression|compression|--index=2 --config=1048576 --config=65536 --config=6"
"Photo filters|image|--index=9"
"Physics simulation|math|--index=6"
"PNG decoding|image|--index=7"
"Regex (Boost)|web|--index=4"
"Route finding|math|--index=7"
"SHA-256|encryption|--index=6"
"Spectrogram|math|--index=5"
"SQLite|database|--index=0"
"Tiled 3D Ray Tracing|image|--index=5 --config=1024 --config=6"
"Tiled Svg Rasterization|image|--index=6 --config=1 --config=0.25 --config=32"
"XML Parsing|web|--index=0"
"Zlib decompression|compression|--index=1"
)
echo "round,benchmark,duration,result" > "$OUT"
for r in $(seq "$N"); do
	k=$(( (r - 1) % ${#D[@]} )); order=("${D[@]:k}" "${D[@]:0:k}")
	for e in "${L[@]}"; do IFS="|" read -r name g args <<< "$e"
		for d in "${order[@]}"; do
			# shellcheck disable=SC2086
			if [ "$CPU" = none ]; then pin=(); else pin=(taskset -c "$CPU"); fi
			v=$("${pin[@]}" "$B/$g-benchmarks" $args --microtask-duration="$d" --format=json 2>/dev/null \
				| grep -o '"result":[0-9.e+]*' | cut -d: -f2)
			echo "$r,$name,$d,$v" >> "$OUT"
		done
	done
	echo "round $r $(date +%T)" >> "$OUT.log"
done
touch "$OUT.done"
