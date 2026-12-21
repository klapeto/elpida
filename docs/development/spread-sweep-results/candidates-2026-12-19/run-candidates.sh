#!/bin/sh
# Test-only candidates of 2026-12-19 (candidate3-benchmarks, out/claude/src-cand3): ROUNDS rounds; in each, the sparse
# solver, SAT solving and the parallel spectrogram single-thread pinned to PROCESSOR for 5 s, then the parallel
# spectrogram on the processors MT (comma list) with one pinned thread each, sharing the chunks (ShareInput), as the
# full run's multi-thread block. Run from the build's bin directory, inputs in ./in, detached, no logins until
# OUT/done exists. Writes OUT/results.csv: round,index,mode,result; the candidates' check lines go to OUT/log.
# Usage: run-candidates.sh OUT PROCESSOR ROUNDS MT
OUT=$1; P=$2; N=$3; MT=$4
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
echo "round,index,mode,result" > "$OUT/results.csv"
sleep 30
run() {	# round index mode arguments...
	r=$1 i=$2 m=$3; shift 3
	v=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C ./Benchmarks/candidate3-benchmarks --index=$i "$@" --microtask-duration=5 \
		--format=json 2>>"$OUT/log" | grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
	echo "$r,$i,$m,$v" >> "$OUT/results.csv"
}
for round in $(seq "$N"); do
	for i in 0 1 2; do run "$round" $i st --affinity=$P; done
	run "$round" 2 mt --affinity=$MT --pin-threads --concurrency-mode=2
done
date '+end %F %T' >> "$OUT/log"
touch "$OUT/done"
