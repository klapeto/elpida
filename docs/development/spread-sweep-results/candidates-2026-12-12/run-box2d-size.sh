#!/bin/sh
# Box2D scene size, second step: 15 rows and 50 circles against 8 rows and 26 circles, interleaved, CPU 0, 3 s,
# 3 rounds (no perf). Output ~/pcand/$OUT.
cd ~/pcand || exit 1
OUT=${OUT:-out-box2d-size}; mkdir -p $OUT
echo "round,workload,result" > $OUT/results.csv
for round in 1 2 3; do
	for rows in 15 8; do
		r=$(ELPIDA_CAND_ROWS=$rows ELPIDA_CAND_DIR=$PWD/in ./bin/candidate-benchmarks --index=15 --affinity=0 --microtask-duration=3 \
			--format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
		echo "$round,box2d-rows$rows,$r" >> $OUT/results.csv
	done
done
touch $OUT/done
