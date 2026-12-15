#!/bin/sh
# As clz-ab.sh, with the variants local, lzcnt and bsr (the build with a test-only dr_flac.h whose drflac__clz is
# the aarch64 path's code, `x == 0` check and __builtin_clzll, which is BSR on baseline x86-64: dr_flac-bsr.diff).
# Writes OUT/results.csv: round,variant,result; touches OUT/done.
# Usage: clz-bsr.sh OUT ROUNDS   (executables: ~/clztest/audio-benchmarks-*)
OUT=$(realpath -m "$1"); N=$2
mkdir -p "$OUT"; echo "round,variant,result" > "$OUT/results.csv"
one() {
	r=$(LC_ALL=C ~/clztest/audio-benchmarks-"$2" --index=0 --affinity=2 --microtask-duration=5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$r" >> "$OUT/results.csv"
}
for round in $(seq "$N"); do
	case $((round % 3)) in
	1) set -- local lzcnt bsr;; 2) set -- lzcnt bsr local;; 0) set -- bsr local lzcnt;;
	esac
	for v in "$@"; do one "$round" "$v"; done
done
touch "$OUT/done"
