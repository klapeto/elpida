#!/bin/sh
# Pools of 8, 16 and 32 different documents against today's input repeated and the 512 KB input (no learning),
# XML and JSON (inputs/<kind>/0-31: about 8 KB each, 0 = the embedded document). One run each per round, CPU 0,
# 3 s, 3 rounds, perf stat (cycles, instructions, branch-misses, L1D load misses, $L2EV). Test-only build.
# Layout: ~/psize/{Benchmarks,inputs,inputs-size}. Output in ~/psize/$OUT.
cd ~/psize || exit 1
OUT=${OUT:-out-pool32}; mkdir -p $OUT
echo "round,workload,mode,n,result" > $OUT/results.csv
EV=cycles,instructions,branch-misses,L1-dcache-load-misses${L2EV:+,$L2EV}
run() {	# workload mode n dir files
	i=0; [ $1 = json ] && i=1
	p="perf stat -x, -o $OUT/perf-$round-$1-$2-$3.txt -e $EV"; [ -n "$NOPERF" ] && p=
	r=$(env ELPIDA_TEST_POOL=$PWD/$4 ELPIDA_TEST_POOL_FILES=$5 LC_ALL=C $p ./Benchmarks/web-benchmarks --index=$i \
		--affinity=0 --microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$3,$r" >> $OUT/results.csv
}
list() { seq -s, 0 $(($1 - 1)); }
for round in 1 2 3; do
	for w in xml json; do
		run $w same 1 inputs/$w 0
		for n in 8 16 32; do run $w pool $n inputs/$w $(list $n); done
		run $w big 512 inputs-size/$w s512
	done
done
touch $OUT/done
