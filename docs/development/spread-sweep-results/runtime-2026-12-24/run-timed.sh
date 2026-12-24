#!/bin/sh
# One full run (elpida-cli --iterations=1) with its wall time and when each benchmark process starts and ends: a
# poller looks once a second for the running benchmark executable and its arguments (/proc), and logs changes.
# Detached, no logins until OUT/done exists. Usage: run-timed.sh OUT BIN
OUT=$(realpath -m "$1"); BIN=$2
unset LD_PRELOAD
mkdir -p "$OUT"
{ date '+start %F %T'; uname -m; uptime; } > "$OUT/log"
sleep 60
cd "$BIN"
LC_ALL=C ./elpida-cli --iterations=1 --format=json --quiet --output="$OUT/full.json" > "$OUT/cli.log" 2>&1 &
CLI=$!
date '+cli start %s.%N' >> "$OUT/log"
last=""
while kill -0 $CLI 2>/dev/null; do
	cur=$(for p in /proc/[0-9]*; do
		c=$(tr '\0' ' ' < $p/cmdline 2>/dev/null)
		case "$c" in *Benchmarks/*-benchmarks*) echo "$c" ;; esac
	done | head -1)
	if [ "$cur" != "$last" ]; then echo "$(date +%s.%N) $cur" >> "$OUT/procs.log"; last=$cur; fi
	sleep 1
done
wait $CLI; rc=$?
date '+cli end %s.%N' >> "$OUT/log"
echo "exit $rc" >> "$OUT/log"
touch "$OUT/done"
