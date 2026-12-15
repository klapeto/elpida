#!/bin/sh
# Repeats chosen paddings of stack-sweep.sh at the full run's 5 s, ROUNDS rounds: AES-256-GCM inside its low band
# (1800, 2000, 2080, 2160) and outside (1000, 3000); XML at its four lowest paddings of the sweep (368, 1488, 2560,
# 2672) and four at the median (0, 1000, 2000, 3000). Same setup as stack-sweep.sh. Writes OUT/results.csv:
# round,pad,benchmark,result; touches OUT/done.
# Usage: stack-repeat.sh OUT ROUNDS
OUT=$(realpath -m "$1"); N=$2
mkdir -p "$OUT"; echo "round,pad,benchmark,result" > "$OUT/results.csv"
one() {	# round pad name executable index
	p=$(head -c "$2" /dev/zero | tr '\0' x)
	r=$(PAD="$p" LC_ALL=C setarch "$(uname -m)" -R ./Benchmarks/$4-benchmarks --index=$5 --affinity=2 \
		--microtask-duration=5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$3,$r" >> "$OUT/results.csv"
}
for round in $(seq "$N"); do
	for pad in 1800 2000 2080 2160 1000 3000; do one "$round" "$pad" aes encryption 4; done
	for pad in 368 1488 2560 2672 0 1000 2000 3000; do one "$round" "$pad" xml web 0; done
done
touch "$OUT/done"
