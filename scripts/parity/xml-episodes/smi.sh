#!/bin/bash
# Counts the SMIs (System Management Interrupts, MSR 0x34) on one CPU during each of N runs of a benchmark pinned to it.
# Run as root (sudo): it loads the msr module to read the counter. Writes OUT/smi.csv (run,result,smis), owned by
# SUDO_USER.
#
#   sudo bash smi.sh N OUT BINARY ARGS...
set -e
N=$1; OUT=$2; BIN=$3; shift 3
CPU=${CPU:-2}
modprobe msr
smi() { od -An -t u8 -j $((0x34)) -N 8 /dev/cpu/$CPU/msr | tr -d " "; }
mkdir -p "$OUT"
echo "run,result,smis" > "$OUT/smi.csv"
for r in $(seq "$N"); do
	a=$(smi)
	res=$(taskset -c "$CPU" "$BIN" "$@" --format=json 2>/dev/null | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	b=$(smi)
	echo "$r,$res,$((b - a))" >> "$OUT/smi.csv"
done
[ -n "$SUDO_USER" ] && chown -R "$SUDO_USER": "$OUT"
