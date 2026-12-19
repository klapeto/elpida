#!/bin/sh
# Repeats chosen paddings of stack-sweep.sh at the full run's 5 s, ROUNDS rounds: Tiled SVG single-thread inside its
# low band (2960, 2992, 3008, 3024, 3072) and outside (1000, 2000); FLAC at its nine lowest paddings of the sweep
# (0, 48, 912, 928, 1568, 2528, 2608, 3072, 3424) and three at the median (1000, 2000, 3000). Same setup as
# stack-sweep.sh. Writes OUT/results.csv: round,pad,benchmark,result; touches OUT/done.
# Usage: stack-repeat.sh OUT ROUNDS
OUT=$(realpath -m "$1"); N=$2
mkdir -p "$OUT"; echo "round,pad,benchmark,result" > "$OUT/results.csv"
one() {	# round pad name executable index args
	p=$(head -c "$2" /dev/zero | tr '\0' x)
	r=$(PAD="$p" LC_ALL=C setarch "$(uname -m)" -R ./Benchmarks/$4-benchmarks --index=$5 $6 --affinity=2 \
		--microtask-duration=5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$3,$r" >> "$OUT/results.csv"
}
for round in $(seq "$N"); do
	for pad in 2960 2992 3008 3024 3072 1000 2000; do one "$round" "$pad" tsvg image 6 "--config=1 --config=0.25 --config=32"; done
	for pad in 0 48 912 928 1568 2528 2608 3072 3424 1000 2000 3000; do one "$round" "$pad" flac audio 0 ""; done
done
touch "$OUT/done"
