#!/bin/sh
# i5-13600K (P-cores CPUs 0-11, E-cores 12-19): the 20 single-thread benchmarks of the i386 build pinned to a P-core
# (the reference for the Prescott and the Celeron M, which run i386), then FLAC decoding of the x86_64 build on a P-core
# and an E-core (the other 19 are unchanged since hybrid-13600k-2026-12-14). Powers the machine off at the end.
# Usage: run-13600k.sh OUT X64_BIN I386_BIN
OUT=$(realpath -m "$1"); X64=$2; I386=$3
unset LD_PRELOAD
mkdir -p "$OUT/p-i386" "$OUT/flac-x64"
{ date '+start %F %T'; uptime; } > "$OUT/log-13600k"
sleep 60
cd "$I386" && ../run-overlap.sh "$OUT/p-i386" 0 5
cd "$X64" && LC_ALL=C ./elpida-affinity-test --no-detect --processor=0 --repeats=5 --filter=FLAC --csv="$OUT/flac-x64/p.csv" > "$OUT/flac-x64/p.txt" 2>&1
LC_ALL=C ./elpida-affinity-test --no-detect --processor=12 --repeats=5 --filter=FLAC --csv="$OUT/flac-x64/e.csv" > "$OUT/flac-x64/e.txt" 2>&1
date '+end %F %T' >> "$OUT/log-13600k"
sync
systemctl poweroff
