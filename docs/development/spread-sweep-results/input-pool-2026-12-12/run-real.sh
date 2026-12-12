#!/bin/sh
# Today's inputs against real content, one run each per round: XML and JSON: today's document repeated against 64 real
# documents of natural sizes cycled (inputs/real/<kind>/c0-c63); regex: today's 12 KB excerpt against the whole book
# (inputs/real/regex/0.txt); zlib decompression: today's 16 KB of generated text against a 1.25 MB tar of real files
# compressed at level 6 (inputs/real/zlib/0.zz). CPU 0, 3 s, 3 rounds, perf stat with the machine's memory events in
# $EV. Test-only build. Layout: ~/psize/{Benchmarks,inputs}. Output in ~/psize/$OUT.
cd ~/psize || exit 1
OUT=${OUT:-out-real}; mkdir -p $OUT
echo "round,workload,mode,result" > $OUT/results.csv
R=$PWD/inputs/real
one() {	# workload mode env args...
	w=$1; mode=$2; e=$3; shift 3
	r=$(env $e LC_ALL=C perf stat -x, -o $OUT/perf-$round-$w-$mode.txt -e $EV "$@" --affinity=0 --microtask-duration=3 \
		--format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$w,$mode,$r" >> $OUT/results.csv
}
C64=$(seq -s, -f 'c%g' 0 63)
for round in 1 2 3; do
	one xml today "ELPIDA_TEST_POOL=$PWD/inputs/xml ELPIDA_TEST_POOL_FILES=0" ./Benchmarks/web-benchmarks --index=0
	one xml real "ELPIDA_TEST_POOL=$R/xml ELPIDA_TEST_POOL_FILES=$C64" ./Benchmarks/web-benchmarks --index=0
	one json today "ELPIDA_TEST_POOL=$PWD/inputs/json ELPIDA_TEST_POOL_FILES=0" ./Benchmarks/web-benchmarks --index=1
	one json real "ELPIDA_TEST_POOL=$R/json ELPIDA_TEST_POOL_FILES=$C64" ./Benchmarks/web-benchmarks --index=1
	one regex today "X=1" ./Benchmarks/web-benchmarks --index=4
	one regex real "ELPIDA_TEST_POOL=$R/regex ELPIDA_TEST_POOL_FILES=0" ./Benchmarks/web-benchmarks --index=4
	one zlibdec today "X=1" ./Benchmarks/compression-benchmarks --index=1 --config=16384
	one zlibdec real "ELPIDA_TEST_POOL=$R/zlib ELPIDA_TEST_POOL_FILES=0 ELPIDA_TEST_PLAIN_SIZE=$(cat $R/zlib/plain-size.txt)" ./Benchmarks/compression-benchmarks --index=1 --config=16384
done
touch $OUT/done
