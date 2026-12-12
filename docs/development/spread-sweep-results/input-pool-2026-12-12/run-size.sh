#!/bin/sh
# Size sweep: one input per size, repeated as the benchmarks do, single-thread on CPU ${CPU:-0}, 3 s per run, under
# perf stat (cycles, instructions, branch-misses, L1D load misses, L2 data misses with the machine's event in $L2EV,
# LLC load misses). Workloads: zlib decompression (compression-benchmarks 1, generated lorem ipsum of the size),
# XML and JSON parsing (web-benchmarks 0 / 1, inputs-size/<kind>/s<KB>.<kind> through the test pool). Sizes 8-512 KB;
# 3 rounds, sizes ascending in rounds 1 and 3, descending in round 2. Test-only build (test-only.diff).
# NOPERF=1: results only, no perf (a machine without perf access).
# Layout: ~/psize/{Benchmarks,inputs-size}. Output in ~/psize/$OUT.
cd ~/psize || exit 1
OUT=${OUT:-out-size}; mkdir -p $OUT
echo "round,workload,kb,bytes,result" > $OUT/results.csv
EV=cycles,instructions,branch-misses,L1-dcache-load-misses${L2EV:+,$L2EV}${LLC:+,LLC-load-misses}
SIZES="8 16 32 64 128 256 512"
one() {	# workload kb
	case $1 in
	zlibdec) env=; bytes=$(($2 * 1024)); args="--index=1 --config=$bytes"; bin=compression-benchmarks ;;
	xml|json) env="ELPIDA_TEST_POOL=$PWD/inputs-size/$1 ELPIDA_TEST_POOL_FILES=s$2"; bytes=$(wc -c < inputs-size/$1/s$2.$1)
		bin=web-benchmarks; [ $1 = xml ] && args="--index=0" || args="--index=1" ;;
	esac
	p="perf stat -x, -o $OUT/perf-$round-$1-$2.txt -e $EV"; [ -n "$NOPERF" ] && p=
	r=$(env $env LC_ALL=C $p \
		./Benchmarks/$bin $args --affinity=${CPU:-0} --microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$bytes,$r" >> $OUT/results.csv
}
for round in 1 2 3; do
	s=$SIZES; [ $round = 2 ] && s=$(echo $SIZES | tr ' ' '\n' | sort -rn | tr '\n' ' ')
	for w in ${WORKLOADS:-zlibdec xml json}; do for k in $s; do one $w $k; done; done
done
touch $OUT/done
