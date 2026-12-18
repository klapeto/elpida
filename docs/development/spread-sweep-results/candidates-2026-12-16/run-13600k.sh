#!/bin/sh
# i5-13600K (P-cores CPUs 0-11, E-cores 12-19): run-candidates.sh with the x86_64 build on a P-core (CPU 0) and on an
# E-core (CPU 12), then with the i386 build on the P-core. Desktop left idle; LD_PRELOAD unset (the desktop preloads a
# Qt shim). Usage: run-13600k.sh OUT X64_PACKAGE I386_PACKAGE
OUT=$(realpath -m "$1"); X64=$2; I386=$3
unset LD_PRELOAD
mkdir -p "$OUT"
{ date '+start %F %T'; uptime; } > "$OUT/log-13600k"
sleep 60
cd "$X64" && ./run-candidates.sh "$OUT/p-x64" 0 5
./run-candidates.sh "$OUT/e-x64" 12 5
cd "$I386" && ./run-candidates.sh "$OUT/p-i386" 0 5
date '+end %F %T' >> "$OUT/log-13600k"
touch "$OUT/done-13600k"
