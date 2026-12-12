#!/bin/sh
# SQLite memory dependence: the full database (24,277 bills, 2,509 paragraphs) against a quarter of it
# (ELPIDA_CAND_DB_STEP=4: every 4th row and paragraph), same query mix; CPU 0, 5 s, 3 rounds interleaved, perf stat
# with $EV. Output ~/pcand/$OUT.
cd ~/pcand || exit 1
OUT=${OUT:-out-sqlite-size}; mkdir -p $OUT
echo "round,workload,result" > $OUT/results.csv
for round in 1 2 3; do
	for step in 1 4; do
		r=$(ELPIDA_CAND_DB_STEP=$step ELPIDA_CAND_DIR=$PWD/in LC_ALL=C perf stat -x, -o $OUT/perf-$round-sqlite-step$step.txt -e $EV \
			./bin/candidate-benchmarks --index=9 --affinity=0 --microtask-duration=5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
		echo "$round,sqlite-step$step,$r" >> $OUT/results.csv
	done
done
touch $OUT/done
