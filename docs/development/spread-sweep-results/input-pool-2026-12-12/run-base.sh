#!/bin/sh
# Provisional base scores of the real-content XML Parsing, Json Parsing and Zlib decompression as implemented in the
# repository (build of the working tree, 2026-12-12): one thread (CPU 0, 10 s) and all CPUs (pinned, CopyInput as the
# full run, 30 s), 3 rounds, the order of the six runs rotated each round, 10 s pause after each run. Default machine
# settings, as the provisional multi-thread base scores (parallel-zlib-2026-12-12/run.sh). Layout: ~/preal/*-benchmarks.
cd ~/preal || exit 1
all=$(seq -s, 0 $(($(nproc) - 1)))
echo "round,benchmark,threads,start,result" > base-results.csv
one() {	# name threads
	case $1 in
	xml) b=web; idx=0 ;;
	json) b=web; idx=1 ;;
	zlibdec) b=compression; idx=1 ;;
	esac
	if [ "$2" = 1 ]; then extra="--affinity=0"; d=10; else extra="--affinity=$all --concurrency-mode=CopyInput --pin-threads"; d=30; fi
	s=$(date +%T)
	r=$(LC_ALL=C ./$b-benchmarks --index=$idx $extra --microtask-duration=$d --format=json | grep -o '"result":[0-9.e+]*' | cut -d: -f2)
	echo "$round,$1,$2,$s,$r" >> base-results.csv
	sleep 10
}
set -- "xml 1" "xml N" "json 1" "json N" "zlibdec 1" "zlibdec N"
for round in 1 2 3; do
	k=$((round - 1)); i=0
	while [ $i -lt 6 ]; do
		j=$(( (i + k) % 6 + 1 )); eval "x=\${$j}"
		one $x; i=$((i + 1))
	done
done
touch base-done
