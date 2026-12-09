#!/bin/bash
# The full run's multi-thread block, unpinned (as the full run: no affinity, the OS places the threads) against
# pinned (--pin-threads: thread i on CPU i, every CPU), alternating: C++ Compilation (CopyInput, DC seconds) then
# Tiled 3D Ray Tracing (ChunkInput, 1024 frame, 6x6 samples, DR seconds), as the full run runs them. Each block
# starts after REST idle seconds so turbo/boost budgets refill as at the start of a full run. Rounds alternate which
# variant runs first. Run from the package's bin directory (Linux).
# Writes OUT/results.csv: variant,run,benchmark,start,result and touches OUT/done.
# Env: DC (default 60), DR (default 30), REST (default 120).
# Usage: pinning-mt.sh OUT RUNS
OUT=$(realpath -m "$1"); N=$2
DC=${DC:-60}; DR=${DR:-30}; REST=${REST:-120}
mkdir -p "$OUT"; echo "variant,run,benchmark,start,result" > "$OUT/results.csv"
result() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
block() {	# variant run
	local pin=""; [ "$1" = pinned ] && pin=--pin-threads
	sleep "$REST"
	local ts=$(date +%s)
	local r=$(LC_ALL=C ./Benchmarks/compilation-benchmarks --index=0 --concurrency-mode=CopyInput $pin \
		--microtask-duration=$DC --format=json | result)
	echo "$1,$2,compilation,$ts,$r" >> "$OUT/results.csv"
	ts=$(date +%s)
	r=$(LC_ALL=C ./Benchmarks/image-benchmarks --index=5 --config=1024 --config=6 --concurrency-mode=ChunkInput $pin \
		--microtask-duration=$DR --format=json | result)
	echo "$1,$2,raytracing,$ts,$r" >> "$OUT/results.csv"
}
for run in $(seq "$N"); do
	if (( run % 2 )); then block unpinned "$run"; block pinned "$run"; else block pinned "$run"; block unpinned "$run"; fi
done
touch "$OUT/done"
