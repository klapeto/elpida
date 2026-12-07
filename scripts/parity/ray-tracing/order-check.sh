#!/bin/bash
# Single-thread ray tracing on CPU 2 at several micro task durations (does a part of a round give the same rays/s as
# many rounds?), then 20 runs single-thread and all CPUs. Writes OUT/results.csv: part,threads,duration,run,result and
# touches OUT/done. Usage: order-check.sh OUT BINARY CONFIGS...   (e.g. ./image-il2 --config=1024 --config=6 --config=1)
OUT=$1; B=$2; shift 2
mkdir -p "$OUT"; echo "part,threads,duration,run,result" > "$OUT/results.csv"
res() { grep -o '"result":[0-9.e+]*' | cut -d: -f2; }
for run in 1 2 3; do for d in 0.5 1 2 5 10 15; do
	echo "order,1,$d,$run,$(taskset -c 2 $B --index=4 "$@" --microtask-duration=$d --format=json | res)" >> "$OUT/results.csv"
done; done
for run in $(seq 20); do
	echo "spread,1,5,$run,$(taskset -c 2 $B --index=4 "$@" --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
	echo "spread,20,5,$run,$($B --index=4 "$@" --concurrency-mode=ChunkInput --microtask-duration=5 --format=json | res)" >> "$OUT/results.csv"
done
touch "$OUT/done"
