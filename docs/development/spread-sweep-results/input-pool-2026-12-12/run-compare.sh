#!/bin/sh
# The three ways to feed the benchmarks that learn their input, one run each per round: "same" = today's input
# repeated (XML: inputs/xml/0.xml, JSON: inputs/json/0.json, zlib decompression: --config=16384), "pool" = the 8
# different inputs of inputs/<kind>/ (zlib decompression: seeded lorem, ELPIDA_TEST_SEEDS) cycled, "big" = one
# larger input (inputs-size/<kind>/s<KB>, zlib decompression --config=<bytes>): 64, 128, 256 and 512 KB
# (zlib decompression 128-512). CPU 0, 3 s, 3 rounds, perf stat (cycles, instructions, branch-misses, L1D load
# misses, $L2EV). Test-only build. Layout: ~/psize/{Benchmarks,inputs,inputs-size}. Output in ~/psize/$OUT.
cd ~/psize || exit 1
OUT=${OUT:-out-compare}; mkdir -p $OUT
echo "round,workload,mode,kb,result" > $OUT/results.csv
EV=cycles,instructions,branch-misses,L1-dcache-load-misses${L2EV:+,$L2EV}
one() {	# workload mode kb env args...
	w=$1; mode=$2; kb=$3; e=$4; shift 4
	p="perf stat -x, -o $OUT/perf-$round-$w-$mode-$kb.txt -e $EV"; [ -n "$NOPERF" ] && p=
	r=$(env $e LC_ALL=C $p "$@" --affinity=0 --microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$w,$mode,$kb,$r" >> $OUT/results.csv
}
web() {	# workload mode kb dir files
	i=0; [ $1 = json ] && i=1
	one $1 $2 $3 "ELPIDA_TEST_POOL=$PWD/$4 ELPIDA_TEST_POOL_FILES=$5" ./Benchmarks/web-benchmarks --index=$i
}
for round in 1 2 3; do
	for w in xml json; do
		web $w same 8 inputs/$w 0
		web $w pool 8 inputs/$w 0,1,2,3,4,5,6,7
		for k in 64 128 256 512; do web $w big $k inputs-size/$w s$k; done
	done
	one zlibdec same 16 "X=1" ./Benchmarks/compression-benchmarks --index=1 --config=16384
	one zlibdec pool 16 "ELPIDA_TEST_SEEDS=0,1,2,3,4,5,6,7 ELPIDA_TEST_LOREM_SIZE=16384" ./Benchmarks/compression-benchmarks --index=1 --config=16384
	for k in 128 256 512; do one zlibdec big $k "X=1" ./Benchmarks/compression-benchmarks --index=1 --config=$((k * 1024)); done
done
touch $OUT/done
