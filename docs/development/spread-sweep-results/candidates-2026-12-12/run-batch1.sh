#!/bin/sh
# Batch 1 candidates (test-only build, out/claude/src-cand: src/Benchmarks/Candidates) against the full-run benchmarks
# they would replace, single-thread: CPU 0, 3 s, 3 rounds, perf stat with the machine's events in $EV. Inputs in
# ~/pcand/in (files.tar: the 1.25 MB tar of real files of the zlib decompression input; photo.png: 1024x1030 RGB
# NASA photo AS11-40-5903, public domain). Full-run configurations for the current benchmarks. Output ~/pcand/$OUT.
cd ~/pcand || exit 1
OUT=${OUT:-out-batch1}; mkdir -p $OUT
echo "round,workload,result" > $OUT/results.csv
one() {	# name binary args...
	w=$1; b=$2; shift 2
	r=$(ELPIDA_CAND_DIR=$PWD/in LC_ALL=C perf stat -x, -o $OUT/perf-$round-$w.txt -e $EV ./bin/$b "$@" --affinity=0 \
		--microtask-duration=3 --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$w,$r" >> $OUT/results.csv
}
for round in 1 2 3; do
	one sha256 candidate-benchmarks --index=0
	one cand-aes-cbc candidate-benchmarks --index=1
	one aes-gcm candidate-benchmarks --index=2
	one chacha20-poly1305 candidate-benchmarks --index=3
	one rsa-sign candidate-benchmarks --index=4
	one ecdsa-p256 candidate-benchmarks --index=5
	one ed25519 candidate-benchmarks --index=6
	one x25519 candidate-benchmarks --index=7
	one png-decode candidate-benchmarks --index=8
	one rsa-enc encryption-benchmarks --index=0
	one rsa-dec encryption-benchmarks --index=1
	one aes-enc encryption-benchmarks --index=2 --config=131072
	one aes-dec encryption-benchmarks --index=3 --config=131072
	one base64-enc web-benchmarks --index=2 --config=2048
	one base64-dec web-benchmarks --index=3 --config=2048
	one fft math-benchmarks --index=0 --config=2048
	one matmul32 math-benchmarks --index=2
	one matinv4 math-benchmarks --index=3
	one nbody math-benchmarks --index=4
done
touch $OUT/done
