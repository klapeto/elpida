#!/bin/bash
# The Linux side of wpr-pmc-runs.ps1: C++ compilation multi-thread (CopyInput) at 1, 10 (one per core) and 20 threads
# (i9-10900K numbering: CPUs n and n+10 share core n), each run counted with perf stat: instructions, cycles,
# cache-references and cache-misses (on Intel the architectural LLC reference and miss events, the same as Windows'
# LLCReference and LLCMisses). Needs perf_event_paranoid <= 0. Run from the package's bin directory.
# Writes OUT/perf-<layout>-<run>.txt, OUT/results.csv: layout,run,result and touches OUT/done.
# Usage: perf-runs.sh OUT RUNS DURATION
OUT=$1; N=$2; D=$3
COMP=${COMP:-./Benchmarks/compilation-benchmarks}
declare -A AFF=([t1]=--affinity=2 [t10]=--affinity=0,1,2,3,4,5,6,7,8,9 [t20]=)
mkdir -p "$OUT"; echo "layout,run,result" > "$OUT/results.csv"
for run in $(seq "$N"); do for l in t1 t10 t20; do
	r=$(LC_ALL=C perf stat -x, -o "$OUT/perf-$l-$run.txt" -e instructions,cycles,cache-references,cache-misses -- \
		$COMP --index=0 --concurrency-mode=CopyInput ${AFF[$l]} --microtask-duration=$D --format=json \
		| grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$l,$run,$r" >> "$OUT/results.csv"
done; done
touch "$OUT/done"
