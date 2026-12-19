#!/bin/sh
# Main-stack offset sweep (method of stack-offset-10900k-2026-12-14) for the two results with layout lows in the
# 2026-12-18 reference session: Tiled SVG Rasterization single-thread (image 6, the full run's configurations) and
# FLAC decoding (audio 0). Without address randomization (setarch -R), the environment padded with a variable PAD of
# 0, 16, ... 4080 characters (moves the main stack by known bytes over a whole page; the kernel randomizes it in
# 16-byte steps), each benchmark once per padding in turn, pinned to CPU 2, DUR-second micro tasks. Run from a
# package's directory (bin/). Writes OUT/results.csv: pad,benchmark,result; touches OUT/done.
# Usage: stack-sweep.sh OUT DUR
OUT=$(realpath -m "$1"); DUR=$2
mkdir -p "$OUT"; echo "pad,benchmark,result" > "$OUT/results.csv"
one() {	# name executable index args
	r=$(PAD="$p" LC_ALL=C setarch "$(uname -m)" -R ./Benchmarks/$2-benchmarks --index=$3 $4 --affinity=2 \
		--microtask-duration="$DUR" --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$pad,$1,$r" >> "$OUT/results.csv"
}
for pad in $(seq 0 16 4080); do
	p=$(head -c "$pad" /dev/zero | tr '\0' x)
	one tsvg image 6 "--config=1 --config=0.25 --config=32"
	one flac audio 0 ""
done
touch "$OUT/done"
