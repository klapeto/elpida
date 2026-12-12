#!/bin/sh
# Same input repeated against a pool of 8 different inputs of the same kind and size, single-thread (CPU 0), 3 s per
# run, under perf stat (cycles, instructions, branches, branch-misses). Per workload and round: each of the 8 inputs
# alone (8 runs), and the pool of all 8 cycled one per iteration (1 run); the pool first in rounds 2, the single
# inputs first in rounds 1 and 3. 3 rounds. Test-only build: ELPIDA_TEST_POOL / ELPIDA_TEST_POOL_FILES select the
# inputs (see README). Layout: ~/pool/{Benchmarks,inputs}. Output in ~/pool/out.
cd ~/pool || exit 1
OUT=${OUT:-out}; mkdir -p $OUT
echo "round,workload,mode,files,result" > $OUT/results.csv
EV=cycles,instructions,branches,branch-misses
one() {	# workload mode files
	case $1 in
	xml) bin=web-benchmarks; args="--index=0" ;;
	json) bin=web-benchmarks; args="--index=1" ;;
	regex) bin=web-benchmarks; args="--index=4" ;;
	zlib) bin=compression-benchmarks; args="--index=0 --config=16384" ;;
	esac
	tag="$round-$1-$2-$(echo $3 | tr , _)"
	r=$(ELPIDA_TEST_POOL=$PWD/inputs/$1 ELPIDA_TEST_POOL_FILES=$3 LC_ALL=C perf stat -x, -o $OUT/perf-$tag.txt -e $EV \
		./Benchmarks/$bin $args --affinity=0 --microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$3,$r" >> $OUT/results.csv
}
singles() { for i in 0 1 2 3 4 5 6 7; do one $1 single $i; done; }
for round in 1 2 3; do
	for w in ${WORKLOADS:-xml json regex zlib}; do
		if [ $round = 2 ]; then one $w pool 0,1,2,3,4,5,6,7; singles $w; else singles $w; one $w pool 0,1,2,3,4,5,6,7; fi
	done
done
touch $OUT/done
