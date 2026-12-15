#!/bin/sh
# Main-stack offset sweep (prescott-2026-12-14 found Json's slow layout there decided by the stack's position in a
# cache line): without address randomization (setarch -R), the environment padded with a variable PAD of 0, 16, ...
# 4080 characters (moves the main stack by known bytes over a whole page; the kernel randomizes it in 16-byte steps),
# each benchmark once per padding in turn: Json Parsing (web 1), XML Parsing (web 0), AES-256-GCM (encryption 4), the
# full run's configurations (none), pinned to CPU 2, DUR-second micro tasks. Run from a package's directory
# (Benchmarks/). Writes OUT/results.csv: pad,benchmark,result; touches OUT/done.
# Usage: stack-sweep.sh OUT DUR
OUT=$(realpath -m "$1"); DUR=$2
mkdir -p "$OUT"; echo "pad,benchmark,result" > "$OUT/results.csv"
one() {	# pad name executable index
	r=$(PAD="$p" LC_ALL=C setarch "$(uname -m)" -R ./Benchmarks/$3-benchmarks --index=$4 --affinity=2 \
		--microtask-duration="$DUR" --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$r" >> "$OUT/results.csv"
}
for pad in $(seq 0 16 4080); do
	p=$(head -c "$pad" /dev/zero | tr '\0' x)
	one "$pad" json web 1
	one "$pad" xml web 0
	one "$pad" aes encryption 4
done
touch "$OUT/done"
