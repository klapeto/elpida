#!/bin/bash
# Run-to-run spread sweep: N runs of every benchmark under perf stat, pinned to one CPU, one CSV per benchmark.
# See docs/development/run-to-run-spread.md.
#
#   bash sweep.sh BENCHMARKS_DIR OUT_DIR [N] [EXTRA...]
#
# BENCHMARKS_DIR holds the *-benchmarks executables (a Linux build's apps/Benchmarks, or a parity package's
# Benchmarks). N defaults to 15. Each EXTRA is "Name|/path/to/binary|args" for builds to compare, e.g.
#   "Base64 Decode final|$HOME/web-final|--index=3 --config=2048"
# Run on an idle machine with the performance governor and kernel.perf_event_paranoid <= 1 (perf-stat.sh). Summary:
#   python3 summary.py OUT_DIR
# Takes about 75 s per benchmark with N=15 (5 s per run). CPU and EVENTS are passed through to perf-stat.sh.
HERE=$(cd "$(dirname "$0")" && pwd)
PERF_STAT=$HERE/../base64-spread/perf-stat.sh
BENCH=$(cd "${1:?usage: sweep.sh BENCHMARKS_DIR OUT_DIR [N] [EXTRA...]}" && pwd)
OUT=$(realpath -m "${2:?usage: sweep.sh BENCHMARKS_DIR OUT_DIR [N] [EXTRA...]}")
N=${3:-15}
shift 3 2>/dev/null || shift $#
mkdir -p "$OUT"
L=(
"$@"
"AES-256-GCM|$BENCH/encryption-benchmarks|--index=4"
"C++ Compilation|$BENCH/compilation-benchmarks|--index=0"
"Chess search|$BENCH/games-benchmarks|--index=0"
"ECDSA P-256 signing|$BENCH/encryption-benchmarks|--index=5"
"FLAC decoding|$BENCH/audio-benchmarks|--index=0"
"JavaScript|$BENCH/scripting-benchmarks|--index=0"
"JPEG decoding|$BENCH/image-benchmarks|--index=8"
"Json Parsing|$BENCH/web-benchmarks|--index=1"
"Photo filters|$BENCH/image-benchmarks|--index=9"
"Physics simulation|$BENCH/math-benchmarks|--index=6"
"PNG decoding|$BENCH/image-benchmarks|--index=7"
"Ray Tracing|$BENCH/image-benchmarks|--index=4 --config=32"
"Regex|$BENCH/web-benchmarks|--index=4"
"Route finding|$BENCH/math-benchmarks|--index=7"
"SHA-256|$BENCH/encryption-benchmarks|--index=6"
"Spectrogram|$BENCH/math-benchmarks|--index=5"
"SQLite|$BENCH/database-benchmarks|--index=0"
"SVG Rasterization|$BENCH/image-benchmarks|--index=2 --config=1 --config=0.06 --config=32"
"XML Parsing|$BENCH/web-benchmarks|--index=0"
"Zlib compression|$BENCH/compression-benchmarks|--index=0 --config=16384"
"Zlib decompression|$BENCH/compression-benchmarks|--index=1"
)
for e in "${L[@]}"; do
	[ -n "$e" ] || continue
	IFS='|' read -r name bin args <<< "$e"
	f="$OUT/$(echo "$name" | tr ' +/' '_pp').csv"
	echo "$(date +%T) $name"
	# shellcheck disable=SC2086
	bash "$PERF_STAT" "$N" "$bin" $args > "$f"
done
echo "$(date +%T) done"
