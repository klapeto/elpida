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
"AES Decryption|encryption|--index=3 --config=131072"
"AES Encryption|encryption|--index=2 --config=131072"
"Base64 Decode|web|--index=3 --config=2048"
"Base64 Encode|web|--index=2 --config=2048"
"C++ Compilation|compilation|--index=0"
"FFT|math|--index=0 --config=2048"
"Json Parsing|web|--index=1"
"Matrix inverse 4x4|math|--index=3"
"Matrix mult 32x32|math|--index=2"
"NBody|math|--index=4"
"Ray Tracing|image|--index=4 --config=32"
"Regex|web|--index=4"
"RSA Decryption|encryption|--index=1"
"RSA Encryption|encryption|--index=0"
"SVG Rasterization|image|--index=2 --config=1 --config=0.06 --config=32"
"XML Parsing|web|--index=0"
"Zlib compression|compression|--index=0 --config=16384"
"Zlib decompression|compression|--index=1 --config=16384"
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
