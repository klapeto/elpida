#!/bin/sh
# Memory dependence of three batch 3 candidates: full size against a smaller version, interleaved, CPU 0, 3 s,
# 3 rounds, perf stat with $EV: route finding on the whole network (25,285 nodes) against its central quarter
# (roads-small.txt, 8,368 nodes); Box2D with 30 rows and 100 circles against 15 rows and 50 circles; JPEG decode of
# the 1024x1030 photo against a 512x515 one (photo-512.jpg). Output ~/pcand/$OUT.
cd ~/pcand || exit 1
OUT=${OUT:-out-batch3-size}; mkdir -p $OUT
echo "round,workload,result" > $OUT/results.csv
one() {	# name env index
	r=$(env $2 ELPIDA_CAND_DIR=$PWD/in LC_ALL=C perf stat -x, -o $OUT/perf-$round-$1.txt -e $EV ./bin/candidate-benchmarks \
		--index=$3 --affinity=0 --microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$r" >> $OUT/results.csv
}
for round in 1 2 3; do
	one routes-full X=1 16
	one routes-small ELPIDA_CAND_ROADS=roads-small.txt 16
	one box2d-full X=1 15
	one box2d-small ELPIDA_CAND_ROWS=15 15
	one jpeg-full X=1 13
	one jpeg-small ELPIDA_CAND_JPEG=photo-512.jpg 13
done
touch $OUT/done
