#!/bin/bash
# Run-to-run spread at two micro task durations: N rounds, each running every full-run benchmark single-thread,
# pinned to one CPU, once per duration (interleaved). See docs/development/run-to-run-spread.md.
#
#   bash run.sh BENCHMARKS_DIR OUT.csv [N] [DURATIONS]      e.g. bash run.sh ./Benchmarks results.csv 10 "5 15"
#
# Output: round,benchmark,duration,result. Summary: python3 summary.py OUT.csv [MORE.csv...]
# CPU (default 2) can be overridden. Takes about 6.5 minutes per round with "5 15".
B=$(cd "${1:?usage: run.sh BENCHMARKS_DIR OUT.csv [N] [DURATIONS]}" && pwd)
OUT=${2:?usage: run.sh BENCHMARKS_DIR OUT.csv [N] [DURATIONS]}
N=${3:-10}; DURATIONS=${4:-5 15}; CPU=${CPU:-2}
L=(
"AES-256-GCM|encryption|--index=4"
"C++ Compilation|compilation|--index=0"
"ECDSA P-256 signing|encryption|--index=5"
"FLAC decoding|audio|--index=0"
"JavaScript|scripting|--index=0"
"JPEG decoding|image|--index=8"
"Json Parsing|web|--index=1"
"Photo filters|image|--index=9"
"Physics simulation|math|--index=6"
"PNG decoding|image|--index=7"
"Ray Tracing|image|--index=4 --config=32"
"Regex|web|--index=4"
"Route finding|math|--index=7"
"SHA-256|encryption|--index=6"
"Spectrogram|math|--index=5"
"SQLite|database|--index=0"
"SVG Rasterization|image|--index=2 --config=1 --config=0.06 --config=32"
"XML Parsing|web|--index=0"
"Zlib compression|compression|--index=0 --config=16384"
"Zlib decompression|compression|--index=1"
)
echo "round,benchmark,duration,result" > "$OUT"
for r in $(seq "$N"); do for e in "${L[@]}"; do IFS="|" read -r name g args <<< "$e"
	for d in $DURATIONS; do
		# shellcheck disable=SC2086
		v=$(taskset -c "$CPU" "$B/$g-benchmarks" $args --microtask-duration="$d" --format=json 2>/dev/null \
			| grep -o '"result":[0-9.e+]*' | cut -d: -f2)
		echo "$r,$name,$d,$v" >> "$OUT"
	done
done; done
