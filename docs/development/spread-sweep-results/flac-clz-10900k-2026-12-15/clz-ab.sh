#!/bin/sh
# FLAC decoding (audio 0, the full run's configuration: none), pinned to CPU 2, 5 s micro tasks, address
# randomization on: three executables in turn, the order rotating each round:
#   ci1260  CI build 1260's audio-benchmarks (~/ref20261213, the reference session's package)
#   local   the working tree built with scripts/docker/ci-build.sh x86_64-linux-gnu (dr_flac's C leading-zero count)
#   lzcnt   the same build with DrFlac.c.o replaced by a test-only one that sets drflac__gIsLZCNTSupported, so
#           dr_flac uses its LZCNT path (see README)
# Writes OUT/results.csv: round,variant,result; touches OUT/done.
# Usage: clz-ab.sh OUT ROUNDS   (executables: ~/ref20261213/Benchmarks/audio-benchmarks, ~/clztest/audio-benchmarks-*)
OUT=$(realpath -m "$1"); N=$2
mkdir -p "$OUT"; echo "round,variant,result" > "$OUT/results.csv"
exe() { case $1 in ci1260) echo ~/ref20261213/Benchmarks/audio-benchmarks;; *) echo ~/clztest/audio-benchmarks-$1;; esac; }
one() {
	r=$(LC_ALL=C "$(exe "$2")" --index=0 --affinity=2 --microtask-duration=5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$1,$2,$r" >> "$OUT/results.csv"
}
for round in $(seq "$N"); do
	case $((round % 3)) in
	1) set -- ci1260 local lzcnt;; 2) set -- local lzcnt ci1260;; 0) set -- lzcnt ci1260 local;;
	esac
	for v in "$@"; do one "$round" "$v"; done
done
touch "$OUT/done"
