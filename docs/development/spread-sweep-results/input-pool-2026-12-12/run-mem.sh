#!/bin/sh
# Memory sweep: as run-size.sh, sizes 256 KB to 32 MB (past every L3 measured), ${DUR:-5} s per run, perf events
# per machine in $EV (memory stalls / misses, see README). XML and JSON above 512 KB: inputs-size/make-big.py.
# NOPERF=1: results only. Layout: ~/psize/{Benchmarks,inputs-size}. Output in ~/psize/$OUT.
cd ~/psize || exit 1
OUT=${OUT:-out-mem}; mkdir -p $OUT
[ -e inputs-size/xml/s32768.xml ] || python3 inputs-size/make-big.py inputs-size 1024 2048 4096 8192 16384 32768 > $OUT/inputs.txt
echo "round,workload,kb,bytes,result" > $OUT/results.csv
EV=${EV:-cycles,instructions}
SIZES=${SIZES:-"256 512 1024 2048 4096 8192 16384 32768"}
one() {	# workload kb
	case $1 in
	zlibdec) env=; bytes=$(($2 * 1024)); args="--index=1 --config=$bytes"; bin=compression-benchmarks ;;
	xml|json) env="ELPIDA_TEST_POOL=$PWD/inputs-size/$1 ELPIDA_TEST_POOL_FILES=s$2"; bytes=$(wc -c < inputs-size/$1/s$2.$1)
		bin=web-benchmarks; [ $1 = xml ] && args="--index=0" || args="--index=1" ;;
	esac
	p="perf stat -x, -o $OUT/perf-$round-$1-$2.txt -e $EV"; [ -n "$NOPERF" ] && p=
	r=$(env $env LC_ALL=C $p \
		./Benchmarks/$bin $args --affinity=${CPU:-0} --microtask-duration=${DUR:-5} --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$bytes,$r" >> $OUT/results.csv
}
for round in 1 2 3; do
	s=$SIZES; [ $round = 2 ] && s=$(echo $SIZES | tr ' ' '\n' | sort -rn | tr '\n' ' ')
	for w in ${WORKLOADS:-zlibdec xml json}; do for k in $s; do one $w $k; done; done
done
touch $OUT/done
