#!/bin/sh
# The other 15 single-thread benchmarks of the full run (full-run configurations): the same input repeated against a
# pool of 8 different inputs of the same kind and size, single-thread (CPU 0), 3 s per run, under perf stat (cycles,
# instructions, branches, branch-misses). Per workload and round: each of the 8 inputs alone (8 runs) and the 8
# cycled one per iteration (1 run); the pool first in round 2. 3 rounds. DUR overrides the 3 s. Test-only build, inputs chosen by:
#   ELPIDA_TEST_SEEDS=i,...   generated inputs with seed 12345 + i (lorem text, FFT values, matrices); matrix inverse:
#                             the fixed matrix + 0.37 i on the diagonal; N-body: velocities x (1 + 0.01 i)
#   ELPIDA_TEST_POOL(_FILES)  compilation: inputs/cpp/<i>.cpp (8 variants of the benchmark source, 0 = the original)
#   ELPIDA_TEST_TILES=a,...   tiled ray tracing / tiled SVG / parallel zlib: only these tiles / blocks, cycled
# Layout: ~/pool2/{Benchmarks,inputs}. Output in ~/pool2/$OUT.
cd ~/pool2 || exit 1
OUT=${OUT:-out}; mkdir -p $OUT
echo "round,workload,mode,files,result" > $OUT/results.csv
EV=cycles,instructions,branches,branch-misses
RT_TILES="100 612 1124 1636 2148 2660 3172 3684"
SVG_TILES="10 42 74 106 138 170 202 234"
ZB_TILES="0 2 4 6 8 10 12 14"
one() {	# workload mode list (0-based input indices, comma separated)
	env="ELPIDA_TEST_SEEDS=$3"
	case $1 in
	aesenc) bin=encryption-benchmarks; args="--index=2 --config=131072"; env="$env ELPIDA_TEST_LOREM_SIZE=131072" ;;
	aesdec) bin=encryption-benchmarks; args="--index=3 --config=131072"; env="$env ELPIDA_TEST_LOREM_SIZE=131072" ;;
	rsaenc) bin=encryption-benchmarks; args="--index=0"; env="$env ELPIDA_TEST_LOREM_SIZE=224" ;;
	rsadec) bin=encryption-benchmarks; args="--index=1"; env="$env ELPIDA_TEST_LOREM_SIZE=224" ;;
	b64enc) bin=web-benchmarks; args="--index=2 --config=2048"; env="$env ELPIDA_TEST_LOREM_SIZE=2048" ;;
	b64dec) bin=web-benchmarks; args="--index=3 --config=2048"; env="$env ELPIDA_TEST_LOREM_SIZE=2048" ;;
	zlibdec) bin=compression-benchmarks; args="--index=1 --config=16384"; env="$env ELPIDA_TEST_LOREM_SIZE=16384" ;;
	fft) bin=math-benchmarks; args="--index=0 --config=2048" ;;
	matmul) bin=math-benchmarks; args="--index=2" ;;
	matinv) bin=math-benchmarks; args="--index=3" ;;
	nbody) bin=math-benchmarks; args="--index=4" ;;
	cpp) bin=compilation-benchmarks; args="--index=0"; env="ELPIDA_TEST_POOL=$PWD/inputs/cpp ELPIDA_TEST_POOL_FILES=$3" ;;
	rt|svg|pzlib)
		case $1 in
		rt) bin=image-benchmarks; args="--index=5 --config=1024 --config=6"; t=$RT_TILES ;;
		svg) bin=image-benchmarks; args="--index=6 --config=1 --config=0.25 --config=32"; t=$SVG_TILES ;;
		pzlib) bin=compression-benchmarks; args="--index=2 --config=1048576 --config=65536 --config=6"; t=$ZB_TILES ;;
		esac
		env="ELPIDA_TEST_TILES=$(for i in $(echo $3 | tr , ' '); do echo $t | cut -d' ' -f$((i + 1)); done | paste -sd,)" ;;
	esac
	tag="$round-$1-$2-$(echo $3 | tr , _)"
	r=$(env $env LC_ALL=C perf stat -x, -o $OUT/perf-$tag.txt -e $EV \
		./Benchmarks/$bin $args --affinity=0 --microtask-duration=${DUR:-3} --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$3,$r" >> $OUT/results.csv
}
singles() { for i in 0 1 2 3 4 5 6 7; do one $1 single $i; done; }
for round in 1 2 3; do
	for w in ${WORKLOADS:-aesenc aesdec rsaenc rsadec b64enc b64dec zlibdec fft matmul matinv nbody cpp rt svg pzlib}; do
		if [ $round = 2 ]; then one $w pool 0,1,2,3,4,5,6,7; singles $w; else singles $w; one $w pool 0,1,2,3,4,5,6,7; fi
	done
done
touch $OUT/done
