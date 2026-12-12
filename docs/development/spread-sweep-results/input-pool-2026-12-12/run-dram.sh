#!/bin/sh
# How much a pool of 1024 documents (about 8 MB XML, 10 MB JSON) uses DRAM and is affected by it. Per round, XML and
# JSON: pools of 32, 256 and 1024 different documents (inputs/<kind>1024/0-1023, about 8 KB each; 0-31 = the
# 32-document pool), and the control "copies": 1024 separate buffers holding documents 0-31 (each 32 times), the
# 1024-pool's footprint with the 32-pool's content. copies / pool 32 = the memory effect alone, pool 1024 / copies =
# the content effect (variety, learning) at the same footprint. CPU 0, 3 s, 3 rounds, perf stat with the machine's
# memory events in $EV. Test-only build. Layout: ~/psize/{Benchmarks,inputs}. Output in ~/psize/$OUT.
cd ~/psize || exit 1
OUT=${OUT:-out-dram}; mkdir -p $OUT
echo "round,workload,mode,n,result" > $OUT/results.csv
run() {	# workload mode n files
	i=0; [ $1 = json ] && i=1
	p="perf stat -x, -o $OUT/perf-$round-$1-$2-$3.txt -e $EV"; [ -n "$NOPERF" ] && p=
	r=$(env ELPIDA_TEST_POOL=$PWD/inputs/${1}1024 ELPIDA_TEST_POOL_FILES=$4 LC_ALL=C $p ./Benchmarks/web-benchmarks \
		--index=$i --affinity=0 --microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$3,$r" >> $OUT/results.csv
}
list() { seq -s, 0 $(($1 - 1)); }
copies=$(for k in $(seq 32); do list 32; done | paste -sd,)
for round in 1 2 3; do
	for w in xml json; do
		run $w pool 32 $(list 32)
		run $w copies 1024 $copies
		run $w pool 256 $(list 256)
		run $w pool 1024 $(list 1024)
	done
done
touch $OUT/done
