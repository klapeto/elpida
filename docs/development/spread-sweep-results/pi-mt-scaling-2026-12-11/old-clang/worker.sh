#!/bin/sh
# One compile loop: compiles test.cpp with the given clang for about SECONDS, then prints
# "<compiles> <seconds from start to the end of the last compile>". Usage: worker.sh <clang> <seconds> <id>
c=$1; secs=$2; id=$3
start=$(date +%s.%N); n=0; last=$start
while :; do
	"$c" -std=gnu++17 -O3 -c -target x86_64-none-none -nostdinc -x c++ test.cpp -o /tmp/oldclang-$id.o || exit 1
	n=$((n + 1)); last=$(date +%s.%N)
	[ $(echo "$last - $start >= $secs" | bc) -eq 1 ] && break
done
echo "$n $(echo "$last - $start" | bc)"
