#!/bin/bash
# Does run-timed.sh's poller (runtime-2026-12-24) slow the benchmarks? C++ Compilation single-thread (new build,
# unpinned, 3 s window) N rounds, each once alone and once with the poller loop of run-timed.sh running, the order
# alternated per round. First the machine's CPU use over 60 s idle and 60 s with the poller alone.
#
#   bash run-poller.sh OUT.csv N BIN        e.g. bash run-poller.sh p.csv 6 ~/elpida/bin-chacha
OUT=${1:?usage}; N=${2:?usage}; BIN=${3:?usage}
poller() {
	last=""
	while :; do
		cur=$(for p in /proc/[0-9]*; do
			c=$(tr '\0' ' ' < $p/cmdline 2>/dev/null)
			case "$c" in *Benchmarks/*-benchmarks*) echo "$c" ;; esac
		done | head -1)
		[ "$cur" != "$last" ] && last=$cur
		sleep 1
	done
}
echo "round,poller,result" > "$OUT"
{ echo "processes $(ls -d /proc/[0-9]* | wc -l)"; } > "$OUT.log"
sleep 10
# Machine CPU use (/proc/stat "cpu" line) over 60 s idle and over 60 s with the poller running.
head -1 /proc/stat >> "$OUT.log"; sleep 60; head -1 /proc/stat >> "$OUT.log"
( poller ) & P=$!; sleep 60; kill $P; wait $P 2>/dev/null
head -1 /proc/stat >> "$OUT.log"
for r in $(seq "$N"); do
	if [ $((r % 2)) = 1 ]; then order="off on"; else order="on off"; fi
	for m in $order; do
		if [ $m = on ]; then ( poller ) & P=$!; sleep 2; fi
		v=$("$BIN/Benchmarks/compilation-benchmarks" --index=0 --microtask-duration=3 --format=json 2>/dev/null \
			| grep -o '"result":[0-9.e+-]*' | cut -d: -f2)
		if [ $m = on ]; then kill $P; wait $P 2>/dev/null; fi
		echo "$r,$m,$v" >> "$OUT"
	done
done
touch "$OUT.done"
