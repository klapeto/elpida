#!/bin/sh
# Batch 2 candidates (test-only build): SQLite app database (index 9) and QuickJS marked + acorn (index 10), single
# thread: CPU 0, 5 s (an iteration is 50-250 ms on the 10900K), 3 rounds, perf stat with the machine's events in $EV.
# Inputs in ~/pcand/in: bills.tsv, book.txt (SQLite); docs.md, marked.umd.js, acorn.js (QuickJS). Output ~/pcand/$OUT.
cd ~/pcand || exit 1
OUT=${OUT:-out-batch2}; mkdir -p $OUT
echo "round,workload,result" > $OUT/results.csv
one() {	# name index
	r=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C perf stat -x, -o $OUT/perf-$round-$1.txt -e $EV ./bin/candidate-benchmarks \
		--index=$2 --affinity=0 --microtask-duration=5 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$r" >> $OUT/results.csv
}
for round in 1 2 3; do
	one sqlite 9
	one quickjs 10
done
touch $OUT/done
