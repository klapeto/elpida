#!/bin/sh
# Batch 3 candidates (test-only build, indices 11-16) against the full-run benchmarks they would replace (FFT, 32x32
# matrix multiplication, N-body), single-thread: CPU 0, 3 s, 3 rounds, perf stat with the machine events in $EV.
# Inputs in ~/pcand/in: audio-mono.s16, audio.flac (Mozart, Figaro overture, Musopen, public domain, 60-70 s),
# photo.jpg, photo.png (NASA AS11-40-5903), roads.txt (OpenStreetMap, ODbL). Output ~/pcand/$OUT.
cd ~/pcand || exit 1
OUT=${OUT:-out-batch3}; mkdir -p $OUT
echo "round,workload,result" > $OUT/results.csv
one() {	# name binary args...
	w=$1; b=$2; shift 2
	r=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C perf stat -x, -o $OUT/perf-$round-$w.txt -e $EV ./bin/$b "$@" --affinity=0 \
		--microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$w,$r" >> $OUT/results.csv
}
for round in 1 2 3; do
	one spectrogram candidate-benchmarks --index=11
	one flac-decode candidate-benchmarks --index=12
	one jpeg-decode candidate-benchmarks --index=13
	one photo-filters candidate-benchmarks --index=14
	one box2d candidate-benchmarks --index=15
	one routes candidate-benchmarks --index=16
	one fft math-benchmarks --index=0 --config=2048
	one matmul32 math-benchmarks --index=2
	one nbody math-benchmarks --index=4
done
touch $OUT/done
