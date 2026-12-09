#!/bin/bash
# pinning-mt.sh with background load: the full run's multi-thread block (C++ Compilation CopyInput DC s, then Tiled 3D
# Ray Tracing ChunkInput DR s), unpinned against --pin-threads, while bgload.py runs a background load started just
# before the block (after REST idle seconds) and stopped after it. Each MODE is name=threads,duty,period for bgload.py
# or none. Rounds rotate the mode order and alternate pinned and unpinned. Run from the package's bin directory.
# Writes OUT/results.csv: background,variant,run,benchmark,start,result and touches OUT/done.
# Env: DC (default 60), DR (default 30), REST (default 120), BGLOAD (default bgload.py next to this script).
# Usage: pinning-bg.sh OUT RUNS MODE...   e.g. none hog=1,1,0.1 bursty=2,0.5,0.2
OUT=$(realpath -m "$1"); N=$2; shift 2
DC=${DC:-60}; DR=${DR:-30}; REST=${REST:-120}; BGLOAD=${BGLOAD:-$(dirname "$(realpath "$0")")/bgload.py}
mkdir -p "$OUT"; echo "background,variant,run,benchmark,start,result" > "$OUT/results.csv"
result() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
block() {	# mode variant run
	local name=${1%%=*} args=${1#*=} pin="" bg=""
	[ "$2" = pinned ] && pin=--pin-threads
	sleep "$REST"
	if [ "$name" != none ]; then setsid python3 "$BGLOAD" ${args//,/ } & bg=$!; sleep 1; fi	# own process group
	local ts=$(date +%s)
	local r=$(LC_ALL=C ./Benchmarks/compilation-benchmarks --index=0 --concurrency-mode=CopyInput $pin \
		--microtask-duration=$DC --format=json | result)
	echo "$name,$2,$3,compilation,$ts,$r" >> "$OUT/results.csv"
	ts=$(date +%s)
	r=$(LC_ALL=C ./Benchmarks/image-benchmarks --index=5 --config=1024 --config=6 --concurrency-mode=ChunkInput $pin \
		--microtask-duration=$DR --format=json | result)
	echo "$name,$2,$3,raytracing,$ts,$r" >> "$OUT/results.csv"
	if [ -n "$bg" ]; then kill -- "-$bg"; wait "$bg" 2>/dev/null; fi
}
modes=("$@")
for run in $(seq "$N"); do
	k=$(( (run - 1) % ${#modes[@]} ))
	for i in $(seq 0 $(( ${#modes[@]} - 1 ))); do
		m=${modes[$(( (i + k) % ${#modes[@]} ))]}
		if (( (run + i) % 2 )); then block "$m" unpinned "$run"; block "$m" pinned "$run"
		else block "$m" pinned "$run"; block "$m" unpinned "$run"; fi
	done
done
touch "$OUT/done"
