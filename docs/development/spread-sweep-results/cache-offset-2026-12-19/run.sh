#!/bin/sh
# mimalloc's cache offset (MI_PAGE_CACHE_OFFSET) against single-thread spread: two local CI-image builds of the same
# tree (on: as is; off: -DMI_PAGE_CACHE_OFFSET=0), in DIR/on and DIR/off (Benchmarks/ and assets/ each). N rounds;
# in each, every benchmark once per build, the order alternating per round. The kernel's layout fixed (setarch -R),
# the same environment every run (env -i), pinned to CPU 2, the full run's 5 s micro tasks, perf stat for 4K
# aliasing. With the stack and the kernel's layout fixed, what still varies between runs is mimalloc's own
# placement (its random arena start and, with the offset on, the per-page block offset).
# Usage: run.sh DIR OUT N
# Output: OUT/results.csv: round,benchmark,build,result,instructions,alias; OUT/done.
DIR=$(realpath "$1"); OUT=$(realpath -m "$2"); N=$3
mkdir -p "$OUT"; echo "round,benchmark,build,result,instructions,alias" > "$OUT/results.csv"
one() {	# round name build executable args
	c="$OUT/c.txt"
	r=$(env -i HOME="$HOME" PATH=/usr/bin:/bin LC_ALL=C setarch "$(uname -m)" -R taskset -c 2 \
		perf stat -x, -o "$c" -e instructions:u,ld_blocks_partial.address_alias:u \
		"$DIR/$3/Benchmarks/$4-benchmarks" $5 --affinity=2 --microtask-duration=5 --format=json 2>/dev/null \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	i=$(grep ',instructions' "$c" | cut -d, -f1); a=$(grep 'address_alias' "$c" | cut -d, -f1)
	echo "$1,$2,$3,$r,$i,$a" >> "$OUT/results.csv"
}
for round in $(seq "$N"); do
	if [ $((round % 2)) = 1 ]; then A=on B=off; else A=off B=on; fi
	while IFS='|' read -r name exe args; do
		one "$round" "$name" $A "$exe" "$args"; one "$round" "$name" $B "$exe" "$args"
	done <<'LIST'
FLAC decoding|audio|--index=0
XML Parsing|web|--index=0
Json Parsing|web|--index=1
Regex|web|--index=4
AES-256-GCM|encryption|--index=4
Photo filters|image|--index=9
Physics simulation|math|--index=6
Route finding|math|--index=7
SQLite|database|--index=0
Spectrogram|math|--index=5
LIST
done
touch "$OUT/done"
