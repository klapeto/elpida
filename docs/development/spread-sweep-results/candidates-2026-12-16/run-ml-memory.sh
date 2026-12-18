#!/bin/sh
# Memory check of image classification: MobileNetV2 at 224x224 (the candidate, index 9), 160x160 (10) and 112x112 (11):
# the same 14 MB of weights, activations and compute scaling with the image area. ROUNDS rounds, pinned to PROCESSOR,
# 5 s per run, perf stat with the events in $EV when set. Run from the build's bin directory, inputs in ./in, detached,
# no logins until OUT/done exists. Writes OUT/results.csv: round,index,result and OUT/perf-<round>-<index>.txt.
# IDX overrides the indices: "12 13 14" for the runtime-kernel network at 224, 160 and 112 (2026-12-17).
# Usage: [EV=...] [IDX=...] run-ml-memory.sh OUT PROCESSOR ROUNDS
OUT=$1; P=$2; N=$3
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; echo "EV=${EV:-} IDX=${IDX:-9 10 11}"; } > "$OUT/log"
echo "round,index,result" > "$OUT/results.csv"
sleep 30
for round in $(seq "$N"); do
	for i in ${IDX:-9 10 11}; do
		p=""; [ -n "${EV:-}" ] && p="perf stat -x, -o $OUT/perf-$round-$i.txt -e $EV"
		r=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C $p ./Benchmarks/candidate2-benchmarks --index=$i --affinity=$P \
			--microtask-duration=5 --format=json 2>>"$OUT/log" | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		echo "$round,$i,$r" >> "$OUT/results.csv"
	done
done
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
