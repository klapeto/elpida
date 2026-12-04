#!/bin/bash
# Samples the mispredicted branches of N runs with timestamps (precise attribution, as ../base64-spread/mispredicts.sh)
# and writes OUT/ms-<run>.txt (time, address, symbol+offset) and OUT/msr-<run>.txt (result). Analyze with sites.py.
#
#   bash mispredict-sites.sh N OUT BINARY ARGS...
#
# Sampling slows the run a little; episodes then come less often than without it. CPU (default 2), EVENT
# (default br_misp_retired.all_branches:pp, Intel) and PERIOD (default 20011) can be overridden.
N=$1; OUT=$2; BIN=$3; shift 3
CPU=${CPU:-2}; EVENT=${EVENT:-br_misp_retired.all_branches:pp}; PERIOD=${PERIOD:-20011}
mkdir -p "$OUT"
for r in $(seq "$N"); do
	LC_ALL=C taskset -c "$CPU" perf record -q -e "$EVENT" -c "$PERIOD" -o "$OUT/ms.data" "$BIN" "$@" --format=json 2>/dev/null \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2 > "$OUT/msr-$r.txt"
	LC_ALL=C perf script -i "$OUT/ms.data" -F time,ip,sym,symoff 2>/dev/null > "$OUT/ms-$r.txt"
	rm -f "$OUT/ms.data"
done
