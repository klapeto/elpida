#!/bin/bash
# Hybrid CPU (i5-13600K: P-cores CPUs 0-11 with HT, E-cores CPUs 12-19): the full run's multi-thread block pinned
# (--pin-threads, as the full run: thread i on CPU i, every CPU) against unpinned (the OS places the threads),
# alternating, each round starting with the other variant. The four benchmarks with the full run's arguments
# (FullBenchmarkInstances/*.cpp): C++ Compilation (CopyInput, 60 s), Tiled 3D Ray Tracing (1024, 6, ChunkInput, 30 s),
# Tiled Svg Rasterization (1, 0.25, 32, ChunkInput, 30 s), Parallel zlib compression (1048576, 65536, 6, ShareInput,
# 30 s). Each block starts after REST idle seconds, as at the start of a full run's multi-thread block.
# Run from the package's bin directory. Writes OUT/results.csv: variant,run,benchmark,start,load1,result; touches
# OUT/done.
# Usage: hybrid-mt.sh OUT RUNS   (env REST, default 120)
OUT=$(realpath -m "$1"); N=$2; REST=${REST:-120}
mkdir -p "$OUT"; echo "variant,run,benchmark,start,load1,result" > "$OUT/results.csv"
result() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
one() {	# variant run name executable index mode duration configs...
	local v=$1 run=$2 name=$3 exe=$4 idx=$5 mode=$6 dur=$7; shift 7
	local pin=""; [ "$v" = pinned ] && pin=--pin-threads
	local cfg=(); for c in "$@"; do cfg+=("--config=$c"); done
	local ts=$(date +%s) load=$(cut -d' ' -f1 /proc/loadavg)
	local r=$(LC_ALL=C ./Benchmarks/$exe-benchmarks --index=$idx "${cfg[@]}" --concurrency-mode=$mode $pin \
		--microtask-duration=$dur --format=json | result)
	echo "$v,$run,$name,$ts,$load,$r" >> "$OUT/results.csv"
}
block() {	# variant run
	sleep "$REST"
	one "$1" "$2" compilation compilation 0 CopyInput 60
	one "$1" "$2" raytracing image 5 ChunkInput 30 1024 6
	one "$1" "$2" svg image 6 ChunkInput 30 1 0.25 32
	one "$1" "$2" pzlib compression 2 ShareInput 30 1048576 65536 6
}
for run in $(seq "$N"); do
	if (( run % 2 )); then block unpinned "$run"; block pinned "$run"; else block pinned "$run"; block unpinned "$run"; fi
done
touch "$OUT/done"
