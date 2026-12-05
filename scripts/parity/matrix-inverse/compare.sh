#!/bin/bash
# Interleaved comparison of math-benchmarks builds on matrix inverse (--index=3), as a full run runs it.
# See docs/development/run-to-run-spread.md ("Matrix inverse: store forwarding").
#
#   bash compare.sh OUT.csv ROUNDS MODE NAME=BINARY [NAME=BINARY...]
#     e.g. bash compare.sh st.csv 20 st ci=./math-ci final=./math-final
#
# MODE st: single-thread, pinned to CPU (default 2) with taskset. MODE mt: multi-thread like the full run (no affinity,
# --concurrency-mode=2, share input). Each round runs every build once. DURATION (default 5) is the micro task duration.
# Output: round,variant,threads,result. Summary: python3 summary.py OUT.csv
OUT=${1:?usage}; N=${2:?usage}; MODE=${3:?usage}; shift 3
CPU=${CPU:-2}; DURATION=${DURATION:-5}
echo "round,variant,threads,result" > "$OUT"
for r in $(seq "$N"); do
	for e in "$@"; do
		name=${e%%=*}; bin=${e#*=}
		if [ "$MODE" = st ]; then
			x=$(taskset -c "$CPU" "$bin" --index=3 --microtask-duration="$DURATION" --format=json 2>/dev/null)
		else
			x=$("$bin" --index=3 --concurrency-mode=2 --microtask-duration="$DURATION" --format=json 2>/dev/null)
		fi
		echo "$r,$name,$MODE,$(echo "$x" | grep -o '"result":[0-9.e+]*' | cut -d: -f2)" >> "$OUT"
	done
done
